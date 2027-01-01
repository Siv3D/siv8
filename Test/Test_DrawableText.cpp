//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <algorithm>

namespace
{
	struct GlyphPositions final : ITextEffect
	{
		mutable Array<Vec2> positions;
		mutable Array<Point> indices;
		mutable Array<Vec2> lineBounds;
		mutable Array<ReadingDirection> directions;
		mutable Array<TextRange> sources;
		mutable Array<int32> ellipsisIndices;

		void draw(const TextureRegion&, const GlyphContext& context) const override
		{
			positions.push_back(context.pos);
			indices.emplace_back(context.index, context.totalGlyphCount);
			lineBounds.emplace_back(context.top, context.bottom);
			directions.push_back(context.readingDirection);
			sources.push_back(context.source);
			if (context.isEllipsis)
			{
				ellipsisIndices.push_back(context.index);
			}
		}
	};
}

TEST_CASE("DrawableText.owned_source_and_glyphs")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const RectF box{ 10, 20, 300, 120 };
	String text = U"春夏秋冬";
	auto label = font(text);
	text.clear();
	CHECK(label.text() == U"春夏秋冬");
	CHECK(label.font() == font);
	CHECK(label.readingDirection() == ReadingDirection::LeftToRight);
	const auto area = label.fits(box).region;
	REQUIRE(area.w > 0);
	CHECK(label.region(box.pos) == area);

	// Extracting an array must leave the retained source usable for both paths.
	const auto glyphs = std::move(label).resolvedGlyphs();
	REQUIRE(glyphs.size() == 4);
	REQUIRE(label.resolvedGlyphs().size() == glyphs.size());
	CHECK(label.resolvedGlyphs().back().glyphIndex == glyphs.back().glyphIndex);
	CHECK(label.region(box.pos) == area);
	CHECK(label.fits(box).region == area);

	const auto copy = label;
	const auto& shared = copy.resolvedGlyphs();
	const auto extracted = std::move(label).resolvedGlyphs();
	REQUIRE(extracted.size() == glyphs.size());
	REQUIRE(shared.size() == extracted.size());
	CHECK(shared.back().glyphIndex == extracted.back().glyphIndex);
	const String source = std::move(label).text();
	CHECK(source == U"春夏秋冬");
	CHECK(label.resolvedGlyphs().isEmpty());
	CHECK(label.region().w == 0);
	CHECK(label.fits(box).region.w == 0);
	CHECK(copy.text() == source);
	CHECK(copy.region(box.pos) == area);
	CHECK(copy.fits(box).region == area);
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("DrawableText.effect_replaces_active_label")
{
	struct Replace final : ITextEffect
	{
		DrawableText& label;
		GlyphPositions trace;

		explicit Replace(DrawableText& target) : label{ target } {}

		void draw(const TextureRegion& texture, const GlyphContext& context) const override
		{
			if (trace.positions.isEmpty())
			{
				label = DrawableText{};
			}
			trace.draw(texture, context);
		}
	};

	const auto compare = [](const GlyphPositions& actual, const GlyphPositions& expected)
	{
		REQUIRE(expected.positions.size() > 1);
		CHECK(actual.positions == expected.positions);
		CHECK(actual.indices == expected.indices);
		CHECK(actual.lineBounds == expected.lineBounds);
		CHECK(actual.directions == expected.directions);
		CHECK(actual.sources == expected.sources);
		CHECK(actual.ellipsisIndices == expected.ellipsisIndices);
	};

	// The label is the only owner of the primary and fallback fonts when drawing starts.
	constexpr Vec2 pos{ 150, 30 };
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		CAPTURE(direction);
		DrawableText label;
		{
			const Font font{ 32, Typeface::ChangaOne_Italic };
			REQUIRE(font.addFallback(Font{ 32, Typeface::CJK_Regular_JP }));
			label = font(direction, U"A文\tB\n文");
		}
		GlyphPositions reference;
		const auto region = label.drawBase(pos, reference);
		Replace effect{ label };
		CHECK(label.drawBase(pos, effect) == region);
		CHECK(label.text().isEmpty());
		compare(effect.trace, reference);
	}

	auto label = Font{ 32, Typeface::CJK_Regular_JP }(U"あい\nうえ");
	const RectF box{ pos, 240, label.font().height() };
	GlyphPositions reference;
	const auto expected = label.draw(box, reference);
	REQUIRE(expected.isTruncated());
	Replace effect{ label };
	const auto result = label.draw(box, effect);
	CHECK(label.text().isEmpty());
	CHECK(result.status == expected.status);
	CHECK(result.region == expected.region);
	CHECK(result.omittedRange == expected.omittedRange);
	compare(effect.trace, reference);
}

