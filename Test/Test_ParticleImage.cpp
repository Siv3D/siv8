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

namespace PI = s3d::ParticleImage;

TEST_CASE("ParticleImage.brush_local_coordinates_and_dryness")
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

TEST_CASE("ParticleImage.paint_preserves_coverage")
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

TEST_CASE("ParticleImage.paint_outline_shadow_and_atlas")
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

TEST_CASE("ParticleImage.loop_sheets")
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
	check(PI::FlameOptions{ .phase = -0.75, .gradient = PI::PaintOptions::Gold().gradient }, PI::FlameSheet, PI::Flame);
	check(PI::ShockwaveOptions{ .phase = 0.25 }, PI::ShockwaveSheet, PI::Shockwave);
	check(PI::LightningOptions{ .phase = 0.25 }, PI::LightningSheet, PI::Lightning);
	CHECK(PI::FlameSheet({ { 64, 64 } }) == PI::Flame(64));
	CHECK(saved == GetDefaultRNG());
}
