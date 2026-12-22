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
# include "LineString.hpp"
# include "GlyphInfo.hpp"

namespace s3d
{
	/// @brief 曲線を線分に分割したグリフです。
	struct OutlineGlyph : GlyphInfo
	{
		/// @brief 字形の左上を基準とした輪郭。画面座標で外周は時計回り、穴は反時計回りです。
		/// @remark 隣り合う同一点を除き、CloseRing::Yes のときだけ始点を末尾にも含めます。
		Array<LineString> rings;
	};
}
