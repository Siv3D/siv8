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

namespace s3d
{
	namespace detail
	{
		TextFileWriterBuffer& TextFileWriterBuffer::operator <<(const Concept::Formattable auto& value)
		{
			Formatter(m_formatData, value);

			return *this;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	write
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::write(const Concept::Formattable auto& ... args)
	{
		return write(Format(args...));
	}

	////////////////////////////////////////////////////////////////
	//
	//	writeln
	//
	////////////////////////////////////////////////////////////////

	bool TextFileWriter::writeln(const Concept::Formattable auto& ... args)
	{
		return writeln(Format(args...));
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator <<
	//
	////////////////////////////////////////////////////////////////

	detail::TextFileWriterBuffer TextFileWriter::operator <<(const Concept::Formattable auto& value)
	{
		detail::TextFileWriterBuffer buffer{ *this };

		buffer << value;

		return buffer;
	}
}
