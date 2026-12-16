//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("TextureRegion.fit_and_crop_at_zero_and_negative_scales")
{
	const Texture texture{ Image{ 64, 64, Palette::White } };
	REQUIRE(texture);
	const auto source = texture(16, 8, 32, 16).mirrored().flipped().scaled(2);
	const auto check = [&](const TextureRegion& result, const Float2 size, const FloatRect uv)
	{
		CHECK(result.texture == texture);
		CHECK(result.size == size);
		CHECK(result.uvRect.left == uv.left);
		CHECK(result.uvRect.top == uv.top);
		CHECK(result.uvRect.right == uv.right);
		CHECK(result.uvRect.bottom == uv.bottom);
	};

	for (const auto& region : { source.scaled(0, 1), source.scaled(1, 0), source.scaled(0) })
	{
		CAPTURE(region.size);
		check(region.fitted(80), { 0, 0 }, source.uvRect);
		check(region.fitted(SizeF{ 80, 40 }, AllowUpscaling::No), { 0, 0 }, source.uvRect);
		check(region(0, 0, 20, 10), { 0, 0 }, source.uvRect);
		check(region(RectF{ 16, 8, 32, 16 }), { 0, 0 }, source.uvRect);
	}

	check(source.fitted(32), { 32, 16 }, source.uvRect);
	check(source.scaled(1, -1).fitted(32), { 32, -16 }, source.uvRect);
	check(source.scaled(-1, 1).fitted(64, 8), { -16, 8 }, source.uvRect);
	const auto negative = source.scaled(-1);
	check(negative.fitted(80), { -80, -40 }, source.uvRect);
	check(negative.fitted(80, AllowUpscaling::No), { -64, -32 }, source.uvRect);
	check(negative.fitted(SizeF{ 32, 80 }, AllowUpscaling::No), { -32, -16 }, source.uvRect);

	const FloatRect center{ 0.625f, 0.3125f, 0.375f, 0.1875f };
	check(source(16, 8, 32, 16), { 32, 16 }, center);
	check(negative(-16, -8, -32, -16), { -32, -16 }, center);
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