TEST_CASE("DrawableText.measurement_and_visible_glyphs")
{
	constexpr Vec2 pos{ 17, 13 };
	constexpr double size = 60;
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 40, Typeface::ChangaOne_Italic };
		const Font fallback{ method, 32, Typeface::CJK_Regular_JP };
		REQUIRE(font.addFallback(fallback));
		const auto text = font(U"AV\tあ ");
		const TextLine line{ font, text.text(), { .size = size } };
		const auto& glyphs = line.glyphs();
		REQUIRE(glyphs.size() == 4);
		REQUIRE(line.runs().size() == 4);
		REQUIRE(line.runs()[2].font == fallback);
		const auto advances = text.getXAdvances(size);
		CHECK(advances == Array<double>{ glyphs[0].advance.x, glyphs[1].advance.x,
			line.runs()[1].advance.x, glyphs[2].advance.x, glyphs[3].advance.x });
		CHECK(text.region(size, pos).w == line.width());
		CHECK(text.regionBase(size, pos).w == line.width());
		const RectF area{ pos, line.width(), 200 };
		const auto measured = text.fits(TextStyle::Default(), size, area);
		CHECK(measured.fits);
		CHECK(measured.region == line.region(pos));
		CHECK_FALSE(font.getTexture());
		CHECK_FALSE(fallback.getTexture());

		const RenderTexture output{ Size{ 384, 192 }, Palette::Black };
		const ScopedRenderTarget2D target{ output };
		const auto clipped = font(U"AV\nあ").draw(TextStyle::Default(), RectF{ pos, 300, font.height() });
		CHECK(clipped.isTruncated());
		CHECK(clipped.omittedRange == TextRange{ 2, 4 });
		CHECK(clipped.region.w == (TextLine{ font, U"AV" }.width() + TextLine{ font, U"…" }.width()));
		CHECK(font.getTexture());
		CHECK_FALSE(fallback.getTexture());
		CHECK(text.draw(TextStyle::Default(), size, area).region == measured.region);
		CHECK(fallback.getTexture());
	}
}

TEST_CASE("DrawableText.positioned_marks_and_spacing")
{
	constexpr Vec2 pos{ 13, 15 };
	constexpr double size = 60;
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 40, Typeface::Oxanium_ExtraBold };
		const auto text = font(U"t\u0301t");
		const TextLine line{ font, text.text(), { .size = size } };
		REQUIRE(line.glyphs().size() == 3);
		CHECK(text.region(size, pos) == line.region(pos));
		CHECK(text.regionBase(size, pos) == line.regionBase(pos));
		const auto& mark = line.glyphs()[1];
		REQUIRE(mark.offset != Vec2{ 0, 0 });
		GlyphPositions direct;
		CHECK(text.drawBase(size, pos, direct) == line.regionBase(pos));
		REQUIRE(direct.positions.size() == 3);
		CHECK(direct.sources == Array<TextRange>{ { 0, 2 }, { 0, 2 }, { 2, 3 } });
		CHECK(direct.lineBounds[1] == direct.lineBounds[0]);
		const auto glyph = font.getGlyphByGlyphIndex(mark.glyphIndex);
		CHECK(direct.positions[1] == (pos + mark.pen + mark.offset + glyph.getBase(1.5)));

		TextStyle style;
		style.characterSpacing = 4.5;
		const double width = (line.width() + style.characterSpacing);
		CHECK(text.region(style, size).w == width);
		const RectF area{ pos, width, line.height() };
		REQUIRE(text.fits(style, size, area).fits);
		GlyphPositions spaced;
		CHECK(text.draw(style, size, area, spaced).region == area);
		REQUIRE(spaced.positions.size() == 3);
		for (size_t i = 0; i < 3; ++i)
		{
			const double dx = ((i == 2) ? style.characterSpacing : 0.0);
			CHECK(spaced.positions[i] == direct.positions[i].movedBy(dx, line.ascender()));
		}
		const double single = Max(mark.pen.x, line.glyphs().back().advance.x);
		const RectF twoRows{ pos, single, 2 * line.height() };
		GlyphPositions wrapped;
		REQUIRE(text.draw(style, size, twoRows, wrapped).fits());
		REQUIRE(wrapped.positions.size() == 3);
		CHECK(wrapped.sources == direct.sources);
		CHECK(wrapped.positions[1] == spaced.positions[1]);
		CHECK(wrapped.positions[2] == spaced.positions[0].movedBy(0, line.height()));
		style.characterSpacing = -1000;
		CHECK(text.region(style, size).w == line.glyphs().back().advance.x);

		const RenderTexture output{ Size{ 192, 128 }, Palette::Black };
		const ScopedRenderTarget2D target{ output };
		Image reference, actual;
		REQUIRE(line.draw(pos));
		REQUIRE(output.readAsImage(reference));
		output.clear(Palette::Black);
		CHECK(text.draw(size, pos) == line.region(pos));
		REQUIRE(output.readAsImage(actual));
		CHECK(actual == reference);
	}
}

TEST_CASE("DrawableText.effect_source_ranges")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const auto label = font(U"office…\nAB");
	GlyphPositions direct;
	label.draw(0, 0, direct);
	CHECK(direct.sources == Array<TextRange>{ { 0, 1 }, { 1, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 8, 9 }, { 9, 10 } });
	CHECK(direct.ellipsisIndices.isEmpty());

	// The original U+2026 and the generated marker are adjacent.
	GlyphPositions clipped;
	const auto result = label.draw(RectF{ 0, 0, 400, font.height() }, clipped);
	REQUIRE(result.isTruncated());
	CHECK(result.omittedRange == TextRange{ 7, 10 });
	CHECK(clipped.sources == Array<TextRange>{ { 0, 1 }, { 1, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 7 } });
	CHECK(clipped.ellipsisIndices == Array<int32>{ 5 });

	GlyphPositions rtl;
	font(ReadingDirection::RightToLeft, U"AB\nCD").draw(0, 0, rtl);
	CHECK(rtl.sources == Array<TextRange>{ { 1, 2 }, { 0, 1 }, { 4, 5 }, { 3, 4 } });
}

