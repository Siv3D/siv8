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

# include <Siv3D/XML.hpp>
# include <climits>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/Demangle.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/FormatLiteral.hpp>
# include <ThirdParty/fast_float/fast_float.h>
# include "XMLDocument.hpp"

namespace s3d
{
	namespace
	{
		using Document = detail::XMLDocument;
		using XMLResult = Result<XML, Array<XMLParseErrorReason>>;

		[[nodiscard]]
		static XMLResult Failure(XMLParseErrorReason error)
		{
			Array<XMLParseErrorReason> errors;
			errors.push_back(std::move(error));
			return Err{ std::move(errors) };
		}

		[[nodiscard]]
		static uint32 FindElement(const Document& doc, uint32 index, const std::string_view name = {}) noexcept
		{
			while (index)
			{
				const auto& node = doc.nodes[index];
				if ((node.type == XMLNodeType::Element) && (name.empty() || (doc.view(node.name) == name)))
				{
					break;
				}

				index = node.next;
			}

			return index;
		}

		enum class TextMode
		{
			Direct,
			Descendants,
			Scalar,
		};

		// Use the stored UTF-8 directly until a second nonempty text fragment is encountered.
		[[nodiscard]]
		static Optional<std::string_view> CollectText(const Document& doc, const uint32 element, const TextMode mode, std::string& buffer)
		{
			std::string_view result;
			uint32 index = doc.nodes[element].first;
			while (index)
			{
				const auto& node = doc.nodes[index];
				if (node.type == XMLNodeType::Element)
				{
					if (mode == TextMode::Scalar)
					{
						return none;
					}

					if ((mode == TextMode::Descendants) && node.first)
					{
						index = node.first;
						continue;
					}
				}
				else if (((node.type == XMLNodeType::Text) || (node.type == XMLNodeType::CData)) && node.body.size)
				{
					const auto part = doc.view(node.body);
					if (result.empty())
					{
						result = part;
					}
					else
					{
						if (buffer.empty())
						{
							buffer.assign(result);
						}

						buffer.append(part);
						result = buffer;
					}
				}

				while ((not doc.nodes[index].next) && (doc.nodes[index].parent != element))
				{
					index = doc.nodes[index].parent;
				}

				index = doc.nodes[index].next;
			}

			return result;
		}
	}

	namespace detail
	{
		template <class Float>
		Optional<Float> ParseXMLFloat(std::string_view text) noexcept
		{
			const auto end = text.find_last_not_of(" \t\r\n");
			if (end == std::string_view::npos)
			{
				return none;
			}

			// Unlike parsing a prefix, an XML value must consume the entire field.
			using fast_float::chars_format;
			constexpr auto flags = (chars_format::general | chars_format::skip_white_space | chars_format::allow_leading_plus);
			const auto last = (text.data() + end + 1);
			Float value;
			const auto [ptr, ec] = fast_float::from_chars(text.data(), last, value, flags);
			if ((ec != std::errc{}) || (ptr != last))
			{
				return none;
			}

			return value;
		}

		template Optional<float> ParseXMLFloat<float>(std::string_view) noexcept;
		template Optional<double> ParseXMLFloat<double>(std::string_view) noexcept;

		uint32 NextXMLNode(const XMLDocument& doc, const uint32 index) noexcept
		{
			return doc.nodes[index].next;
		}

		uint32 NextXMLElement(const XMLDocument& doc, const uint32 index, const uint32 filter) noexcept
		{
			return FindElement(doc, doc.nodes[index].next, doc.view(doc.nodes[filter].name));
		}

