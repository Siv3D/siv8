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

# include <cstring>
# include <type_traits>
# include "TextFileWriterDetail.hpp"
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/Endian.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/UnicodeConverter.hpp>

namespace s3d
{
	namespace
	{
		static bool WriteBytes(BinaryFileWriter& writer, const void* data, const int64 size)
		{
			return (writer.write(data, size) == size);
		}

		// Bound temporary storage even when writing an entire file in a single call.
		static constexpr size_t ChunkSize = 32 * 1024;

		template <class Char>
		static void EncodeText(const StringView s, std::basic_string<Char>& buffer)
		{
			constexpr bool UTF8 = std::is_same_v<Char, char8>;
			std::conditional_t<UTF8, UTF32toUTF8_Converter, UTF32toUTF16_Converter> converter;
			buffer.resize_and_overwrite((s.size() * (UTF8 ? 4 : 2)), [&](Char* dst, size_t) noexcept
			{
				Char* out = dst;
				for (const char32 ch : s)
				{
					if (ch == U'\r')
					{
						continue;
					}
					if (ch == U'\n')
					{
						*out++ = '\r';
					}

					if (ch < (UTF8 ? 0x80 : 0xD800))
					{
						*out++ = static_cast<Char>(ch);
					}
					else
					{
						const size_t n = converter.put(ch);
						std::memcpy(out, converter.data(), (n * sizeof(Char)));
						out += n;
					}
				}
				return static_cast<size_t>(out - dst);
			});
		}

		static void NormalizeUTF8(const std::string_view s, std::string& buffer)
		{
			buffer.resize_and_overwrite((s.size() * 2), [&](char* dst, size_t) noexcept
			{
				char* out = dst;
				for (const char ch : s)
				{
					if (ch == '\r')
					{
						continue;
					}
					if (ch == '\n')
					{
						*out++ = '\r';
					}
					*out++ = ch;
				}
				return static_cast<size_t>(out - dst);
			});
		}

		static void ConvertToUTF16(const std::string_view s, std::u16string& buffer)
		{
			Unicode::UTF8ToUTF16(s, buffer);
			if ((not buffer.empty()) || s.empty())
			{
				return;
			}

			// The bulk conversion failed. Preserve valid text around malformed sequences.
			UTF8toUTF32_Converter decoder;
			UTF32toUTF16_Converter encoder;
			for (size_t i = 0; i < s.size();)
			{
				const auto result = decoder.put(s[i]);
				i += result.consumed;
				if (result.status != UnicodeDecodeStatus::NeedMore)
				{
					const size_t n = encoder.put(decoder.get());
					buffer.append(encoder.data(), n);
				}
			}

			if (decoder.finish())
			{
				buffer.push_back(u'\uFFFD');
			}
		}

