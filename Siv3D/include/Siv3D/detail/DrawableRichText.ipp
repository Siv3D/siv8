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
	inline RectF DrawableRichText::region(const std::same_as<TextStyle> auto& style, const Vec2 pos) const
	{
		return place(style, pos, Origin::TopLeft, nullptr);
	}

	inline RectF DrawableRichText::draw(const std::same_as<TextStyle> auto& style, const Vec2 pos, const ColorF& color) const
	{
		return place(style, pos, Origin::TopLeft, &color);
	}

	inline RectF DrawableRichText::regionAt(const std::same_as<TextStyle> auto& style, const Vec2 pos) const
	{
		return place(style, pos, Origin::Center, nullptr);
	}

	inline RectF DrawableRichText::drawAt(const std::same_as<TextStyle> auto& style, const Vec2 pos, const ColorF& color) const
	{
		return place(style, pos, Origin::Center, &color);
	}

	inline RectF DrawableRichText::regionBase(const std::same_as<TextStyle> auto& style, const Vec2 pos) const
	{
		return place(style, pos, Origin::Baseline, nullptr);
	}

	inline RectF DrawableRichText::drawBase(const std::same_as<TextStyle> auto& style, const Vec2 pos, const ColorF& color) const
	{
		return place(style, pos, Origin::Baseline, &color);
	}

	// draw(style, { x, y }) は位置指定。矩形は Rect または RectF など型が分かる場合に受け取る。
	inline TextDrawResult DrawableRichText::draw(const std::same_as<TextStyle> auto& style, const std::convertible_to<RectF> auto& area, const ColorF& color) const
	{
		return draw(style, area, TextDrawOptions{}, color);
	}

	inline TextLayoutResult DrawableRichText::fits(const std::same_as<TextStyle> auto& style, const RectF& area) const
	{
		return fits(style, area, TextDrawOptions{});
	}
}
