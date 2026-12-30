//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Font/TypefaceUtility.hpp"
# include <algorithm>
# include <cmath>
# include <iostream>

namespace
{
	Glyph GetSingleGlyph(const Font& font, const char32 ch, const ReadingDirection direction, const int32 api)
	{
		switch (api)
		{
		case 0:
			return font.getGlyph(ch, direction);
		case 1:
			return font.getGlyph(StringView{ &ch, 1 }, direction);
		default:
			return font.getGlyphByGlyphIndex(font.getGlyphIndex(ch, direction), direction);
		}
	}

	void CheckSameMetrics(const GlyphInfo& actual, const GlyphInfo& expected)
	{
		CHECK(actual.glyphIndex == expected.glyphIndex);
		CHECK(actual.bufferThickness == expected.bufferThickness);
		CHECK(actual.left == expected.left);
		CHECK(actual.top == expected.top);
		CHECK(actual.width == expected.width);
		CHECK(actual.height == expected.height);
		CHECK(actual.ascender == expected.ascender);
		CHECK(actual.descender == expected.descender);
		CHECK(actual.advance == expected.advance);
	}

	void CheckSameGlyph(const Glyph& actual, const Glyph& expected)
	{
		CheckSameMetrics(actual, expected);
		CHECK(actual.texture.texture == expected.texture.texture);
		CHECK(actual.texture.size == expected.texture.size);
		CHECK(actual.texture.uvRect.left == expected.texture.uvRect.left);
		CHECK(actual.texture.uvRect.top == expected.texture.uvRect.top);
		CHECK(actual.texture.uvRect.right == expected.texture.uvRect.right);
		CHECK(actual.texture.uvRect.bottom == expected.texture.uvRect.bottom);
	}

	void CheckAtlasPixels(const Glyph& glyph, const Image& expected)
	{
		const auto& atlas = glyph.texture.texture;
		REQUIRE(atlas);
		REQUIRE(expected);
		REQUIRE(glyph.texture.size == Float2{ expected.size() });
		const Point pos{ static_cast<int32>(std::round(glyph.texture.uvRect.left * atlas.width())),
			static_cast<int32>(std::round(glyph.texture.uvRect.top * atlas.height())) };
		const RenderTexture target{ expected.size(), atlas.format() };
		RenderTextureOps::Copy(atlas, Rect{ pos, expected.size() }, target, Rect{ expected.size() });
		Image pixels;
		REQUIRE(target.readAsImage(pixels));
		CHECK(pixels == expected);
	}

	void CheckSingleGlyph(const FontMethod method, const ReadingDirection direction, const char32 ch, const int32 api)
	{
		INFO("method = " << static_cast<int32>(method) << ", direction = " << static_cast<int32>(direction)
			<< ", character = " << static_cast<uint32>(ch) << ", API = " << api);
		// Each entry point must populate its own fresh cache, without preload or prior drawing.
		const Font font{ method, 24, 4 };
		REQUIRE(font);
		REQUIRE_FALSE(font.getTexture());
		const GlyphIndex index = font.getGlyphIndex(ch, direction);
		CHECK((index == 0) == (ch == U'\U0010FFFF'));
		const Glyph actual = GetSingleGlyph(font, ch, direction, api);
		REQUIRE(actual.glyphIndex == index);
		CHECK(actual.codePoint == ((api == 2) ? U'\0' : ch));
		REQUIRE(actual.texture.texture);
		CHECK(actual.texture.size.x >= 0);
		CHECK(actual.texture.size.y >= 0);
		CHECK(actual.texture.uvRect.left >= 0);
		CHECK(actual.texture.uvRect.top >= 0);
		CHECK(actual.texture.uvRect.left <= actual.texture.uvRect.right);
		CHECK(actual.texture.uvRect.top <= actual.texture.uvRect.bottom);
		CHECK(actual.texture.uvRect.right <= 1);
		CHECK(actual.texture.uvRect.bottom <= 1);
		if (ch == U'A')
		{
			CHECK(actual.texture.size.x > 0);
			CHECK(actual.texture.size.y > 0);
		}
		if (ch == U' ')
		{
			CHECK(actual.advance > 0);
		}

		const Glyph repeated = GetSingleGlyph(font, ch, direction, api);
		CheckSameGlyph(repeated, actual);
		// This fresh Font has no fallback fonts, including for the notdef case.
		const auto glyphs = font.getGlyphs(StringView{ &ch, 1 }, { .direction = direction, .ligatures = EnableLigatures::No });
		REQUIRE(glyphs.size() == 1);
		CheckSameGlyph(actual, glyphs.front());
	}
}

TEST_CASE("Font.cap_height")
{
	for (const auto typeface : { Typeface::Oxanium_ExtraBold, Typeface::ChangaOne_Italic })
	{
		const Font font{ FontMethod::MSDF, 64, typeface };
		REQUIRE(font);
		CHECK(font.capHeight() > 0);
		CHECK(Abs(font.capHeight() - font.generateOutlineGlyph(U'H').height) < 2.0);
		CHECK(font.capHeight(32) == Test::Approx(font.capHeight() * 0.5));
		CHECK(font.capHeight(0) == 0);
	}
	CHECK(Font{}.capHeight() == 0);
}

TEST_CASE("Font.game_typefaces")
{
	struct GameFont
	{
		Typeface typeface;
		StringView postscriptName;
		FilePathView resourcePath;
	};

	constexpr GameFont fonts[]{
		{ Typeface::ChangaOne_Italic, U"ChangaOne-Italic", U"engine/font/changaone/ChangaOne-Italic.ttf.zstdcmp" },
		{ Typeface::Oxanium_ExtraBold, U"Oxanium-ExtraBold", U"engine/font/oxanium/Oxanium-ExtraBold.ttf.zstdcmp" },
	};

	for (const auto& [typeface, postscriptName, resourcePath] : fonts)
	{
		CAPTURE(typeface);
		// A previously populated engine cache can hide a missing resource.
		CHECK(FileSystem::Exists(Resource(resourcePath)));
		REQUIRE(Font::IsAvailable(typeface));

		for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
		{
			CAPTURE(method);
			const Font font{ method, 64, typeface };
			REQUIRE(font);
			CHECK(font.method() == method);
			CHECK(font.postscriptName() == postscriptName);

			for (const char32 ch : StringView{ U"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 +-−±×÷/:.,%!" })
			{
				INFO("character = " << static_cast<uint32>(ch));
				CHECK(font.hasGlyph(ch));
			}

			// Compare the drawing advances. The last glyph's bounds can change region().w.
			const auto advances = font(U"0123456789").getXAdvances(32);
			REQUIRE(advances.size() == 10);
			REQUIRE(advances.front() > 0);
			for (size_t i = 1; i < advances.size(); ++i)
			{
				CAPTURE(i);
				CHECK(advances[i] == Test::Approx(advances.front()));
			}
		}
	}
}

