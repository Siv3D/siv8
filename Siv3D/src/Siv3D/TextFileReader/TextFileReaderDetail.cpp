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

# include "TextFileReaderDetail.hpp"
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/MemoryViewReader.hpp>
# include <Siv3D/UnicodeConverter.hpp>
# include <cstring>
# include <exception>

namespace s3d
{
	namespace
	{
		static size_t RemoveCR(char* const data, const size_t size)
		{
			char* const end = (data + size);
			char* dst = std::find(data, end, '\r');
			if (dst == end)
			{
				return size;
			}

			// Short runs favor the standard compactor over a search and move per run.
			constexpr size_t MinRunLength = 256;
			if (static_cast<size_t>(dst - data) < MinRunLength)
			{
				return (std::remove(dst, end, '\r') - data);
			}

			char* src = (dst + 1);
			while (src < end)
			{
				char* const next = std::find(src, end, '\r');
				size_t count = (next - src);
				if ((count < MinRunLength) && (next != end))
				{
					count = (std::remove(src, end, '\r') - src);
					std::memmove(dst, src, count);
					return (dst + count - data);
				}

				std::memmove(dst, src, count);
				dst += count;
				if (next == end)
				{
					break;
				}
				src = (next + 1);
			}
			return (dst - data);
		}

		static void DecodeUTF8(const std::string_view s, String& dst)
		{
			// Use the bulk converter for valid UTF-8. Only malformed input needs a retry.
			Unicode::FromUTF8(s, dst);
			if ((not dst.empty()) || s.empty())
			{
				return;
			}

			UTF8toUTF32_Converter converter;
			for (size_t i = 0; i < s.size();)
			{
				const auto result = converter.put(static_cast<char8>(s[i]));
				if (result.status != UnicodeDecodeStatus::NeedMore)
				{
					dst.push_back(converter.get());
				}
				i += result.consumed;
			}

			if (converter.finish())
			{
				dst.push_back(converter.get());
			}
		}

		static void AppendLine(Array<std::string>& lines, const std::string_view s)
		{
			lines.emplace_back(s);
		}

		static void AppendLine(Array<String>& lines, const std::string_view s)
		{
			DecodeUTF8(s, lines.emplace_back());
		}

		static void AppendCodePoint(String& dst, const char32 ch)
		{
			dst.push_back(ch);
		}

		static void AppendCodePoint(std::string& dst, const char32 ch)
		{
			if (ch < 0x80)
			{
				dst.push_back(static_cast<char>(ch));
				return;
			}

			UTF32toUTF8_Converter converter;
			const size_t count = converter.put(ch);
			dst.append(reinterpret_cast<const char*>(converter.data()), count);
		}

