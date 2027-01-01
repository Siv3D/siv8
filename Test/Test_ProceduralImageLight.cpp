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
# include <Siv3D/ProceduralImageLight.hpp>

namespace PI = s3d::ProceduralImage::v1;

TEST_CASE("ProceduralImage.light_views_and_alpha")
{
	const auto check = [](const auto generate, const bool whiteMask = false)
	{
		CHECK_FALSE(generate(-1));
		CHECK_FALSE(generate(0));
		CHECK_FALSE(generate(Image::MaxWidth + 1));
		CHECK_FALSE(generate(MutableImageView{}));
		CHECK(generate(1).size() == Size{ 1, 1 });

		const Color marker{ 255, 0, 255 };
		Image atlas{ 64, 52, marker };
		const auto cell = atlas(11, 6, 41);
		REQUIRE(generate(cell));
		const Image image = generate(41);
		CHECK(cell.cloned() == image);
		CHECK(image[0, 0] == Color{ 0, 0 });
		CHECK(std::ranges::any_of(image, [](Color c) { return (120 < c.a); }));
		CHECK(std::ranges::any_of(image, [](Color c) { return (0 < c.a) && (c.a < 120); }));
		CHECK(std::ranges::all_of(image, [=](Color c)
		{
			if (whiteMask)
			{
				return (c == Color{ c.a, c.a });
			}
			return (c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a) && (c.a <= 128);
		}));
		cell.fill(marker);
		CHECK(std::ranges::all_of(atlas, [=](Color c) { return (c == marker); }));

		const auto rectangle = atlas(5, 7, 53, 23);
		Image expected{ rectangle.size(), Palette::Yellow };
		REQUIRE(generate(rectangle));
		REQUIRE(generate(MutableImageView{ expected }));
		CHECK(rectangle.cloned() == expected);
		rectangle.fill(marker);
		CHECK(std::ranges::all_of(atlas, [=](Color c) { return (c == marker); }));
	};

	check([](auto dst) { return PI::SoftDot(dst); }, true);
	check([](auto dst) { return PI::Streak(dst); }, true);
	check([](auto dst) { return PI::SoftRing(dst); }, true);
	check([](auto dst) { return PI::Sparkle(dst, { .color = ColorF{ 1.0, 0.5 } }); });
	check([](auto dst) { return PI::Sparkle(dst, { .color = ColorF{ 0.4, 0.6, 1, 0.5 }, .rayPairs = 3, .angle = 17_deg }); });
	check([](auto dst) { return PI::Lightning(dst, { .color = ColorF{ 1.0, 0.5 }, .coreWidthScale = 3 }); });
	check([](auto dst) { return PI::Bubble(dst, { .color = ColorF{ 1.0, 0.5 } }); });
	check([](auto dst) { return PI::Shard(dst, { .color = ColorF{ 1.0, 0.5 } }); });
}

TEST_CASE("ProceduralImage.soft_dot_falloff")
{
	Image expected{ 96, Arg::generator0_1 = [](const Vec2 uv)
	{
		const double v = Max(0.0, 1 - (uv * 2 - Vec2{ 1, 1 }).lengthSq());
		return ColorF{ 1.0, v * v * v }.toColor();
	} };
	expected.premultiplyAlpha();
	CHECK(PI::SoftDot(96) == expected);
	const Image concentrated = PI::SoftDot(96, { .falloff = 6.0 });
	CHECK(concentrated[48, 72].a < expected[48, 72].a);
	CHECK(concentrated[48, 72].a > 0);
	const Image broad = PI::SoftDot(9, { .falloff = 1.0 });
	CHECK(broad[4, 4] == Palette::White);
	CHECK(broad[4, 7].a == Color::ToUint8(5.0 / 9.0));
	CHECK(PI::SoftDot(9, { .falloff = 0 }) == PI::SoftDot(9, { .falloff = 0.25 }));
}

TEST_CASE("ProceduralImage.streak_direction_and_subpixel_width")
{
	const Image streak = PI::Streak(101);
	CHECK(streak[20, 50].a > 250);
	CHECK(streak[0, 50].a < streak[20, 50].a);
	CHECK(streak[20, 50].a > streak[50, 50].a);
	CHECK(streak[50, 50].a > streak[80, 50].a);
	CHECK(streak[100, 50] == Color{ 0, 0 });
	CHECK(streak[60, 62].a < PI::Streak(101, { .taper = 0 })[60, 62].a);
	CHECK(streak[60, 50].a > PI::Streak(101, { .falloff = 4 })[60, 50].a);

	const Image thin = PI::Streak(16, { .width = 0.03 });
	CHECK(thin[3, 7].a > 0);
	CHECK(thin[3, 7] == thin[3, 8]);
	CHECK(thin[3, 6] == Color{ 0, 0 });
	CHECK(PI::Streak(16, { .width = 0 }) == Image{ 16, Color{ 0, 0 } });
}

