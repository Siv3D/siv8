//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("TextureRegion.rounded_uses_drawing_size_and_preserves_uv")
{
	const Texture texture{ Image{ 200, 100, Palette::White } };
	REQUIRE(texture);
	const auto region = texture(10, 15, 160, 60).mirrored().flipped().resized(40.5, 81.0);
	for (const auto& [radius, expected] : { std::pair{ 0.0, 0.0 }, std::pair{ 8.0, 8.0 },
		std::pair{ -8.0, 8.0 }, std::pair{ 20.25, 20.25 }, std::pair{ 80.0, 20.25 }, std::pair{ -80.0, 20.25 } })
	{
		CAPTURE(radius);
		const auto rounded = region.rounded(radius);
		CHECK(rounded.rect == RoundRect{ 0, 0, 40.5, 81.0, expected });
		CHECK(rounded.texture == texture);
		CHECK(rounded.uvRect.left == region.uvRect.left);
		CHECK(rounded.uvRect.top == region.uvRect.top);
		CHECK(rounded.uvRect.right == region.uvRect.right);
		CHECK(rounded.uvRect.bottom == region.uvRect.bottom);
	}
	CHECK(region.resized(0, 20).rounded(5).rect.r == 0.0);
}

TEST_CASE("TextureRegion.rounded_matches_texture_drawing")
{
	const Texture texture{ Image{ 200, 100, Palette::White } };
	REQUIRE(texture);
	const RenderTexture canvas{ texture.size(), Palette::Black };
	REQUIRE(canvas);
	const ScopedRenderTarget2D target{ canvas };
	const TextureRegion region{ texture };
	for (const double radius : { 80.0, -20.0, -80.0 })
	{
		CAPTURE(radius);
		Image reference, actual;
		canvas.clear(Palette::Black);
		const auto expected = texture.rounded(radius);
		expected.draw();
		REQUIRE(canvas.readAsImage(reference));
		CHECK(reference[0][0] == Palette::Black);
		CHECK(reference[50][100] == Palette::White);

		canvas.clear(Palette::Black);
		const auto rounded = region.rounded(radius);
		CHECK(rounded.rect == expected.rect);
		rounded.draw();
		REQUIRE(canvas.readAsImage(actual));
		CHECK(actual == reference);
	}
}
