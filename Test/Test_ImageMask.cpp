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

namespace IP = s3d::ImageProcessing;

static_assert(std::convertible_to<Image&, MutableImageView>);
static_assert(std::convertible_to<const Image&, ImageView>);
static_assert(not std::convertible_to<Image&&, ImageView>);
static_assert(not std::convertible_to<const Image&&, ImageView>);
static_assert(not std::convertible_to<Image&&, MutableImageView>);

TEST_CASE("ImageMask.generate_local_pixels_and_centers")
{
	const Color guard{ 28, 37, 83, 125 };
	Image atlas{ 12, 6, guard };
	const auto cell = atlas(4, 2, 3, 2);
	const auto pattern = [](const Vec2 uv) { return ColorF{ (uv.x * 0.8), uv.y, 0.5, 0.2 }.toColor(); };
	IP::Generate0_1(cell, pattern);
	CHECK(cell.cloned() == Image{ 3, 2, Arg::generator0_1 = pattern });
	CHECK(cell[0, 0] == pattern(Vec2{ 1.0 / 6, 0.25 }));
	CHECK(cell[1, 2] == pattern(Vec2{ 5.0 / 6, 0.75 }));
	CHECK(std::count(atlas.begin(), atlas.end(), guard) == (12 * 6 - 6));

	int32 calls = 0;
	IP::Generate(cell, [&](const Point p)
	{
		CHECK(p == Point{ calls % 3, calls / 3 });
		++calls;
		return Color{ 255 };
	});
	IP::Generate0_1(atlas(0, 0, 1), [](const double x, const double y)
	{
		CHECK(x == 0.5);
		CHECK(y == 0.5);
		return Color{ 0, 0 };
	});
	atlas.clear();
	CHECK_FALSE(ImageView{ atlas });
	CHECK_FALSE(MutableImageView{ atlas });
	IP::Generate(atlas, [&] { ++calls; return guard; });
	CHECK(calls == 6);
}

TEST_CASE("ImageMask.channels_tint_and_replacement")
{
	const Color straight{ 255, 128, 0, 128 };
	const Image src{ 2, 1, straight.premultiplied() };
	Image mask{ 2, 1, Color{ 64, 128, 192, 0 } };
	mask[0, 1].a = 255;
	CHECK(IP::WhiteMask(mask)[0, 0] == Color{ 0, 0 });
	CHECK(IP::WhiteMask(mask, ImageChannel::Grayscale)[0, 0] == Color{ 116, 116 });
	CHECK(IP::WhiteMask(mask, ImageChannel::Blue)[0, 0] == Color{ 192, 192 });
	CHECK(IP::MultiplyAlpha(src, mask, ImageChannel::Red)[0, 0] == Color{ 32, 16, 0, 32 });
	CHECK(IP::ReplaceAlpha(src, mask, ImageChannel::Green) == src);
	CHECK(IP::ReplaceAlpha(src, mask)[0, 1] == Color{ 255, 128, 0, 255 });
	CHECK(IP::Tint(src, Color{ 255, 64, 0, 128 })[0, 0] == Color{ 64, 8, 0, 64 });
	Image raw{ 2, 1, straight };
	CHECK(IP::Tint(raw, Color{ 255, 64, 0, 128 }, IsAlphaPremultiplied::No)[0, 0] == Color{ 255, 32, 0, 64 });
	CHECK(IP::ReplaceAlpha(raw, raw, mask, ImageChannel::Alpha, IsAlphaPremultiplied::No));
	CHECK(raw[0, 0] == straight.withA(0));
	CHECK(raw[0, 1] == straight.withA(255));
	Image transparent{ 2, 1, Color{ 0, 0 } };
	CHECK(IP::ReplaceAlpha(transparent, mask)[0, 1] == Color{ 0, 255 });
	CHECK_FALSE(IP::MultiplyAlpha(src, raw, mask(0, 0, 1)));
	CHECK_FALSE(IP::ReplaceAlpha(src, mask(0, 0, 1)));
	CHECK_FALSE(IP::WhiteMask(ImageView{}, raw));
	CHECK(raw[0, 0] == straight.withA(0));
	CHECK(raw[0, 1] == straight.withA(255));
}

