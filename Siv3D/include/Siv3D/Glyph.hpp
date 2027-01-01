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
# include "GlyphInfo.hpp"
# include "TextureRegion.hpp"

namespace s3d
{
	/// @brief 描画用のテクスチャ領域を持つグリフです。
	struct Glyph : GlyphInfo
	{
		/// @brief レンダリング済みテクスチャ
		TextureRegion texture;

		/// @brief 元の文字の先頭の UTF-32 コードポイント
		/// @remark 一括取得では対応するクラスタの先頭です。インデックス指定や空の結果では `U'\0'` です。
		char32 codePoint = U'\0';

		[[nodiscard]]
		Glyph() = default;

		explicit Glyph(const GlyphInfo& glyphInfo);

	private:

		friend class GlyphCacheManager;

		Glyph(const GlyphInfo& glyphInfo, const Texture& atlas, const FloatRect& uv, Size size, char32 ch);
	};
}

# include "detail/Glyph.ipp"
