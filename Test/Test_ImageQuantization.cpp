//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

namespace
{
	constexpr IsAlphaPremultiplied StraightAlpha = IsAlphaPremultiplied::No;
	constexpr ImageDither Dithers[] = { ImageDither::None_, ImageDither::Ordered, ImageDither::FloydSteinberg };
}

TEST_CASE("ImageQuantization.exact_and_transparent")
{
	using namespace ImageProcessing;
	// 256 visible RGB colors, repeated with different alpha, plus a hidden color.
	const Image src{ 256, 2, Arg::generator = [](const int32 x, const int32 y)
	{
		return (((y == 1) && (x == 0)) ? Color{ 0, 255, 0, 0 } : Color{ x, (y ? x : 255) });
	} };
	const auto palette = BuildPalette(src, 256, StraightAlpha);
	REQUIRE(palette.size() == 256);
	CHECK(std::ranges::all_of(palette, [](const Color c) { return (c.a == 255); }));
	for (const auto dither : Dithers)
	{
		CAPTURE(dither);
		CHECK(QuantizeColors(src, 256, dither, StraightAlpha) == src);
		CHECK(ApplyPalette(src, palette, dither, StraightAlpha) == src);
	}

	const Image hidden{ 3, 2, Color{ 12, 34, 56, 0 } };
	CHECK(BuildPalette(hidden, 2, StraightAlpha).isEmpty());
	CHECK(QuantizeColors(hidden, 2, ImageDither::None_, StraightAlpha) == hidden);
	Image dst{ hidden.size(), Color{ 255 } };
	REQUIRE(QuantizeColors(hidden, dst, 2, ImageDither::FloydSteinberg, StraightAlpha));
	CHECK(dst == hidden);
}

TEST_CASE("ImageQuantization.shared_palette_alpha_weights")
{
	using namespace ImageProcessing;
	Image atlas{ 5, 2, Color{ 0, 0, 255, 0 } };
	atlas[0, 1] = Color{ 0 };
	atlas[1, 1] = Color{ 80, 0, 0, 85 };
	atlas[1, 3] = Color{ 255 };
	const Array<ImageView> frames = { atlas(1, 0, 1, 2), ImageView{}, atlas(3, 0, 1, 2) };
	const auto palette = BuildPalette(frames, 2, StraightAlpha);
	REQUIRE(palette.size() == 2);
	// The dark cluster is 3 parts black and 1 part red, weighted by coverage.
	CHECK(palette.contains(Color{ 20, 0, 0 }));
	CHECK(palette.contains(Color{ 255 }));
	CHECK(BuildPalette(atlas, 2, StraightAlpha) == palette);

	Image expected = atlas;
	expected[0, 1] = Color{ 20, 0, 0 };
	expected[1, 1] = Color{ 20, 0, 0, 85 };
	CHECK(QuantizeColors(atlas, 2, ImageDither::None_, StraightAlpha) == expected);
}

TEST_CASE("ImageQuantization.dense_histogram_alpha_weights")
{
	using namespace ImageProcessing;
	// 32^3 distinct faint colors force histogram compaction. Two rows of opaque
	// black contribute nearly twice their combined weight to the dark cluster.
	Image src{ 256, 131, Color{ 0 } };
	for (int32 y = 0; y < 128; ++y)
	{
		for (int32 x = 0; x < 256; ++x)
		{
			src[y, x] = Color{ (x % 32), (y % 32), (x / 32 + 8 * (y / 32)), 2 };
		}
	}
	src(0, 130, 256, 1).fill(Color{ 255 });
	const auto palette = BuildPalette(src, 2, StraightAlpha);
	REQUIRE(palette.size() == 2);
	CHECK(palette.contains(Color{ 255 }));
	const Color dark = ((palette[0] == Color{ 255 }) ? palette[1] : palette[0]);
	CHECK(dark.a == 255);
	for (const uint8 channel : { dark.r, dark.g, dark.b })
	{
		CHECK(Abs(channel - 5) <= 1);
	}
}