		template <class Text>
		void AppendCodePoint(Array<Text>& lines, const char32 ch)
		{
			if (lines.empty())
			{
				lines.emplace_back();
			}

			if (ch == U'\n')
			{
				lines.emplace_back();
			}
			else
			{
				AppendCodePoint(lines.back(), ch);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	open
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::open(const FilePathView path, const Optional<TextEncoding>& encoding)
	{
		// path may refer to our previous fullPath.
		auto file = std::make_unique<BinaryFileReader>(path);
		FilePath fullPath = file->path();
		if (not open(std::move(file), encoding))
		{
			return false;
		}

		m_fullPath = std::move(fullPath);
		return true;
	}

	bool TextFileReader::TextFileReaderDetail::open(std::unique_ptr<IReader> reader, const Optional<TextEncoding>& encoding)
	{
		close();
		if ((not reader) || (not reader->isOpen()))
		{
			return false;
		}

		const int64 pos = reader->getPos();
		const int64 size = reader->size();
		if ((pos < 0) || (size < pos))
		{
			return false;
		}

		const int64 remaining = (size - pos);
		int64 prefixSize = 0;
		TextEncoding detected = TextEncoding::UTF8_NO_BOM;
		if ((not encoding) || (*encoding != TextEncoding::UTF8_NO_BOM))
		{
			if (reader->supportsLookahead())
			{
				if (not Unicode::GetTextEncoding(*reader, detected))
				{
					return false;
				}
			}
			else if (2 <= remaining)
			{
				// Retain the bytes following the BOM without seeking the source back.
				ensureBuffer();
				prefixSize = Min(remaining, static_cast<int64>(sizeof(BOM_UTF8)));
				if (not reader->readFully(m_buffer.get(), prefixSize))
				{
					return false;
				}

				const MemoryViewReader prefix{ m_buffer.get(), static_cast<size_t>(prefixSize) };
				if (not Unicode::GetTextEncoding(prefix, detected))
				{
					return false;
				}
			}

			if (encoding && (*encoding != detected))
			{
				return false;
			}
		}

		const int64 bomSize = Unicode::GetBOMSize(detected);
		if (prefixSize)
		{
			m_bufferPos = static_cast<size_t>(bomSize);
			m_bufferLength = static_cast<size_t>(prefixSize);
			m_remaining = (remaining - prefixSize);
		}
		else
		{
			if ((remaining < bomSize) || (bomSize && (reader->skip(bomSize) != (pos + bomSize))))
			{
				return false;
			}

			m_remaining = (remaining - bomSize);
		}

		m_encoding = detected;
		m_reader = std::move(reader);
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	close
	//
	////////////////////////////////////////////////////////////////

	void TextFileReader::TextFileReaderDetail::close()
	{
		m_reader.reset();
		m_fullPath.clear();
		m_encoding = TextEncoding::UTF8_NO_BOM;
		m_hasError = false;
		m_remaining = 0;
		m_bufferPos = 0;
		m_bufferLength = 0;
		m_pendingUTF16 = none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOpen
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::isOpen() const noexcept
	{
		return (m_reader != nullptr);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEOF
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::isEOF() const noexcept
	{
		return (isOpen() && (not m_hasError) && (m_remaining == 0)
			&& (m_bufferPos == m_bufferLength) && (not m_pendingUTF16));
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasError
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::hasError() const noexcept
	{
		return m_hasError;
	}

	////////////////////////////////////////////////////////////////
	//
	//	readChar
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::readChar(char32& ch)
	{
		while (isUTF16() ? readCodePointUTF16(ch) : readCodePointUTF8(ch))
		{
			if (ch != U'\r')
			{
				return true;
			}
		}

		ch = U'\0';
		return false;
	}

	////////////////////////////////////////////////////////////////
	//
	//	readLine
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::readLine(std::string& line)
	{
		line.clear();
		if (isUTF16())
		{
			return readDecoded(line, [this](char32& ch) { return readCodePointUTF16(ch); }, true);
		}

		return readLineUTF8(line);
	}

	bool TextFileReader::TextFileReaderDetail::readLine(String& line)
	{
		line.clear();
		if (isUTF16())
		{
			return readDecoded(line, [this](char32& ch) { return readCodePointUTF16(ch); }, true);
		}

		return readDecoded(line, [this](char32& ch) { return readCodePointUTF8(ch); }, true);
	}

	////////////////////////////////////////////////////////////////
	//
	//	readLines
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::readLines(Array<std::string>& lines)
	{
		return readLinesImpl(lines);
	}

	bool TextFileReader::TextFileReaderDetail::readLines(Array<String>& lines)
	{
		return readLinesImpl(lines);
	}

	////////////////////////////////////////////////////////////////
	//
	//	readAll
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::readAll(std::string& s)
	{
		s.clear();
		if (isUTF16())
		{
			return readDecoded(s, [this](char32& ch) { return readCodePointUTF16(ch); }, false);
		}

		return readAllUTF8(s);
	}

	bool TextFileReader::TextFileReaderDetail::readAll(String& s)
	{
		s.clear();
		if (isUTF16())
		{
			return readDecoded(s, [this](char32& ch) { return readCodePointUTF16(ch); }, false);
		}

		std::string_view s8;
		if (not readAllUTF8(s8))
		{
			return false;
		}

		DecodeUTF8(s8, s);
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	encoding
	//
	////////////////////////////////////////////////////////////////

	TextEncoding TextFileReader::TextFileReaderDetail::encoding() const noexcept
	{
		return m_encoding;
	}

	////////////////////////////////////////////////////////////////
	//
	//	path
	//
	////////////////////////////////////////////////////////////////

	const FilePath& TextFileReader::TextFileReaderDetail::path() const noexcept
	{
		return m_fullPath;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::TextFileReaderDetail::isUTF16() const noexcept
	{
		return ((m_encoding == TextEncoding::UTF16LE) || (m_encoding == TextEncoding::UTF16BE));
	}

	bool TextFileReader::TextFileReaderDetail::readCodePointUTF8(char32& codePoint)
	{
		uint8 byte;
		if (not readByte(byte))
		{
			return false;
		}

		if (byte < 0x80)
		{
			codePoint = byte;
			return true;
		}

		UTF8toUTF32_Converter converter;
		do
		{
			// Match the bulk path, which strips CR before decoding.
			if (byte == '\r')
			{
				continue;
			}

			const auto result = converter.put(static_cast<char8>(byte));
			if (result.status == UnicodeDecodeStatus::NeedMore)
			{
				continue;
			}

			if (not result.consumed)
			{
				// Leave the next code unit available to all reader methods.
				--m_bufferPos;
			}

			codePoint = converter.get();
			return true;
		} while (readByte(byte));

		if ((not m_hasError) && converter.finish())
		{
			codePoint = converter.get();
			return true;
		}

		return false;
	}

	bool TextFileReader::TextFileReaderDetail::readCodePointUTF16(char32& codePoint)
	{
		char16 unit;
		if (m_pendingUTF16)
		{
			unit = *m_pendingUTF16;
			m_pendingUTF16 = none;
		}
		else if (not readUnitUTF16(unit))
		{
			return false;
		}

		if ((unit < 0xD800) || (0xDFFF < unit))
		{
			codePoint = unit;
			return true;
		}

		UTF16toUTF32_Converter converter;
		if (converter.put(unit).status == UnicodeDecodeStatus::NeedMore)
		{
			if (readUnitUTF16(unit))
			{
				if (not converter.put(unit).consumed)
				{
					m_pendingUTF16 = unit;
				}
			}
			else if (m_hasError || (not converter.finish()))
			{
				return false;
			}
		}

		codePoint = converter.get();
		return true;
	}

	bool TextFileReader::TextFileReaderDetail::readUnitUTF16(char16& unit)
	{
		uint8 a, b;
		if (not readByte(a))
		{
			return false;
		}

		if (not readByte(b))
		{
			// A final odd byte cannot form a UTF-16 code unit.
			unit = u'\uFFFD';
			return (not m_hasError);
		}

		unit = static_cast<char16>((m_encoding == TextEncoding::UTF16LE) ? (a | (b << 8)) : ((a << 8) | b));
		return true;
	}

	bool TextFileReader::TextFileReaderDetail::readByte(uint8& c)
	{
		if ((m_bufferPos == m_bufferLength) && (not refillBuffer()))
		{
			return false;
		}

		c = m_buffer[m_bufferPos++];
		return true;
	}

	void TextFileReader::TextFileReaderDetail::ensureBuffer()
	{
		if (not m_buffer)
		{
			m_buffer = std::make_unique_for_overwrite<uint8[]>(BufferSize);
			m_bufferCapacity = BufferSize;
		}
	}

	bool TextFileReader::TextFileReaderDetail::refillBuffer()
	{
		if ((m_remaining == 0) || m_hasError)
		{
			return false;
		}

		ensureBuffer();
		m_bufferPos = m_bufferLength = 0;
		m_bufferLength = readFromSource(m_buffer.get(), Min(m_remaining, static_cast<int64>(BufferSize)));
		return (0 < m_bufferLength);
	}

	size_t TextFileReader::TextFileReaderDetail::readFromSource(void* const dst, const int64 size)
	{
		int64 count;
		try
		{
			count = m_reader->read(dst, size);
		}
		catch (...)
		{
			m_hasError = true;
			throw;
		}

		if ((count <= 0) || (size < count))
		{
			m_hasError = true;
			return 0;
		}

		m_remaining -= count;
		return static_cast<size_t>(count);
	}

	template <class Output, class Read>
	bool TextFileReader::TextFileReaderDetail::readDecoded(Output& output, Read readCodePoint, const bool singleLine)
	{
		bool hasInput = false;
		char32 ch;
		while (readCodePoint(ch))
		{
			hasInput = true;
			if (singleLine && (ch == U'\n'))
			{
				return true;
			}

			if (ch != U'\r')
			{
				AppendCodePoint(output, ch);
			}
		}

		if (m_hasError)
		{
			output.clear();
			return false;
		}

		return hasInput;
	}

	template <class Text>
	bool TextFileReader::TextFileReaderDetail::readLinesImpl(Array<Text>& lines)
	{
		lines.clear();
		if (isUTF16())
		{
			return readDecoded(lines, [this](char32& ch) { return readCodePointUTF16(ch); }, false);
		}

		std::string_view s;
		if (not readAllUTF8(s))
		{
			return false;
		}

		if (not s.empty())
		{
			size_t start = 0;
			for (size_t end; (end = s.find('\n', start)) != std::string_view::npos; start = (end + 1))
			{
				AppendLine(lines, s.substr(start, (end - start)));
			}

			AppendLine(lines, s.substr(start));
		}

		return true;
	}

	bool TextFileReader::TextFileReaderDetail::readLineUTF8(std::string& line)
	{
		bool hasInput = false;

		for (;;)
		{
			if ((m_bufferPos == m_bufferLength) && (not refillBuffer()))
			{
				if (m_hasError)
				{
					line.clear();
					return false;
				}

				return hasInput;
			}

			hasInput = true;
			const size_t start = m_bufferPos;
			size_t end = start;
			while (end < m_bufferLength)
			{
				const uint8 ch = m_buffer[end];
				if ((ch == '\r') || (ch == '\n'))
				{
					break;
				}
				++end;
			}

			line.append(reinterpret_cast<const char*>(m_buffer.get() + start), (end - start));
			m_bufferPos = end;

			if (end < m_bufferLength)
			{
				++m_bufferPos;
				if (m_buffer[end] != '\r')
				{
					return true;
				}
			}
		}
	}

	bool TextFileReader::TextFileReaderDetail::readAllUTF8(std::string& s)
	{
		const size_t size = (m_bufferLength - m_bufferPos + static_cast<size_t>(m_remaining));
		if (m_hasError || (size == 0))
		{
			return false;
		}

		size_t readBytes = 0;
		std::exception_ptr readException;
		s.resize_and_overwrite(size, [&](char* dst, size_t) noexcept -> size_t
			{
				try
				{
					readBytes = readRemainingUTF8(dst);
					return RemoveCR(dst, readBytes);
				}
				catch (...)
				{
					// resize_and_overwrite requires a non-throwing operation, but
					// an IReader can throw after writing part of the destination.
					readException = std::current_exception();
					return 0;
				}
			});

		if (readException)
		{
			std::rethrow_exception(readException);
		}

		return (0 < readBytes);
	}

	bool TextFileReader::TextFileReaderDetail::readAllUTF8(std::string_view& s)
	{
		s = {};
		const size_t size = (m_bufferLength - m_bufferPos + static_cast<size_t>(m_remaining));
		if (m_hasError || (size == 0))
		{
			return false;
		}

		if (m_remaining == 0)
		{
			// The entire remainder is already buffered; convert it without moving it.
			char* const dst = reinterpret_cast<char*>(m_buffer.get() + m_bufferPos);
			m_bufferPos = m_bufferLength;
			s = std::string_view{ dst, RemoveCR(dst, size) };
			return true;
		}

		std::unique_ptr<uint8[]> buffer;
		const size_t capacity = Max(size, BufferSize);
		if (m_bufferCapacity < size)
		{
			buffer = std::make_unique_for_overwrite<uint8[]>(capacity);
		}

		char* const dst = reinterpret_cast<char*>(buffer ? buffer.get() : m_buffer.get());
		const size_t readBytes = readRemainingUTF8(dst);
		if (buffer)
		{
			m_buffer = std::move(buffer);
			m_bufferCapacity = capacity;
		}
		m_bufferPos = m_bufferLength = 0;

		// Normalize bytes before decoding: removing a CR can join UTF-8 code units.
		s = std::string_view{ dst, RemoveCR(dst, readBytes) };
		return (0 < readBytes);
	}

	size_t TextFileReader::TextFileReaderDetail::readRemainingUTF8(char* const dst)
	{
		size_t count = (m_bufferLength - m_bufferPos);
		if (count)
		{
			// The destination can be the input buffer itself when reusing its storage.
			std::memmove(dst, (m_buffer.get() + m_bufferPos), count);
			m_bufferPos = m_bufferLength;
		}

		while (m_remaining)
		{
			const size_t n = readFromSource((dst + count), m_remaining);
			if (n == 0)
			{
				return 0;
			}

			count += n;
		}

		return count;
	}
}
