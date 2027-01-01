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
# include <concepts>
# include <limits>

namespace PI = s3d::ProceduralImage::v1;

TEST_CASE("ProceduralImage.default_version")
{
	static_assert(std::same_as<ProceduralImage::GemOptions, PI::GemOptions>);
	static_assert(std::same_as<ProceduralImage::FlameGenerator, PI::FlameGenerator>);
	static_assert(&ProceduralImage::ShardSheet == &PI::ShardSheet);

	const PI::StarOptions star{ .points = 6 };
	CHECK(ProceduralImage::Painted(ProceduralImage::Star(32, star), PI::PaintOptions::Gold())
		== PI::Painted(PI::Star(32, star), PI::PaintOptions::Gold()));
}

TEST_CASE("ProceduralImage.brush_local_coordinates_and_dryness")
{
	CHECK_FALSE(PI::Brush(MutableImageView{}));
	CHECK_FALSE(PI::Brush(-1));
	CHECK(PI::Brush(9, { .width = 0 }) == Image{ 9, Color{ 0, 0 } });
	const auto thin = PI::Brush(65, { .width = 0.002, .bend = 0, .dryness = 0 });
	CHECK(thin[32, 32].a > 0);
	CHECK(thin[32, 32].a < 20);
	const Image stroke = PI::Brush(96);
	CHECK(stroke == PI::Brush(96));
	CHECK(stroke != PI::Brush(96, { .seed = 17 }));
	CHECK(std::ranges::all_of(stroke, [](const Color c) { return c == Color{ c.a, c.a }; }));
	const auto load = [](const Image& mask)
	{
		return std::count_if(mask.begin(), mask.end(), [](const Color c) { return c.a > 127; });
	};
	CHECK(load(PI::Brush(96, { .dryness = 0 })) > load(stroke));
	CHECK(load(stroke) > load(PI::Brush(96, { .dryness = 1 })));

	Image atlas{ 337, 85, Color{ 28 } };
	const auto left = atlas(2, 4, 159, 71), right = atlas(173, 9, 159, 71);
	REQUIRE(PI::Brush(left));
	REQUIRE(PI::Brush(right));
	CHECK(left.cloned() == right.cloned());
	const auto bounds = ImageProcessing::AlphaBounds(left);
	REQUIRE(bounds);
	CHECK(bounds->w > 100);
	CHECK(std::count(atlas.begin(), atlas.end(), Color{ 28 }) == (atlas.size().area() - 2 * left.size().area()));
}

TEST_CASE("ProceduralImage.brush_wet_start_and_split_tip")
{
	// Vertical sections of the InkSlash stroke start solid and separate into strands.
	Image stroke{ 600, 160 };
	const DefaultRNG saved = GetDefaultRNG();
	REQUIRE(PI::Brush(stroke, { .width = 0.96, .bend = 0.75, .taper = 1, .dryness = 0.74 }));
	CHECK(GetDefaultRNG() == saved);
	const auto bands = [&](const int32 x)
	{
		int32 count = 0;
		bool inside = false;
		for (int32 y = 0; y < stroke.height(); ++y)
		{
			const bool covered = (stroke[y, x].a >= 128);
			if (covered && (not inside))
			{
				++count;
			}
			inside = covered;
		}
		return count;
	};
	for (const int32 x : { 120, 135, 150 })
	{
		CAPTURE(x);
		CHECK(bands(x) == 1);
		CHECK(bands(x + 300) >= 3);
	}
}

TEST_CASE("ProceduralImage.brush_bend_and_resolution")
{
	const PI::BrushOptions options{ .bend = 0.500, .dryness = 0.74 };
	const Image stroke = PI::Brush(128, options);
	const Image bent = PI::Brush(128, { .bend = 0.501, .dryness = options.dryness });
	REQUIRE(stroke.size() == Size{ 128, 128 });
	CHECK(stroke != bent);
	CHECK(std::ranges::equal(stroke, bent, [](Color a, Color b) { return (std::abs(a.a - b.a) < 32); }));

	// Compare each small pixel with the same area in the larger mask.
	const Image small = PI::Brush(64, options);
	REQUIRE(small.size() == Size{ 64, 64 });
	int32 error = 0, coverage = 0;
	for (int32 y = 0; y < small.height(); ++y)
	{
		for (int32 x = 0; x < small.width(); ++x)
		{
			const int32 sum = (stroke[2 * y, 2 * x].a + stroke[2 * y, 2 * x + 1].a
				+ stroke[2 * y + 1, 2 * x].a + stroke[2 * y + 1, 2 * x + 1].a);
			error += std::abs(4 * small[y, x].a - sum);
			coverage += sum;
		}
	}
	CHECK(error < (coverage / 16));
}