TEST_CASE("ImageMask.replace_alpha_single_rounding")
{
	// Vary both alphas independently. In particular, scaling 3 from 4 to 2
	// must yield 2, whereas going through 8-bit straight RGB would yield 1.
	const Image src{ 256, Arg::generator = [](const int32 a, int32)
	{
		return Color{ a, (a / 2), Max(0, (a - 1)), a };
	} };
	const Image mask{ 256, Arg::generator = [](int32, const int32 a) { return Color{ 0, a }; } };
	const Image expected{ 256, Arg::generator = [&](const int32 oldAlpha, const int32 newAlpha)
	{
		const Color c = src[newAlpha, oldAlpha];
		const auto scale = [=](const uint8 v)
		{
			return (oldAlpha ? ((v * newAlpha + oldAlpha / 2) / oldAlpha) : 0);
		};
		return Color{ scale(c.r), scale(c.g), scale(c.b), newAlpha };
	} };
	CHECK(IP::ReplaceAlpha(src, mask) == expected);
}

TEST_CASE("ImageMask.aliasing_clipping_and_compositing")
{
	Image atlas{ 9, 6, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ 20 * x, 30 * y, 75, (20 * x + 9 * y) }.premultiplied();
	} };
	const Image original = atlas;
	const Rect region{ 1, 1, 6, 4 };
	Image expected = original;
	IP::MultiplyAlpha(original(0, 0, 6, 4), expected(region), original(2, 2, 6, 4));
	REQUIRE(IP::MultiplyAlpha(atlas(0, 0, 6, 4), atlas(region), atlas(2, 2, 6, 4)));
	CHECK(atlas == expected);

	for (const Point pos : { Point{ -1, 0 }, Point{ 1, 1 }, Point{ 0, 0 }, Point{ 20, 0 } })
	{
		CAPTURE(pos);
		atlas = expected = original;
		IP::SourceOver(atlas(region), atlas(region), pos);
		for (int32 y = 0; y < region.h; ++y)
		{
			for (int32 x = 0; x < region.w; ++x)
			{
				const Point p{ x, y };
				const Point q = (p - pos);
				if ((q.x < 0) || (region.w <= q.x) || (q.y < 0) || (region.h <= q.y))
				{
					continue;
				}
				const Color s = original[region.pos + p - pos];
				const Color d = original[region.pos + p];
				const auto value = [&](const int32 a, const int32 b) { return (a + ((b * (255 - s.a) + 127) / 255)); };
				expected[region.pos + p] = Color{ value(s.r, d.r), value(s.g, d.g), value(s.b, d.b), value(s.a, d.a) };
			}
		}
		CHECK(atlas == expected);
	}

	const Image foreground{ 1, 1, Color{ 255, 0, 0, 128 } };
	Image background{ 3, 2, Color{ 0, 0, 255, 128 } };
	IP::SourceOver(foreground, background, { 1, 0 }, IsAlphaPremultiplied::No);
	CHECK(background[0, 1] == Color{ 170, 0, 85, 192 });
	CHECK(background[1, 1] == Color{ 0, 0, 255, 128 });
}

TEST_CASE("ImageMask.overlap_in_both_inputs")
{
	const Image original{ 41, 9, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ 20 * x, 30 * y, 75, (13 * x + 9 * y) }.premultiplied();
	} };
	const Rect dst{ 3, 2, 35, 5 };
	const Point shifts[] = { { 0, 0 }, { -1, 0 }, { 1, 0 }, { 1, -1 }, { -1, 1 } };
	for (const Point sourceShift : shifts)
	{
		for (const Point maskShift : shifts)
		{
			CAPTURE(sourceShift, maskShift);
			const Rect src = dst.movedBy(sourceShift);
			const Rect mask = dst.movedBy(maskShift);
			Image actual = original, expected = original;
			REQUIRE(IP::ReplaceAlpha(original(src), expected(dst), original(mask), ImageChannel::Red));
			REQUIRE(IP::ReplaceAlpha(actual(src), actual(dst), actual(mask), ImageChannel::Red));
			CHECK(actual == expected);
			for (const bool replace : { false, true })
			{
				actual = expected = original;
				const auto apply = [=](Image& target, const Image& input)
				{
					return (replace
						? IP::ReplaceAlpha(input(src), target(dst), input(mask))
						: IP::MultiplyAlpha(input(src), target(dst), input(mask)));
				};
				REQUIRE(apply(expected, original));
				REQUIRE(apply(actual, actual));
				CHECK(actual == expected);
			}
		}
	}
}

