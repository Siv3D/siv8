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
# include <Siv3D/LoggerBuffer.hpp>
# include <Siv3D/Logger.hpp>

namespace s3d
{
	namespace detail
	{
		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		LoggerBuffer::LoggerBuffer(LoggerBuffer&& other) noexcept
			: m_formatData{ std::move(other.m_formatData) }
			, m_active{ std::exchange(other.m_active, false) } {}

		LoggerBuffer::LoggerBuffer(const char32* s)
			: m_formatData{ s } {}

		LoggerBuffer::LoggerBuffer(const StringView s)
			: m_formatData{ s } {}

		LoggerBuffer::LoggerBuffer(const String& s)
			: m_formatData{ s } {}

		LoggerBuffer::LoggerBuffer(String&& s)
			: m_formatData{ std::move(s) } {}

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		LoggerBuffer::~LoggerBuffer()
		{
			if (m_active)
			{
				Logger.writeln(m_formatData.string);
			}
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		LoggerBuffer& LoggerBuffer::operator <<(const char32* s)
		{
			m_formatData.string.append(s);
			return *this;
		}

		LoggerBuffer& LoggerBuffer::operator <<(const StringView s)
		{
			m_formatData.string.append(s);
			return *this;
		}

		LoggerBuffer& LoggerBuffer::operator <<(const String& s)
		{
			m_formatData.string.append(s);
			return *this;
		}
	}
}
