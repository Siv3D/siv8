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

# include "BitmapGlyphRenderer.hpp"
# include <algorithm>
# include <cmath>
# include <cstdlib>

# if SIV3D_PLATFORM(WINDOWS) | SIV3D_PLATFORM(MACOS)
#	include <ThirdParty-prebuilt/harfbuzz/hb-ot.h>
#	include <ThirdParty-prebuilt/harfbuzz/hb-raster.h>
# else
#	include <harfbuzz/hb-ot.h>
#	include <harfbuzz/hb-raster.h>
# endif

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		const uint8* BitmapRow(const FT_Bitmap& bitmap, const uint32 y)
		{
			const auto pitch = static_cast<ptrdiff_t>(bitmap.pitch);
			const auto row = ((pitch < 0) ? (bitmap.rows - 1 - y) : y);
			return (bitmap.buffer + (row * std::abs(pitch)));
		}

		template <uint32 Bits, uint32 Levels = (1u << Bits)>
		void CopyGrayBitmap(const FT_Bitmap& bitmap, Image& image)
		{
			constexpr uint32 Mask = ((1u << Bits) - 1);
			for (uint32 y = 0; y < bitmap.rows; ++y)
			{
				const uint8* src = BitmapRow(bitmap, y);
				Color* dst = image[y];
				for (uint32 x = 0; x < bitmap.width; ++x)
				{
					// 埋め込み画像の 1, 2, 4 ビット階調は各バイトの上位から並ぶ。
					const uint32 bit = (x * Bits);
					const uint32 value = ((src[bit / 8] >> (8 - Bits - (bit % 8))) & Mask);
					const uint8 a = static_cast<uint8>(value * (255 / (Levels - 1)));
					dst[x] = Color{ a, a };
				}
			}
		}

		void CopyBGRAPixels(const uint8* src, Color* dst, const size_t count)
		{
			for (size_t i = 0; i < count; ++i)
			{
				dst[i].set(src[2], src[1], src[0], src[3]);
				src += 4;
			}
		}

		void CopyRasterTile(const hb_raster_image_t* raster, Image& image, const bool silhouette)
		{
			hb_raster_extents_t rect{};
			::hb_raster_image_get_extents(raster, &rect);
			const uint8* src = ::hb_raster_image_get_buffer(raster);
			for (uint32 row = 0; row < rect.height; ++row)
			{
				// HarfBuzz の BGRA は乗算済み。シルエットの RGB もアルファ値にそろえる。
				Color* dst = (image[rect.y_origin + row] + rect.x_origin);
				if (silhouette)
				{
					for (uint32 i = 0; i < rect.width; ++i)
					{
						const uint8 a = src[i * 4 + 3];
						dst[i] = Color{ a, a };
					}
				}
				else
				{
					CopyBGRAPixels(src, dst, rect.width);
				}
				src += rect.stride;
			}
		}
	}

	std::unique_ptr<COLRv1Renderer> COLRv1Renderer::Create(hb_font_t* shapingFont)
	{
		std::unique_ptr<COLRv1Renderer> renderer{ new COLRv1Renderer };
		renderer->m_font = ::hb_font_create_without_funcs_or_fail(::hb_font_get_face(shapingFont));
		renderer->m_paint = ::hb_raster_paint_create_or_fail();
		if ((not renderer->m_font) || (not renderer->m_paint))
		{
			return{};
		}

		// hb-ft で選択済みの可変軸だけを引き継ぎ、描画用の OpenType フォントは設計単位で使う。
		::hb_ot_font_set_funcs(renderer->m_font);
		unsigned count = 0;
		const int* coords = ::hb_font_get_var_coords_normalized(shapingFont, &count);
		if (count)
		{
			::hb_font_set_var_coords_normalized(renderer->m_font, coords, count);
		}

		return renderer;
	}

	COLRv1Renderer::~COLRv1Renderer()
	{
		::hb_raster_paint_destroy(m_paint);
		::hb_font_destroy(m_font);
	}

	Image COLRv1Renderer::renderEmoji(const GlyphIndex glyphIndex, const int32 size, const bool silhouette)
	{
		hb_font_extents_t metrics{};
		if ((glyphIndex == GlyphIndexNotdef) || (not ::hb_font_get_h_extents(m_font, &metrics)))
		{
			return{};
		}

		// Noto Emoji の送りを正方形の中央に置き、下端をディセンダーに合わせる。
		constexpr float ScalingFactor = (436.90667f / 512);
		const float scale = (size * ScalingFactor / ::hb_face_get_upem(::hb_font_get_face(m_font)));
		const float advance = (scale * ::hb_font_get_glyph_h_advance(m_font, glyphIndex));
		const float x = std::floor((size - advance) * 0.5f + 0.5f);
		const float y = std::floor(size + metrics.descender * scale + 0.5f);
		return render(glyphIndex, Size{ size, size }, scale, x, y, (silhouette ? Output::Silhouette : Output::Emoji));
	}

	BitmapGlyph COLRv1Renderer::renderGlyph(const ::FT_Face face, const GlyphIndex glyphIndex, const FontFaceInfo& info, const ReadingDirection readingDirection)
	{
		const bool vertical = (readingDirection == ReadingDirection::TopToBottom);
		if (::FT_Load_Glyph(face, glyphIndex, (vertical ? FT_LOAD_VERTICAL_LAYOUT : FT_LOAD_NO_BITMAP)))
		{
			return{};
		}

		BitmapGlyph glyph;
		glyph.glyphIndex	= glyphIndex;
		glyph.ascender		= info.ascender;
		glyph.descender		= info.descender;

		// 空白は画像がなくても送りを保つ。COLRv1 の範囲は ClipBox がなければ描画命令から求まる。
		hb_glyph_extents_t bounds{};
		if (::hb_font_get_glyph_extents(m_font, glyphIndex, &bounds) && (0 < bounds.width) && (bounds.height < 0))
		{
			const float scale = (static_cast<float>(info.baseSize) / ::hb_face_get_upem(::hb_font_get_face(m_font)));
			const float left = std::floor(bounds.x_bearing * scale);
			const float top = std::ceil(bounds.y_bearing * scale);
			const float width = (std::ceil((static_cast<float>(bounds.x_bearing) + bounds.width) * scale) - left);
			const float height = (top - std::floor((static_cast<float>(bounds.y_bearing) + bounds.height) * scale));
			if ((Image::MaxWidth < width) || (Image::MaxHeight < height))
			{
				return{};
			}

			const Size size{ static_cast<int32>(width), static_cast<int32>(height) };
			glyph.image = render(glyphIndex, size, scale, -left, top, Output::Glyph);
			if (not glyph.image)
			{
				return{};
			}
			glyph.left		= left;
			glyph.top		= top;
			glyph.width		= width;
			glyph.height	= height;
		}

		if (vertical)
		{
			glyph.left		= (face->glyph->metrics.vertBearingX / 64.0f);
			glyph.top		= (face->glyph->metrics.vertBearingY / 64.0f);
			glyph.advance	= (face->glyph->metrics.vertAdvance / 64.0f);

			if (glyph.top == 0.0f)
			{
				glyph.top = ((glyph.advance - glyph.height) / 2.0f);
			}
		}
		else
		{
			glyph.advance = (face->glyph->metrics.horiAdvance / 64.0f);
		}
		return glyph;
	}

	Image COLRv1Renderer::render(const GlyphIndex glyphIndex, const Size size, const float scale, const float x, const float y, const Output output)
	{
		Image image{ size };
		if (not image)
		{
			return{};
		}

		// 内部マスクの一辺の上限は 4096。再利用する BGRA バッファを 1 枚 4 MiB 以内に抑える。
		constexpr int32 TileSize = 1024;
		::hb_raster_paint_set_transform(m_paint, scale, 0, 0, -scale, x, y);
		for (int32 top = 0; top < size.y; top += TileSize)
		{
			const uint32 height = static_cast<uint32>(std::min(TileSize, (size.y - top)));
			for (int32 left = 0; left < size.x; left += TileSize)
			{
				const uint32 width = static_cast<uint32>(std::min(TileSize, (size.x - left)));
				const hb_raster_extents_t rect{ left, top, width, height, 0 };
				::hb_raster_paint_set_extents(m_paint, &rect);
				if (output == Output::Glyph)
				{
					// カラー書体には単色の輪郭しか持たないグリフも含まれる。
					::hb_raster_paint_glyph(m_paint, m_font, glyphIndex);
				}
				else if (not ::hb_raster_paint_glyph_or_fail(m_paint, m_font, glyphIndex))
				{
					::hb_raster_paint_clear(m_paint);
					return{};
				}

				hb_raster_image_t* raster = ::hb_raster_paint_render(m_paint);
				if (not raster)
				{
					return{};
				}
				CopyRasterTile(raster, image, (output == Output::Silhouette));
				::hb_raster_paint_recycle_image(m_paint, raster);
			}
		}
		return image;
	}

	BitmapGlyph RenderBitmapGlyph(const ::FT_Face face, const GlyphIndex glyphIndex, const FontFaceInfo& info, const ReadingDirection readingDirection, COLRv1Renderer* colr)
	{
		if (info.properties.hasColor)
		{
			if (colr)
			{
				return colr->renderGlyph(face, glyphIndex, info, readingDirection);
			}

			if (::FT_Load_Glyph(face, glyphIndex, FT_LOAD_COLOR))
			{
				return{};
			}
		}
		else
		{
			uint32 loadFlags = FT_LOAD_NO_HINTING;

			if (not info.options.preferEmbeddedBitmap)
			{
				loadFlags |= FT_LOAD_NO_BITMAP;
			}

			if (readingDirection == ReadingDirection::TopToBottom)
			{
				loadFlags |= FT_LOAD_VERTICAL_LAYOUT;
			}

			if (::FT_Load_Glyph(face, glyphIndex, loadFlags))
			{
				return{};
			}

			if (info.options.bold)
			{
				::FT_GlyphSlot_Embolden(face->glyph);
			}

			if (info.options.italic)
			{
				::FT_GlyphSlot_Oblique(face->glyph);
			}
		}

		if ((face->glyph->format != FT_GLYPH_FORMAT_BITMAP)
			&& ::FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL))
		{
			return{};
		}

		const auto& bitmap = face->glyph->bitmap;
		Image image{ Size{ bitmap.width, bitmap.rows } };
		if (image)
		{
			switch (bitmap.pixel_mode)
			{
			case FT_PIXEL_MODE_MONO:
				CopyGrayBitmap<1>(bitmap, image);
				break;
			case FT_PIXEL_MODE_GRAY2:
				CopyGrayBitmap<2>(bitmap, image);
				break;
			case FT_PIXEL_MODE_GRAY4:
				CopyGrayBitmap<4>(bitmap, image);
				break;
			case FT_PIXEL_MODE_GRAY:
				// FreeType が太字合成で 2 / 4 ビットの画素を 1 バイトに展開しても階調数は変わらない。
				if (bitmap.num_grays == 4)
				{
					CopyGrayBitmap<8, 4>(bitmap, image);
				}
				else if (bitmap.num_grays == 16)
				{
					CopyGrayBitmap<8, 16>(bitmap, image);
				}
				else
				{
					CopyGrayBitmap<8>(bitmap, image);
				}
				break;
			case FT_PIXEL_MODE_BGRA:
				for (uint32 y = 0; y < bitmap.rows; ++y)
				{
					CopyBGRAPixels(BitmapRow(bitmap, y), image[y], bitmap.width);
				}
				break;
			default:
				return{};
			}
		}

		BitmapGlyph glyph;
		glyph.glyphIndex	= glyphIndex;
		glyph.width			= static_cast<float>(bitmap.width);
		glyph.height		= static_cast<float>(bitmap.rows);
		glyph.ascender		= info.ascender;
		glyph.descender		= info.descender;
		
		if (readingDirection == ReadingDirection::TopToBottom)
		{
			glyph.left		= (face->glyph->metrics.vertBearingX / 64.0f);
			glyph.top		= (face->glyph->metrics.vertBearingY / 64.0f);
			glyph.advance	= (face->glyph->metrics.vertAdvance / 64.0f);

			if ((glyph.left == 0.0f) && (glyph.top == 0.0f) && (glyph.advance == 0.0f))
			{
				glyph.left		= -(glyph.width / 2.0f);
				glyph.advance	= glyph.height;
			}
		}
		else
		{
			glyph.left		= static_cast<float>(face->glyph->bitmap_left);
			glyph.top		= static_cast<float>(face->glyph->bitmap_top);
			glyph.advance	= (face->glyph->metrics.horiAdvance / 64.0f);
		}
		
		glyph.image			= std::move(image);
		return glyph;
	}
}