TEST_CASE("DrawableText.area_boundaries_and_indices")
{
	constexpr auto style = TextStyle::Default();
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double h = font.height();
	const double em = TextLine{ font, U"あ" }.width();
	const auto text = font(U"あ\tい\nう\rえ\n");
	const double width = Max(TextLine{ font, U"あ\tい" }.width(), 2 * em);
	// The paragraph treats the standalone CR as a mandatory break and omits controls from effect indices.
	const RectF area{ 11, 17, width, 4 * h };
	const RectF directArea{ area.pos, width, 3 * h };
	CHECK(text.region(area.pos) == directArea);
	CHECK(text.fits(style, area).fits);
	GlyphPositions direct, wrapped;
	CHECK(text.draw(area.pos, direct) == directArea);
	CHECK(text.draw(area, wrapped).region == area);
	CHECK(direct.indices == Array<Point>{ { 0, 8 }, { 2, 8 }, { 4, 8 }, { 6, 8 } });
	REQUIRE(wrapped.indices == Array<Point>{ { 0, 4 }, { 1, 4 }, { 2, 4 }, { 3, 4 } });
	CHECK(direct.sources == Array<TextRange>{ { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 } });
	CHECK(wrapped.sources == direct.sources);
	REQUIRE(direct.positions.size() == 4);
	CHECK(wrapped.positions[1] == direct.positions[1]);
	CHECK(wrapped.lineBounds[2].x == (area.y + h));
	CHECK(wrapped.lineBounds[3].x == (area.y + 2 * h));
	CHECK_FALSE(text.fits(style, directArea).fits);
	CHECK(font(U"あ\r\n").fits(style, RectF{ area.pos, em, 2 * h }).region.h == (2 * h));

	const RectF tiny{ area.pos, em, 0 };
	CHECK_FALSE(text.fits(style, tiny).fits);
	GlyphPositions empty;
	const auto truncated = text.draw(style, tiny, empty);
	CHECK(truncated.isTruncated());
	CHECK(truncated.region == RectF{ area.pos, 0, 0 });
	CHECK(truncated.omittedRange == TextRange{ 0, text.text().size() });
	CHECK(empty.positions.isEmpty());
	CHECK_FALSE(text.draw(style, RectF{ area.pos, -1, h }, empty).succeeded());
	CHECK(empty.positions.isEmpty());
	const RectF twoRows{ area.pos, 2 * em, 2 * h };
	CHECK(font(U"あいう").fits(style, twoRows).region == twoRows);
	const double dot = TextLine{ font, U"." }.width();
	const RectF narrow{ area.pos, dot, h };
	const auto prefix = font(U".\nあ");
	CHECK_FALSE(prefix.fits(style, narrow).fits);
	CHECK(prefix.fits(style, narrow).region == narrow);
	CHECK(prefix.fits(style, RectF{ area.pos, dot, 2 * h }).region == narrow);
	GlyphPositions visible;
	CHECK(prefix.draw(narrow, visible).region == narrow);
	CHECK(visible.positions.size() == 1);
	CHECK(font(U"あ").fits(style, RectF{ area.pos, dot * 0.5, h }).region.w == 0);
}

TEST_CASE("DrawableText.paragraph_style_and_effect")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double h = font.height();
	const double em = TextLine{ font, U"あ" }.width();
	const Vec2 pos{ 17, 19 };
	const auto text = font(U"あい、う");
	const RectF box{ pos, 2 * em, 3 * h };
	REQUIRE(System::Update());
	const auto plain = text.draw(box);
	REQUIRE(plain.fits());
	CHECK(plain.region == box);
	GlyphPositions wrapped;
	const auto withEffect = text.draw(TextStyle::Default(), box, wrapped);
	CHECK(withEffect.status == plain.status);
	CHECK(withEffect.region == plain.region);
	CHECK(withEffect.omittedRange == plain.omittedRange);
	REQUIRE(wrapped.lineBounds.size() == 4);
	CHECK(wrapped.lineBounds[1].x == (pos.y + h));
	CHECK(wrapped.lineBounds[1] == wrapped.lineBounds[2]);
	CHECK(wrapped.lineBounds[3].x == (pos.y + 2 * h));

	TextStyle style;
	style.lineHeightScale = 1.25;
	style.characterSpacing = 3;
	const double pitch = (h * style.lineHeightScale);
	const RectF expanded{ pos, (2 * em + style.characterSpacing), 3 * pitch };
	CHECK(text.fits(style, expanded).region == expanded);
	GlyphPositions spaced;
	REQUIRE(text.draw(style, expanded, spaced).fits());
	REQUIRE(spaced.positions.size() == 4);
	CHECK(spaced.lineBounds[1].x == (pos.y + pitch));
	CHECK(spaced.positions[2].x == (wrapped.positions[2].x + style.characterSpacing));

	// Three scaled lines have two unscaled gaps, including when the label is reused.
	const TextDrawOptions gaps{ .lineGap = 3.5 };
	const RectF taller{ pos, expanded.w, (expanded.h + 2 * gaps.lineGap) };
	CHECK_FALSE(text.fits(style, expanded, gaps).fits);
	CHECK(text.fits(style, taller, gaps).region == taller);
	CHECK(text.draw(style, taller, gaps).region == taller);
	GlyphPositions separated;
	REQUIRE(text.draw(style, taller, gaps, separated).fits());
	REQUIRE(separated.lineBounds.size() == 4);
	CHECK(separated.lineBounds[1].x == (pos.y + pitch + gaps.lineGap));
	CHECK(separated.lineBounds[3].x == (pos.y + 2 * (pitch + gaps.lineGap)));
	CHECK(text.fits(style, taller).region == expanded);
	CHECK(text.fits(box).region == box);

	// A single generated ellipsis follows the displayed glyphs in the same index space.
	const auto clipped = font(U"あい\nう\nえお");
	const double marker = TextLine{ font, U"…" }.width();
	const RectF twoRows{ pos, (em + Max(em, marker) + style.characterSpacing), 2 * pitch };
	GlyphPositions visible;
	const auto result = clipped.draw(style, twoRows, visible);
	REQUIRE(result.isTruncated());
	CHECK(result.omittedRange == TextRange{ 4, 7 });
	CHECK(result.region == clipped.fits(style, twoRows).region);
	CHECK(visible.indices == Array<Point>{ { 0, 4 }, { 1, 4 }, { 2, 4 }, { 3, 4 } });

	const TextDrawOptions stop{ .wrap = TextWrap::Phrase, .maxLines = 1, .overflow = TextOverflow::Stop };
	GlyphPositions first;
	const auto noMarker = clipped.draw(twoRows, stop, first);
	REQUIRE(noMarker.isTruncated());
	CHECK(noMarker.region == clipped.fits(twoRows, stop).region);
	CHECK(noMarker.omittedRange == TextRange{ 2, 7 });
	CHECK(first.indices == Array<Point>{ { 0, 2 }, { 1, 2 } });
	CHECK_FALSE(clipped.draw(style, twoRows, { .size = 0 }, first).succeeded());
	CHECK(first.positions.size() == 2);
}