TEST_CASE("ProceduralImage.soft_ring_rim_and_bokeh")
{
	const Image ring = PI::SoftRing(101);
	CHECK(ring[50, 50] == Color{ 0, 0 });
	CHECK(ring[50, 88].a > 210);
	CHECK(ring[50, 88] == ring[12, 50]);
	CHECK(ring[50, 83].a > PI::SoftRing(101, { .softness = 0 })[50, 83].a);
	const auto bokeh = PI::SoftRingOptions::Bokeh();
	const Image disk = PI::SoftRing(101, bokeh);
	CHECK(disk[50, 50].a == Color::ToUint8(bokeh.fill));
	CHECK(disk[50, 50] == disk[50, 75]);
	CHECK(disk[50, 90].a > disk[50, 50].a);
	CHECK(disk[50, 100] == Color{ 0, 0 });

	const Image clear{ 9, Color{ 0, 0 } };
	CHECK(PI::SoftRing(9, { .radius = 0, .fill = 1 }) == clear);
	CHECK(PI::SoftRing(9, { .thickness = 0 }) == clear);
	CHECK(PI::SoftRing(9, { .thickness = 0, .fill = 1 })[4, 4] == Palette::White);
	const Image thin = PI::SoftRing(9, { .thickness = 0.03 });
	CHECK(thin[4, 7].a > 0);
	CHECK(thin[4, 7].a < PI::SoftRing(9)[4, 7].a);
}

TEST_CASE("ProceduralImage.soft_ring_diameter")
{
	// Once the inner disk disappears, extra thickness must not spread out the blur.
	for (const int32 size : { 32, 129 })
	{
		CAPTURE(size);
		const Image disk = PI::SoftRing(size, { .radius = 0.1, .thickness = 0.2 });
		CHECK(disk[size / 2, size / 2] == Palette::White);
		CHECK(disk == PI::SoftRing(size, { .radius = 0.1, .thickness = 1.0 }));
		CHECK(disk == PI::SoftRing(size, { .radius = 0.1, .thickness = 1.0, .fill = 0.46 }));
		CHECK(std::equal(disk.begin(), disk.end(), disk.rbegin()));
	}
}

TEST_CASE("ProceduralImage.sparkle_rays")
{
	const Image cross = PI::Sparkle(81);
	CHECK(cross[40, 40] == Palette::White);
	CHECK(cross[40, 62].a > cross[54, 57].a);
	const Image line = PI::Sparkle(81, { .rayPairs = 1 });
	CHECK(line[18, 40].a > line[40, 62].a);
	const Image rotated = PI::Sparkle(81, { .rayPairs = 1, .angle = 90_deg });
	CHECK(rotated[40, 62].a > rotated[18, 40].a);
	CHECK(PI::Sparkle(81, { .rayPairs = 0 }) == line);

	const Image glow = PI::Sparkle(81, { .rayWidthScale = 0 });
	const Image core = PI::Sparkle(81, { .rayWidthScale = 0, .glow = 0 });
	CHECK(glow == PI::Sparkle(81, { .rayPairs = 7, .rayWidthScale = 0, .angle = 23_deg }));
	CHECK(glow[40, 62].a == glow[18, 40].a);
	CHECK(glow[40, 62].a > core[40, 62].a);
	const Image wide = PI::Sparkle(81, { .rayWidthScale = 2 });
	CHECK(wide[39, 62].a > cross[39, 62].a);
}

TEST_CASE("ProceduralImage.sparkle_core_and_tips")
{
	// The main rays should still be distinct four fifths of the way to the edge.
	CHECK(PI::Sparkle(128)[64, 114].a > 96);

	// Even with many rays, retain the tint just outside the white core.
	const Image blue = PI::Sparkle(128, { .color = ColorF{ 0, 0, 1, 0.5 }, .rayPairs = 8 });
	CHECK(blue[64, 64] == Color{ 128, 128 });
	const Color shoulder = blue[65, 73];
	CHECK(shoulder.b > (shoulder.r + 12));
	CHECK(PI::Sparkle(32, { .color = ColorF{ 1.0, 0.0 } }) == Image{ 32, Color{ 0, 0 } });
}