TEST_CASE("ProceduralImage.paint_preserves_coverage")
{
	CHECK_FALSE(PI::Paint(MutableImageView{}, {}));
	CHECK_FALSE(PI::Painted({}, PI::PaintOptions::Gold()));
	Image input{ 1, 256 };
	for (int32 i = 0; i < 256; ++i)
	{
		input[i][0] = Color{ 23, 24, 25, static_cast<uint8>(i) };
	}
	const Image mask = ImageProcessing::WhiteMask(input);
	CHECK(PI::Painted(input, {}) == mask);
	const auto painted = PI::Painted(input, { .gradient = { { 0, ColorF{ 1, 0, 0, 0.5 } } } });
	CHECK(painted[255][0] == Color{ 128, 0, 0, 128 });
	CHECK(painted[128][0] == Color{ 64, 0, 0, 64 });
	CHECK(painted[0][0] == Color{ 0, 0 });
	CHECK(input[0][0] == Color{ 23, 24, 25, 0 });

	const PI::PaintOptions ink{ .gradient = { { 0, ColorF{ 1, 0, 0 } }, { 1, ColorF{ 0, 0, 1 } } },
		.gloss = 0.8, .grain = 0.5 };
	const Image result = PI::Painted(input, ink);
	CHECK(ImageProcessing::WhiteMask(result) == mask);
	CHECK(result == PI::Painted(mask, ink));
	CHECK(PI::Painted(Image{ 1, Color{ 0, 0 } }, PI::PaintOptions::Sticker()) == Image{ 1, Color{ 0, 0 } });
}

TEST_CASE("ProceduralImage.paint_surface_and_bevel")
{
	CHECK(PI::PaintOptions::Sticker().surface == PI::PaintSurface::Resin);
	CHECK(PI::PaintOptions::Gold().surface == PI::PaintSurface::Metal);
	const Image mask = PI::Star(48);
	PI::PaintOptions paint{ .gradient = { { 0, ColorF{ 1, 0, 0, 0 } }, { 1, ColorF{ 0, 0, 1, 0.75 } } } };
	const Image flat = PI::Painted(mask, paint);
	paint.gloss = 1;
	const Image smooth = PI::Painted(mask, paint);
	for (const auto surface : { PI::PaintSurface::Resin, PI::PaintSurface::Metal })
	{
		const Image automatic = PI::Painted(mask, { .surface = surface });
		CHECK(automatic != mask);
		CHECK(automatic == PI::Painted(mask, { .surface = surface, .gloss = 1, .bevel = 1 }));
		CHECK(PI::Painted(mask, { .surface = surface, .gloss = 0 }) == mask);

		paint.surface = surface;
		paint.gloss = 1;
		paint.bevel = 0;
		CHECK(PI::Painted(mask, paint) == smooth);
		paint.bevel = 0.8;
		const Image raised = PI::Painted(mask, paint);
		CHECK(raised != smooth);
		CHECK(ImageProcessing::WhiteMask(raised) == ImageProcessing::WhiteMask(flat));
		CHECK(std::ranges::all_of(raised, [](const Color c) { return (c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a); }));
		paint.gloss = 0;
		CHECK(PI::Painted(mask, paint) == flat);
	}
}

TEST_CASE("ProceduralImage.paint_light_direction_and_scale")
{
	const auto lit = [](const int32 height, const double angle)
	{
		Image mask{ 121, height, Color{ 0, 0 } };
		mask(20, 16, 80, 50).fill(Palette::White);
		REQUIRE(PI::Paint(mask, { .gradient = { { 0, ColorF{ 0.25 } } }, .gloss = 1, .lightAngle = angle }));
		return mask;
	};
	const Image above = lit(83, 0);
	const Image below = lit(83, Math::Pi);
	CHECK(above[16, 60].r > above[65, 60].r);
	CHECK(below[16, 60].r < below[65, 60].r);

	// Keep the same edge in place across the former integer sampling step.
	const Image taller = lit(84, 0);
	for (int32 y = 16; y < 28; ++y)
	{
		CHECK(std::abs(above[y, 60].r - taller[y, 60].r) < 8);
	}
}

