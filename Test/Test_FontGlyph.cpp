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
# include <cstdio>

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

	void CheckSameGlyph(const Glyph& actual, const Glyph& expected)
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
		CHECK(actual.texture.texture == expected.texture.texture);
		CHECK(actual.texture.size == expected.texture.size);
		CHECK(actual.texture.uvRect.left == expected.texture.uvRect.left);
		CHECK(actual.texture.uvRect.top == expected.texture.uvRect.top);
		CHECK(actual.texture.uvRect.right == expected.texture.uvRect.right);
		CHECK(actual.texture.uvRect.bottom == expected.texture.uvRect.bottom);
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
		const auto glyphs = font.getGlyphs(StringView{ &ch, 1 }, EnableLigatures::No, direction);
		REQUIRE(glyphs.size() == 1);
		CheckSameGlyph(actual, glyphs.front());
	}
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

TEST_CASE("FontGlyph.fallback_observations", "[.benchmark]")
{
	const Font latin{ 48, Typeface::ChangaOne_Italic };
	const Font japanese{ 48, Typeface::Regular };
	REQUIRE(latin);
	REQUIRE(japanese);
	REQUIRE(latin.addFallback(japanese));
	const auto dump = [&](const char* name, StringView input, ReadingDirection direction)
	{
		for (const auto* font : { &japanese, &latin })
		{
			const auto glyphs = font->getResolvedGlyphs(input, direction);
			std::printf("%s %s count=%zu pos:glyph:font", name, (font == &latin ? "fallback" : "direct"), glyphs.size());
			for (const auto& glyph : glyphs)
			{
				std::printf(" %u:%u:%u", glyph.pos, glyph.glyphIndex, glyph.fontIndex);
			}
			std::printf("\n");
		}
	};
	dump("combining", U"A\u031A", ReadingDirection::LeftToRight);
	dump("RTL", U"あいう", ReadingDirection::RightToLeft);

	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		const char* name = (method == FontMethod::Bitmap ? "Bitmap" : "MSDF");
		const Font controls{ method, 40, Typeface::Regular };
		REQUIRE(controls);
		controls.setTabSize(0);
		// Do not exercise the divide-by-zero path in GetTabAdvance().
		std::printf("%s setTabSize(0) stored=%d\n", name, controls.tabSize());
		controls.setTabSize(5);
		constexpr std::pair<const char*, StringView> samples[]{
			{ "crlf", U"AV\tB\r\nC" }, { "cr", U"AV\tB\rC" }, { "lf", U"AV\tB\nC" }, { "tabs", U"AV\t\tB  " }
		};
		for (const auto& [label, input] : samples)
		{
			const auto text = controls(input);
			const auto size = text.region().size;
			const auto box = text.fits(RectF{ 0, 0, 400, 160 });
			std::printf("%s controls %s region=%.3fx%.3f box=%.3fx%.3f\n", name, label,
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
		REQUIRE(reordered.preload(extra));
		const auto after = controls(U"AV\tB\nC").region();
		const auto reversed = reordered(U"AV\tB\nC").region();
		std::printf("%s atlas height=%d->%d unchanged(growth,order)=%d,%d\n", name,
			initial.y, controls.getTexture().height(), before == after, before == reversed);
		for (const auto face : { Typeface::CJK_Regular_JP, Typeface::CJK_Regular_KR, Typeface::CJK_Regular_SC,
			Typeface::CJK_Regular_TC, Typeface::CJK_Regular_HK })
		{
			const auto source = GetTypefaceInfo(face, method);
			if (FileSystem::Extension(source.path) != U"ttc")
			{
				std::printf("%s CJK skipped (no TTC)\n", name);
				break;
			}
			const Font selected{ method, 48, face };
			const Font direct{ method, 48, source.path, FontOptions{ .faceIndex = source.faceIndex } };
			REQUIRE(selected);
			REQUIRE(direct);
			std::printf("%s CJK face=%u selected=%s direct=%s glyphs(骨,直,者)=%u/%u %u/%u %u/%u\n",
				name, source.faceIndex, selected.postscriptName().toUTF8().c_str(), direct.postscriptName().toUTF8().c_str(),
				selected.getGlyphIndex(U'骨'), direct.getGlyphIndex(U'骨'), selected.getGlyphIndex(U'直'), direct.getGlyphIndex(U'直'),
				selected.getGlyphIndex(U'者'), direct.getGlyphIndex(U'者'));
		}

		const Font main{ method, 64, Typeface::Regular };
		const Font icons{ method, 64, Typeface::Icon_MaterialDesign };
		REQUIRE(main);
		REQUIRE(icons);
		REQUIRE(main.addFallback(icons));
		constexpr StringView mark = U"\u031A", icon = U"\U000F02DC";
		const auto primary = main(mark), direct = icons(icon), mixed = main(icon);
		const auto id = icons.getGlyphIndex(icon);
		// Only query getGlyphs() with the same valid glyph index already cached in both fonts.
		if ((id == 0) || (primary.resolvedGlyphs.size() != 1) || (primary.resolvedGlyphs.front().fontIndex != 0)
			|| (primary.resolvedGlyphs.front().glyphIndex != id) || (mixed.resolvedGlyphs.size() != 1)
			|| (mixed.resolvedGlyphs.front().fontIndex != 1) || (mixed.resolvedGlyphs.front().glyphIndex != id))
		{
			std::printf("%s icon skipped (no shared glyph index)\n", name);
			continue;
		}
		REQUIRE(main.preload(mark));
		REQUIRE(icons.preload(icon));
		const auto glyphs = main.getGlyphs(icon);
		REQUIRE(glyphs.size() == 1);
		const auto& glyph = glyphs.front();
		const auto outlines = mixed.renderOutlines();
		const auto area = [](const DrawableText& text)
		{
			const auto polygons = text.renderPolygons();
			REQUIRE(polygons.size() == 1);
			return polygons.front().area();
		};
		std::printf("%s U+F02DC glyph=%u texture_matches(main,icon)=%d,%d outlines_match(main,icon)=%d,%d "
			"advance(mixed,main,icon)=%.3f,%.3f,%.3f area(mixed,main,icon)=%.3f,%.3f,%.3f\n",
			name, id, glyph.texture.texture == main.getTexture(), glyph.texture.texture == icons.getTexture(),
			outlines == primary.renderOutlines(), outlines == direct.renderOutlines(), glyph.advance,
			main.getGlyphByGlyphIndex(id).advance, icons.getGlyphByGlyphIndex(id).advance, area(mixed), area(primary), area(direct));
	}
}

TEST_CASE("FontGlyph.bitmap_options", "[.benchmark]")
{
	for (const auto face : { Typeface::Regular, Typeface::Bold })
	{
		for (const bool synthetic : { false, true })
		{
			if (synthetic && (face == Typeface::Bold))
			{
				continue;
			}
			for (const bool embedded : { false, true })
			{
				const FontOptions options{ .bold = synthetic, .preferEmbeddedBitmap = embedded };
				const Font bitmap{ FontMethod::Bitmap, 40, face, options };
				const Font msdf{ FontMethod::MSDF, 40, face, options };
				REQUIRE(bitmap);
				REQUIRE(msdf);
				const auto glyph = bitmap.generateBitmapGlyph(U'A');
				REQUIRE(glyph.image);
				const auto advances = msdf(U"A").getXAdvances();
				REQUIRE(advances.size() == 1);
				size_t partial = 0;
				for (const auto pixel : glyph.image)
				{
					partial += ((0 < pixel.a) && (pixel.a < 255));
				}
				std::printf("options face=%s synthetic=%d embedded=%d bitmap_partial=%zu MSDF_single=%.6f MSDF_string=%.6f\n",
					bitmap.postscriptName().toUTF8().c_str(), synthetic, embedded, partial, msdf.getXAdvance(U'A'), advances[0]);
			}
		}
	}
}
