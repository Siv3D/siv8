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

# include <utility>
# include <Siv3D/TextFileWriter.hpp>
# include "TextFileWriterDetail.hpp"

namespace s3d
{
	namespace detail
	{
		TextFileWriterBuffer::TextFileWriterBuffer(TextFileWriter& writer) noexcept
			: m_writer{ &writer } {}

		TextFileWriterBuffer::TextFileWriterBuffer(TextFileWriterBuffer&& other) noexcept
			: m_formatData{ std::move(other.m_formatData) }
			, m_writer{ std::exchange(other.m_writer, nullptr) } {}

		TextFileWriterBuffer::~TextFileWriterBuffer()
		{
			if (m_writer)
			{
				m_writer->writeln(m_formatData.string);
			}
		}
	}

	namespace
	{
		static const FilePath EmptyFilePath;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	TextFileWriter::TextFileWriter() = default;

	TextFileWriter::TextFileWriter(const FilePathView path, const TextEncoding encoding)
		: TextFileWriter{}
	{
		open(path, FileWriteMode::Trunc, encoding);
	}

	TextFileWriter::TextFileWriter(const FilePathView path, const FileWriteMode writeMode, const TextEncoding encoding)
		: TextFileWriter{}
	{
		open(path, writeMode, encoding);
	}

	TextFileWriter::TextFileWriter(TextFileWriter&& other) noexcept = default;

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	TextFileWriter::~TextFileWriter() = default;

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	TextFileWriter& TextFileWriter::operator =(TextFileWriter&& other) noexcept = default;

	////////////////////////////////////////////////////////////////
	//
	//	open
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::open(const FilePathView path, const TextEncoding encoding)
	{
		return open(path, FileWriteMode::Trunc, encoding);
	}

	bool TextFileWriter::open(const FilePathView path, const FileWriteMode writeMode, const TextEncoding encoding)
	{
		if (not pImpl)
		{
			pImpl = std::make_unique<TextFileWriterDetail>();
		}
		else if (pImpl->isOpen())
		{
			// path may refer to the previous file's full path.
			return pImpl->open(path.toString(), writeMode, encoding);
		}

		return pImpl->open(path, writeMode, encoding);
	}

	////////////////////////////////////////////////////////////////
	//
	//	close
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::close()
	{
		return ((not pImpl) || pImpl->close());
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::flush()
	{
		return ((not pImpl) || pImpl->flush());
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasError
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::hasError() const noexcept
	{
		return (pImpl && pImpl->hasError());
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOpen
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::isOpen() const noexcept
	{
		return (pImpl && pImpl->isOpen());
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	TextFileWriter::operator bool() const noexcept
	{
		return isOpen();
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::clear()
	{
		return (pImpl && pImpl->clear());
	}

	////////////////////////////////////////////////////////////////
	//
	//	write
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::write(const char32 ch)
	{
		return write(StringView(&ch, 1));
	}

	bool TextFileWriter::write(const char32* s)
	{
		return write(StringView(s));
	}

	bool TextFileWriter::write(const String& s)
	{
		return write(StringView(s));
	}

	bool TextFileWriter::write(const StringView s)
	{
		return (pImpl && pImpl->write(s));
	}

	////////////////////////////////////////////////////////////////
	//
	//	writeln
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::writeln(const char32 ch)
	{
		return writeln(StringView(&ch, 1));
	}

	bool TextFileWriter::writeln(const char32* s)
	{
		return writeln(StringView(s));
	}

	bool TextFileWriter::writeln(const String& s)
	{
		return writeln(StringView(s));
	}

	bool TextFileWriter::writeln(const StringView s)
	{
		return (write(s) && pImpl->writeNewLine());
	}

	////////////////////////////////////////////////////////////////
	//
	//	writeUTF8
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::writeUTF8(const std::string_view s)
	{
		return (pImpl && pImpl->writeUTF8(s));
	}

	////////////////////////////////////////////////////////////////
	//
	//	writelnUTF8
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::writelnUTF8(const std::string_view s)
	{
		return (writeUTF8(s) && pImpl->writeNewLine());
	}

	////////////////////////////////////////////////////////////////
	//
	//	encoding
	//
	////////////////////////////////////////////////////////////////

	TextEncoding TextFileWriter::encoding() const noexcept
	{
		return (pImpl ? pImpl->encoding() : TextEncoding::UTF8_NO_BOM);
	}

	////////////////////////////////////////////////////////////////
	//
	//	path
	//
	////////////////////////////////////////////////////////////////

	const FilePath& TextFileWriter::path() const noexcept
	{
		return (pImpl ? pImpl->path() : EmptyFilePath);
	}
}
