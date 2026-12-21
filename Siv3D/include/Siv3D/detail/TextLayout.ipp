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
	inline PlacedTextLayout TextLayout::operator ()(const Vec2 origin) const& noexcept
	{
		return PlacedTextLayout{ *this, origin };
	}

	inline PlacedTextLayout::PlacedTextLayout(const TextLayout& layout, const Vec2 origin) noexcept
		: m_layout{ &layout }
		, m_origin{ origin } {}

	inline RectF PlacedTextLayout::region() const noexcept
	{
		return m_layout->region(m_origin);
	}

	inline Optional<TextHit> PlacedTextLayout::hitTest(const Vec2 pos) const
	{
		return m_layout->hitTest(pos - m_origin);
	}

	inline Optional<TextHit> PlacedTextLayout::hitTest(const Vec2 pos, const TextPosition until) const
	{
		return m_layout->hitTest((pos - m_origin), until);
	}

	inline Optional<RectF> PlacedTextLayout::caretRect(const TextPosition position, const double width) const
	{
		auto rect = m_layout->caretRect(position, width);
		if (rect)
		{
			rect->moveBy(m_origin);
		}
		return rect;
	}

	inline Array<RectF> PlacedTextLayout::selectionRects(const TextRange range) const
	{
		Array<RectF> result;
		selectionRects(range, result);
		return result;
	}

	inline void PlacedTextLayout::selectionRects(const TextRange range, Array<RectF>& dst) const
	{
		m_layout->selectionRectsAt(range, dst, m_origin);
	}

	inline bool PlacedTextLayout::draw(const ColorF& color) const
	{
		return m_layout->draw(m_origin, color);
	}

	inline bool PlacedTextLayout::drawGraphemes(const size_t graphemeCount, const ColorF& color) const
	{
		return m_layout->drawGraphemes(graphemeCount, m_origin, color);
	}

	inline bool PlacedTextLayout::drawUntil(const TextPosition until, const ColorF& color) const
	{
		return m_layout->drawUntil(until, m_origin, color);
	}
}
