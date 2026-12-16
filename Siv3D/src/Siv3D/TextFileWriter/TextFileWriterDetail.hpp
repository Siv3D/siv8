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
# include <Siv3D/TextFileWriter.hpp>
# include <Siv3D/BinaryFileWriter.hpp>

namespace s3d
{
	class TextFileWriter::TextFileWriterDetail
	{
	public:

		bool open(FilePathView path, FileWriteMode writeMode, TextEncoding encoding);

		bool close();

		bool flush();

		[[nodiscard]]
		bool hasError() const noexcept;

		[[nodiscard]]
		bool isOpen() const noexcept;

		bool clear();

		bool write(StringView s);

		bool writeNewLine();

		bool writeUTF8(std::string_view s);

		[[nodiscard]]
		TextEncoding encoding() const noexcept;

		[[nodiscard]]
		const FilePath& path() const noexcept;

	private:

		BinaryFileWriter m_binaryWriter;

		std::string m_utf8;

		std::u16string m_utf16;

		TextEncoding m_encoding = TextEncoding::UTF8_NO_BOM;

		bool writeBOM();
	};
}
