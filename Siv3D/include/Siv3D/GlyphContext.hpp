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
# include "TextBoundary.hpp"

namespace s3d
{
	/// @brief TextEffect のためのグリフコンテキスト
	struct GlyphContext
	{
		Vec2 pos;

		/// @brief 描画するグリフの添字。矩形では表示分の TextLayout::glyphs() に対応し、位置指定では DrawableText::resolvedGlyphs() に対応します。
		int32 index = 0;

		/// @brief 添字の基準となるグリフ列の要素数。矩形では生成した省略記号を含み、非表示部分や改行は数えません。
		/// @remark 位置指定ではタブや改行も数えますが、制御文字に対して効果は呼ばれません。
		int32 totalGlyphCount = 0;

		/// @brief 横書きでは担当書体の行の上端、縦書きではクラスタの送りの始点の Y 座標
		double top = 0.0;

		/// @brief 横書きでは担当書体の行の下端、縦書きでは字間を加える前のクラスタの送りの終点の Y 座標
		double bottom = 0.0;

		ReadingDirection readingDirection = ReadingDirection::LeftToRight;

		bool isColorGlyph = false;

		/// @brief 省略のために生成した字形か。原文に含まれる「…」では false です。
		bool isEllipsis = false;

		/// @brief この字形に対応する原文の UTF-32 範囲。生成した省略記号では本文の切断位置の空範囲です。
		/// @remark 合字では複数の書記素にまたがり、結合記号などで複数の字形が同じ範囲を持つことがあります。
		TextRange source;
	};
}
