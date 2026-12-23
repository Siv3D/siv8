//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include "XMLDocument.hpp"
# include <algorithm>
# include <array>
# include <climits>
# include <exception>
# include <Siv3D/Char.hpp>
# include <Siv3D/TextEncoding.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Utility.hpp>
# ifndef XML_STATIC
#	define XML_STATIC
# endif
# include <ThirdParty/expat/expat.h>

namespace s3d::detail
{
	namespace
	{
		using ParseResult = Result<std::shared_ptr<XMLDocument>, XMLParseErrorReason>;
		using Code = XMLParseErrorCode;

		[[nodiscard]]
		static ParseResult Fail(const Code code, String message, const FilePathView path, const size_t line = 0, const size_t character = 0)
		{
			return Err{ XMLParseErrorReason{ code, std::move(message), FilePath{ path }, line, character } };
		}

		[[nodiscard]]
		static bool IsUTF16(const TextEncoding encoding) noexcept
		{
			return ((encoding == TextEncoding::UTF16LE) || (encoding == TextEncoding::UTF16BE));
		}

		[[nodiscard]]
		static bool MatchesEncoding(const TextEncoding input, const std::string_view label) noexcept
		{
			const auto matches = [label](const std::string_view expected)
			{
				return std::ranges::equal(label, expected, CaseInsensitiveEquals);
			};

			if (IsUTF16(input))
			{
				return (matches("UTF-16") || matches((input == TextEncoding::UTF16LE) ? "UTF-16LE" : "UTF-16BE"));
			}

			return matches("UTF-8");
		}

		struct DOMBuilder
		{
			XMLDocument& doc;
			const XMLReadOptions& options;
			XML_Parser parser;
			TextEncoding encoding = TextEncoding::UTF8_NO_BOM;
			uint32 current = XMLDocument::Document;
			size_t depth = 0;
			bool inCData = false;
			Code stopCode = Code::InvalidSyntax;
			const char32* stopMessage = nullptr;
			size_t stopLine = 0;
			size_t stopCharacter = 0;
			std::exception_ptr exception;

			DOMBuilder(XMLDocument& document, const XMLReadOptions& readOptions, XML_Parser p)
				: doc{ document }
				, options{ readOptions }
				, parser{ p }
			{
				XML_SetUserData(parser, this);
				XML_SetStartDoctypeDeclHandler(parser, Doctype);
				XML_SetXmlDeclHandler(parser, Declaration);
				XML_SetElementHandler(parser, StartElement, EndElement);
				XML_SetCharacterDataHandler(parser, Characters);
				XML_SetCdataSectionHandler(parser, StartCData, EndCData);
				XML_SetCommentHandler(parser, Comment);
				XML_SetProcessingInstructionHandler(parser, ProcessingInstruction);
			}

			void stop(const Code code, const char32* message) noexcept
			{
				stopCode = code;
				stopMessage = message;
				stopLine = XML_GetCurrentLineNumber64(parser);
				stopCharacter = (XML_GetCurrentColumnNumber64(parser) + 1);
				XML_StopParser(parser, XML_FALSE);
			}

			// Expat can still deliver an end event for an empty element after a stop.
			// Propagate exceptions only after the C parser has returned.
			template <class F>
			static void Invoke(void* context, F f) noexcept
			{
				auto& b = *static_cast<DOMBuilder*>(context);
				if (b.stopMessage || b.exception)
				{
					return;
				}

				try
				{
					f(b);
				}
				catch (...)
				{
					b.exception = std::current_exception();
					XML_StopParser(b.parser, XML_FALSE);
				}
			}

			[[nodiscard]]
			bool canAppend() noexcept
			{
				// Index 0 is invalid and index 1 represents the document itself.
				if (options.maxNodes && (options.maxNodes <= (doc.nodes.size() - 2)))
				{
					stop(Code::NodeLimitExceeded, U"XML node count limit exceeded.");
					return false;
				}

				return true;
			}