TEST_CASE("ProceduralImage.paint_thin_outline_threshold")
{
	const PI::PaintOptions paint{ .outline = (0.25 / 16), .shadowColor = ColorF{ 0, 1 }, .shadowOffset = Vec2{ 0, 0.5 } };
	Image mask{ 24, 16, Color{ 0, 0 } };
	mask(5, 2, 14, 8).fill(Color{ 127, 127 });
	const Image faint = PI::Painted(mask, paint);
	CHECK(faint[6, 4].a == 0);
	CHECK(faint[12, 12].a == 0);
	mask(5, 2, 14, 8).fill(Color{ 128, 128 });
	const Image solid = PI::Painted(mask, paint);
	CHECK(solid[6, 4].a == 64);
	CHECK(solid[12, 12].a == 255);
}

TEST_CASE("ProceduralImage.paint_outline_shadow_and_atlas")
{
	Image mask{ 64, Color{ 0, 0 } };
	mask(20, 20, 24).fill(Palette::White);
	const Image styled = PI::Painted(mask, {
		.gradient = { { 0, ColorF{ 0, 1, 0 } } },
		.outline = 0.0625, .outlineColor = ColorF{ 1, 0, 0 },
		.shadowColor = ColorF{ 0, 0, 1, 0.5 }, .shadowOffset = Vec2{ 0, 0.125 }
	});
	CHECK(styled[32][32] == Color{ 0, 255, 0 });
	CHECK(styled[32][17] == Color{ 255, 0, 0 });
	CHECK(styled[32][15] == Color{ 0, 0 });
	CHECK(styled[54][32] == Color{ 0, 0, 128, 128 });
	CHECK(styled[56][32] == Color{ 0, 0 });

	const SpriteSheetLayout layout{ { 64, 64 }, 3, 1, 8 };
	Image atlas{ layout.size(), Color{ 0, 0 } };
	const Image star = PI::Star(64);
	for (int32 i = 0; i < 3; ++i)
	{
		const auto cell = atlas(layout.region(i));
		const auto paint = (i == 1) ? PI::PaintOptions::Gold() : PI::PaintOptions::Sticker();
		REQUIRE(PI::Star(cell));
		REQUIRE(PI::Paint(cell, paint));
		CHECK(cell.cloned() == PI::Painted(star, paint));
	}
	CHECK(atlas(layout.region(0)).cloned() == atlas(layout.region(2)).cloned());
	CHECK(atlas(layout.region(0)).cloned() != atlas(layout.region(1)).cloned());
	CHECK(std::ranges::all_of(atlas, [](const Color c) { return (c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a); }));
	CHECK(ImageProcessing::GenerateMipmaps(atlas, layout).size() == 3);
}

TEST_CASE("ProceduralImage.loop_sheets")
{
	constexpr SpriteSheetLayout layout{ { 34, 41 }, 3, 2, 4 };
	const DefaultRNG saved = GetDefaultRNG();
	const auto check = [&]<class Options>(Options options, Image (*sheet)(const SpriteSheetLayout&, Options),
		bool (*frame)(MutableImageView, const Options&))
	{
		CHECK_FALSE(sheet({ { 32, 32 }, 1, 0 }, options));
		const Image atlas = sheet(layout, options);
		REQUIRE(atlas.size() == layout.size());
		Image reference{ layout.size(), Color{ 0, 0 } };
		for (int32 i = 0; i < 6; ++i)
		{
			options.phase = (0.25 + i / 6.0);
			REQUIRE(frame(reference(layout.region(i)), options));
		}
		CHECK(atlas == reference);
		CHECK(atlas(layout.region(0)).cloned() != atlas(layout.region(5)).cloned());
	};

	check(PI::SmokeOptions{ .seed = 5, .phase = 0.25 }, PI::SmokeSheet, PI::Smoke);
	check(PI::WispOptions{ .seed = 4, .phase = 1.25 }, PI::WispSheet, PI::Wisp);
	check(PI::FlameOptions{ .phase = -0.75, .gradient = PI::PaintOptions::Gold().gradient }, PI::FlameSheet, PI::Flame);
	check(PI::ShockwaveOptions{ .phase = 0.25 }, PI::ShockwaveSheet, PI::Shockwave);
	check(PI::LightningOptions{ .phase = 0.25 }, PI::LightningSheet, PI::Lightning);
	check(PI::ShardOptions{ .color = Palette::Orange, .seed = 11, .phase = -0.75, .width = 0.7 }, PI::ShardSheet, PI::Shard);
	CHECK(PI::FlameSheet({ { 64, 64 } }) == PI::Flame(64));
	CHECK(PI::ShardSheet({ { 64, 64 } }) == PI::Shard(64));
	CHECK(saved == GetDefaultRNG());
}

