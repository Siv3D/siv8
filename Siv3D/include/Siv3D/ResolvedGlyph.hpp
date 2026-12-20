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
# include "GlyphIndex.hpp"

namespace s3d
{
	struct ResolvedGlyph
	{
		/// @brief フォントのインデックス（フォールバックフォントの場合 1 以上の値）
		uint32 fontIndex = 0;

		/// @brief `fontIndex` に対応するフォントでのグリフインデックス
		GlyphIndex glyphIndex = 0;

		/// @brief このグリフが属するクラスタの先頭位置（入力文字列の UTF-32 インデックス）
		/// @remark 複数のグリフが同じ位置を持つことがあります。右から左に読む場合は位置が降順になります。
		uint32 pos = 0;
	};
}