			static void XMLCALL Doctype(void* context, const char*, const char*, const char*, int) noexcept
			{
				static_cast<DOMBuilder*>(context)->stop(Code::DoctypeNotAllowed, U"DOCTYPE is not allowed.");
			}

			static void XMLCALL Declaration(void* context, const char* version, const char* label, const int standalone) noexcept
			{
				Invoke(context, [&](DOMBuilder& b)
				{
					if (label && (not MatchesEncoding(b.encoding, label)))
					{
						b.stop(Code::InvalidEncoding, U"Unsupported or mismatched XML encoding declaration.");
						return;
					}

					auto& out = b.doc.declaration;
					out = "<?xml version=\"";
					out += version;
					out += '"';
					if (label)
					{
						out += " encoding=\"UTF-8\"";
					}

					if (0 <= standalone)
					{
						out += (standalone ? " standalone=\"yes\"" : " standalone=\"no\"");
					}

					out += "?>";
				});
			}

			static void XMLCALL StartElement(void* context, const char* name, const char** attributes) noexcept
			{
				Invoke(context, [&](DOMBuilder& b)
				{
					if (b.options.maxDepth && (b.options.maxDepth <= b.depth))
					{
						b.stop(Code::DepthLimitExceeded, U"XML element depth limit exceeded.");
						return;
					}

					if (not b.canAppend())
					{
						return;
					}

					auto& doc = b.doc;
					const auto key = doc.stash(name);
					const auto start = static_cast<uint32>(doc.attributes.size());
					for (auto a = attributes; *a; a += 2)
					{
						doc.attributes.push_back({ doc.stash(a[0]), doc.stash(a[1]) });
					}

					const auto count = static_cast<uint32>(doc.attributes.size() - start);
					b.current = doc.append(b.current, XMLNodeType::Element, key, { start, count });
					if (b.depth == 0)
					{
						doc.root = b.current;
					}

					++b.depth;
				});
			}

			static void XMLCALL EndElement(void* context, const char*) noexcept
			{
				Invoke(context, [](DOMBuilder& b)
				{
					b.current = b.doc.nodes[b.current].parent;
					--b.depth;
				});
			}

			static void XMLCALL Characters(void* context, const char* data, const int length) noexcept
			{
				Invoke(context, [&](DOMBuilder& b)
				{
					const std::string_view text{ data, static_cast<size_t>(length) };
					auto& doc = b.doc;
					const auto last = doc.nodes[b.current].last;
					// Character references and input buffer boundaries can split a single run.
					if (b.inCData || (doc.nodes[last].type == XMLNodeType::Text))
					{
						doc.bytes.append(text);
						doc.nodes[last].body.size += static_cast<uint32>(text.size());
					}
					else if (b.canAppend())
					{
						doc.append(b.current, XMLNodeType::Text, {}, doc.stash(text));
					}
				});
			}

			static void XMLCALL StartCData(void* context) noexcept
			{
				Invoke(context, [](DOMBuilder& b)
				{
					if (b.canAppend())
					{
						// Preserve empty and adjacent CDATA sections as separate nodes.
						b.doc.append(b.current, XMLNodeType::CData, {}, b.doc.stash(""));
						b.inCData = true;
					}
				});
			}

			static void XMLCALL EndCData(void* context) noexcept
			{
				static_cast<DOMBuilder*>(context)->inCData = false;
			}

			static void XMLCALL Comment(void* context, const char* data) noexcept
			{
				Invoke(context, [&](DOMBuilder& b)
				{
					if (b.canAppend())
					{
						b.doc.append(b.current, XMLNodeType::Comment, {}, b.doc.stash(data));
					}
				});
			}

			static void XMLCALL ProcessingInstruction(void* context, const char* target, const char* data) noexcept
			{
				Invoke(context, [&](DOMBuilder& b)
				{
					if (b.canAppend())
					{
						const auto name = b.doc.stash(target);
						b.doc.append(b.current, XMLNodeType::ProcessingInstruction, name, b.doc.stash(data));
					}
				});
			}
		};