TEST_CASE("DrawableText.styled_area_matches_basic_effect")
{
	const Font font{ FontMethod::MSDF, 32, 8, Typeface::CJK_Regular_JP };
	const bool hasEmoji = Font::IsAvailable(Typeface::ColorEmoji);
	if (hasEmoji)
	{
		REQUIRE(font.addFallback(Font{ 32, Typeface::ColorEmoji }));
	}
	const RectF area{ 12, 10, 192, 192 };
	const TextDrawOptions options{ .maxLines = 1 };
	const ColorF ink{ 0.4, 0.8, 1.0, 0.75 };
	auto style = TextStyle::OutlineShadow(0, 3, Palette::Red, Vec2{ 3, 4 }, Palette::Blue);
	style.characterSpacing = 3;
	const RenderTexture output{ Size{ 216, 216 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		CAPTURE(direction);
		const auto label = font(direction, hasEmoji ? U"春🌙秋\n冬" : U"春夏秋\n冬");
		Image reference, actual;
		output.clear(Palette::Black);
		const auto expected = label.draw(style, area, options, TextEffect::BasicTextEffect{ ink });
		REQUIRE(expected.isTruncated());
		REQUIRE(expected.omittedRange == TextRange{ 3, 5 });
		REQUIRE(output.readAsImage(reference));
		REQUIRE(std::any_of(reference.begin(), reference.end(), [](const Color pixel) { return (pixel.r != 0); }));

		output.clear(Palette::Black);
		const auto result = label.draw(style, area, options, ink);
		CHECK(result.status == expected.status);
		CHECK(result.region == expected.region);
		CHECK(result.omittedRange == expected.omittedRange);
		REQUIRE(output.readAsImage(actual));
		CHECK(actual == reference);
	}
}

TEST_CASE("DrawableText.spacing_and_unavailable_marker")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const auto text = font(U"あ.");
	const double em = font(U"あ").region().w;
	TextStyle style;
	style.characterSpacing = -em;
	const RectF bounds = text.region(style, 32);
	CHECK(bounds.w == em);
	CHECK(text.fits(style, 32, bounds).fits);

	font.setTabSize(0);
	style.characterSpacing = 3;
	CHECK(font(U"あ\tい").region(style, 32) == font(U"あい").region(style, 32));
	const auto separated = font(U"あい").region(style, 32);
	CHECK(font(U"あ\tい").fits(style, separated).region == separated);

	// This fixture lacks U+2026. Keep all four visible letters until a fallback supplies the marker.
	const Font sparse{ 40, U"../../Test/data/font/strikes.ttf" };
	REQUIRE(sparse);
	const RectF box = sparse(U"AAAA").region();
	const auto prefix = sparse(U"AAAAA");
	CHECK_FALSE(prefix.fits(TextStyle::Default(), box).fits);
	GlyphPositions positions;
	const auto unmarked = prefix.draw(box, positions);
	CHECK(unmarked.region == box);
	CHECK(unmarked.omittedRange == TextRange{ 4, 5 });
	CHECK(positions.positions.size() == 4);
	REQUIRE(sparse.addFallback(font));
	CHECK_FALSE(font.getTexture());
	const auto updated = sparse(prefix.text());
	const RectF taller{ box.pos, box.w, TextLine{ sparse, U"A…" }.height() };
	const auto measured = updated.fits(TextStyle::Default(), taller);
	CHECK_FALSE(font.getTexture());
	const auto marked = updated.draw(TextStyle::Default(), taller);
	CHECK(marked.isTruncated());
	CHECK(marked.omittedRange.begin < 4);
	CHECK(marked.region == measured.region);
	CHECK(font.getTexture());
}

TEST_CASE("DrawableText.shaped_outlines_and_polygons")
{
	for (const auto face : { Typeface::ChangaOne_Italic, Typeface::Oxanium_ExtraBold })
	{
		CAPTURE(face);
		const Font font{ 40, face };
		const auto text = font((face == Typeface::ChangaOne_Italic) ? U"AV V" : U"t\u0301");
		const TextLine line{ font, text.text() };
		const auto outlines = text.renderOutlines();
		const auto polygons = text.renderPolygons();
		REQUIRE(outlines.size() == line.glyphs().size());
		REQUIRE(polygons.size() == line.glyphs().size());
		for (size_t i = 0; i < line.glyphs().size(); ++i)
		{
			CAPTURE(i);
			const auto& glyph = line.glyphs()[i];
			if (text.text()[glyph.source.begin] == U' ')
			{
				CHECK(outlines[i].empty());
				CHECK(polygons[i].isEmpty());
				continue;
			}
			const Vec2 origin = (Vec2{ 0, line.ascender() } + glyph.pen + glyph.offset);
			const auto outline = font.generateOutlineGlyphByGlyphIndex(glyph.glyphIndex);
			const auto polygon = font.generatePolygonGlyphByGlyphIndex(glyph.glyphIndex);
			REQUIRE_FALSE(outlines[i].empty());
			REQUIRE_FALSE(outline.rings.empty());
			CHECK(outlines[i].front() == outline.rings.front().movedBy(origin + outline.getBase()));
			CHECK(polygons[i].boundingRect() == polygon.polygons.boundingRect().movedBy(origin + polygon.getBase()));
		}
		CHECK_FALSE(font.getTexture());
	}
}

