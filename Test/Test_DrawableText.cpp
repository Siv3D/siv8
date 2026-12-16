//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <algorithm>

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