TEST_CASE("Font.glyph_after_reader_source_closed")
{
	const auto path = GetTypefaceInfo(Typeface::Regular, FontMethod::Bitmap).path;
	ReadOnlyMemoryMappedFile file{ path };
	const auto mapped = file.mapAll();
	REQUIRE(mapped);
	const Font font{ 24, MemoryViewReader{ mapped.asSpan() } };
	REQUIRE(font);
	file.close();

	const Font reference{ 24, path };
	REQUIRE(reference);
	for (const char32 ch : { U'A', U'あ' })
	{
		INFO("character = " << static_cast<uint32>(ch));
		const auto expected = reference.generateBitmapGlyph(ch);
		REQUIRE(expected.glyphIndex != 0);
		REQUIRE(expected.image);
		const auto glyph = font.generateBitmapGlyph(ch);
		CHECK(glyph.glyphIndex == expected.glyphIndex);
		CHECK(glyph.image == expected.image);
	}
}

TEST_CASE("Font.glyph_uncached")
{
	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		for (const ReadingDirection direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom, ReadingDirection::RightToLeft })
		{
			for (const int32 api : { 0, 1, 2 })
			{
				CheckSingleGlyph(method, direction, U'A', api);
			}
		}
	}
}

TEST_CASE("Font.glyph_space_and_notdef")
{
	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		for (const char32 ch : { U' ', U'\U0010FFFF' })
		{
			for (const int32 api : { 0, 1, 2 })
			{
				CheckSingleGlyph(method, ReadingDirection::LeftToRight, ch, api);
			}
		}
	}
}

TEST_CASE("FontGlyph.empty_outline_metrics")
{
	const Font font{ FontMethod::Bitmap, 16, U"../../Test/data/font/strikes.ttf" };
	REQUIRE(font);
	const auto space = font.getGlyphIndex(U' ');
	REQUIRE(space != GlyphIndexNotdef);
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		CAPTURE(direction);
		const auto bitmap = font.generateBitmapGlyphByGlyphIndex(space, direction);
		REQUIRE(bitmap.advance > 0);
		for (const auto close : { CloseRing::No, CloseRing::Yes })
		{
			const auto outline = font.generateOutlineGlyphByGlyphIndex(space, close, direction);
			CHECK(outline.glyphIndex == space);
			CHECK(outline.rings.isEmpty());
			CHECK(outline.width == 0);
			CHECK(outline.height == 0);
			CHECK(outline.advance == bitmap.advance);
		}

		const auto polygon = font.generatePolygonGlyph(U' ', direction);
		CHECK(polygon.glyphIndex == space);
		CHECK(polygon.polygons.isEmpty());
		CHECK(polygon.width == 0);
		CHECK(polygon.height == 0);
		CHECK(polygon.advance == bitmap.advance);
	}

	const auto glyphs = font.generateOutlineGlyphs(U"A A");
	REQUIRE(glyphs.size() == 3);
	CHECK(glyphs[0].width > 0);
	CHECK(glyphs[1].width == 0);
	CHECK(glyphs[1].height == 0);
	CHECK(glyphs[1].advance == 6);
	CHECK(glyphs[2].rings == glyphs[0].rings);
}

TEST_CASE("FontGlyph.preload_matches_drawing")
{
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		CAPTURE(direction);
		const Font font{ FontMethod::MSDF, 40, 3, Typeface::CJK_Regular_JP };
		REQUIRE(font.preload(U"\t\r\n", { .direction = direction }));
		CHECK_FALSE(font.getTexture());
		const auto text = font(direction, U"「縦。」AVか\u3099");
		REQUIRE(font.preload(text.text(), { .direction = direction }));
		REQUIRE(font.getTexture());
		font.setBufferThickness(9);
		CHECK(text.draw(Vec2{ 0, 0 }, TextEffect::NoDraw{}) == text.region());
		REQUIRE_FALSE(text.resolvedGlyphs().isEmpty());
		for (const auto& glyph : text.resolvedGlyphs())
		{
			REQUIRE(glyph.glyphIndex != 0);
			const auto image = font.getGlyphByGlyphIndex(glyph.glyphIndex);
			CHECK(image.bufferThickness == 3);
			const auto direct = font.getGlyphByGlyphIndex(glyph.glyphIndex, direction);
			CHECK(direct.bufferThickness == 3);
			CHECK(direct.texture.uvRect.left == image.texture.uvRect.left);
			CHECK(direct.texture.uvRect.top == image.texture.uvRect.top);
			CHECK(direct.texture.size == image.texture.size);
		}
		CHECK(font.getGlyph(U'X').bufferThickness == 9);
	}
}

TEST_CASE("FontGlyph.directional_cache")
{
	constexpr auto horizontal = ReadingDirection::LeftToRight;
	constexpr auto vertical = ReadingDirection::TopToBottom;
	for (const auto first : { horizontal, vertical })
	{
		CAPTURE(first);
		const auto check = [first](const Font& font, const char32 ch)
		{
			INFO("character = " << static_cast<uint32>(ch));
			const auto id = font.getGlyphIndex(ch);
			REQUIRE(id != GlyphIndexNotdef);
			const auto compare = [&](const auto& h, const auto& v)
			{
				REQUIRE(h.image == v.image);
				CHECK_FALSE(font.getTexture());
				const auto initial = font.getGlyphByGlyphIndex(id, first);
				REQUIRE(initial.texture.texture);
				font.setBufferThickness(9);
				const auto a = font.getGlyphByGlyphIndex(id, horizontal);
				const auto b = font.getGlyphByGlyphIndex(id, vertical);
				CheckSameGlyph(initial, (first == horizontal ? a : b));
				CheckSameMetrics(a, h);
				CheckSameMetrics(b, v);
				CHECK(a.texture.texture == b.texture.texture);
				CHECK(a.texture.uvRect.left == b.texture.uvRect.left);
				CHECK(a.texture.uvRect.top == b.texture.uvRect.top);
				CHECK(a.texture.size == b.texture.size);
				CheckAtlasPixels(b, v.image);
			};

			if (font.method() == FontMethod::Bitmap)
			{
				compare(font.generateBitmapGlyphByGlyphIndex(id, horizontal), font.generateBitmapGlyphByGlyphIndex(id, vertical));
			}
			else
			{
				compare(font.generateMSDFGlyphByGlyphIndex(id, horizontal), font.generateMSDFGlyphByGlyphIndex(id, vertical));
				// The first unrelated glyph must not commit the padding of .notdef.
				CHECK(font.getGlyphByGlyphIndex(GlyphIndexNotdef).bufferThickness == 9);
			}

			const auto space = font.getGlyphIndex(U' ');
			REQUIRE(space != GlyphIndexNotdef);
			const auto blank = font.getGlyphByGlyphIndex(space, vertical);
			if (font.method() == FontMethod::Bitmap)
			{
				CheckSameMetrics(blank, font.generateBitmapGlyphByGlyphIndex(space, vertical));
			}
			else
			{
				CheckSameMetrics(blank, font.generateMSDFGlyphByGlyphIndex(space, vertical));
			}
		};

		for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
		{
			CAPTURE(method);
			check(Font{ method, 28, 3, Typeface::CJK_Regular_JP, FontOptions{ .bold = true, .italic = true } }, U'語');
		}
		check(Font{ 18, U"../../Test/data/font/strikes.ttf", FontOptions{ .bold = true, .preferEmbeddedBitmap = true } }, U'A');
		check(Font{ 32, Typeface::ColorEmoji }, U'🍎');
	}
}

