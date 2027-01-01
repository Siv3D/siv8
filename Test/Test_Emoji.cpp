//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("Emoji.literal")
{
	static_assert(std::same_as<decltype(U"🍎"_emoji), Emoji>);

	CHECK(U"❤"_emoji.codePoints == U"❤");
	CHECK(U"❤\uFE0F"_emoji.codePoints == U"❤\uFE0F");
	CHECK(U"⛹\uFE0F\u200D♀\uFE0F"_emoji.codePoints == U"⛹\uFE0F\u200D♀\uFE0F");
	CHECK(U""_emoji.codePoints.isEmpty());
	CHECK(U" 🍎 "_emoji.codePoints == U" 🍎 ");
	CHECK(U"🍎🍊"_emoji.codePoints == U"🍎🍊");
	CHECK(U"A\0B"_emoji.codePoints == U"A\0B"_sv);
}

TEST_CASE("Emoji.render_size")
{
	const Emoji emoji{ U"\U0001F600" };
	const GlyphIndex glyph = Emoji::GetGlyphIndex(emoji.codePoints);
	REQUIRE(glyph != GlyphIndexNotdef);

	constexpr int32 side = 64;
	const Image color = Emoji::CreateImage(emoji.codePoints, side);
	const Image silhouette = Emoji::CreateSilhouetteImage(emoji.codePoints, side);
	REQUIRE(color.size() == Size{ side, side });
	REQUIRE(silhouette.size() == color.size());
	CHECK(color[0][0] == Color{ 0, 0 });
	CHECK(std::ranges::any_of(color, [](Color c) { return (c.a == 255) && (c.r > 220) && (c.g > 150) && (c.b < 80); }));
	CHECK(std::ranges::any_of(color, [](Color c) { return (0 < c.a) && (c.a < 255); }));
	CHECK(std::ranges::all_of(color, [](Color c) { return (c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a); }));
	CHECK(std::ranges::equal(color, silhouette, [](Color c, Color mask) { return mask == Color{ c.a, c.a }; }));
	CHECK(Emoji::CreateImageByGlyphIndex(glyph, side) == color);
	CHECK(Emoji::CreateSilhouetteImageByGlyphIndex(glyph, side) == silhouette);
	CHECK(Image{ emoji, side } == color);
	const Texture texture{ emoji, side };
	REQUIRE(texture);
	CHECK(texture.size() == Size{ side, side });

	for (const int32 size : { 0, -1, (Image::MaxWidth + 1) })
	{
		CAPTURE(size);
		CHECK(Emoji::CreateImage(emoji.codePoints, size).isEmpty());
		CHECK(Emoji::CreateImageByGlyphIndex(glyph, size).isEmpty());
		CHECK(Emoji::CreateSilhouetteImage(emoji.codePoints, size).isEmpty());
		CHECK(Emoji::CreateSilhouetteImageByGlyphIndex(glyph, size).isEmpty());
		CHECK(Image{ emoji, size }.isEmpty());
		CHECK(Texture{ emoji, size }.isEmpty());
	}
}

TEST_CASE("Emoji.composed_glyphs")
{
	// The two bands exercise layer compositing and distinguish both Y direction and R/B order.
	constexpr StringView flag = U"🇺🇦";
	constexpr int32 side = 93;
	const Image image = Emoji::CreateImage(flag, side);
	REQUIRE(image.size() == Size{ side, side });
	const Color blue = image[side / 3][side / 2];
	const Color yellow = image[2 * side / 3][side / 2];
	CAPTURE(blue, yellow);
	CHECK(((blue.a == 255) && (blue.b > 140) && (blue.r < 60)));
	CHECK(((yellow.a == 255) && (yellow.r > 180) && (yellow.g > 140) && (yellow.b < 60)));

	// Odd row widths exercise the trailing pixels in both conversions. Returned pixels are independent.
	Image mask = Emoji::CreateSilhouetteImage(flag, side);
	REQUIRE(mask.size() == image.size());
	CHECK(std::ranges::equal(image, mask, [](Color c, Color a) { return a == Color{ c.a, c.a }; }));
	mask.fill(Color{ 0, 0 });
	CHECK(Emoji::CreateSilhouetteImage(flag, side) != mask);
	CHECK(Emoji::CreateImage(flag, side) == image);
	CHECK(Emoji::CreateImage(U"🇯🇵", side) != image);
	CHECK(Emoji::CreateImage(flag, side) == image);
	CHECK(Emoji::CreateImage(flag, 32).size() == Size{ 32, 32 });
	CHECK(Emoji::CreateImage(flag, side) == image);

	// Vary the glyph and target size before using the same flag again.
	const Image astronaut = Emoji::CreateImage(U"👩🏽‍🚀", 31);
	REQUIRE(astronaut.size() == Size{ 31, 31 });
	CHECK(std::ranges::any_of(astronaut, [](Color c) { return (c.a == 255); }));
	CHECK(Emoji::CreateImage(U"🍎🍊", 31).isEmpty());
	const GlyphIndex space = Emoji::GetGlyphIndex(U" ");
	REQUIRE(space != GlyphIndexNotdef);
	CHECK(Emoji::CreateImageByGlyphIndex(space, 31).isEmpty());
	CHECK(Emoji::CreateImageByGlyphIndex(Emoji::GetGlyphIndex(flag), side) == image);
}

TEST_CASE("Emoji.create_images")
{
	CHECK(Emoji::CreateImages({}).isEmpty());
	CHECK(Emoji::CreateSilhouetteImages({}).isEmpty());

	constexpr StringView single[]{ U"🍎" };
	const auto one = Emoji::CreateImages(single);
	REQUIRE(one.size() == 1);
	CHECK(one.front().size() == Emoji::ImageSize);
	CHECK(one.front() == Emoji::CreateImage(single[0]));

	// Include an empty input, multiple glyphs and a glyph without color paint among valid sequences.
	constexpr StringView emojis[]{
		U"🍎", U"👩🏽‍🚀", U"", U"🇺🇦", U"😀", U"🍎🍊", U"⚽", U"🔥", U"🌴", U" ", U"👍🏽", U"🐈", U"🚲", U"🍎"
	};
	constexpr int32 side = 93;
	auto colors = Emoji::CreateImages(emojis, side);
	const auto masks = Emoji::CreateSilhouetteImages(emojis, side);
	REQUIRE(colors.size() == std::size(emojis));
	REQUIRE(masks.size() == std::size(emojis));
	for (size_t i = 0; i < colors.size(); ++i)
	{
		CAPTURE(i);
		CHECK(colors[i] == Emoji::CreateImage(emojis[i], side));
		CHECK(masks[i] == Emoji::CreateSilhouetteImage(emojis[i], side));
	}

	colors.front().fill(Color{ 0, 0 });
	CHECK(colors.back() != colors.front());
	CHECK(colors.back() == Emoji::CreateImage(emojis[0], side));

	for (const int32 size : { 0, -1, (Image::MaxWidth + 1) })
	{
		CAPTURE(size);
		const Array<Image> emptyImages(std::size(emojis));
		CHECK(Emoji::CreateImages(emojis, size) == emptyImages);
		CHECK(Emoji::CreateSilhouetteImages(emojis, size) == emptyImages);
	}
}
