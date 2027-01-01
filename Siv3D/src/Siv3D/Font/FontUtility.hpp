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
# include <Siv3D/FontFaceProperties.hpp>
# include <Siv3D/GlyphInfo.hpp>
# include <Siv3D/FontMethod.hpp>
# include <Siv3D/FontOptions.hpp>
# include <Siv3D/ReadingDirection.hpp>
# include <Siv3D/PredefinedYesNo.hpp>
# include "FontCommon.hpp"

namespace s3d
{
	struct FontFaceInfo
	{
		FontFaceProperties properties;

		int16 baseSize = 16;

		FontMethod renderingMethod = FontMethod::Bitmap;

		EnableHinting hinting = EnableHinting::Yes;

		// 単色の字形をこの描画方式で配置するときに、埋め込み画像を使えるか。
		bool useBitmapStrikes = false;

		FontOptions options = {};

		int16 tabSize = 8;

		float ascender = 0.0f;

		float descender = 0.0f;

		float capHeight = 0.0f;

		float spaceXAdvance = 0.0f;

		float spaceYAdvance = 0.0f;

		[[nodiscard]]
		constexpr float height() const noexcept
		{
			return (ascender + descender);
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	GetFontFaceProperties
	//
	////////////////////////////////////////////////////////////////

	[[nodiscard]]
	FontFaceProperties GetFontFaceProperties(::FT_Face face, const ::FT_MM_Var* mmVar, ::FT_UInt instanceIndex = 0);

	// 画像を描画するときと、その縦メトリクスだけを補うときで同じ読み込み条件を使う。
	[[nodiscard]]
	bool LoadGlyphForImage(::FT_Face face, GlyphIndex glyphIndex, const FontFaceInfo& info, FontMethod method, ReadingDirection direction);

	void SetVerticalGlyphMetrics(GlyphInfo& glyph, const ::FT_Glyph_Metrics& metrics, bool colrv1 = false);
}
