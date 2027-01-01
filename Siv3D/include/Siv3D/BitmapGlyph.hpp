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
	////////////////////////////////////////////////////////////////
	//
	//	BitmapGlyph
	//
	////////////////////////////////////////////////////////////////

	/// @brief ビットマップグリフ
	struct BitmapGlyph : GlyphInfo
	{
		/// @brief 乗算済みアルファの画像。単色の字形では RGB の各成分はアルファ値と同じです。
		Image image;
	};
}