TEST_CASE("DrawableText.disabled_tabs")
{
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 40, Typeface::Regular };
		REQUIRE(font);
		CHECK(font.tabSize() == 8);
		CHECK(font.setTabSize(32768).tabSize() == 32767);
		CHECK(font.setTabSize(-1).tabSize() == 0);
		font.setTabSize(0);

		for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
		{
			CAPTURE(direction);
			const auto plain = font(direction, U"AB");
			const auto tabs = font(direction, U"\tA\t\tB\t");
			constexpr Vec2 origin{ 17, 23 };
			GlyphPositions expected, actual;
			const RectF region = plain.draw(40, origin, expected);
			REQUIRE(expected.positions.size() == 2);
			CHECK(tabs.region(origin) == region);
			CHECK(tabs.draw(40, origin, actual) == region);
			CHECK(actual.positions == expected.positions);

			if (direction == ReadingDirection::LeftToRight)
			{
				const auto advances = plain.getXAdvances();
				REQUIRE(advances.size() == 2);
				CHECK(tabs.getXAdvances() == Array<double>{ 0, advances[0], 0, 0, advances[1], 0 });
			}
			GlyphPositions inBox;
			const auto result = tabs.draw(region, inBox);
			CHECK(result.fits());
			CHECK(result.region == region);
			CHECK(tabs.fits(TextStyle::Default(), region).region == region);
			CHECK(inBox.positions == expected.positions);
		}
	}
}

TEST_CASE("DrawableText.tab_stops_use_advances")
{
	// Compare unrounded texture origins at twice the base size.
	constexpr double size = 80;
	constexpr RectF box{ 17, 23, 600, 200 };
	for (const auto padding : { 0, 2, 12 })
	{
		CAPTURE(padding);
		const auto method = (padding == 0) ? FontMethod::Bitmap : FontMethod::MSDF;
		const Font font{ method, 40, padding, Typeface::Regular };
		REQUIRE(font);
		font.setTabSize(5);
		const auto text = font(U"AV\tB");
		const auto advances = text.getXAdvances(size);
		REQUIRE(advances.size() == 4);
		const double stop = (advances[0] + advances[1] + advances[2]);
		CHECK(stop == Test::Approx(font.spaceXAdvance() * 5 * 2));

		GlyphPositions single, direct, wrapped;
		font(U"B").draw(size, box.pos, single);
		REQUIRE(single.positions.size() == 1);
		const auto region = text.draw(size, box.pos, direct);
		REQUIRE(direct.positions.size() == 3);
		CHECK((direct.positions.back().x - single.positions.front().x) == Test::Approx(stop));
		const auto result = text.draw(size, box, wrapped);
		CHECK(result.fits());
		CHECK(result.region == region);
		CHECK(text.fits(TextStyle::Default(), size, box).region == region);
		CHECK(wrapped.positions == direct.positions);

		font.setTabSize(1);
		constexpr auto vertical = ReadingDirection::TopToBottom;
		const double step = (font.spaceYAdvance() * 2);
		REQUIRE(step > 0);
		const double advance = (font.getYAdvance(U'文') * 2);
		GlyphPositions column;
		font(vertical, U"文\t文").draw(size, box.pos, column);
		REQUIRE(column.positions.size() == 2);
		const double nextStop = ((static_cast<int32>(advance / step) + 1) * step);
		CHECK((column.positions.back().y - column.positions.front().y) == Test::Approx(nextStop));
	}
}

TEST_CASE("DrawableText.fractional_tab_stops")
{
	const Font font{ FontMethod::MSDF, 40, Typeface::Regular };
	REQUIRE(font);
	constexpr StringView tabs = U"\t\t\t\t";
	for (const double size : { 22.75, 23.0, 23.25, 24.0 })
	{
		CAPTURE(size);
		const double step = (font.spaceXAdvance() * font.tabSize() * (size / font.baseSize()));
		const auto label = font(tabs);
		const auto advances = label.getXAdvances(size);
		REQUIRE(advances.size() == tabs.size());
		for (const double dx : advances)
		{
			CHECK(dx == Test::Approx(step));
		}
		const double width = (4 * step);
		CHECK(label.region(size, Vec2{}).w == Test::Approx(width));
		CHECK(TextLine{ font, tabs, { .size = size } }.width() == Test::Approx(width));
		const TextLayout paragraph{ font, U"\t\t\t\tB", { .size = size } };
		REQUIRE(paragraph.glyphs().size() == 1);
		CHECK(paragraph.glyphs().front().pen.x == Test::Approx(width));
		const auto column = font(ReadingDirection::TopToBottom, tabs);
		CHECK(column.region(size, Vec2{}).h == Test::Approx(4 * font.spaceYAdvance() * font.tabSize() * (size / font.baseSize())));

		// Eight spaces already reach the first stop, even when their scaled advances are added separately.
		CHECK(font(U"        \t").region(size, Vec2{}).w == Test::Approx(2 * step));
	}

	// An actual gap before the stop still counts, even when it is smaller than a pixel.
	constexpr double size = 24;
	const double step = (font.spaceXAdvance() * font.tabSize() * (size / font.baseSize()));
	const Image pixel{ 1, 1, Palette::White };
	for (const double gap : { -0.001, 0.0, 0.001 })
	{
		CAPTURE(gap);
		RichText text;
		text.append(TextIcon{ pixel, U"key", { .advance = (step - gap) / size } }).append(U"\t");
		const double expected = ((gap > 0) ? step : (2 * step));
		CHECK(TextLayout{ font, text, { .size = size } }.width() == Test::Approx(expected));
	}
}