TEST_CASE("FontGlyph.atlas_updates_and_growth")
{
	const Font latin{ 24, Typeface::ChangaOne_Italic };
	const Font japanese{ 128, Typeface::CJK_Regular_JP };
	const Font emoji{ 32, Typeface::ColorEmoji };
	REQUIRE(latin.addFallback(japanese));
	REQUIRE(latin.addFallback(emoji));
	const auto first = latin.getGlyphs(U"A日🍎");
	REQUIRE(first.size() == 3);
	const auto more = latin.getGlyphs(U"B月🍊C火");
	REQUIRE(more.size() == 5);
	CHECK(first[1].texture.texture == more[1].texture.texture);
	CHECK(first[2].texture.texture == more[2].texture.texture);
	CheckAtlasPixels(first[1], japanese.generateBitmapGlyph(U'日').image);
	CheckAtlasPixels(more[1], japanese.generateBitmapGlyph(U'月').image);
	CheckAtlasPixels(more[4], japanese.generateBitmapGlyph(U'火').image);
	CheckAtlasPixels(more[2], emoji.generateBitmapGlyph(U'🍊').image);

	// Force a taller fallback atlas. Both the original handle and the new UVs must still sample the same pixels.
	const auto grown = latin.getGlyphs(U"日春夏秋冬東西南北山川草木花鳥風雪星空海水森林晴雨雲空天地銀河金土青緑白黒朝昼夜光道橋池公園");
	REQUIRE_FALSE(grown.isEmpty());
	CHECK(grown.front().texture.texture.height() > first[1].texture.texture.height());
	CheckSameGlyph(grown.front(), japanese.getGlyph(U'日'));
	CheckAtlasPixels(first[1], japanese.generateBitmapGlyph(U'日').image);
	CheckAtlasPixels(grown.front(), japanese.generateBitmapGlyph(U'日').image);
	CheckAtlasPixels(grown.back(), japanese.generateBitmapGlyph(U'園').image);
}

TEST_CASE("FontGlyph.material_design_icons")
{
	constexpr char32 home = U'\U000F02DC';
	const Font font{ FontMethod::Bitmap, 32, Typeface::Icon_MaterialDesign };
	REQUIRE(font);
	const GlyphIndex index = font.getGlyphIndex(home);
	REQUIRE(index != GlyphIndexNotdef);
	CHECK(Icon::HasGlyph(home));
	CHECK(Icon::GetGlyphIndex(home) == index);
	CHECK_FALSE(Icon::HasGlyph(U'A'));
	CHECK(Icon::GetGlyphIndex(U'A') == GlyphIndexNotdef);

	const Image bitmap = font.generateBitmapGlyph(home).image;
	REQUIRE(bitmap);
	CHECK(Icon::CreateImage(home, 32) == bitmap);
	const Image msdf = Icon::CreateMSDFImageByGlyphIndex(index, 32, 4);
	REQUIRE(msdf);
	CHECK(Icon::CreateImageByGlyphIndex(index, 32) == bitmap);
	CHECK(Icon::CreateImage(home, 60).size() != bitmap.size());
	CHECK(Icon::CreateMSDFImage(home, 32, 4) == msdf);
	CHECK(Icon::CreateImage(home, 32) == bitmap);
}

TEST_CASE("FontGlyph.colrv1")
{
	const Font font{ FontMethod::Bitmap, 48, Typeface::ColorEmoji };
	REQUIRE(font);
	REQUIRE(font.properties().isCOLRv1);

	const auto apple = font.generateBitmapGlyph(U'🍎');
	REQUIRE(apple.glyphIndex != GlyphIndexNotdef);
	REQUIRE(apple.image);
	CHECK(apple.width == static_cast<float>(apple.image.width()));
	CHECK(apple.height == static_cast<float>(apple.image.height()));
	CHECK(apple.ascender == font.ascender());
	CHECK(apple.descender == font.descender());
	CHECK(Abs(apple.advance - font.getXAdvanceByGlyphIndex(apple.glyphIndex)) < 1.0);
	CHECK(Abs(apple.left + apple.width / 2 - apple.advance / 2) < 2.0);
	const Color center = apple.image[apple.image.height() / 2][apple.image.width() / 2];
	CAPTURE(center);
	CHECK(((center.a == 255) && (center.r > 180) && (center.b < 90)));

	// A space in the same face has an advance but no color layers or outline.
	const auto space = font.generateBitmapGlyph(U' ');
	CHECK(space.image.isEmpty());
	CHECK(space.advance > 0);

	const auto vertical = font.generateBitmapGlyphByGlyphIndex(apple.glyphIndex, ReadingDirection::TopToBottom);
	CHECK(vertical.image == apple.image);
	CHECK(Abs(vertical.advance - font.getYAdvanceByGlyphIndex(apple.glyphIndex)) < 1.0);
	CHECK(Abs(vertical.top + vertical.height / 2 - vertical.advance / 2) < 1.0);
}

TEST_CASE("FontGlyph.colrv1_wide_layer")
{
	// A single horizontal stroke extends beyond the 4096 px mask limit in harfbuzz-raster.
	const Font font{ FontMethod::Bitmap, 4096, Typeface::ColorEmoji };
	REQUIRE(font);
	const auto minus = font.generateBitmapGlyph(U'➖');
	REQUIRE(minus.image);
	const int32 width = minus.image.width();
	REQUIRE(width > 4096);
	const auto* row = minus.image[minus.image.height() / 2];
	CHECK(std::ranges::all_of(row + width / 20, row + width * 19 / 20, [](Color c) { return (c.a == 255); }));
}

