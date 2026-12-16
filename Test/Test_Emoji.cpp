//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("Emoji.render_size")
{
	const Emoji emoji{ U"\U0001F600" };
	const GlyphIndex glyph = Emoji::GetGlyphIndex(emoji.codePoints);
	REQUIRE(glyph != GlyphIndexNotdef);

	constexpr int32 side = 64;
	const Image color = Emoji::CreateImage(emoji.codePoints, side);
	const Image silhouette = Emoji::CreateSilhouetteImage(emoji.codePoints, side);
	for (const Image* image : { &color, &silhouette })
	{
		REQUIRE(image->size() == Size{ side, side });
		REQUIRE(std::ranges::any_of(*image, [](Color c) { return (c.a != 0); }));
	}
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