TEST_CASE("ImageQuantization.fixed_palette_and_premultiplied_alpha")
{
	using namespace ImageProcessing;
	// Dim stored red is bright in straight RGB. Ignore the palette's alpha.
	Image src{ 4, 1, Color{ 0, 0 } };
	src[0, 0] = Color{ 64, 0, 0, 64 };
	src[0, 1] = Color{ 255, 0, 0 };
	src[0, 2] = Color{ 0, 123 };
	const auto palette = BuildPalette(src, 2);
	REQUIRE(palette.size() == 2);
	CHECK(palette.contains(Color{ 255, 0, 0 }));
	CHECK(palette.contains(Color{ 0 }));
	CHECK(QuantizeColors(src, 2) == src);

	std::array colors = { Color{ 0, 32 }, Color{ 255, 0, 0, 0 } };
	PaletteMapper mapper{ colors };
	REQUIRE_FALSE(mapper.isEmpty());
	CHECK(ApplyPalette(src, colors) == src);
	colors.fill(Color{ 0 });
	CHECK(mapper.apply(src) == src);
	PaletteMapper moved{ std::move(mapper) };
	CHECK(mapper.isEmpty());
	CHECK(moved.apply(src) == src);
	mapper = std::move(moved);
	CHECK(mapper.apply(src) == src);

	const std::array single = { Color{ 0, 255, 0, 12 } };
	const Image result = ApplyPalette(src, single);
	REQUIRE(result.size() == src.size());
	CHECK(result[0, 0] == Color{ 0, 64, 0, 64 });
	CHECK(result[0, 1] == Color{ 0, 255, 0 });
	CHECK(result[0, 2] == Color{ 0, 123, 0, 123 });
	CHECK(result[0, 3] == Color{ 0, 0 });
}

TEST_CASE("ImageQuantization.diffusion_at_alpha_edges")
{
	using namespace ImageProcessing;
	const std::array palette = { Color{ 0 }, Color{ 255 } };
	Image src{ 2, 1 };
	src[0, 0] = Color{ 127, 1 };
	src[0, 1] = Color{ 96 };
	const auto diffuse = ImageDither::FloydSteinberg;
	// A nearly invisible pixel must not shift its opaque neighbor by 56 levels.
	const Image edge = ApplyPalette(src, palette, diffuse, StraightAlpha);
	REQUIRE(edge.size() == src.size());
	CHECK(edge[0, 0] == Color{ 0, 1 });
	CHECK(edge[0, 1] == Color{ 0 });

	// At uniform coverage the same straight RGB error should still be diffused.
	src[0, 0] = Color{ 126, 128 };
	src[0, 1].a = 128;
	const Image uniform = ApplyPalette(src, palette, diffuse, StraightAlpha);
	REQUIRE(uniform.size() == src.size());
	CHECK(uniform[0, 0] == Color{ 0, 128 });
	CHECK(uniform[0, 1] == Color{ 255, 128 });
	src.premultiplyAlpha();
	const Image premultiplied = ApplyPalette(src, palette, diffuse);
	REQUIRE(premultiplied.size() == src.size());
	CHECK(premultiplied[0, 0] == Color{ 0, 128 });
	CHECK(premultiplied[0, 1] == Color{ 128, 128 });
}

TEST_CASE("ImageQuantization.gradient_and_dithering")
{
	using namespace ImageProcessing;
	const Image ramp{ 256, 8, Arg::generator = [](const int32 x, int32) { return Color{ x }; } };
	const auto palette = BuildPalette(ramp, 8);
	REQUIRE(palette.size() == 8);
	const Image nearest = ApplyPalette(ramp, palette);
	const Image ordered = QuantizeColors(ramp, 8, ImageDither::Ordered);
	const Image diffused = QuantizeColors(ramp, 8);
	CHECK(nearest == QuantizeColors(ramp, 8, ImageDither::None_));
	CHECK(ordered == ApplyPalette(ramp, palette, ImageDither::Ordered));
	CHECK(diffused == ApplyPalette(ramp, palette, ImageDither::FloydSteinberg));
	CHECK(nearest != ordered);
	CHECK(nearest != diffused);
	CHECK(ordered != diffused);
	for (const Image* image : { &nearest, &ordered, &diffused })
	{
		REQUIRE(image->size() == ramp.size());
		CHECK(std::ranges::all_of(*image, [&](const Color c) { return palette.contains(c); }));
		int32 error = 0;
		for (size_t i = 0; i < ramp.pixelCount(); ++i)
		{
			error += Abs(image->data()[i].r - ramp.data()[i].r);
		}
		CHECK(error < (16 * ramp.width() * ramp.height()));
	}
}