TEST_CASE("FontGlyph.bitmap_image_limit")
{
	// A narrow vertical line exceeds the image height limit with only a small FreeType bitmap.
	const Font font{ FontMethod::Bitmap, 18000, Typeface::Mplus_Regular };
	REQUIRE(font);
	constexpr char32 ch = U'│';
	REQUIRE(font.hasGlyph(ch));
	REQUIRE(font.generateOutlineGlyph(ch).height > Image::MaxHeight);
	const auto glyph = font.generateBitmapGlyph(ch);
	CHECK(glyph.image.isEmpty());
	CHECK(glyph.glyphIndex == 0);
	CHECK(glyph.advance == 0);
	CHECK_FALSE(font.getGlyph(ch).texture.texture);
	CHECK_FALSE(font.getTexture());
	CHECK(font.generateBitmapGlyph(U' ').advance > 0);
}

TEST_CASE("FontGlyph.bitmap_only")
{
	// Derived from strikes.ttf by removing the glyf and loca tables.
	for (const bool prefer : { false, true })
	{
		CAPTURE(prefer);
		const Font font{ 16, U"../../Test/data/font/bitmap-only.ttf", FontOptions{ .preferEmbeddedBitmap = prefer } };
		REQUIRE(font);
		REQUIRE_FALSE(font.properties().isScalable);
		const auto index = font.getGlyphIndex(U'A');
		REQUIRE(index != GlyphIndexNotdef);

		const auto bitmap = font.generateBitmapGlyph(U'A');
		REQUIRE(bitmap.image.size() == Size{ 5, 7 });
		CHECK(bitmap.image[3][2].a == 255);
		CHECK(bitmap.image[0][0].a == 0);
		CHECK(bitmap.advance == 8);
		CHECK(font.getXAdvance(U'A') == bitmap.advance);

		const auto outline = font.generateOutlineGlyph(U'A');
		const auto polygon = font.generatePolygonGlyphByGlyphIndex(index);
		CHECK(outline.rings.isEmpty());
		CHECK(polygon.polygons.isEmpty());
		for (const GlyphInfo& info : { static_cast<const GlyphInfo&>(outline), static_cast<const GlyphInfo&>(polygon) })
		{
			CHECK(info.glyphIndex == index);
			CHECK(info.width == 0);
			CHECK(info.height == 0);
			CHECK(info.advance == bitmap.advance);
		}
	}
}

TEST_CASE("FontGlyph.embedded_bitmaps")
{
	// Original test face. A has a triangular outline and a 5x7 cross at 1, 2, 4 and 8 bits.
	// B has only an outline. No strike exists at 17 px.
	constexpr FilePathView path = U"../../Test/data/font/strikes.ttf";
	for (const int32 size : { 16, 17, 18, 19, 20 })
	{
		for (const bool bold : { false, true })
		{
			CAPTURE(size, bold);
			const FontOptions options{ .bold = bold, .preferEmbeddedBitmap = true };
			const Font outline{ size, path, FontOptions{ .bold = bold } };
			const Font bitmap{ size, path, options };
			const Font msdf{ FontMethod::MSDF, size, path, options };
			REQUIRE(outline);
			REQUIRE(bitmap);
			REQUIRE(msdf);
			const auto glyph = bitmap.generateBitmapGlyph(U'A');
			const auto reference = outline.generateBitmapGlyph(U'A');
			CHECK(bitmap.generateBitmapGlyph(U'B').image == outline.generateBitmapGlyph(U'B').image);
			CHECK(bitmap.getXAdvance(U'A') == glyph.advance);
			CHECK(msdf.getXAdvance(U'A') == reference.advance);
			CHECK(msdf.generateMSDFGlyph(U'A').advance == reference.advance);
			// The two faces use the same glyph IDs but may have different horizontal adjustments.
			CHECK(TextLine{ bitmap, U"AAA" }.width() == (3 * glyph.advance));
			CHECK(TextLine{ outline, U"AAA" }.width() == (3 * reference.advance));
			CHECK(TextLine{ bitmap, U"A" }.width() == glyph.advance);
			CHECK(bitmap(U"A").getXAdvances() == Array<double>{ glyph.advance });
			if (size == 17)
			{
				CHECK(glyph.image == reference.image);
				continue;
			}

			CHECK(glyph.image != reference.image);
			REQUIRE(glyph.image.height() == 7);
			REQUIRE(glyph.image.width() >= 5);
			CHECK(glyph.image[3][2].a == 255);
			if (not bold)
			{
				CHECK(glyph.advance == 8);
				CHECK(glyph.image.width() == 5);
				CHECK(glyph.image[0][0].a == 0);
				CHECK(glyph.image[0][1].a == ((size == 16) ? 0 : 85));
				CHECK(glyph.image[0][2].a == 255);
				CHECK(glyph.image[0][3].a == ((size == 16) ? 0 : 170));
				CHECK(glyph.image[0][4].a == 0);
			}
		}
	}
}

TEST_CASE("FontGlyph.regional_typefaces")
{
	constexpr StringView names[]{ U"NotoSansCJKjp-Medium", U"NotoSansCJKkr-Medium", U"NotoSansCJKsc-Medium",
		U"NotoSansCJKtc-Medium", U"NotoSansCJKhk-Medium" };
	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		const auto source = GetTypefaceInfo(Typeface::CJK_Regular_JP, method);
		if (FileSystem::Extension(source.path) != U"ttc")
		{
			SKIP("Regional typefaces require the bundled Noto Sans CJK collection.");
		}
		uint32 index = 0;
		for (const auto face : { Typeface::CJK_Regular_JP, Typeface::CJK_Regular_KR, Typeface::CJK_Regular_SC,
			Typeface::CJK_Regular_TC, Typeface::CJK_Regular_HK })
		{
			CAPTURE(method, index);
			const Font selected{ method, 48, face };
			const Font direct{ method, 48, source.path, FontOptions{ .faceIndex = index } };
			REQUIRE(selected);
			REQUIRE(direct);
			CHECK(selected.postscriptName() == names[index]);
			CHECK(selected.postscriptName() == direct.postscriptName());
			for (const char32 ch : StringView{ U"骨直者" })
			{
				CHECK(selected.getGlyphIndex(ch) == direct.getGlyphIndex(ch));
			}
			++index;
		}

		const Font overrideFace{ method, 48, Typeface::CJK_Regular_SC, FontOptions{ .faceIndex = 1 } };
		CHECK(overrideFace.postscriptName() == names[1]);
	}
}

