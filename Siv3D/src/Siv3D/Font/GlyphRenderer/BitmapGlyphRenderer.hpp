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
# include <memory>
# include <Siv3D/BitmapGlyph.hpp>
# include <Siv3D/Optional.hpp>
# include "../FontUtility.hpp"

struct hb_raster_paint_t;

namespace s3d
{
	// シェーピング用の hb-ft とフェイスを共有し、描画用のサイズと作業領域は独立させる。
	class COLRv1Renderer
	{
	public:

		[[nodiscard]]
		static std::unique_ptr<COLRv1Renderer> Create(hb_font_t* shapingFont);

		COLRv1Renderer(const COLRv1Renderer&) = delete;

		COLRv1Renderer& operator =(const COLRv1Renderer&) = delete;

		~COLRv1Renderer();

		[[nodiscard]]
		Image renderEmoji(GlyphIndex glyphIndex, int32 size, bool silhouette);

		[[nodiscard]]
		Optional<BitmapGlyph> renderGlyph(::FT_Face face, GlyphIndex glyphIndex, const FontFaceInfo& info, ReadingDirection readingDirection);

	private:

		enum class Output { Glyph, Emoji, Silhouette };

		COLRv1Renderer() = default;

		[[nodiscard]]
		Image render(GlyphIndex glyphIndex, Size size, float scale, float x, float y, Output output);

		hb_font_t* m_font = nullptr;

		hb_raster_paint_t* m_paint = nullptr;
	};

	[[nodiscard]]
	Optional<BitmapGlyph> RenderBitmapGlyph(::FT_Face face, GlyphIndex glyphIndex, const FontFaceInfo& info, ReadingDirection readingDirection, COLRv1Renderer* colr);
}
