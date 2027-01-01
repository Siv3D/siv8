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
# include <Siv3D/PrintBuffer.hpp>
# include <Siv3D/Print.hpp>

namespace s3d
{
	namespace detail
	{
		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		PrintBuffer::PrintBuffer(PrintBuffer&& other) noexcept
			: m_formatData{ std::move(other.m_formatData) }
			, m_active{ std::exchange(other.m_active, false) } {}

		PrintBuffer::PrintBuffer(const char32* s)
			: m_formatData{ s } {}

		PrintBuffer::PrintBuffer(const StringView s)
			: m_formatData{ s } {}

		PrintBuffer::PrintBuffer(const String& s)
			: m_formatData{ s } {}

		PrintBuffer::PrintBuffer(String&& s)
			: m_formatData{ std::move(s) } {}

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		PrintBuffer::~PrintBuffer()
		{
			if (m_active)
			{
				Print.writeln(m_formatData.string);
			}
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		PrintBuffer& PrintBuffer::operator <<(const char32* s)
		{
			m_formatData.string.append(s);
			return *this;
		}

		PrintBuffer& PrintBuffer::operator <<(const StringView s)
		{
			m_formatData.string.append(s);
			return *this;
		}

		PrintBuffer& PrintBuffer::operator <<(const String& s)
		{
			m_formatData.string.append(s);
			return *this;
		}
	}
}