TEST_CASE("FontGlyph.fallback_ownership")
{
	struct ObservedFont : Font
	{
		using Font::Font;
		auto lifetime() const { return std::weak_ptr<AssetIDWrapperType>{ m_handle }; }
	};

	ObservedFont icons{ 40, Typeface::Icon_MaterialDesign };
	ObservedFont japanese{ 40, Typeface::Regular };
	const auto iconsLife = icons.lifetime();
	const auto japaneseLife = japanese.lifetime();
	Font retained;
	{
		const Font latin{ 40, Typeface::ChangaOne_Italic };
		const Font copy = latin;
		CHECK_FALSE(latin.addFallback(Font{}));
		CHECK_FALSE(latin.addFallback(copy));
		REQUIRE(copy.addFallback(icons));
		CHECK_FALSE(latin.addFallback(icons));
		CHECK_FALSE(icons.addFallback(latin));
		REQUIRE(icons.addFallback(japanese));
		CHECK_FALSE(japanese.addFallback(copy));

		// Only direct candidates participate in lookup, even when the same face is retained indirectly.
		const auto missing = latin.getResolvedGlyphs(U"あ");
		REQUIRE(missing.size() == 1);
		CHECK(missing.front().glyphIndex == GlyphIndexNotdef);
		REQUIRE(latin.addFallback(japanese));
		icons.release();
		japanese.release();
		REQUIRE_FALSE(iconsLife.expired());
		REQUIRE_FALSE(japaneseLife.expired());
		const auto glyphs = copy.getResolvedGlyphs(U"\U000F02DCあ");
		REQUIRE(glyphs.size() == 2);
		CHECK(glyphs[0].fontIndex == 1);
		CHECK(glyphs[1].fontIndex == 2);
		retained = copy.getGlyphFont(glyphs[1]);
		REQUIRE(retained);
		CHECK(retained.getGlyphIndex(U'あ') == glyphs[1].glyphIndex);
	}
	CHECK(iconsLife.expired());
	CHECK_FALSE(japaneseLife.expired());
	retained.release();
	CHECK(japaneseLife.expired());
}

TEST_CASE("FontGlyph.batch_matches_label")
{
	const Font latin{ 40, Typeface::ChangaOne_Italic };
	const Font japanese{ 32, Typeface::Regular };
	REQUIRE(latin.addFallback(japanese));
	CHECK_FALSE(latin.hasGlyph(U"あ"));
	CHECK_FALSE(latin.hasGlyph(U"AB"));
	CHECK_FALSE(latin.getGlyphFont({ .fontIndex = 2 }));
	CHECK(Font{}.getResolvedGlyphs(U"A").isEmpty());
	constexpr GlyphOptions options{ .direction = ReadingDirection::RightToLeft, .ligatures = EnableLigatures::No };
	constexpr StringView text = U"AB\tC\r\nあい\nXY";
	constexpr size_t order[]{ 3, 2, 1, 0, 4, 5, 7, 6, 8, 10, 9 };
	const DrawableText label{ latin, String{ text }, options.direction, options.ligatures };
	const auto resolved = latin.getResolvedGlyphs(text, options);
	REQUIRE(resolved.size() == std::size(order));
	REQUIRE(label.resolvedGlyphs().size() == resolved.size());
	REQUIRE(latin.getGlyphs(U"\t\r\n", options).size() == 3);
	CHECK_FALSE(latin.getTexture());
	CHECK_FALSE(japanese.getTexture());

	const auto glyphs = latin.getGlyphs(text, options);
	const auto outlines = latin.generateOutlineGlyphs(text, CloseRing::Yes, options);
	const auto polygons = latin.generatePolygonGlyphs(text, options);
	REQUIRE(glyphs.size() == resolved.size());
	REQUIRE(outlines.size() == resolved.size());
	REQUIRE(polygons.size() == resolved.size());
	for (size_t i = 0; i < resolved.size(); ++i)
	{
		CAPTURE(i);
		const size_t pos = order[i];
		const auto ch = text[pos];
		const auto& glyph = resolved[i];
		const auto& actual = label.resolvedGlyphs()[i];
		CHECK(glyph.source() == TextRange{ pos, pos + 1 });
		CHECK(actual.source() == glyph.source());
		CHECK(actual.fontIndex == glyph.fontIndex);
		CHECK(actual.glyphIndex == glyph.glyphIndex);
		CHECK(glyphs[i].codePoint == ch);
		CHECK(glyphs[i].glyphIndex == glyph.glyphIndex);
		CHECK(outlines[i].glyphIndex == glyph.glyphIndex);
		CHECK(polygons[i].glyphIndex == glyph.glyphIndex);
		if (IsControl(ch))
		{
			CHECK_FALSE(glyphs[i].texture.texture);
			CHECK(outlines[i].rings.isEmpty());
			CHECK(polygons[i].polygons.isEmpty());
			continue;
		}
		const auto source = label.font().getGlyphFont(actual);
		REQUIRE(source == (((ch == U'あ') || (ch == U'い')) ? japanese : latin));
		REQUIRE(glyph.glyphIndex == source.getGlyphIndex(ch));
		CheckSameGlyph(glyphs[i], source.getGlyphByGlyphIndex(glyph.glyphIndex, options.direction));
	}
}

