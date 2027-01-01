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
# include <Siv3D/ConsoleBuffer.hpp>
# include <Siv3D/Console.hpp>

namespace s3d
{
	namespace detail
	{		
		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		ConsoleBuffer::ConsoleBuffer(ConsoleBuffer&& other) noexcept
			: m_formatData{ std::move(other.m_formatData) }
			, m_active{ std::exchange(other.m_active, false) } {}

		ConsoleBuffer::ConsoleBuffer(const char32* s)
			: m_formatData{ s } {}

		ConsoleBuffer::ConsoleBuffer(const StringView s)
			: m_formatData{ s } {}

		ConsoleBuffer::ConsoleBuffer(const String& s)
			: m_formatData{ s } {}

		ConsoleBuffer::ConsoleBuffer(String&& s)
			: m_formatData{ std::move(s) } {}
			
		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		ConsoleBuffer::~ConsoleBuffer()
		{
			if (m_active)
			{
				Console.writeln(m_formatData.string);
			}
		}
			
		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		ConsoleBuffer& ConsoleBuffer::operator <<(const char32* s)
		{
			m_formatData.string.append(s);
			return *this;
		}

		ConsoleBuffer& ConsoleBuffer::operator <<(const StringView s)
		{
			m_formatData.string.append(s);
			return *this;
		}

		ConsoleBuffer& ConsoleBuffer::operator <<(const String& s)
		{
			m_formatData.string.append(s);
			return *this;
		}
	}
}
