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
	struct TabGlyphPositions final : ITextEffect
	{
		mutable Array<Vec2> positions;

		void draw(const TextureRegion&, const GlyphContext& context) const override
		{
			positions.push_back(context.pos);
		}
	};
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
			TabGlyphPositions expected, actual;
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
				TabGlyphPositions inBox;
				const auto result = tabs.draw(region, inBox);
				CHECK(result.fits);
				CHECK(result.region == region);
				CHECK(tabs.fits(region).region == region);
				CHECK(inBox.positions == expected.positions);
			}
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

		TabGlyphPositions single, direct, wrapped;
		font(U"B").draw(size, box.pos, single);
		REQUIRE(single.positions.size() == 1);
		const auto region = text.draw(size, box.pos, direct);
		REQUIRE(direct.positions.size() == 3);
		CHECK((direct.positions.back().x - single.positions.front().x) == Test::Approx(stop));
		const auto result = text.draw(size, box, wrapped);
		CHECK(result.fits);
		CHECK(result.region == region);
		CHECK(text.fits(size, box).region == region);
		CHECK(wrapped.positions == direct.positions);

		font.setTabSize(1);
		constexpr auto vertical = ReadingDirection::TopToBottom;
		const double step = (font.spaceYAdvance() * 2);
		REQUIRE(step > 0);
		const double advance = (font.getGlyph(U'文', vertical).advance * 2);
		TabGlyphPositions column;
		font(vertical, U"文\t文").draw(size, box.pos, column);
		REQUIRE(column.positions.size() == 2);
		const double nextStop = ((static_cast<int32>(advance / step) + 1) * step);
		CHECK((column.positions.back().y - column.positions.front().y) == Test::Approx(nextStop));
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
			style.lineSpacing = (multipleColumns ? 1.25 : 1.0);
			const RectF unanchored = text.region(style, size, pos);
			REQUIRE(unanchored.x < pos.x);
			REQUIRE(unanchored.h > 0);
			CHECK(text.draw(style, size, pos, effect) == unanchored);

			for (const Anchor anchor : { Anchor::TopLeft, Anchor::Center, Anchor::BottomRight })
			{
				CAPTURE(anchor);
				const RectF expected = text.region(style, size, anchor, pos);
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