TEST_CASE("ProceduralImage.generate_sheet_variants_and_subviews")
{
	constexpr SpriteSheetLayout layout{ { 9, 5 }, 4, 3, 2 };
	const PI::SheetRange range{ .first = 2, .count = 8, .variants = 2 };
	int32 calls = 0;
	const auto fill = [&](const MutableImageView cell, const PI::SheetFrame& frame)
	{
		CHECK(cell.size() == layout.cellSize);
		CHECK(frame.variant == (calls / 4));
		CHECK(frame.index == (calls % 4));
		CHECK(frame.phase == ((calls % 4) / 4.0));
		CHECK(frame.progress == ((calls % 4) / 3.0));
		cell.fill(Color{ ++calls });
	};

	const Image sheet = PI::GenerateSheet(layout, fill, range);
	CHECK(calls == 8);
	Image expected{ layout.size(), Color{ 0, 0 } };
	for (int32 i = 0; i < 8; ++i)
	{
		expected(layout.region(2 + i)).fill(Color{ i + 1 });
	}
	CHECK(sheet == expected);

	calls = 0;
	Image atlas{ 100, 80, Palette::Pink };
	const Rect area{ 12, 14, layout.size() };
	REQUIRE(PI::GenerateSheet(atlas(area), layout, fill, range));
	CHECK(calls == 8);
	Image reference{ atlas.size(), Palette::Pink };
	for (int32 i = 0; i < 8; ++i)
	{
		reference(layout.region(2 + i).movedBy(area.pos)).fill(Color{ i + 1 });
	}
	CHECK(atlas == reference);
}

TEST_CASE("ProceduralImage.generate_sheet_keeps_initial_layout_and_range")
{
	SpriteSheetLayout layout{ { 4, 2 }, 2, 1 };
	PI::SheetRange range{ .variants = 2 };
	const Image sheet = PI::GenerateSheet(layout, [&](MutableImageView cell, const PI::SheetFrame& frame)
	{
		layout.cellSize = { 1, 1 };
		range.variants = 1;
		cell.fill(frame.variant ? Palette::Blue : Palette::Red);
	}, range);
	REQUIRE(sheet.size() == Size{ 8, 2 });
	CHECK(sheet[1, 0] == Palette::Red);
	CHECK(sheet[1, 7] == Palette::Blue);
}

TEST_CASE("ProceduralImage.generate_sheet_single_frames_and_invalid_ranges")
{
	constexpr SpriteSheetLayout layout{ { 13, 13 }, 3, 2, 1 };
	int32 calls = 0;
	const auto fill = [&](const MutableImageView cell, const PI::SheetFrame& frame)
	{
		CHECK(frame.variant == calls);
		CHECK(frame.index == 0);
		CHECK(frame.phase == 0.0);
		CHECK(frame.progress == 0.0);
		++calls;
		cell.fill(Palette::Blue);
	};
	Image atlas{ layout.size(), Palette::Red };
	REQUIRE(PI::GenerateSheet(atlas, layout, fill, { .first = 4, .variants = 2 }));
	CHECK(calls == 2);
	CHECK(atlas(layout.region(3)).cloned() == Image{ 13, Palette::Red });
	CHECK(atlas(layout.region(5)).cloned() == Image{ 13, Palette::Blue });
	const Image saved = atlas;
	calls = 0;
	const PI::SheetRange invalid[]{
		{ .first = -1 }, { .first = 6 }, { .first = 4, .count = 3 }, { .count = 0 }, { .count = -1 },
		{ .first = 1, .count = std::numeric_limits<int32>::max() }, { .variants = 0 }, { .variants = -2 }, { .variants = 4 }
	};
	for (const auto& range : invalid)
	{
		CHECK_FALSE(PI::GenerateSheet(atlas, layout, fill, range));
		CHECK_FALSE(PI::GenerateSheet(layout, fill, range));
	}
	CHECK_FALSE(PI::GenerateSheet(atlas, { { 13, 13 }, 2, 3, 1 }, fill));
	CHECK_FALSE(PI::GenerateSheet(MutableImageView{}, layout, fill));
	CHECK_FALSE(PI::GenerateSheet({}, fill));
	CHECK(calls == 0);
	CHECK(atlas == saved);
}