TEST_CASE("FontGlyph.fallback_clusters")
{
	const Font latin{ 48, Typeface::ChangaOne_Italic };
	const Font japanese{ 48, Typeface::Regular };
	REQUIRE(latin);
	REQUIRE(japanese);
	REQUIRE_FALSE(latin.hasGlyph(U'あ'));
	REQUIRE_FALSE(latin.hasGlyph(U'\u031A'));
	REQUIRE(japanese.hasGlyph(U'\u031A'));
	REQUIRE_FALSE(Font{}.addFallback(latin));
	REQUIRE(latin.addFallback(japanese));
	CHECK(latin.getResolvedGlyphs(U"").isEmpty());

	const String longText(512, U'あ');
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::RightToLeft, ReadingDirection::TopToBottom })
	{
		constexpr StringView combined = U"A\u031A";
		for (const StringView input : { StringView{ U"あいう" }, combined, StringView{ longText } })
		{
			const auto glyphs = latin.getResolvedGlyphs(input, { .direction = direction });
			const auto expected = japanese.getResolvedGlyphs(input, { .direction = direction });
			REQUIRE(glyphs.size() == expected.size());
			CHECK(std::equal(glyphs.begin(), glyphs.end(), expected.begin(), [](const auto& a, const auto& b)
			{
				return ((a.fontIndex == 1) && (a.glyphIndex == b.glyphIndex) && (a.source() == b.source()));
			}));
		}

		for (const auto& glyph : latin.getResolvedGlyphs(combined, { .direction = direction }))
		{
			CHECK(glyph.source() == TextRange{ 0, 2 });
		}
		const auto mixed = latin.getResolvedGlyphs(U"AあいBう", { .direction = direction });
		REQUIRE(mixed.size() == 5);
		for (uint32 i = 0; i < 5; ++i)
		{
			const uint32 pos = ((direction == ReadingDirection::RightToLeft) ? (4 - i) : i);
			CHECK(mixed[i].pos == pos);
			CHECK(mixed[i].fontIndex == (((pos == 0) || (pos == 3)) ? 0u : 1u));
		}

		const auto unresolved = latin.getResolvedGlyphs(U"あ", { .direction = direction }, EnableFontFallback::No);
		REQUIRE(unresolved.size() == 1);
		CHECK(unresolved.front().glyphIndex == GlyphIndexNotdef);
	}
}

TEST_CASE("FontGlyph.explicit_bold_fallback")
{
	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		// Separate handles let the same Latin face use two different Japanese weights.
		const Font normal{ method, 40, Typeface::Oxanium_ExtraBold };
		const Font emphasis{ method, 40, Typeface::Oxanium_ExtraBold };
		const Font regular{ method, 40, Typeface::Regular };
		const Font bold{ method, 40, Typeface::Bold };
		REQUIRE(normal.addFallback(regular));
		REQUIRE(emphasis.addFallback(bold));
		REQUIRE_FALSE(normal.hasGlyph(U'回'));
		REQUIRE(regular.hasGlyph(U'回'));
		REQUIRE(bold.hasGlyph(U'回'));
		CHECK(regular.postscriptName() == U"mplus-1p-regular");
		CHECK(bold.postscriptName() == U"mplus-1p-bold");
		CHECK_FALSE(bold.options().bold);

		const auto ordinary = normal.getGlyphs(U"3回");
		const auto strong = emphasis.getGlyphs(U"3回");
		REQUIRE(ordinary.size() == 2);
		REQUIRE(strong.size() == 2);
		CheckSameGlyph(ordinary[0], normal.getGlyph(U'3'));
		CheckSameGlyph(strong[0], emphasis.getGlyph(U'3'));
		CheckSameGlyph(ordinary[1], regular.getGlyph(U'回'));
		CheckSameGlyph(strong[1], bold.getGlyph(U'回'));
		CHECK(ordinary[1].texture.texture != strong[1].texture.texture);
	}
}

TEST_CASE("FontGlyph.fallback_priority_and_missing")
{
	const Font latin{ 40, Typeface::ChangaOne_Italic };
	const Font icons{ 40, Typeface::Icon_MaterialDesign };
	const Font jp{ 40, Typeface::Regular };
	REQUIRE(latin.addFallback(icons));
	REQUIRE(latin.addFallback(jp));
	constexpr char32 icon = U'\U000F02DC';
	REQUIRE(icons.hasGlyph(icon));
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::RightToLeft })
	{
		const auto glyphs = latin.getResolvedGlyphs(U"あ\U000F02DC\U0010FFFFい", { .direction = direction });
		constexpr uint32 fonts[]{ 2, 1, 0, 2 };
		REQUIRE(glyphs.size() == 4);
		for (uint32 i = 0; i < 4; ++i)
		{
			const uint32 pos = ((direction == ReadingDirection::RightToLeft) ? (3 - i) : i);
			CHECK(glyphs[i].pos == pos);
			CHECK(glyphs[i].fontIndex == fonts[pos]);
			CHECK((glyphs[i].glyphIndex == GlyphIndexNotdef) == (pos == 2));
		}
	}

	// A later candidate that covers the whole run must not replace an earlier match.
	const Font second{ 40, Typeface::ChangaOne_Italic };
	const Font cjk{ 40, Typeface::CJK_Regular_JP };
	REQUIRE(second.addFallback(jp));
	REQUIRE(second.addFallback(cjk));
	char32 rare = 0;
	for (char32 ch = U'一'; ch <= U'龥'; ++ch)
	{
		if ((not jp.hasGlyph(ch)) && cjk.hasGlyph(ch))
		{
			rare = ch;
			break;
		}
	}
	REQUIRE(rare != 0);
	const auto mixed = second.getResolvedGlyphs(String{ U'あ', rare });
	REQUIRE(mixed.size() == 2);
	CHECK(mixed[0].fontIndex == 1);
	CHECK(mixed[1].fontIndex == 2);
}

TEST_CASE("FontGlyph.fallback_ligatures_around_missing_cluster")
{
	const Font primary{ 40, U"../../Test/data/font/strikes.ttf" };
	REQUIRE(primary.addFallback(Font{ 40, Typeface::CJK_Regular_JP }));
	const Font reference{ 40, Typeface::CJK_Regular_JP };
	constexpr StringView text = U"office\U0010FFFFoffice";
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::RightToLeft })
	{
		const auto expected = reference.getResolvedGlyphs(text, { .direction = direction });
		if (direction == ReadingDirection::LeftToRight)
		{
			REQUIRE(expected.size() < text.size());
		}
		const auto actual = primary.getResolvedGlyphs(text, { .direction = direction });
		REQUIRE(actual.size() == expected.size());
		for (size_t i = 0; i < actual.size(); ++i)
		{
			CHECK(actual[i].fontIndex == ((expected[i].pos == 6) ? 0u : 1u));
			CHECK(actual[i].glyphIndex == expected[i].glyphIndex);
			CHECK(actual[i].pos == expected[i].pos);
		}
	}
	const auto glyphs = primary.getGlyphs(U"あ");
	REQUIRE(glyphs.size() == 1);
	REQUIRE(glyphs.front().texture.texture);
	CHECK(glyphs.front().advance == reference.getGlyph(U'あ').advance);
}