		// Expat may report the start of a malformed character in the previous
		// chunk. XML_GetInputContext64 is unavailable outside of callbacks.
		[[nodiscard]]
		static std::string_view ErrorBytes(const size_t index, const size_t offset, const std::string_view chunk, std::array<char, 8>& boundary)
		{
			if ((offset <= index) && (index < (offset + chunk.size())))
			{
				return chunk.substr((index - offset), 4);
			}

			if ((index < offset) && ((offset - index) <= 4))
			{
				const size_t previous = (offset - index);
				const size_t count = chunk.copy((boundary.data() + 4), (4 - previous));
				return { (boundary.data() + (4 - previous)), (previous + count) };
			}

			return {};
		}

		[[nodiscard]]
		static Code ErrorCode(const XML_Error error, const TextEncoding encoding, const std::string_view input)
		{
			switch (error)
			{
			case XML_ERROR_NO_MEMORY:
				return Code::OutOfMemory;
			case XML_ERROR_NO_ELEMENTS:
				return Code::NoRootElement;
			case XML_ERROR_JUNK_AFTER_DOC_ELEMENT:
				return Code::MultipleRootElements;
			case XML_ERROR_DUPLICATE_ATTRIBUTE:
				return Code::DuplicateAttribute;
			case XML_ERROR_TAG_MISMATCH:
				return Code::MismatchedTag;
			case XML_ERROR_UNDEFINED_ENTITY:
				return Code::UndefinedEntity;
			case XML_ERROR_UNKNOWN_ENCODING:
			case XML_ERROR_INCORRECT_ENCODING:
			case XML_ERROR_PARTIAL_CHAR:
				return Code::InvalidEncoding;
			case XML_ERROR_UNCLOSED_TOKEN:
			case XML_ERROR_INVALID_TOKEN:
			{
				// Expat uses the same error for malformed markup and invalid code units.
				// Check only the first character. The four-byte window can end mid-sequence.
				if (input.empty())
				{
					return Code::InvalidSyntax;
				}

				Result<void, size_t> valid;
				if (IsUTF16(encoding))
				{
					char16 buffer[2]{};
					const size_t copied = input.copy(reinterpret_cast<char*>(buffer), sizeof(buffer));
					const std::u16string_view units{ buffer, (copied / 2) };
					valid = (encoding == TextEncoding::UTF16LE) ? Unicode::ValidateUTF16(units) : Unicode::ValidateUTF16BE(units);
				}
				else
				{
					valid = Unicode::ValidateUTF8(input);
				}

				return ((not valid) && (valid.error() == 0)) ? Code::InvalidEncoding : Code::InvalidSyntax;
			}
			default:
				break;
			}

			return Code::InvalidSyntax;
		}

