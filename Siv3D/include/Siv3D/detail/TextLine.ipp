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
	// { x, y } を TextStyle の集成体初期化と解釈しないよう、型が確定したスタイルだけを受け取る。
	inline bool TextLine::draw(const std::same_as<TextStyle> auto& style, const Vec2 pos, const ColorF& color) const
	{
		return drawBaseImpl({ pos.x, (pos.y + m_ascender) }, color, &style);
	}

	inline bool TextLine::drawBase(const std::same_as<TextStyle> auto& style, const Vec2 pos, const ColorF& color) const
	{
		return drawBaseImpl(pos, color, &style);
	}
}
