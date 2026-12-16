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

# include <Siv3D/TextFileReader.hpp>
# include "TextFileReaderDetail.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	TextFileReader::TextFileReader() = default;

	TextFileReader::TextFileReader(const FilePathView path, const Optional<TextEncoding>& encoding)
		: TextFileReader{}
	{
		open(path, encoding);
	}

	TextFileReader::TextFileReader(std::unique_ptr<IReader> reader, const Optional<TextEncoding>& encoding)
		: TextFileReader{}
	{
		open(std::move(reader), encoding);
	}

	TextFileReader::TextFileReader(TextFileReader&& other) noexcept = default;

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	TextFileReader::~TextFileReader() = default;

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	TextFileReader& TextFileReader::operator =(TextFileReader&& other) noexcept = default;

	////////////////////////////////////////////////////////////////
	//
	//	open
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::open(const FilePathView path, const Optional<TextEncoding>& encoding)
	{
		if (not pImpl)
		{
			pImpl = std::make_unique<TextFileReaderDetail>();
		}

		return pImpl->open(path, encoding);
	}

	bool TextFileReader::open(std::unique_ptr<IReader> reader, const Optional<TextEncoding>& encoding)
	{
		if (not pImpl)
		{
			pImpl = std::make_unique<TextFileReaderDetail>();
		}

		return pImpl->open(std::move(reader), encoding);
	}

	////////////////////////////////////////////////////////////////
	//
	//	close
	//
	////////////////////////////////////////////////////////////////

	void TextFileReader::close()
	{
		if (pImpl)
		{
			pImpl->close();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOpen
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::isOpen() const noexcept
	{
		return (pImpl && pImpl->isOpen());
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	TextFileReader::operator bool() const noexcept
	{
		return isOpen();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEOF
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::isEOF() const noexcept
	{
		return (pImpl && pImpl->isEOF());
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasError
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::hasError() const noexcept
	{
		return (pImpl && pImpl->hasError());
	}

	////////////////////////////////////////////////////////////////
	//
	//	readChar
	//
	////////////////////////////////////////////////////////////////

	Optional<char32> TextFileReader::readChar()
	{
		char32 ch;

		if (readChar(ch))
		{
			return ch;
		}
		else
		{
			return none;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	readLine
	//
	////////////////////////////////////////////////////////////////

	Optional<String> TextFileReader::readLine()
	{
		String line;

		if (readLine(line))
		{
			return line;
		}
		else
		{
			return none;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	readLines
	//
	////////////////////////////////////////////////////////////////

	Array<String> TextFileReader::readLines()
	{
		Array<String> lines;

		readLines(lines);

		return lines;
	}

	////////////////////////////////////////////////////////////////
	//
	//	readAll
	//
	////////////////////////////////////////////////////////////////

	String TextFileReader::readAll()
	{
		String s;
		
		readAll(s);
		
		return s;
	}

	////////////////////////////////////////////////////////////////
	//
	//	readAllUTF8
	//
	////////////////////////////////////////////////////////////////

	std::string TextFileReader::readAllUTF8()
	{
		std::string s;

		readAll(s);

		return s;
	}

	////////////////////////////////////////////////////////////////
	//
	//	readChar
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::readChar(char32& ch)
	{
		if (not pImpl)
		{
			ch = U'\0';
			return false;
		}

		return pImpl->readChar(ch);
	}

	////////////////////////////////////////////////////////////////
	//
	//	readLine
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::readLine(std::string& line)
	{
		if (not pImpl)
		{
			line.clear();
			return false;
		}

		return pImpl->readLine(line);
	}

	bool TextFileReader::readLine(String& line)
	{
		if (not pImpl)
		{
			line.clear();
			return false;
		}

		return pImpl->readLine(line);
	}

	////////////////////////////////////////////////////////////////
	//
	//	readLines
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::readLines(Array<std::string>& lines)
	{
		if (not pImpl)
		{
			lines.clear();
			return false;
		}

		return pImpl->readLines(lines);
	}

	bool TextFileReader::readLines(Array<String>& lines)
	{
		if (not pImpl)
		{
			lines.clear();
			return false;
		}

		return pImpl->readLines(lines);
	}

	////////////////////////////////////////////////////////////////
	//
	//	readAll
	//
	////////////////////////////////////////////////////////////////

	bool TextFileReader::readAll(std::string& s)
	{
		if (not pImpl)
		{
			s.clear();
			return false;
		}

		return pImpl->readAll(s);
	}

	bool TextFileReader::readAll(String& s)
	{
		if (not pImpl)
		{
			s.clear();
			return false;
		}

		return pImpl->readAll(s);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encoding
	//
	////////////////////////////////////////////////////////////////

	TextEncoding TextFileReader::encoding() const noexcept
	{
		return (pImpl ? pImpl->encoding() : TextEncoding::UTF8_NO_BOM);
	}

	////////////////////////////////////////////////////////////////
	//
	//	path
	//
	////////////////////////////////////////////////////////////////

	const FilePath& TextFileReader::path() const noexcept
	{
		static const FilePath Empty;
		return (pImpl ? pImpl->path() : Empty);
	}
}
