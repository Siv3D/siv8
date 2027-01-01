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

# include <Siv3D/RichText.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	append
	//
	////////////////////////////////////////////////////////////////

	RichText& RichText::append(const StringView text, const TextSpanStyle& style) &
	{
		if (text)
		{
			const size_t begin = m_text.size();
			m_text.append(text);
			m_spans.push_back({ { begin, m_text.size() }, style, {} });
		}

		return *this;
	}

	RichText RichText::append(const StringView text, const TextSpanStyle& style) &&
	{
		append(text, style);
		return std::move(*this);
	}

	RichText& RichText::append(const TextIcon& icon, const TextSpanStyle& style) &
	{
		if (icon)
		{
			const size_t begin = m_text.size();
			m_text.push_back(U'\uFFFC');
			m_spans.push_back({ { begin, m_text.size() }, style, icon });
		}

		return *this;
	}

	RichText RichText::append(const TextIcon& icon, const TextSpanStyle& style) &&
	{
		append(icon, style);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	text
	//
	////////////////////////////////////////////////////////////////

	const String& RichText::text() const& noexcept
	{
		return m_text;
	}

	////////////////////////////////////////////////////////////////
	//
	//	spans
	//
	////////////////////////////////////////////////////////////////

	const Array<TextSpan>& RichText::spans() const& noexcept
	{
		return m_spans;
	}
}
