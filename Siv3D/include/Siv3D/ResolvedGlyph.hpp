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
# include "TextBoundary.hpp"

namespace s3d
{
	/// @brief 折り返し前のグリフと原文の対応です。
	struct ResolvedGlyph
	{
		/// @brief 主書体は 0、代替書体は登録順に 1 から始まる番号。担当書体は Font::getGlyphFont() で取得できます。
		uint32 fontIndex = 0;

		/// @brief `fontIndex` に対応するフォントでのグリフインデックス
		GlyphIndex glyphIndex = 0;

		/// @brief このグリフが属するクラスタの先頭位置（入力文字列の UTF-32 インデックス）
		/// @remark 複数のグリフが同じ原文範囲を持つことがあります。表示順と原文順は異なる場合があります。
		uint32 pos = 0;

		/// @brief クラスタの末尾の次の位置（入力文字列の UTF-32 インデックス）
		uint32 endPos = 0;

		/// @brief グリフに対応する原文の範囲 `[pos, endPos)` を返します。
		[[nodiscard]]
		constexpr TextRange source() const noexcept;
	};
}

# include "detail/ResolvedGlyph.ipp"
