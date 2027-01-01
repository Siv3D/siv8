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

namespace s3d
{
	/// @brief フォントファイル内のグリフインデックス
	/// @remark 同じ文字であっても、フォントごとにグリフインデックスは異なります。
	/// @remark 0 は欠字用のグリフ (.notdef) です。文字に対応するグリフがない場合にも 0 が返ります。
	using GlyphIndex = uint32;

	/// @brief .notdef グリフインデックス
	inline constexpr GlyphIndex GlyphIndexNotdef = 0;
}

