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
# include "Image.hpp"
# include "GlyphInfo.hpp"

namespace s3d
{
	/// @brief 符号付き距離を格納した MSDF グリフ
	/// @remark 各チャンネルを 0～1 として、RGB の中央値を m、A を a とすると、角を保つ距離は `16 * m - 8`、
	/// 輪郭までの真の距離は `24 * a - 16` です。単位はテクセルで、字形の内側が正です。
	struct MSDFGlyph : GlyphInfo
	{
		/// @brief 距離を格納した画像。A は不透明度としては使用しません。
		Image image;
	};
}
