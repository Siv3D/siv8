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
# include "Common.hpp"
# include "PointsAndVectors.hpp"
# include "ReadingDirection.hpp"

namespace s3d
{
	/// @brief TextEffect のためのグリフコンテキスト
	struct GlyphContext
	{
		Vec2 pos;

		/// @brief 描画するグリフの添字。矩形では表示分の TextLayout::glyphs() に対応し、位置指定では DrawableText::resolvedGlyphs() に対応します。
		int32 index = 0;

		/// @brief 添字の基準となるグリフ列の要素数。矩形では生成した省略記号を含み、非表示部分や改行は数えません。
		int32 totalGlyphCount = 0;

		double top = 0.0;

		double bottom = 0.0;

		ReadingDirection readingDirection = ReadingDirection::LeftToRight;

		bool isColorGlyph = false;
	};
}
