//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

namespace
{
	void CheckRegion(const Texture& texture, const TextureRegion& result, const Float2 size, const FloatRect uv)
	{
		CAPTURE(size);
		CHECK(result.texture == texture);
		CHECK(result.size == size);
		CHECK(result.uvRect.left == uv.left);
		CHECK(result.uvRect.top == uv.top);
		CHECK(result.uvRect.right == uv.right);
		CHECK(result.uvRect.bottom == uv.bottom);
	}
}

TEST_CASE("TextureRegion.fit_and_crop_at_zero_and_negative_scales")
{
	const Texture texture{ Image{ 64, 64, Palette::White } };
	REQUIRE(texture);
	const auto source = texture(16, 8, 32, 16).mirrored().flipped().scaled(2);

	for (const auto& region : { source.scaled(0, 1), source.scaled(1, 0), source.scaled(0) })
	{
		CAPTURE(region.size);
		CheckRegion(texture, region.fitted(80), { 0, 0 }, source.uvRect);
		CheckRegion(texture, region.fitted(SizeF{ 80, 40 }, AllowUpscaling::No), { 0, 0 }, source.uvRect);
		CheckRegion(texture, region(0, 0, 20, 10), { 0, 0 }, source.uvRect);
		CheckRegion(texture, region(RectF{ 16, 8, 32, 16 }), { 0, 0 }, source.uvRect);
	}

	CheckRegion(texture, source.fitted(32), { 32, 16 }, source.uvRect);
	CheckRegion(texture, source.scaled(1, -1).fitted(32), { 32, -16 }, source.uvRect);
	CheckRegion(texture, source.scaled(-1, 1).fitted(64, 8), { -16, 8 }, source.uvRect);
	const auto negative = source.scaled(-1);
	CheckRegion(texture, negative.fitted(80), { -80, -40 }, source.uvRect);
	CheckRegion(texture, negative.fitted(80, AllowUpscaling::No), { -64, -32 }, source.uvRect);
	CheckRegion(texture, negative.fitted(SizeF{ 32, 80 }, AllowUpscaling::No), { -32, -16 }, source.uvRect);

	const FloatRect center{ 0.625f, 0.3125f, 0.375f, 0.1875f };
	CheckRegion(texture, source(16, 8, 32, 16), { 32, 16 }, center);
	CheckRegion(texture, negative(-16, -8, -32, -16), { -32, -16 }, center);
}

TEST_CASE("TextureRegion.crop_preserves_endpoints_and_extrapolates")
{
	const Texture texture{ Image{ 100, 100, Palette::White } };
	REQUIRE(texture);
	// Subtracting the two UV endpoints in float loses the exact stored 0.1f.
	const auto region = texture(10, 10, 80, 80).mirrored().flipped().scaled(-2, 1);
	CheckRegion(texture, region(0, 0, -160, 80), region.size, region.uvRect);
	CheckRegion(texture, texture.mirrored()(90, 0, 10, 100), { 10, 100 }, { 0.1f, 0, 0, 1 });
	const auto signedRegion = texture.mirrored().scaled(-1, 1);
	CheckRegion(texture, signedRegion(25, -25, -150, 150), { -150, 150 }, { 1.25f, -0.25f, -0.25f, 1.25f });
}

TEST_CASE("TextureRegion.resized_uses_current_long_side")
{
	const Texture texture{ Image{ 200, 100, Palette::White } };
	REQUIRE(texture);
	const TextureRegion full{ texture };
	CheckRegion(texture, texture.resized(80), { 80, 40 }, full.uvRect);
	CheckRegion(texture, full.resized(80), { 80, 40 }, full.uvRect);
	CheckRegion(texture, texture.resized(-80), { -80, -40 }, full.uvRect);
	const auto region = texture(10, 20, 80, 40).flipped().scaled(-0.5, 2);
	CheckRegion(texture, region.resized(160), { -80, 160 }, region.uvRect);
	CheckRegion(texture, region.resized(-160), { 80, -160 }, region.uvRect);
	CheckRegion(texture, region.resized(80, 80), { 80, 80 }, region.uvRect);
	CheckRegion(texture, region.resized(0), { 0, 0 }, region.uvRect);
	CheckRegion(texture, region.scaled(0, 1).resized(80), { 0, 0 }, region.uvRect);
	CheckRegion(texture, region.scaled(1, 0).resized(80), { 0, 0 }, region.uvRect);
}

TEST_CASE("TextureRegion.stretched_uses_visible_edges_in_drawing_coordinates")
{
	const Texture texture{ Image{ 128, 64, Palette::White } };
	REQUIRE(texture);
	CheckRegion(texture, TextureRegion{ texture }.stretched(16, 8), { 160, 80 }, { -0.125f, -0.125f, 1.125f, 1.125f });

	// Drawing size 128 x 16. Each drawing unit covers 1/256 in U and 1/32 in V.
	const auto region = texture(32, 16, 64, 32).mirrored().flipped().scaled(2, 0.5);
	CheckRegion(texture, region.stretched(16, 4), { 160, 24 }, { 0.8125f, 0.875f, 0.1875f, 0.125f });
	CheckRegion(texture, region.stretched(Vec2{ -16, -4 }), { 96, 8 }, { 0.6875f, 0.625f, 0.3125f, 0.375f });
	CheckRegion(texture, region.stretched(2, 16, 4, 8), { 152, 22 }, { 0.78125f, 0.8125f, 0.1875f, 0.125f });
	CheckRegion(texture, region.scaled(-1, 1).stretched(2, 16, 4, 8), { -152, 22 }, { 0.8125f, 0.8125f, 0.21875f, 0.125f });
	CheckRegion(texture, region.scaled(1, -1).stretched(2, 16, 4, 8), { 152, -22 }, { 0.78125f, 0.875f, 0.1875f, 0.1875f });

	CheckRegion(texture, region.scaled(0, 1).stretched(8, 4), { 0, 0 }, region.uvRect);
	CheckRegion(texture, region.scaled(1, 0).stretched(8, 4), { 0, 0 }, region.uvRect);
	CheckRegion(texture, region.stretched(-64, 0), { 0, 0 }, region.uvRect);
	CheckRegion(texture, region.stretched(0, 3, -17, 1), { 0, 0 }, region.uvRect);
}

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