TEST_CASE("ImageMask.bounds_and_trim")
{
	Image atlas{ 11, 7, Color{ 255 } };
	const auto cell = atlas(2, 2, 7, 4);
	cell.fill(Color{ 255, 0 });
	CHECK_FALSE(IP::AlphaBounds(cell));
	CHECK_FALSE(IP::Trimmed(cell));
	CHECK(IP::AlphaBounds(cell, 0) == Rect{ 0, 0, 7, 4 });
	cell[1, 5].a = 2;
	cell[3, 0].a = 128;
	CHECK(IP::AlphaBounds(cell) == Rect{ 0, 1, 6, 3 });
	CHECK(IP::AlphaBounds(cell, 128) == Rect{ 0, 3, 1, 1 });
	CHECK(IP::Trimmed(cell) == atlas(2, 3, 6, 3).cloned());
	CHECK_FALSE(IP::AlphaBounds(cell, 129));
}

TEST_CASE("ImageMask.colorize_matches_extracted_channel")
{
	const Image ramp{ 256, 1, Arg::generator = [](const int32 x, int32) { return Color{ x, x }; } };
	const ColorGradient gradient{ { 0, Palette::Black }, { 0.8, Palette::White } };
	const Grid<float> density = IP::ExtractChannel(ramp);
	CHECK(IP::Colorize(ramp, gradient, ImageChannel::Alpha) == IP::Colorize(density, gradient));
}

TEST_CASE("ImageMask.gradient_and_reusable_density")
{
	const ColorGradient steps{ { 0, ColorF{ 0.8 } }, { 0.3, ColorF{ 0.1 } }, { 1, ColorF{ 0.9 } } };
	CHECK(steps(0.3) == ColorF{ 0.1 });
	const ColorGradient fire{
		{ 0.1, ColorF{ 1, 0, 0, 0 } }, { 0.5, ColorF{ 1, 0.5, 0, 0.5 } }, { 0.9, ColorF{ 1 } }
	};
	CHECK(fire(-1) == ColorF{ 1, 0, 0, 0 });
	CHECK(fire(0.5) == ColorF{ 1, 0.5, 0, 0.5 });
	CHECK(fire(1) == ColorF{ 1 });
	CHECK_THROWS_AS((ColorGradient{ { 0.5, Palette::White }, { 0.5, Palette::Black } }), Error);
	CHECK_THROWS_AS((ColorGradient{ { -0.5, Palette::White } }), Error);
	CHECK_THROWS_AS((ColorGradient{ Array<ColorGradient::Stop>{} }), Error);

	Grid<float> density{ 5, 4, 0.5f };
	CHECK(IP::Colorize(density, fire)[0, 0] == Color{ 128, 64, 0, 128 });
	CHECK(IP::Colorize(density, fire, PremultiplyAlpha::No)[0, 0] == Color{ 255, 128, 0, 128 });
	const PerlinNoise noise{ 54 };
	Image src{ density.size(), Arg::generator0_1 = [&](const Vec2 uv)
	{
		return ColorF{ noise.octaveMean0_1(uv * 3, { 3 }) }.toColor();
	} };
	const auto storage = density.data();
	IP::Generate0_1(density, [](const Vec2 uv) { return (uv.x - uv.y); });
	CHECK(density[0, 0] == static_cast<float>(0.1 - 0.125));
	CHECK(density[3, 4] == static_cast<float>(0.9 - 0.875));
	IP::ExtractChannel(src, density, ImageChannel::Grayscale);
	CHECK(density.data() == storage);
	const ColorGradient ice{ { 0, ColorF{ 0, 0, 1, 0 } }, { 1, ColorF{ 0, 1, 1 } } };
	Image atlas{ 15, 6, Color{ 0, 0 } };
	REQUIRE(IP::Colorize(density, atlas(1, 1, 5, 4), fire));
	REQUIRE(IP::Colorize(density, atlas(8, 1, 5, 4), ice));
	CHECK(atlas(1, 1, 5, 4).cloned() != atlas(8, 1, 5, 4).cloned());
	CHECK(atlas[1, 6] == Color{ 0, 0 });
	REQUIRE(IP::Colorize(src, src, ice));
	CHECK(src == atlas(8, 1, 5, 4).cloned());
	IP::ExtractChannel(ImageView{}, density);
	CHECK(density.isEmpty());
}