TEST_CASE("ImageQuantization.aliased_views_and_reuse")
{
	using namespace ImageProcessing;
	const Image atlas{ 25, 13, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ (x * 10), (y * 20), ((x + y) % 9 * 30), ((x + y) % 6 * 51) };
	} };
	const Rect source{ 3, 2, 17, 9 };
	const Image input = atlas(source).cloned();
	const auto palette = BuildPalette(input, 7, StraightAlpha);
	PaletteMapper mapper{ palette };
	for (const auto dither : Dithers)
	{
		CAPTURE(dither);
		const Image result = ApplyPalette(input, palette, dither, StraightAlpha);
		REQUIRE(result.size() == input.size());
		CHECK(std::ranges::equal(result, input, {}, &Color::a, &Color::a));
		CHECK(mapper.apply(atlas(source), dither, StraightAlpha) == result);
		CHECK(mapper.apply(atlas, dither, StraightAlpha) == ApplyPalette(atlas, palette, dither, StraightAlpha));

		for (const Point pos : { source.pos, Point{ 1, 1 }, Point{ 5, 3 } })
		{
			CAPTURE(pos);
			Image expected = atlas;
			result.overwrite(expected, pos);
			Image actual = atlas;
			REQUIRE(mapper.apply(actual(source), actual(pos, source.size), dither, StraightAlpha));
			CHECK(actual == expected);
			actual = atlas;
			REQUIRE(ApplyPalette(actual(source), actual(pos, source.size), palette, dither, StraightAlpha));
			CHECK(actual == expected);
			actual = atlas;
			REQUIRE(QuantizeColors(actual(source), actual(pos, source.size), 7, dither, StraightAlpha));
			CHECK(actual == expected);
		}
	}
}

TEST_CASE("ImageQuantization.invalid_arguments")
{
	using namespace ImageProcessing;
	const Image src{ 3, 2, Color{ 255 } };
	Image dst{ src.size(), Color{ 123 } };
	const std::array palette = { Color{ 0 }, Color{ 255 } };
	const auto invalid = static_cast<ImageDither>(255);
	CHECK(BuildPalette(ImageView{}, 2).isEmpty());
	CHECK(BuildPalette(std::span<const ImageView>{}, 2).isEmpty());
	CHECK(QuantizeColors(ImageView{}, 2).isEmpty());
	CHECK(ApplyPalette(ImageView{}, palette).isEmpty());
	for (const int32 count : { -1, 0, 1, 257 })
	{
		CAPTURE(count);
		CHECK(BuildPalette(src, count).isEmpty());
		CHECK(QuantizeColors(src, count).isEmpty());
		CHECK_FALSE(QuantizeColors(src, dst, count));
	}
	CHECK(QuantizeColors(src, 2, invalid).isEmpty());
	CHECK_FALSE(QuantizeColors(src, dst, 2, invalid));
	CHECK_FALSE(QuantizeColors(src, dst(0, 0, 2), 2));
	CHECK_FALSE(ApplyPalette(src, dst, palette, invalid));
	CHECK_FALSE(ApplyPalette(src, dst(0, 0, 2), palette));
	for (const size_t count : { 0u, 257u })
	{
		const Array<Color> colors(count, Color{ 0 });
		CHECK(ApplyPalette(src, colors).isEmpty());
		CHECK_FALSE(ApplyPalette(src, dst, colors));
		CHECK(PaletteMapper{ colors }.isEmpty());
	}
	PaletteMapper empty;
	CHECK(empty.isEmpty());
	CHECK(empty.apply(src).isEmpty());
	CHECK_FALSE(empty.apply(src, dst));
	PaletteMapper mapper{ palette };
	CHECK_FALSE(mapper.apply(src, dst, invalid));
	CHECK_FALSE(mapper.apply(src, dst(0, 0, 2)));
	CHECK(dst == Image(src.size(), Color{ 123 }));
}