		[[nodiscard]]
		static ParseResult Parse(const size_t size, const char* bytes, IReader* reader, const XMLReadOptions& options, const FilePathView path)
		try
		{
			// Even UTF-16 expanded to UTF-8 fits in the DOM's 32-bit offsets.
			if ((INT_MAX < size) || (options.maxInputBytes && (options.maxInputBytes < size)))
			{
				return Fail(Code::SizeLimitExceeded, U"XML input byte limit exceeded.", path);
			}

			if (size == 0)
			{
				return Fail(Code::NoRootElement, U"No root element.", path, 1, 1);
			}

			const std::unique_ptr<std::remove_pointer_t<XML_Parser>, decltype(&XML_ParserFree)> parser{ XML_ParserCreate(nullptr), XML_ParserFree };
			if (not parser)
			{
				return Fail(Code::OutOfMemory, U"Failed to allocate XML parser.", path);
			}

			auto doc = std::make_shared<XMLDocument>();
			constexpr size_t ChunkSize = (64 * 1024);
			const size_t hint = Min(size, ChunkSize);
			doc->bytes.reserve(hint);
			doc->nodes.reserve(2 + Min((hint / 32), (options.maxNodes ? options.maxNodes : hint)));
			doc->attributes.reserve(1 + (hint / 32));

			const auto p = parser.get();
			DOMBuilder builder{ *doc, options, p };
			std::array<char, 8> boundary{};
			for (size_t offset = 0; offset < size;)
			{
				const size_t length = Min(ChunkSize, (size - offset));
				const char* data;
				if (reader)
				{
					// Read directly into Expat's buffer. readFully also collects a split BOM.
					auto* buffer = static_cast<char*>(XML_GetBuffer64(p, length));
					if (not buffer)
					{
						return Fail(Code::OutOfMemory, U"Failed to allocate XML input buffer.", path);
					}

					if (not reader->readFully(buffer, static_cast<int64>(length)))
					{
						return Fail(Code::ReadFailed, U"Failed to read XML input.", path);
					}

					data = buffer;
				}
				else
				{
					data = (bytes + offset);
				}

				const std::string_view chunk{ data, length };
				if (offset == 0)
				{
					if (chunk.starts_with("\xFF\xFE"))
					{
						builder.encoding = TextEncoding::UTF16LE;
					}
					else if (chunk.starts_with("\xFE\xFF"))
					{
						builder.encoding = TextEncoding::UTF16BE;
					}
					else if (chunk.substr(0, 2).contains('\0'))
					{
						// Expat also auto-detects UTF-16 without a BOM.
						return Fail(Code::InvalidEncoding, U"UTF-16 XML requires a BOM.", path, 1, 1);
					}

					if (IsUTF16(builder.encoding) && (size % 2))
					{
						return Fail(Code::InvalidEncoding, U"Incomplete UTF-16 code unit.", path);
					}
				}

				const auto final = ((offset + length == size) ? XML_TRUE : XML_FALSE);
				const auto status = (reader ? XML_ParseBuffer64(p, length, final) : XML_Parse64(p, data, length, final));
				if (builder.exception)
				{
					std::rethrow_exception(builder.exception);
				}

				if (builder.stopMessage)
				{
					return Fail(builder.stopCode, builder.stopMessage, path, builder.stopLine, builder.stopCharacter);
				}

				if (status != XML_STATUS_OK)
				{
					const size_t line = XML_GetCurrentLineNumber64(p);
					const size_t character = (XML_GetCurrentColumnNumber64(p) + 1);
					const auto error = XML_GetErrorCode(p);
					if ((error == XML_ERROR_NO_ELEMENTS) && doc->root)
					{
						return Fail(Code::InvalidSyntax, U"Unclosed XML element.", path, line, character);
					}

					const auto index = static_cast<size_t>(XML_GetCurrentByteIndex64(p));
					const auto code = ErrorCode(error, builder.encoding, ErrorBytes(index, offset, chunk, boundary));
					if (code == Code::InvalidEncoding)
					{
						return Fail(code, IsUTF16(builder.encoding) ? U"Invalid UTF-16 sequence." : U"Invalid UTF-8 sequence.", path, line, character);
					}

					return Fail(code, Unicode::FromUTF8(XML_ErrorString(error)), path, line, character);
				}

				if (not final)
				{
					chunk.copy(boundary.data(), 4, (length - 4));
				}

				offset += length;
			}

			return doc;
		}
		catch (const std::bad_alloc&)
		{
			return Fail(Code::OutOfMemory, U"Failed to allocate XML document.", path);
		}
	}

	ParseResult ParseXML(const std::string_view bytes, const XMLReadOptions& options, const FilePathView pathHint)
	{
		return Parse(bytes.size(), bytes.data(), nullptr, options, pathHint);
	}

	ParseResult ReadXML(IReader& reader, const XMLReadOptions& options, const FilePathView pathHint)
	{
		if (not reader.isOpen())
		{
			return Fail(Code::InvalidReader, U"XML reader is not open.", pathHint);
		}

		const int64 size = reader.size();
		const int64 pos = reader.getPos();
		if ((pos < 0) || (size < pos))
		{
			return Fail(Code::InvalidReader, U"Invalid XML reader position.", pathHint);
		}

		return Parse(static_cast<size_t>(size - pos), nullptr, &reader, options, pathHint);
	}
}
