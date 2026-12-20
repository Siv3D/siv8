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
# include <cstdlib>

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4244)
# include <ThirdParty/skia/include/core/SkBitmap.h>
# include <ThirdParty/skia/include/core/SkCanvas.h>
# include <ThirdParty/skia/include/core/SkTextBlob.h>
# include <ThirdParty/skia/include/core/SkFontMetrics.h>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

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

		static BitmapGlyph RenderBitmapGlyphCOLRv1(const ::FT_Face face, const GlyphIndex glyphIndex, const int32 baseSize, const FontFaceInfo& info, const ReadingDirection readingDirection, SkFont* skFont)
		{
			skFont->setSize(static_cast<SkScalar>(baseSize));

			SkFontMetrics metrics;
			skFont->getMetrics(&metrics);
			
			const SkGlyphID skGlyphIndex = static_cast<SkGlyphID>(glyphIndex);
			SkRect bounds{};
			const SkScalar textWidth = skFont->measureText(&skGlyphIndex, sizeof(skGlyphIndex), SkTextEncoding::kGlyphID, &bounds);
			const auto blob = SkTextBlob::MakeFromText(&skGlyphIndex, sizeof(skGlyphIndex), *skFont, SkTextEncoding::kGlyphID);

			const Size imageSize{ static_cast<int32>(bounds.width()), static_cast<int32>(bounds.height()) };
			Image image;
			
			if ((0 < imageSize.x) && (0 < imageSize.y))
			{
				image.resize(imageSize, Color{ 0, 0, 0, 0 });

				const SkScalar offsetX = ((imageSize.x - textWidth) / 2);
				auto canvas = SkCanvas::MakeRasterDirectN32(imageSize.x, imageSize.y, (uint32*)image.data(), static_cast<int32>(image.bytesPerRow()));
				canvas->drawTextBlob(blob.get(), offsetX, -bounds.top(), SkPaint{});

				SkPixmap map;
				canvas->peekPixels(&map);

			#if SK_PMCOLOR_BYTE_ORDER(B,G,R,A)

				image.bgraToRGBA();

			# endif
			}

			BitmapGlyph glyph;
			glyph.glyphIndex	= glyphIndex;
			glyph.width			= static_cast<float>(image.width());
			glyph.height		= static_cast<float>(image.height());
			glyph.ascender		= info.ascender;
			glyph.descender		= info.descender;
		
			if (readingDirection == ReadingDirection::TopToBottom)
			{
				if (::FT_Load_Glyph(face, glyphIndex, FT_LOAD_VERTICAL_LAYOUT))
				{
					return{};
				}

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
				glyph.left		= ((textWidth - bounds.width()) / 2);
				glyph.top		= -bounds.top();
				glyph.advance	= textWidth;
			}

			glyph.image			= std::move(image);
			return glyph;
		}
	}

	BitmapGlyph RenderBitmapGlyph(const ::FT_Face face, const GlyphIndex glyphIndex, const FontFaceInfo& info, const ReadingDirection readingDirection, SkFont* skFont)
	{
		if (info.properties.hasColor)
		{
			if (info.properties.isCOLRv1)
			{
				return RenderBitmapGlyphCOLRv1(face, glyphIndex, info.baseSize, info, readingDirection, skFont);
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
					const uint8* src = BitmapRow(bitmap, y);
					Color* dst = image[y];
					for (uint32 x = 0; x < bitmap.width; ++x)
					{
						dst[x].set(src[2], src[1], src[0], src[3]);
						src += 4;
					}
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
