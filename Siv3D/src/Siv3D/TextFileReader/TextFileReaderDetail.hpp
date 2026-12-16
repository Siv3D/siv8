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

# pragma once
# include <Siv3D/TextFileReader.hpp>

namespace s3d
{
	class TextFileReader::TextFileReaderDetail
	{
	public:

		[[nodiscard]]
		bool open(FilePathView path, const Optional<TextEncoding>& encoding);

		[[nodiscard]]
		bool open(std::unique_ptr<IReader> reader, const Optional<TextEncoding>& encoding);

		void close();

		[[nodiscard]]
		bool isOpen() const noexcept;

		[[nodiscard]]
		bool isEOF() const noexcept;

		[[nodiscard]]
		bool hasError() const noexcept;

		[[nodiscard]]
		bool readChar(char32& ch);

		[[nodiscard]]
		bool readLine(std::string& line);

		[[nodiscard]]
		bool readLine(String& line);

		bool readLines(Array<std::string>& lines);

		bool readLines(Array<String>& lines);

		bool readAll(std::string& s);

		bool readAll(String& s);

		[[nodiscard]]
		TextEncoding encoding() const noexcept;

		[[nodiscard]]
		const FilePath& path() const noexcept;

	private:

		std::unique_ptr<IReader> m_reader;

		FilePath m_fullPath;

		TextEncoding m_encoding = TextEncoding::UTF8_NO_BOM;

		bool m_hasError = false;

		// Unread bytes in the source, excluding buffered bytes.
		int64 m_remaining = 0;

		static constexpr size_t BufferSize = (4 * 1024);

		std::unique_ptr<uint8[]> m_buffer;

		size_t m_bufferCapacity = 0;

		size_t m_bufferPos = 0;

		size_t m_bufferLength = 0;

		Optional<char16> m_pendingUTF16;

		[[nodiscard]]
		bool isUTF16() const noexcept;

		[[nodiscard]]
		bool readCodePointUTF8(char32& codePoint);

		[[nodiscard]]
		bool readCodePointUTF16(char32& codePoint);

		[[nodiscard]]
		bool readUnitUTF16(char16& unit);

		[[nodiscard]]
		bool readByte(uint8& c);

		void ensureBuffer();

		[[nodiscard]]
		bool refillBuffer();

		[[nodiscard]]
		size_t readFromSource(void* dst, int64 size);

		template <class Output, class Read>
		[[nodiscard]]
		bool readDecoded(Output& output, Read readCodePoint, bool singleLine);

		template <class Text>
		[[nodiscard]]
		bool readLinesImpl(Array<Text>& lines);

		[[nodiscard]]
		bool readLineUTF8(std::string& line);

		[[nodiscard]]
		bool readAllUTF8(std::string& s);

		// The view remains valid until the next read or destruction of this reader.
		[[nodiscard]]
		bool readAllUTF8(std::string_view& s);

		[[nodiscard]]
		size_t readRemainingUTF8(char* dst);
	};
}