TEST_CASE("DrawableText.vertical_measurement_and_fallback")
{
	constexpr auto vertical = ReadingDirection::TopToBottom;
	constexpr Vec2 pos{ 280, 15 };
	constexpr double size = 60;
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 40, Typeface::ChangaOne_Italic };
		const Font fallback{ method, 32, Typeface::CJK_Regular_JP };
		REQUIRE(font.addFallback(fallback));
		const auto text = font(vertical, U"A文\r\nA文\n");
		REQUIRE(text.resolvedGlyphs().size() == 7);
		REQUIRE(text.resolvedGlyphs()[0].fontIndex == 0);
		REQUIRE(text.resolvedGlyphs()[1].fontIndex == 1);
		const auto a = text.resolvedGlyphs()[0].glyphIndex;
		const auto kanji = text.resolvedGlyphs()[1].glyphIndex;
		const double dx = (font.getXAdvanceByGlyphIndex(a) * size / font.baseSize());
		const double fallbackDX = (fallback.getXAdvanceByGlyphIndex(kanji) * size / fallback.baseSize());
		const auto advances = text.getXAdvances(size);
		CHECK(advances == Array<double>{ dx, fallbackDX, 0, 0, dx, fallbackDX, 0 });

		TextStyle style;
		style.lineHeightScale = 1.25;
		style.characterSpacing = 3.5;
		const double pitch = (font.height(size) * style.lineHeightScale);
		const double step = (font.getYAdvanceByGlyphIndex(a) * size / font.baseSize() + style.characterSpacing);
		const double height = (step + fallback.getYAdvanceByGlyphIndex(kanji) * size / fallback.baseSize());
		const RectF expected{ Anchor::TopRight, pos.movedBy(font.height(size) * 0.5, 0), (3 * pitch), height };
		CHECK(text.region(style, size, pos) == expected);
		CHECK(text.regionBase(style, size, pos) == expected);
		CHECK(text.regionAt(style, size, pos) == RectF{ Anchor::Center, pos, expected.size });
		const RectF area{ Anchor::TopRight, expected.tr(), expected.w + 20, expected.h + 20 };
		REQUIRE(text.fits(style, size, area).fits);
		CHECK(text.fits(style, size, area).region == expected);
		CHECK_FALSE(font.getTexture());
		CHECK_FALSE(fallback.getTexture());

		GlyphPositions drawn;
		CHECK(text.draw(style, size, pos, drawn) == expected);
		CHECK(font.getTexture());
		CHECK(fallback.getTexture());
		CHECK(drawn.indices == Array<Point>{ { 0, 7 }, { 1, 7 }, { 4, 7 }, { 5, 7 } });
		CHECK(drawn.directions == Array<ReadingDirection>{ vertical, vertical, vertical, vertical });
		GlyphPositions wrapped;
		REQUIRE(text.draw(style, size, area, wrapped).region == expected);
		CHECK(wrapped.indices == Array<Point>{ { 0, 4 }, { 1, 4 }, { 2, 4 }, { 3, 4 } });
		CHECK(wrapped.positions == drawn.positions);
		CHECK(wrapped.directions == drawn.directions);
		CHECK(wrapped.lineBounds == drawn.lineBounds);
		CHECK(wrapped.sources == drawn.sources);

		// Compare with each face drawn independently at the same display size.
		GlyphPositions single;
		font(vertical, U"A").draw(size, pos, single);
		fallback(vertical, U"文").draw(size, pos.movedBy(0, step), single);
		REQUIRE(single.positions.size() == 2);
		CHECK(drawn.positions == Array<Vec2>{ single.positions[0], single.positions[1],
			single.positions[0].movedBy(-pitch, 0), single.positions[1].movedBy(-pitch, 0) });
		CHECK(text.getXAdvances(size) == advances);
		CHECK(text.region(style, size, pos) == expected);
	}
}

TEST_CASE("DrawableText.vertical_cluster_spacing")
{
	constexpr Vec2 pos{ 90, 15 };
	const Font font{ 40, Typeface::Oxanium_ExtraBold };
	const auto text = font(ReadingDirection::TopToBottom, U"t\u0301t");
	REQUIRE(text.resolvedGlyphs().size() == 3);
	REQUIRE(text.resolvedGlyphs()[0].pos == text.resolvedGlyphs()[1].pos);
	const RectF normal = text.region(pos);
	TextStyle style;
	style.characterSpacing = 4.5;
	GlyphPositions drawn;
	const RectF spaced = text.draw(style, pos, drawn);
	CHECK(spaced == text.region(style, font.baseSize(), pos));
	CHECK(drawn.sources == Array<TextRange>{ { 0, 2 }, { 0, 2 }, { 2, 3 } });
	CHECK(spaced.h == (normal.h + style.characterSpacing));
	REQUIRE(drawn.lineBounds.size() == 3);
	CHECK(drawn.lineBounds[0] == drawn.lineBounds[1]);
	CHECK(drawn.lineBounds[0].x == pos.y);
	CHECK(drawn.lineBounds[2].x == (drawn.lineBounds[0].y + style.characterSpacing));
	CHECK(drawn.lineBounds[2].y == (pos.y + spaced.h));
	GlyphPositions wrapped;
	REQUIRE(text.draw(style, spaced, wrapped).region == spaced);
	CHECK(wrapped.lineBounds == drawn.lineBounds);
	CHECK(wrapped.positions == drawn.positions);
	style.characterSpacing = -1000;
	CHECK(text.region(style, font.baseSize(), pos).h == (drawn.lineBounds[0].y - pos.y));
}