TEST_CASE("ProceduralImage.sparkle_thin_ray_rotation")
{
	// At zero angle each main ray falls between two pixel centers.
	const auto coverage = [](const double angle)
	{
		const Image image = PI::Sparkle(32, { .rayWidthScale = 0.25, .glow = 0, .angle = angle });
		int32 total = 0;
		for (const Color c : image)
		{
			total += c.a;
		}
		return total;
	};
	const int32 upright = coverage(0);
	REQUIRE(0 < upright);
	for (const double angle : { 4_deg, 17_deg, 31_deg, 45_deg })
	{
		CAPTURE(angle);
		CHECK(std::abs(coverage(angle) - upright) < (0.02 * upright));
	}
}

TEST_CASE("ProceduralImage.bubble_film_and_reflection")
{
	const Image bubble = PI::Bubble(101);
	CHECK(bubble[50, 50].a < 32);
	CHECK(bubble[50, 95].a > 160);
	CHECK(bubble[50, 100] == Color{ 0, 0 });

	const Image overhead = PI::Bubble(101, { .lightAngle = 0 });
	const Image rotated = PI::Bubble(101, { .lightAngle = 45_deg });
	CHECK(bubble == PI::Bubble(101, { .lightAngle = -45_deg }));
	CHECK(overhead[17, 50] == Palette::White);
	CHECK(bubble[27, 27] == Palette::White);
	CHECK(rotated[27, 27].a < 100);
	CHECK(bubble[27, 73].a < 100);
	CHECK(rotated[27, 73] == Palette::White);

	// The reflection moves clockwise, while the film stays in place.
	CHECK(bubble[12, 50].b > (bubble[12, 50].g + 30));
	CHECK(bubble[50, 12].g > (bubble[50, 12].b + 30));
	CHECK(rotated[12, 50] == bubble[12, 50]);

	const Image clear = PI::Bubble(101, { .color = Palette::White, .iridescence = 0 });
	CHECK(std::ranges::all_of(clear, [](Color c) { return (c.r == c.g) && (c.g == c.b); }));
	const Image rainbow = PI::Bubble(101, { .color = Palette::White, .iridescence = 1 });
	CHECK(std::ranges::any_of(rainbow, [](Color c) { return (c.r + 60 < c.b); }));
}

TEST_CASE("ProceduralImage.bubble_coverage_and_premultiplication")
{
	Image small{ 32, 16, Palette::Yellow };
	REQUIRE(PI::Bubble(MutableImageView{ small }));
	CHECK(small[8, 16].a < 32);
	CHECK(small[1, 16].a > 120);
	CHECK(small[8, 29].a > 120);
	CHECK(small[8, 31] == Color{ 0, 0 });

	const Image large = PI::Bubble(311);
	CHECK(std::ranges::all_of(large, [](Color c) { return (c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a); }));
}

TEST_CASE("ProceduralImage.shard_seed_and_width")
{
	const DefaultRNG saved = GetDefaultRNG();
	const Image crystal = PI::Shard(96, { .seed = 87 });
	CHECK(crystal == PI::Shard(96, { .seed = 87 }));
	CHECK(crystal != PI::Shard(96, { .seed = 88 }));
	CHECK(GetDefaultRNG() == saved);
	CHECK(crystal[48, 48].a == 255);
	CHECK(crystal[48, 8].a == 0);
	CHECK(PI::Shard(96, { .width = 0 }) == Image{ 96, Color{ 0, 0 } });
	CHECK(PI::Shard(32, { .width = 2 }) == PI::Shard(32, { .width = 1 }));
	const Image thin = PI::Shard(32, { .width = 0.02 });
	CHECK(std::ranges::any_of(thin, [](Color c) { return (c.a > 0); }));
	CHECK(std::ranges::none_of(thin, [](Color c) { return (c.a == 255); }));
}