TEST_CASE("FontGlyph.atlas_growth_and_order", "[.benchmark]")
{
	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		const char* name = (method == FontMethod::Bitmap ? "Bitmap" : "MSDF");
		const Font controls{ method, 40, Typeface::Regular };
		REQUIRE(controls);
		controls.setTabSize(5);
		constexpr std::pair<const char*, StringView> samples[]{
			{ "crlf", U"AV\tB\r\nC" }, { "cr", U"AV\tB\rC" }, { "lf", U"AV\tB\nC" }, { "tabs", U"AV\t\tB  " }
		};
		for (const auto& [label, input] : samples)
		{
			const auto text = controls(input);
			const auto size = text.region().size;
			const auto box = text.fits(RectF{ 0, 0, 400, 160 });
			std::cout << fmt::format("{} controls {} region={:.3f}x{:.3f} box={:.3f}x{:.3f}\n", name, label,
				size.x, size.y, box.region.w, box.region.h);
		}
		const auto before = controls(U"AV\tB\nC").region();
		const auto initial = controls.getTexture().size();
		String extra;
		for (char32 ch = U'一'; (ch <= U'龥') && (extra.size() < 300); ++ch)
		{
			if (controls.hasGlyph(ch))
			{
				extra.push_back(ch);
			}
		}
		REQUIRE(controls.preload(extra));
		const Font reordered{ method, 40, Typeface::Regular };
		REQUIRE(reordered);
		reordered.setTabSize(5);
		// Request the same set through a fresh fallback atlas. Its first UVs must
		// refer to the final texture even when the later glyphs force growth.
		const Font latin{ method, 40, Typeface::ChangaOne_Italic };
		REQUIRE(latin.addFallback(reordered));
		const auto glyphs = latin.getGlyphs(extra);
		REQUIRE_FALSE(glyphs.isEmpty());
		REQUIRE(glyphs.size() == extra.size());
		CHECK(reordered.getTexture().height() > initial.y);
		CheckSameGlyph(glyphs.front(), reordered.getGlyph(extra.front()));
		CheckSameGlyph(glyphs.back(), reordered.getGlyph(extra.back()));
		const auto after = controls(U"AV\tB\nC").region();
		const auto reversed = reordered(U"AV\tB\nC").region();
		std::cout << fmt::format("{} atlas height={}->{} unchanged(growth,order)={:d},{:d}\n", name,
			initial.y, controls.getTexture().height(), before == after, before == reversed);
		CHECK(before == after);
		CHECK(before == reversed);
	}
}

TEST_CASE("FontGlyph.fallback_assets")
{
	constexpr StringView icon = U"\U000F02DC";
	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font main{ method, 64, Typeface::Regular };
		const Font icons{ method, 32, Typeface::Icon_MaterialDesign };
		REQUIRE(main);
		REQUIRE(icons);
		REQUIRE(main.addFallback(icons));
		const auto mixed = main(icon);
		REQUIRE(mixed.resolvedGlyphs().size() == 1);
		REQUIRE(mixed.resolvedGlyphs().front().fontIndex == 1);

		// Neither atlas exists. Loading an icon alone must leave the main atlas untouched.
		REQUIRE_FALSE(main.getTexture());
		REQUIRE_FALSE(icons.getTexture());
		const auto first = main.getGlyphs(icon);
		REQUIRE(first.size() == 1);
		CHECK_FALSE(main.getTexture());
		CHECK(first.front().codePoint == icon.front());
		const auto expected = icons.getGlyph(icon);
		CheckSameGlyph(first.front(), expected);

		// In the bundled fonts the combining mark shares the icon's glyph number.
		REQUIRE(main.preload(U"\u031A"));
		const auto repeated = main.getGlyphs(U"A\U000F02DCA");
		REQUIRE(repeated.size() == 3);
		CheckSameGlyph(repeated[0], main.getGlyph(U'A'));
		CheckSameGlyph(repeated[1], expected);
		CheckSameGlyph(repeated[2], repeated[0]);

		const auto outlines = main.generateOutlineGlyphs(icon, CloseRing::Yes);
		const auto polygons = main.generatePolygonGlyphs(icon);
		REQUIRE(outlines.size() == 1);
		REQUIRE(polygons.size() == 1);
		CHECK(outlines.front().rings == icons.generateOutlineGlyph(icon, CloseRing::Yes).rings);
		CHECK(polygons.front().polygons.area() == Test::Approx(icons.generatePolygonGlyph(icon).polygons.area()));

		// Match the main baseline and scale the fallback independently of its own base size.
		const Vec2 offset{ 0, (main.ascender() - 2 * icons.ascender()) };
		const auto direct = icons(icon);
		const auto placed = mixed.renderPolygons();
		const auto reference = direct.renderPolygons(64, offset);
		REQUIRE(placed.size() == 1);
		REQUIRE(reference.size() == 1);
		CHECK(placed.front().boundingRect() == reference.front().boundingRect());
		CHECK(placed.front().area() == Test::Approx(reference.front().area()));
		CHECK(mixed.renderOutlines() == direct.renderOutlines(64, offset));
	}
}

TEST_CASE("FontGlyph.single_glyph_contract")
{
	const Font font{ FontMethod::Bitmap, 48, Typeface::Regular };
	REQUIRE(font);
	const Glyph notdef = font.getGlyphByGlyphIndex(GlyphIndexNotdef);
	REQUIRE(notdef.texture.texture);
	CHECK(notdef.codePoint == U'\0');
	CHECK_FALSE(font.hasGlyph(U"AB"));
	CHECK(font.getGlyphIndex(U"AB") == GlyphIndexNotdef);
	const Glyph multiple = font.getGlyph(U"AB");
	CheckSameGlyph(multiple, notdef);
	CHECK(multiple.codePoint == U'A');
	CHECK(font.getXAdvance(U"AB") == font.getXAdvanceByGlyphIndex(GlyphIndexNotdef));
	CHECK(font.getYAdvance(U"AB") == font.getYAdvanceByGlyphIndex(GlyphIndexNotdef));
	CHECK(font.getXAdvance(U"") == 0);
	CHECK(font.getYAdvance(U"") == 0);
	CHECK(font.getGlyph(U"").codePoint == U'\0');
	CHECK(font.getGlyph(U"\U0010FFFF").codePoint == U'\U0010FFFF');
	CHECK(font.generateOutlineGlyph(U"AB").rings == font.generateOutlineGlyphByGlyphIndex(0).rings);

	const Font empty;
	CHECK_FALSE(empty.getGlyph(U'A').texture.texture);
	CHECK(empty.getGlyph(U'A').codePoint == U'\0');
	CHECK(empty.getYAdvance(U'A') == 0);
	CHECK(empty.generateOutlineGlyph(U'A').rings.isEmpty());
	CHECK(empty.generatePolygonGlyph(U'A').polygons.isEmpty());
	CHECK(empty.generateBitmapGlyph(U'A').image.isEmpty());
	CHECK(empty.generateMSDFGlyph(U'A').image.isEmpty());
}