		[[noreturn]]
		void ThrowXMLGetError(const char* source, const char* type, const StringView name)
		{
			throw Error{ U"{}::get<{}>() failed for \"{}\""_fmt(Unicode::FromUTF8(source), Demangle(type), name) };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	XML
	//
	////////////////////////////////////////////////////////////////

	XMLElement XML::root() const noexcept
	{
		return m_document ? XMLElement{ m_document, m_document->root } : XMLElement{};
	}

	XMLView<XMLNode> XML::nodes() const noexcept
	{
		return{ m_document, (m_document ? m_document->nodes[Document::Document].first : 0) };
	}

	String XML::format() const
	{
		return Unicode::FromUTF8(formatUTF8());
	}

	std::string XML::formatUTF8() const
	{
		return m_document ? m_document->formatUTF8() : std::string{};
	}

	bool XML::save(const FilePathView path) const
	{
		if (not isValid())
		{
			return false;
		}

		const std::string bytes = formatUTF8();
		BinaryFileWriter writer{ path };
		if (not writer)
		{
			return false;
		}

		const int64 size = static_cast<int64>(bytes.size());
		const int64 written = writer.write(bytes.data(), size);
		return (writer.close() && (written == size));
	}

	XML XML::Parse(const std::string_view content, const XMLReadOptions& options, const FilePathView pathHint)
	{
		return ParseResult(content, options, pathHint).value_or(XML{});
	}

	XML XML::Parse(const StringView content, const XMLReadOptions& options, const FilePathView pathHint)
	{
		return ParseResult(content, options, pathHint).value_or(XML{});
	}

	XMLResult XML::ParseResult(const std::string_view content, const XMLReadOptions& options, const FilePathView pathHint)
	{
		return FromResult(detail::ParseXML(content, options, pathHint));
	}

	XMLResult XML::ParseResult(const StringView content, const XMLReadOptions& options, const FilePathView pathHint)
	{
		// Each code point requires at least one UTF-8 byte. The parser checks the exact size.
		if ((INT_MAX < content.size()) || (options.maxInputBytes && (options.maxInputBytes < content.size())))
		{
			return Failure({ XMLParseErrorCode::SizeLimitExceeded, U"XML input byte limit exceeded.", FilePath{ pathHint } });
		}

		const std::string utf8 = Unicode::ToUTF8(content);
		if (utf8.empty() && (not content.isEmpty()))
		{
			return Failure({ XMLParseErrorCode::InvalidEncoding, U"Invalid UTF-32 input.", FilePath{ pathHint } });
		}

		return ParseResult(utf8, options, pathHint);
	}

	XML XML::Load(const FilePathView path, const XMLReadOptions& options)
	{
		return LoadResult(path, options).value_or(XML{});
	}

	XML XML::Load(IReader& reader, const XMLReadOptions& options)
	{
		return LoadResult(reader, options).value_or(XML{});
	}

	XML XML::Load(std::unique_ptr<IReader> reader, const XMLReadOptions& options)
	{
		return LoadResult(std::move(reader), options).value_or(XML{});
	}

	XMLResult XML::LoadResult(const FilePathView path, const XMLReadOptions& options)
	{
		BinaryFileReader reader{ path };
		return FromResult(detail::ReadXML(reader, options, path));
	}

	XMLResult XML::LoadResult(IReader& reader, const XMLReadOptions& options)
	{
		return FromResult(detail::ReadXML(reader, options, U""));
	}

	XMLResult XML::LoadResult(std::unique_ptr<IReader> reader, const XMLReadOptions& options)
	{
		if (not reader)
		{
			return Failure({ XMLParseErrorCode::InvalidReader, U"Null XML reader.", {} });
		}

		return LoadResult(*reader, options);
	}

	XMLResult XML::FromResult(Result<std::shared_ptr<detail::XMLDocument>, XMLParseErrorReason>&& result)
	{
		if (not result)
		{
			return Failure(std::move(result.error()));
		}

		XML xml;
		xml.m_document = std::move(*result);
		return xml;
	}

	void Formatter(FormatData& formatData, const XML& xml)
	{
		formatData.string.append(xml.format());
	}

	////////////////////////////////////////////////////////////////
	//
	//	XMLParseErrorReason
	//
	////////////////////////////////////////////////////////////////

	String XMLParseErrorReason::format() const
	{
		String result = path;
		if (line)
		{
			result += U"({},{})"_fmt(line, character);
		}

		if (not result.isEmpty())
		{
			result += U": ";
		}

		result += message;
		return result;
	}

	void Formatter(FormatData& formatData, const XMLParseErrorReason& error)
	{
		formatData.string.append(error.format());
	}

	////////////////////////////////////////////////////////////////
	//
	//	XMLElement
	//
	////////////////////////////////////////////////////////////////

	String XMLElement::name() const
	{
		return isValid() ? Unicode::FromUTF8(m_document->view(m_document->nodes[m_index].name)) : String{};
	}

	String XMLElement::text() const
	{
		std::string buffer;
		return isValid() ? Unicode::FromUTF8(*CollectText(*m_document, m_index, TextMode::Direct, buffer)) : String{};
	}

	String XMLElement::textContent() const
	{
		std::string buffer;
		return isValid() ? Unicode::FromUTF8(*CollectText(*m_document, m_index, TextMode::Descendants, buffer)) : String{};
	}

	Optional<std::string_view> XMLElement::simpleText(std::string& buffer) const
	{
		if (not isValid())
		{
			return none;
		}

		return CollectText(*m_document, m_index, TextMode::Scalar, buffer);
	}

	XMLElement XMLElement::child(const StringView name) const
	{
		return child(Unicode::ToUTF8(name));
	}

	XMLElement XMLElement::child(const std::string_view name) const noexcept
	{
		if (isValid() && (not name.empty()))
		{
			if (const uint32 id = FindElement(*m_document, m_document->nodes[m_index].first, name))
			{
				return{ m_document, id };
			}
		}

		return{};
	}

	XMLElement XMLElement::at(const StringView name) const
	{
		return at(Unicode::ToUTF8(name));
	}

	XMLElement XMLElement::at(const std::string_view name) const
	{
		if (auto element = child(name))
		{
			return element;
		}

		throw Error{ U"XMLElement::at(\"{}\"): child element was not found"_fmt(Unicode::FromUTF8(name)) };
	}

	XMLElement XMLElement::parent() const noexcept
	{
		if (isValid() && (m_document->nodes[m_index].parent != Document::Document))
		{
			return{ m_document, m_document->nodes[m_index].parent };
		}

		return{};
	}

	XMLElement XMLElement::firstChild() const noexcept
	{
		if (isValid())
		{
			if (const uint32 id = FindElement(*m_document, m_document->nodes[m_index].first))
			{
				return{ m_document, id };
			}
		}

		return{};
	}

	XMLElement XMLElement::nextSibling() const noexcept
	{
		if (isValid())
		{
			if (const uint32 id = detail::NextXMLElement(*m_document, m_index, 0))
			{
				return{ m_document, id };
			}
		}

		return{};
	}

	XMLView<XMLElement> XMLElement::children() const noexcept
	{
		return{ m_document, firstChild().m_index };
	}

	XMLView<XMLElement> XMLElement::children(const StringView name) const
	{
		return children(Unicode::ToUTF8(name));
	}

	XMLView<XMLElement> XMLElement::children(const std::string_view name) const noexcept
	{
		// The first match owns the name used to filter subsequent siblings.
		const uint32 first = child(name).m_index;
		return{ m_document, first, first };
	}

	XMLView<XMLNode> XMLElement::nodes() const noexcept
	{
		return{ m_document, (isValid() ? m_document->nodes[m_index].first : 0) };
	}

	XMLAttribute XMLElement::attribute(const StringView name) const
	{
		return attribute(Unicode::ToUTF8(name));
	}

	XMLAttribute XMLElement::attribute(const std::string_view name) const noexcept
	{
		if (isValid())
		{
			const auto range = m_document->nodes[m_index].body;
			for (uint32 i = range.start; i < (range.start + range.size); ++i)
			{
				if (m_document->view(m_document->attributes[i].name) == name)
				{
					return{ m_document, i };
				}
			}
		}

		return{};
	}

	XMLView<XMLAttribute> XMLElement::attributes() const noexcept
	{
		const auto range = isValid() ? m_document->nodes[m_index].body : Document::Span{};
		return{ m_document, (range.size ? range.start : 0), (range.start + range.size) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	XMLAttribute
	//
	////////////////////////////////////////////////////////////////

	String XMLAttribute::name() const
	{
		return isValid() ? Unicode::FromUTF8(m_document->view(m_document->attributes[m_index].name)) : String{};
	}

	String XMLAttribute::value() const
	{
		return isValid() ? Unicode::FromUTF8(valueUTF8()) : String{};
	}

	std::string_view XMLAttribute::valueUTF8() const noexcept
	{
		return m_document->view(m_document->attributes[m_index].value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	XMLNode
	//
	////////////////////////////////////////////////////////////////

	XMLNodeType XMLNode::type() const noexcept
	{
		return *this ? m_document->nodes[m_index].type : XMLNodeType::Invalid;
	}

	String XMLNode::name() const
	{
		return *this ? Unicode::FromUTF8(m_document->view(m_document->nodes[m_index].name)) : String{};
	}

	String XMLNode::value() const
	{
		if (*this && (type() != XMLNodeType::Element))
		{
			return Unicode::FromUTF8(m_document->view(m_document->nodes[m_index].body));
		}

		return{};
	}

	XMLElement XMLNode::asElement() const noexcept
	{
		return (type() == XMLNodeType::Element) ? XMLElement{ m_document, m_index } : XMLElement{};
	}

	XMLElement XMLNode::parent() const noexcept
	{
		if (*this && (m_document->nodes[m_index].parent != Document::Document))
		{
			return{ m_document, m_document->nodes[m_index].parent };
		}

		return{};
	}
}