		static bool WriteUTF16(BinaryFileWriter& writer, std::u16string& buffer, const bool bigEndian)
		{
			if (bigEndian)
			{
				for (char16& ch : buffer)
				{
					ch = SwapEndian(static_cast<uint16>(ch));
				}
			}
			return WriteBytes(writer, buffer.data(), (buffer.size() * sizeof(char16)));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	open
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::open(const FilePathView path, const FileWriteMode writeMode, TextEncoding encoding)
	{
		close();

		// Read the BOM before opening the exclusive write handle on Windows.
		int64 originalSize = 0;
		if ((writeMode == FileWriteMode::Append) && (not path.contains(U'\0')) && FileSystem::Exists(path))
		{
			const BinaryFileReader reader{ path };
			if (not reader)
			{
				return false;
			}

			originalSize = reader.size();
			if (originalSize && (not Unicode::GetTextEncoding(reader, encoding)))
			{
				LOG_FAIL(fmt::format("TextFileWriter: Failed to detect the encoding of \"{}\"", path.toUTF8()));
				return false;
			}

			// Appending after half a UTF-16 unit would misalign every new character.
			if (((encoding == TextEncoding::UTF16LE) || (encoding == TextEncoding::UTF16BE)) && (originalSize % 2))
			{
				LOG_FAIL(fmt::format("TextFileWriter: Cannot append to \"{}\" with an incomplete UTF-16 code unit at byte {}",
					path.toUTF8(), (originalSize - 1)));
				return false;
			}
		}

		// Keep an earlier output error until the new append target has passed both checks.
		if (writeMode == FileWriteMode::Append)
		{
			BinaryFileWriter target{ path, writeMode };
			if (not target)
			{
				return false;
			}

			if (target.size() != originalSize)
			{
				LOG_FAIL(fmt::format("TextFileWriter: Size of \"{}\" changed while opening for append", path.toUTF8()));
				return false;
			}

			m_binaryWriter = std::move(target);
		}
		else if (not m_binaryWriter.open(path, writeMode))
		{
			return false;
		}

		m_encoding = encoding;
		if ((originalSize == 0) && (not writeBOM()))
		{
			close();
			return false;
		}

		return true;
	}

	bool TextFileWriter::TextFileWriterDetail::writeBOM()
	{
		switch (m_encoding)
		{
		case TextEncoding::UTF8_WITH_BOM:
			return m_binaryWriter.write(BOM_UTF8);
		case TextEncoding::UTF16LE:
			return m_binaryWriter.write(BOM_UTF16LE);
		case TextEncoding::UTF16BE:
			return m_binaryWriter.write(BOM_UTF16BE);
		default:
			return true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	close
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::close()
	{
		m_encoding = TextEncoding::UTF8_NO_BOM;
		return m_binaryWriter.close();
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::flush()
	{
		return m_binaryWriter.flush();
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasError
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::hasError() const noexcept
	{
		return m_binaryWriter.hasError();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOpen
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::isOpen() const noexcept
	{
		return m_binaryWriter.isOpen();
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::clear()
	{
		if (not isOpen())
		{
			return false;
		}

		m_binaryWriter.clear();
		return ((not hasError()) && writeBOM());
	}

	////////////////////////////////////////////////////////////////
	//
	//	write
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::write(const StringView s)
	{
		if ((not isOpen()) || hasError())
		{
			return false;
		}

		const bool utf16 = ((m_encoding == TextEncoding::UTF16LE) || (m_encoding == TextEncoding::UTF16BE));
		for (size_t pos = 0; pos < s.size(); pos += ChunkSize)
		{
			const auto chunk = s.substr(pos, ChunkSize);
			if (utf16)
			{
				EncodeText(chunk, m_utf16);
				if (not WriteUTF16(m_binaryWriter, m_utf16, (m_encoding == TextEncoding::UTF16BE)))
				{
					return false;
				}
			}
			else
			{
				EncodeText(chunk, m_utf8);
				if (not WriteBytes(m_binaryWriter, m_utf8.data(), m_utf8.size()))
				{
					return false;
				}
			}
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	writeNewLine
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::writeNewLine()
	{
		switch (m_encoding)
		{
		case TextEncoding::UTF16LE:
			return WriteBytes(m_binaryWriter, u"\r\n", 4);
		case TextEncoding::UTF16BE:
			return WriteBytes(m_binaryWriter, "\0\r\0\n", 4);
		default:
			return WriteBytes(m_binaryWriter, "\r\n", 2);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	writeUTF8
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::TextFileWriterDetail::writeUTF8(std::string_view s)
	{
		if ((not isOpen()) || hasError())
		{
			return false;
		}

		const bool utf16 = ((m_encoding == TextEncoding::UTF16LE) || (m_encoding == TextEncoding::UTF16BE));
		const bool normalize = ((s.find('\n') != std::string_view::npos) || (s.find('\r') != std::string_view::npos));
		if ((not utf16) && (not normalize))
		{
			return WriteBytes(m_binaryWriter, s.data(), s.size());
		}

		while (not s.empty())
		{
			size_t n = Min(s.size(), ChunkSize);
			if (utf16 && (n < s.size()))
			{
				// A UTF-8 scalar can have up to three continuation bytes.
				while (((ChunkSize - 3) < n) && ((s[n] & 0xC0) == 0x80))
				{
					--n;
				}
			}

			std::string_view chunk = s.substr(0, n);
			s.remove_prefix(n);
			if (normalize)
			{
				NormalizeUTF8(chunk, m_utf8);
				chunk = m_utf8;
			}

			if (utf16)
			{
				ConvertToUTF16(chunk, m_utf16);
				if (not WriteUTF16(m_binaryWriter, m_utf16, (m_encoding == TextEncoding::UTF16BE)))
				{
					return false;
				}
			}
			else if (not WriteBytes(m_binaryWriter, chunk.data(), chunk.size()))
			{
				return false;
			}
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	encoding
	//
	////////////////////////////////////////////////////////////////

	TextEncoding TextFileWriter::TextFileWriterDetail::encoding() const noexcept
	{
		return m_encoding;
	}

	////////////////////////////////////////////////////////////////
	//
	//	path
	//
	////////////////////////////////////////////////////////////////

	const FilePath& TextFileWriter::TextFileWriterDetail::path() const noexcept
	{
		return m_binaryWriter.path();
	}
}