TEST_CASE("FontGlyph.bearings_and_padding")
{
	const Font font{ FontMethod::MSDF, 64, 5, Typeface::Mplus_Regular, FontOptions{ .italic = true } };
	REQUIRE(font);
	const auto outline = font.generateOutlineGlyph(U'j');
	const auto bitmap = font.generateBitmapGlyph(U'j');
	const auto msdf = font.generateMSDFGlyph(U'j');
	REQUIRE(bitmap.left < 0);
	CHECK(bitmap.bufferThickness == 0);
	CHECK(outline.bufferThickness == 0);
	CHECK(msdf.bufferThickness == 5);
	CHECK(msdf.image.width() == (msdf.width + 10));
	CHECK(msdf.image.height() == (msdf.height + 10));
	CHECK(msdf.getBase(2) == Vec2{ 2 * (msdf.left - 5), 2 * (-msdf.top - 5) });
	CHECK(msdf.getOffset() == (msdf.getBase() + Vec2{ 0, msdf.ascender }));
	CHECK(Abs(bitmap.left - msdf.left) <= 1);
	CHECK(Abs(bitmap.top - msdf.top) <= 1);
	CHECK(bitmap.descender > 0);
	CHECK(bitmap.ascender == outline.ascender);
	CHECK(bitmap.descender == outline.descender);
	CHECK(bitmap.advance == outline.advance);
	CHECK(msdf.advance == outline.advance);
}

TEST_CASE("FontGlyph.invalid_index")
{
	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		const Font font{ method, 32, Typeface::Regular };
		REQUIRE(font);
		CHECK_FALSE(font.getGlyphByGlyphIndex(font.glyphCount()).texture.texture);
		const GlyphIndex invalid = font.glyphCount();
		CHECK(font.getGlyphNameByGlyphIndex(invalid).isEmpty());
		CHECK(font.getXAdvanceByGlyphIndex(invalid) == 0);
		CHECK(font.getYAdvanceByGlyphIndex(invalid) == 0);
		CHECK(font.generateOutlineGlyphByGlyphIndex(invalid).rings.isEmpty());
		CHECK(font.generatePolygonGlyphByGlyphIndex(invalid).polygons.isEmpty());
		CHECK(font.generateBitmapGlyphByGlyphIndex(invalid).image.isEmpty());
		CHECK(font.generateMSDFGlyphByGlyphIndex(invalid).image.isEmpty());
		CHECK(font.getGlyph(U'A').texture.texture);
		CHECK_FALSE(font.getGlyphByGlyphIndex(invalid).texture.texture);
	}
}

TEST_CASE("FontGlyph.shape_controls")
{
	const Font font{ 40, Typeface::Regular };
	REQUIRE(font);
	font.setTabSize(5);
	constexpr Vec2 pos{ 17, 23 };
	constexpr double size = 80;
	const auto text = font(U"A\tA\nA");
	const auto outlines = text.renderOutlines(size, pos);
	const auto polygons = text.renderPolygons(size, pos);
	REQUIRE(outlines.size() == 4);
	REQUIRE(polygons.size() == 4);
	CHECK(outlines[1].isEmpty());
	CHECK(polygons[1].isEmpty());
	const Vec2 tab{ font.spaceXAdvance() * 5 * 2, 0 };
	const Vec2 line{ 0, font.height(size) };
	REQUIRE_FALSE(outlines[0].isEmpty());
	REQUIRE(outlines[2].size() == outlines[0].size());
	REQUIRE(outlines[3].size() == outlines[0].size());
	CHECK(outlines[2].front() == outlines[0].front().movedBy(tab));
	CHECK(outlines[3].front() == outlines[0].front().movedBy(line));
	CHECK(polygons[2].boundingRect() == polygons[0].boundingRect().movedBy(tab));
	CHECK(polygons[3].boundingRect() == polygons[0].boundingRect().movedBy(line));

	font.setTabSize(0);
	// A disabled tab has no advance but is still a shaping boundary. Adjacent AA may kern.
	const auto disabled = text.renderOutlines();
	REQUIRE(disabled.size() == 4);
	const Vec2 single{ TextLine{ font, U"A" }.width(), 0 };
	CHECK(disabled[2] == disabled[0].map([&](const LineString& ring) { return ring.movedBy(single); }));
	CHECK(text.getXAdvances() == Array<double>{ single.x, 0, single.x, 0, single.x });
}

TEST_CASE("FontGlyph.contours_and_batch_ownership")
{
	for (const auto typeface : { Typeface::Mplus_Regular, Typeface::CJK_Regular_JP })
	{
		const Font font{ 96, typeface };
		for (const char32 ch : StringView{ U"B8@i田語" })
		{
			const auto open = font.generateOutlineGlyph(ch);
			const auto closed = font.generateOutlineGlyph(ch, CloseRing::Yes);
			REQUIRE_FALSE(open.rings.isEmpty());
			REQUIRE(open.rings.size() == closed.rings.size());
			CHECK(open.width == closed.width);
			CHECK(open.height == closed.height);
			double area = 0;
			for (size_t i = 0; i < open.rings.size(); ++i)
			{
				const auto& ring = open.rings[i];
				REQUIRE(ring.size() >= 3);
				REQUIRE(closed.rings[i].size() == (ring.size() + 1));
				CHECK(std::equal(ring.begin(), ring.end(), closed.rings[i].begin()));
				CHECK(closed.rings[i].back() == ring.front());
				CHECK(ring.front() != ring.back());
				CHECK(std::adjacent_find(ring.begin(), ring.end()) == ring.end());
				for (size_t j = 0; j < ring.size(); ++j)
				{
					area += (ring[j].cross(ring[(j + 1) % ring.size()]) * 0.5);
				}
			}
			const auto polygon = font.generatePolygonGlyph(ch);
			CHECK(area > 0);
			CHECK(polygon.polygons.area() == Test::Approx(area));
		}

		auto outlines = font.generateOutlineGlyphs(U"B\t8BB");
		auto polygons = font.generatePolygonGlyphs(U"B\t8BB");
		REQUIRE(outlines.size() == 5);
		REQUIRE(polygons.size() == 5);
		CHECK(outlines[1].rings.isEmpty());
		CHECK(polygons[1].polygons.isEmpty());
		outlines[0].rings.clear();
		polygons[0].polygons.clear();
		CHECK(outlines[3].rings == font.generateOutlineGlyph(U'B').rings);
		CHECK(polygons[3].polygons.area() == font.generatePolygonGlyph(U'B').polygons.area());
	}
}