TEST_CASE("DrawableText.vertical_area_reflow_and_marker")
{
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const auto label = font(vertical, U"あいうえお");
	TextStyle style;
	style.characterSpacing = 2;
	style.lineHeightScale = 1.25;
	const double pitch = (font.height() * style.lineHeightScale);
	const double height = font(vertical, U"あいう").region(style, 32).h;
	const RectF area{ 18, 10, 3 * pitch, height };
	const TextDrawOptions gaps{ .lineGap = 5 };
	const auto measured = label.fits(style, area, gaps);
	REQUIRE(measured.fits);
	CHECK(measured.region == RectF{ Anchor::TopRight, area.tr(), 2 * pitch + gaps.lineGap, height });
	CHECK_FALSE(font.getTexture());

	const auto copy = label;
	const TextDrawOptions clipped{ .maxLines = 1, .lineGap = gaps.lineGap };
	GlyphPositions visible, reference;
	const auto result = label.draw(style, area, clipped, visible);
	REQUIRE(result.isTruncated());
	CHECK(result.omittedRange == TextRange{ 2, 5 });
	CHECK(result.region == label.fits(style, area, clipped).region);
	CHECK(result.region == font(vertical, U"あい…").draw(style, Anchor::TopRight, area.tr(), reference));
	CHECK(visible.sources == Array<TextRange>{ { 0, 1 }, { 1, 2 }, { 2, 2 } });
	CHECK(visible.ellipsisIndices == Array<int32>{ 2 });
	CHECK(visible.positions == reference.positions);
	CHECK(visible.lineBounds == reference.lineBounds);
	CHECK(visible.directions == reference.directions);

	const RectF moved = area.movedBy(11, 20);
	CHECK(copy.fits(style, moved, gaps).region == measured.region.movedBy(11, 20));
	GlyphPositions empty;
	const auto noneVisible = label.draw(style, moved, { .maxLines = 0, .lineGap = gaps.lineGap }, empty);
	CHECK(noneVisible.isTruncated());
	CHECK(noneVisible.region == RectF{ moved.tr(), 0, 0 });
	CHECK(empty.positions.isEmpty());
	CHECK_FALSE(label.draw(style, RectF{ 0, 0, -1, height }, gaps, empty).succeeded());
	CHECK(label.draw(style, area, gaps, empty).region == measured.region);
}

TEST_CASE("DrawableText.vertical_area_pixels")
{
	constexpr RectF area{ 12, 10, 210, 254 };
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 32, Typeface::CJK_Regular_JP };
		const auto label = font(ReadingDirection::TopToBottom, U"「コーヒー」\nか\u3099。 ");
		TextStyle style;
		style.lineHeightScale = 1.25;
		style.characterSpacing = 3;
		const auto measured = label.fits(style, area);
		REQUIRE(measured.fits);
		CHECK_FALSE(font.getTexture());

		const RenderTexture output{ Size{ 240, 280 }, Palette::Black };
		const ScopedRenderTarget2D target{ output };
		Image reference, actual;
		CHECK(label.draw(style, Anchor::TopRight, area.tr()) == measured.region);
		REQUIRE(output.readAsImage(reference));
		REQUIRE(std::any_of(reference.begin(), reference.end(), [](const Color pixel) { return (pixel.r != 0); }));
		output.clear(Palette::Black);
		CHECK(label.draw(style, area).region == measured.region);
		REQUIRE(output.readAsImage(actual));
		CHECK(actual == reference);
	}
}

