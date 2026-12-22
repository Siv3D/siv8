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
	using s3d::detail::IsValidEmojiLiteral;

	static_assert(std::same_as<decltype(U"🍎"_emoji), Emoji>);
	static_assert(IsValidEmojiLiteral(U"🍎"));
	static_assert(IsValidEmojiLiteral(U"*"));
	static_assert(IsValidEmojiLiteral(U"*\u20E3"));
	static_assert(IsValidEmojiLiteral(U"1\uFE0F\u20E3"));
	static_assert(IsValidEmojiLiteral(U"👍🏽"));
	static_assert(IsValidEmojiLiteral(U"👩🏽‍🚀"));
	static_assert(IsValidEmojiLiteral(U"🇯🇵"));
	// England's subdivision flag includes the tag sequence "gbeng" and CANCEL TAG.
	static_assert(IsValidEmojiLiteral(U"🏴\U000E0067\U000E0062\U000E0065\U000E006E\U000E0067\U000E007F"));

	static_assert(not IsValidEmojiLiteral(U""));
	static_assert(not IsValidEmojiLiteral(U" "));
	static_assert(not IsValidEmojiLiteral(U" 🍎"));
	static_assert(not IsValidEmojiLiteral(U"🍎　"));
	static_assert(not IsValidEmojiLiteral(U"🍎\0"_sv));
	static_assert(not IsValidEmojiLiteral(U"A"));
	static_assert(not IsValidEmojiLiteral(U"あ"));
	static_assert(not IsValidEmojiLiteral(U"🍎🍊"));
	static_assert(not IsValidEmojiLiteral(U"🇯🇵🇺🇸"));
	static_assert(not IsValidEmojiLiteral(U"👩‍🚀👍🏽"));
	static_assert(not IsValidEmojiLiteral(U"👩\u200D"));
	static_assert(not IsValidEmojiLiteral(U"❤\uFE0F\uFE0F"));
	static_assert(not IsValidEmojiLiteral(U"🏴\U000E0067"));

	CHECK(U"❤"_emoji.codePoints == U"❤");
	CHECK(U"❤\uFE0F"_emoji.codePoints == U"❤\uFE0F");
	CHECK(U"⛹\uFE0F\u200D♀\uFE0F"_emoji.codePoints == U"⛹\uFE0F\u200D♀\uFE0F");
	CHECK(Emoji{ U"🍎🍊" }.codePoints == U"🍎🍊");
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