TEST_CASE("ProceduralImage.shard_rotation_and_opacity")
{
	const Image front = PI::Shard(48);
	const Image side = PI::Shard(48, { .phase = 0.25 });
	CHECK(front == PI::Shard(48, { .phase = 1.0 }));
	CHECK(side != PI::Shard(48, { .phase = -0.25 }));
	CHECK(side == PI::Shard(48, { .phase = -0.75 }));
	const auto frontBounds = ImageProcessing::AlphaBounds(front);
	const auto sideBounds = ImageProcessing::AlphaBounds(side);
	REQUIRE(frontBounds);
	REQUIRE(sideBounds);
	CHECK(sideBounds->w < frontBounds->w);

	// Internal facet boundaries must not attenuate a fully covered pixel.
	Image frame{ 32, 48 };
	int32 minWidth = frame.width(), maxWidth = 0;
	for (int32 i = 0; i < 16; ++i)
	{
		CAPTURE(i);
		REQUIRE(PI::Shard(frame, { .color = ColorF{ 1.0, 0.5 }, .seed = 4, .phase = (i / 16.0) }));
		const auto bounds = ImageProcessing::AlphaBounds(frame);
		REQUIRE(bounds);
		minWidth = Min(minWidth, bounds->w);
		maxWidth = Max(maxWidth, bounds->w);
		CHECK(frame[24, 16].a == 128);
		CHECK(std::ranges::all_of(frame, [](Color c)
		{
			return (c.r == c.g) && (c.g == c.b) && (c.b <= c.a) && (c.a <= 128);
		}));
	}

	// The crystal should keep its volume as it turns through the narrowest angle.
	CHECK(minWidth >= (0.60 * maxWidth));
}

TEST_CASE("ProceduralImage.lightning_fixed_endpoints_and_cycle")
{
	const auto bolt = PI::Lightning(101);
	REQUIRE(bolt);
	CHECK(bolt == PI::Lightning(101, { .phase = 1.0 }));
	const auto later = PI::Lightning(101, { .phase = 0.25 });
	CHECK(bolt != later);
	CHECK(later == PI::Lightning(101, { .phase = -0.75 }));
	CHECK(bolt != PI::Lightning(101, { .seed = 88 }));
	CHECK(bolt != PI::Lightning(101, { .branches = 0 }));
	CHECK(PI::Lightning(48, { .coreWidthScale = 0 }) == Image{ 48, Color{ 0, 0 } });

	// The first fork turns upward. Only its halo should reach the top of the cell.
	const Image forks = PI::Lightning(128, { .seed = 47553, .roughness = 1, .branches = 8 });
	REQUIRE(forks);
	CHECK(std::ranges::all_of(forks.row(0), [](Color c) { return (c.a < 128); }));

	Image atlas{ 109, 185, Palette::Yellow };
	const auto slot = atlas(5, 4, 95, 175);
	for (int32 i = 0; i < 12; ++i)
	{
		REQUIRE(PI::Lightning(slot, { .phase = (i / 12.0) }));
		CHECK(slot[10, 47].a >= 180);
		CHECK(slot[164, 47].a >= 180);
	}
	REQUIRE(PI::Lightning(slot, { .roughness = 0, .branches = 0 }));
	CHECK(slot[89, 47].a > slot[89, 48].a);
	CHECK(slot[89, 32] == Color{ 0, 0 });
	CHECK(std::count(atlas.begin(), atlas.end(), Palette::Yellow) == (atlas.size().area() - slot.size().area()));
}

TEST_CASE("ProceduralImage.lightning_subpixel_core_and_glow")
{
	// With a blue halo, red measures the white core. A branch must not mask a gap.
	for (const int32 size : { 16, 32 })
	{
		const Image trunk = PI::Lightning(size, { .color = ColorF{ 0, 0, 1 }, .phase = 0.375, .branches = 0 });
		REQUIRE(trunk);
		CHECK(std::ranges::any_of(trunk, [](Color c) { return (c.r + 40 < c.b); }));
		const int32 margin = static_cast<int32>(std::ceil(0.06 * size));
		for (int32 y = margin; y < (size - margin); ++y)
		{
			CAPTURE(size, y);
			CHECK(std::ranges::any_of(trunk.row(y), [](Color c) { return (32 <= c.r); }));
		}
	}

	// Reducing the sample count must not change the weight of a thin channel.
	const auto coverage = [](const int32 size)
	{
		const Image image = PI::Lightning(size, { .coreWidthScale = 0.25 });
		int32 total = 0;
		for (const Color c : image)
		{
			total += c.a;
		}
		return (static_cast<double>(total) / (size * size));
	};
	const double even = coverage(160);
	REQUIRE(0 < even);
	CHECK(std::abs(coverage(159) - even) < (0.02 * even));
}