TEST_CASE("DrawableText.vertical_color_fallback")
{
	if (not Font::IsAvailable(Typeface::ColorEmoji))
	{
		return;
	}
	const Font font{ 40, Typeface::Regular };
	const Font emoji{ 32, Typeface::ColorEmoji };
	REQUIRE(font.addFallback(emoji));
	const auto text = font(ReadingDirection::TopToBottom, U"ー🌙🌙。");
	REQUIRE(text.resolvedGlyphs().size() == 4);
	REQUIRE(text.resolvedGlyphs()[1].fontIndex == 1);
	const RectF region = text.region(42);
	CHECK_FALSE(emoji.getTexture());
	GlyphPositions drawn;
	CHECK(text.draw(42, Vec2{ 0, 0 }, drawn) == region);
	REQUIRE(drawn.positions.size() == 4);
	const double height = (emoji.getGlyph(U'🌙').height * 42.0 / emoji.baseSize());
	for (size_t i : { 1, 2 })
	{
		const auto bounds = drawn.lineBounds[i];
		CHECK(drawn.positions[i].y >= bounds.x);
		CHECK((drawn.positions[i].y + height) <= bounds.y);
	}

	// The space after each emoji must not affect its vertical centering, even at a reveal boundary.
	constexpr RectF area{ 8, 8, 100, 256 };
	const RenderTexture output{ Size{ 128, 280 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	for (const double spacing : { 6.0, -6.0 })
	{
		CAPTURE(spacing);
		TextStyle style;
		style.characterSpacing = spacing;
		GlyphPositions direct, wrapped;
		const auto expected = text.draw(style, 42, Anchor::TopRight, area.tr(), direct);
		CHECK(text.draw(style, 42, area, wrapped).region == expected);
		CHECK(wrapped.positions == direct.positions);
		CHECK(wrapped.lineBounds == direct.lineBounds);

		Image reference, actual;
		output.clear(Palette::Black);
		text.draw(style, 42, Anchor::TopRight, area.tr());
		REQUIRE(output.readAsImage(reference));
		output.clear(Palette::Black);
		REQUIRE(text.draw(style, 42, area).fits());
		REQUIRE(output.readAsImage(actual));
		CHECK(actual == reference);

		const TextLayout layout{ font, text.text(), { .size = 42, .characterSpacing = spacing, .direction = ReadingDirection::TopToBottom } };
		output.clear(Palette::Black);
		font(ReadingDirection::TopToBottom, U"ー🌙").draw(style, 42, Anchor::TopRight, area.tr());
		REQUIRE(output.readAsImage(reference));
		output.clear(Palette::Black);
		REQUIRE(layout.drawUntil({ 2 }, expected.pos));
		REQUIRE(output.readAsImage(actual));
		CHECK(actual == reference);
	}
}

TEST_CASE("DrawableText.vertical_empty_columns_and_tabs")
{
	constexpr auto vertical = ReadingDirection::TopToBottom;
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 40, Typeface::Regular };
		REQUIRE(font);
		font.setTabSize(3);
		CHECK(font(vertical, U"").region().size == SizeF{ font.height(), 0 });
		const auto text = font(vertical, U"\t\t\r\n\t\n");
		const double tab = (3 * font.spaceXAdvance());
		CHECK(text.getXAdvances() == Array<double>{ tab, tab, 0, 0, tab, 0 });
		const RectF region = text.region();
		CHECK(region.size == SizeF{ (3 * font.height()), (6 * font.spaceYAdvance()) });
		GlyphPositions controls;
		CHECK(text.draw(Vec2{ 0, 0 }, controls) == region);
		CHECK(controls.positions.isEmpty());
		CHECK_FALSE(font.getTexture());
	}
}

TEST_CASE("DrawableText.vertical_anchors")
{
	constexpr Vec2 pos{ 400, 300 };
	constexpr double size = 30;
	const TextEffect::NoDraw effect;

	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 40, Typeface::Regular };
		REQUIRE(font);
		const auto horizontal = font(U"AB");
		CHECK(horizontal.draw(Anchor::TopLeft, pos, effect) == horizontal.region(pos));

		for (const bool multipleColumns : { false, true })
		{
			CAPTURE(multipleColumns);
			const auto text = font(ReadingDirection::TopToBottom, multipleColumns ? U"文字\n列" : U"文字");
			TextStyle style;
			style.lineHeightScale = (multipleColumns ? 1.25 : 1.0);
			const RectF unanchored = text.region(style, size, pos);
			REQUIRE(unanchored.x < pos.x);
			REQUIRE(unanchored.h > 0);
			CHECK(text.draw(style, size, pos, effect) == unanchored);
			const RectF left{ Anchor::TopLeft, pos, unanchored.size };
			const RectF center{ Anchor::TopCenter, pos, unanchored.size };
			const RectF right{ Anchor::TopRight, pos, unanchored.size };
			CHECK(text.regionBaseAt(style, size, pos) == center);
			CHECK(text.drawBaseAt(style, size, pos, effect) == center);
			CHECK(text.regionBase(style, size, Arg::left = pos) == left);
			CHECK(text.regionBase(style, size, Arg::center = pos) == center);
			CHECK(text.regionBase(style, size, Arg::right = pos) == right);
			CHECK(text.drawBase(style, size, Arg::left = pos, effect) == left);
			CHECK(text.drawBase(style, size, Arg::center = pos, effect) == center);
			CHECK(text.drawBase(style, size, Arg::right = pos, effect) == right);

			for (const Anchor anchor : { Anchor::TopLeft, Anchor::TopCenter, Anchor::TopRight,
				Anchor::MiddleLeft, Anchor::Center, Anchor::MiddleRight, Anchor::BottomLeft, Anchor::BottomCenter, Anchor::BottomRight })
			{
				CAPTURE(anchor);
				const RectF expected{ anchor, pos, unanchored.size };
				CHECK(text.region(style, size, anchor, pos) == expected);
				const RectF drawn = text.draw(style, size, anchor, pos, effect);
				CHECK(drawn.pos.epsilonEquals(expected.pos, 1e-9));
				CHECK(drawn.size.epsilonEquals(expected.size, 1e-9));
			}
		}
	}
}

TEST_CASE("DrawableText.vertical_center_matches_drawAt")
{
	constexpr Vec2 pos{ 96, 96 };
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 40, Typeface::Regular };
		REQUIRE(font);
		const auto text = font(ReadingDirection::TopToBottom, U"文字");
		const RenderTexture output{ Size{ 192, 192 }, Palette::Black };
		const ScopedRenderTarget2D target{ output };

		Image reference, actual;
		CHECK(text.drawAt(pos) == text.regionAt(pos));
		REQUIRE(output.readAsImage(reference));
		REQUIRE(std::any_of(reference.begin(), reference.end(), [](const Color pixel) { return (pixel.r != 0); }));

		output.clear(Palette::Black);
		CHECK(text.draw(Anchor::Center, pos) == text.region(Anchor::Center, pos));
		REQUIRE(output.readAsImage(actual));
		CHECK(actual == reference);

		output.clear(Palette::Black);
		CHECK(text.draw(Anchor::Center, pos, TextEffect::NoDraw{}) == text.regionAt(pos));
		REQUIRE(output.readAsImage(actual));
		CHECK(std::all_of(actual.begin(), actual.end(), [](const Color pixel) { return (pixel == Palette::Black); }));
	}
}
