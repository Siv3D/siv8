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
# include <Siv3D/SIMD.hpp>
# include <Siv3D/Utility.hpp>
# include <bit>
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

		// 8 ビットの被覆率を乗算済み白の RGBA 各成分に複製する。
		void CopyCoverage(const uint8* src, Color* dst, const size_t count)
		{
			size_t i = 0;

		# if SIV3D_INTRINSIC(NEON)
			for (; (i + 16) <= count; i += 16)
			{
				const uint8x16_t a = vld1q_u8(src + i);
				const uint8x16x4_t rgba{ { a, a, a, a } };
				vst4q_u8(reinterpret_cast<uint8*>(dst + i), rgba);
			}
		# endif

			for (; i < count; ++i)
			{
				dst[i] = std::bit_cast<Color>(0x01010101u * src[i]);
			}
		}

		// 乗算済み BGRA を転記しながら、シルエットでは全成分をアルファ値にそろえる。
		template <bool Silhouette = false>
		void CopyBGRAPixels(const uint8* src, Color* dst, const size_t count)
		{
			size_t i = 0;

		# if SIV3D_INTRINSIC(SSE)
			const __m128i mask = (Silhouette
				? ::_mm_setr_epi8(3, 3, 3, 3, 7, 7, 7, 7, 11, 11, 11, 11, 15, 15, 15, 15)
				: ::_mm_setr_epi8(2, 1, 0, 3, 6, 5, 4, 7, 10, 9, 8, 11, 14, 13, 12, 15));
			for (; (i + 4) <= count; i += 4)
			{
				const __m128i bgra = ::_mm_loadu_si128(reinterpret_cast<const __m128i*>(src + i * 4));
				::_mm_storeu_si128(reinterpret_cast<__m128i*>(dst + i), ::_mm_shuffle_epi8(bgra, mask));
			}
		# elif SIV3D_INTRINSIC(NEON)
			for (; (i + 8) <= count; i += 8)
			{
				const uint8x8x4_t bgra = vld4_u8(src + i * 4);
				const uint8x8x4_t rgba{ { bgra.val[Silhouette ? 3 : 2], bgra.val[Silhouette ? 3 : 1],
					bgra.val[Silhouette ? 3 : 0], bgra.val[3] } };
				vst4_u8(reinterpret_cast<uint8*>(dst + i), rgba);
			}
		# endif

			for (; i < count; ++i)
			{
				const auto* pixel = (src + i * 4);
				if constexpr (Silhouette)
				{
					dst[i] = Color{ pixel[3], pixel[3] };
				}
				else
				{
					dst[i].set(pixel[2], pixel[1], pixel[0], pixel[3]);
				}
			}
		}

		void CopyRasterTile(const hb_raster_image_t* raster, Image& image, const bool silhouette)
		{
			hb_raster_extents_t rect{};
			::hb_raster_image_get_extents(raster, &rect);
			const uint8* src = ::hb_raster_image_get_buffer(raster);
			for (uint32 row = 0; row < rect.height; ++row)
			{
				Color* dst = (image[rect.y_origin + row] + rect.x_origin);
				if (silhouette)
				{
					CopyBGRAPixels<true>(src, dst, rect.width);
				}
				else
				{
					CopyBGRAPixels(src, dst, rect.width);
				}
				src += rect.stride;
			}
		}
	}

	std::unique_ptr<COLRv1Renderer> COLRv1Renderer::Create(hb_face_t* face)
	{
		std::unique_ptr<COLRv1Renderer> renderer{ new COLRv1Renderer };
		renderer->m_font = ::hb_font_create_without_funcs_or_fail(face);
		renderer->m_paint = ::hb_raster_paint_create_or_fail();
		if ((not renderer->m_font) || (not renderer->m_paint))
		{
			return{};
		}

		::hb_ot_font_set_funcs(renderer->m_font);
		return renderer;
	}

	std::unique_ptr<COLRv1Renderer> COLRv1Renderer::Create(hb_font_t* shapingFont)
	{
		// hb-ft で選択済みの可変軸だけを引き継ぎ、描画用の OpenType フォントは設計単位で使う。
		auto renderer = Create(::hb_font_get_face(shapingFont));
		unsigned count = 0;
		const int* coords = ::hb_font_get_var_coords_normalized(shapingFont, &count);
		if (renderer && count)
		{
			::hb_font_set_var_coords_normalized(renderer->m_font, coords, count);
		}

		return renderer;
	}

	COLRv1Renderer::~COLRv1Renderer()
	{
		::hb_raster_image_destroy(m_lastRaster);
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

	Optional<BitmapGlyph> COLRv1Renderer::renderGlyph(const ::FT_Face face, const GlyphIndex glyphIndex, const FontFaceInfo& info, const ReadingDirection readingDirection)
	{
		if (not LoadGlyphForImage(face, glyphIndex, info, FontMethod::Bitmap, readingDirection))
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

		if (readingDirection == ReadingDirection::TopToBottom)
		{
			SetVerticalGlyphMetrics(glyph, face->glyph->metrics, true);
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
		const RasterKey key{ glyphIndex, size, scale, x, y, (output == Output::Glyph) };
		if (m_lastRaster)
		{
			// 色とシルエットは転記時に分ける。別の字形を描く直前に同じバッファを返す。
			if (m_lastKey == key)
			{
				CopyRasterTile(m_lastRaster, image, (output == Output::Silhouette));
				return image;
			}
			::hb_raster_paint_recycle_image(m_paint, m_lastRaster);
			m_lastRaster = nullptr;
		}

		::hb_raster_paint_set_transform(m_paint, scale, 0, 0, -scale, x, y);
		for (int32 top = 0; top < size.y; top += TileSize)
		{
			const uint32 height = static_cast<uint32>(Min(TileSize, (size.y - top)));
			for (int32 left = 0; left < size.x; left += TileSize)
			{
				const uint32 width = static_cast<uint32>(Min(TileSize, (size.x - left)));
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
				if ((size.x <= TileSize) && (size.y <= TileSize))
				{
					m_lastRaster = raster;
					m_lastKey = key;
					return image;
				}
				::hb_raster_paint_recycle_image(m_paint, raster);
			}
		}
		return image;
	}

	Optional<BitmapGlyph> RenderBitmapGlyph(const ::FT_Face face, const GlyphIndex glyphIndex, const FontFaceInfo& info, const ReadingDirection readingDirection, COLRv1Renderer* colr)
	{
		if (colr)
		{
			return colr->renderGlyph(face, glyphIndex, info, readingDirection);
		}

		if (not LoadGlyphForImage(face, glyphIndex, info, FontMethod::Bitmap, readingDirection))
		{
			return{};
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
				else if (bitmap.pitch == image.width())
				{
					CopyCoverage(bitmap.buffer, image.data(), image.pixelCount());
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
		else if (bitmap.width && bitmap.rows)
		{
			// 画素があるのに画像を作れなかった場合は、空白として登録しない。
			return none;
		}

		BitmapGlyph glyph;
		glyph.glyphIndex	= glyphIndex;
		glyph.width			= static_cast<float>(bitmap.width);
		glyph.height		= static_cast<float>(bitmap.rows);
		glyph.ascender		= info.ascender;
		glyph.descender		= info.descender;
		
		if (readingDirection == ReadingDirection::TopToBottom)
		{
			SetVerticalGlyphMetrics(glyph, face->glyph->metrics);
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
