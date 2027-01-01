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
# include <Siv3D/ProceduralImage.hpp>
# include <type_traits>
# include <utility>

namespace
{
	template <class Options>
	void CheckField(Image (*make)(int32, const Options&), bool (*write)(MutableImageView, const Options&))
	{
		Options options;
		CHECK(make(-1, options).isEmpty());
		CHECK(make(0, options).isEmpty());
		CHECK_FALSE(write(MutableImageView{}, options));

		constexpr int32 side = 33;
		const Color guard{ 255, 0, 255, 0 };
		Image atlas{ side + 6, side + 9, guard };
		const auto cell = atlas(3, 5, side);
		REQUIRE(write(cell, options));
		const Image image = make(side, options);
		CHECK(cell.cloned() == image);
		CHECK(std::count(atlas.begin(), atlas.end(), guard) == (atlas.width() * atlas.height() - side * side));
		CHECK(std::ranges::any_of(image, [](Color c) { return (c.a > 128); }));
		CHECK(std::ranges::any_of(image, [](Color c) { return (c.a == 0); }));
		CHECK(std::ranges::all_of(image, [](Color c) { return ((c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a)); }));

		options.phase = 1;
		CHECK(image == make(side, options));
		options.phase = 0.75;
		const Image later = make(side, options);
		CHECK(later != image);
		options.phase = -0.25;
		CHECK(later == make(side, options));
		++options.seed;
		CHECK(later != make(side, options));

		options.gradient = ColorGradient{ { 0.0, ColorF{ 0, 1, 0, 0.5 } } };
		--options.seed;
		const Image tinted = make(side, options);
		CHECK(std::ranges::equal(tinted, later, [](Color a, Color b)
		{
			return ((a.r == 0) && (a.g == a.a) && (a.b == 0) && (std::abs(2 * a.a - b.a) <= 1));
		}));
	}

	template <class Generator, class Options>
	void CheckGenerator(Options options, Image (*sheet)(const SpriteSheetLayout&, Options),
		bool (*write)(MutableImageView, const Options&))
	{
		static_assert(not std::is_copy_constructible_v<Generator>);
		static_assert(std::is_nothrow_move_constructible_v<Generator>);
		static_assert(std::is_nothrow_move_assignable_v<Generator>);

		Generator gen;
		CHECK_FALSE(gen.generate(0, options));
		CHECK_FALSE(gen.generate(MutableImageView{}, options));
		CHECK_FALSE(gen.generateSheet({ { 32, 32 }, 0, 2 }, options));

		// Five cells cross the loop boundary and fall between internal time samples.
		constexpr SpriteSheetLayout layout{ { 33, 41 }, 5, 1, 2 };
		const Image expected = sheet(layout, options);
		REQUIRE(expected.size() == layout.size());
		gen.precompute(options);
		CHECK(gen.generateSheet(layout, options) == expected);

		const double start = options.phase;
		for (const int32 i : { 4, 0, 2, 1, 3 })
		{
			options.phase = (start + i / 5.0);
			const Color sentinel{ 255, 0, 255, 0 };
			Image guarded{ 39, 45, sentinel };
			const auto cell = guarded(3, 2, 33, 41);
			REQUIRE(gen.generate(cell, options));
			CHECK(cell.cloned() == expected(layout.region(i)).cloned());
			CHECK(std::count(guarded.begin(), guarded.end(), sentinel) == (39 * 45 - 33 * 41));
			if (i == 4)
			{
				Image single{ layout.cellSize };
				REQUIRE(write(single, options));
				CHECK(single == cell.cloned());
			}
		}

		const Image small = gen.generate(17, options);
		Generator moved{ std::move(gen) };
		CHECK(moved.generate(17, options) == small);
		gen = std::move(moved);
		CHECK(gen.generate(17, options) == small);

		// Precomputation must not change the default seed or appearance.
		Image defaults{ 17 };
		REQUIRE(write(defaults, { .phase = 0.5 }));
		CHECK(gen.generate(17, { .phase = 0.5 }) == defaults);
		gen.release();
		gen.release();
	}
}

TEST_CASE("ProceduralImage.repeatable_frames_and_palette")
{
	using namespace ProceduralImage::v1;
	SECTION("Smoke") { CheckField<SmokeOptions>(Smoke, Smoke); }
	SECTION("Wisp") { CheckField<WispOptions>(Wisp, Wisp); }
	SECTION("Flame") { CheckField<FlameOptions>(Flame, Flame); }
	SECTION("Shockwave") { CheckField<ShockwaveOptions>(Shockwave, Shockwave); }
}

TEST_CASE("ProceduralImage.zero_size_controls_clear_the_destination")
{
	Image image{ 16, 9, Color{ 255 } };
	const Image clear{ 16, 9, Color{ 0, 0 } };
	REQUIRE(ProceduralImage::v1::Smoke(image, { .density = 0 }));
	CHECK(image == clear);
	image.fill(Color{ 255 });
	REQUIRE(ProceduralImage::v1::Wisp(image, { .width = 0 }));
	CHECK(image == clear);
	image.fill(Color{ 255 });
	REQUIRE(ProceduralImage::v1::Flame(image, { .width = 0 }));
	CHECK(image == clear);
	image.fill(Color{ 255 });
	REQUIRE(ProceduralImage::v1::Shockwave(image, { .radius = 0 }));
	CHECK(image == clear);
	image.fill(Color{ 255 });
	REQUIRE(ProceduralImage::v1::Shockwave(image, { .thickness = 0 }));
	CHECK(image == clear);
}

TEST_CASE("ProceduralImage.wisp_tapers_and_keeps_fine_strands_visible")
{
	using namespace ProceduralImage::v1;
	const DefaultRNG saved = GetDefaultRNG();
	Image veil{ 43, 97, Color{ 255, 0, 255 } };
	REQUIRE(Wisp(veil));
	CHECK(GetDefaultRNG() == saved);
	CHECK(std::ranges::all_of(veil, [](Color c) { return (c == Color{ c.a, c.a }); }));
	CHECK(std::ranges::any_of(veil, [](Color c) { return (c.a > 64); }));
	for (const int32 y : { 0, veil.height() - 1 })
	{
		CHECK(std::all_of(veil[y], veil[y] + veil.width(), [](Color c) { return (c == Color{ 0, 0 }); }));
	}

	// A narrow, sharply bending bundle must still cross the middle rows at icon sizes.
	const Image small = Wisp(8, { .width = 0.25, .curl = 1 });
	REQUIRE(small.size() == Size{ 8, 8 });
	for (int32 y = 2; y < 6; ++y)
	{
		CHECK(std::any_of(small[y], small[y] + small.width(), [](Color c) { return (c.a > 0); }));
	}
	CHECK(Wisp(32, { .width = 2, .curl = -1 }) == Wisp(32, { .width = 1, .curl = 0 }));
}

TEST_CASE("ProceduralImage.white_smoke_and_bent_flame")
{
	const Image cloud = ProceduralImage::v1::Smoke(33, { .density = 1, .roughness = 0, .softness = 0 });
	CHECK(cloud[16, 16] == Color{ 255 });
	CHECK(cloud[0, 0] == Color{ 0, 0 });
	CHECK(std::ranges::all_of(cloud, [](Color c) { return (c == Color{ c.a, c.a }); }));

	const Image flame = ProceduralImage::v1::Flame(65, { .width = 0.25, .bend = 1, .turbulence = 0 });
	CHECK(flame[48, 33].a > 200);
	CHECK(flame[20, 32].a == 0);
	CHECK(flame[20, 41].a > 200);
}

TEST_CASE("ProceduralImage.generators_match_individual_frames_and_sheets")
{
	using namespace ProceduralImage::v1;
	const DefaultRNG saved = GetDefaultRNG();
	const ColorGradient tint{ { 0, ColorF{ 0.4, 0.1, 1, 0.3 } }, { 1, ColorF{ 0.7, 1, 0.2, 0.8 } } };
	SECTION("Flame")
	{
		CheckGenerator<FlameGenerator>(FlameOptions{ .seed = 7, .phase = -0.037, .bend = -0.45,
			.stylization = 0.85, .gradient = tint }, FlameSheet, Flame);
	}
	SECTION("Smoke")
	{
		CheckGenerator<SmokeGenerator>(SmokeOptions{ .seed = 17, .phase = -0.037, .density = 1,
			.advection = 0.78, .gradient = tint }, SmokeSheet, Smoke);
	}
	CHECK(saved == GetDefaultRNG());
}

TEST_CASE("ProceduralImage.flame_width_style_and_reuse")
{
	using namespace ProceduralImage::v1;
	FlameGenerator fire;
	for (const int32 n : { 16, 32, 33, 64 })
	{
		const Image narrow = fire.generate(n, { .width = (1.0 / 32), .turbulence = 0 });
		CHECK(std::ranges::any_of(narrow, [](Color c) { return (c.a != 0); }));
	}
	const Image natural = fire.generate(64, { .stylization = 0 });
	CHECK(fire.generate(64, { .stylization = -1 }) == natural);
	const Image anime = fire.generate(64, { .stylization = 1 });
	CHECK(anime != natural);
	CHECK(fire.generate(64, { .stylization = 2 }) == anime);
	CHECK(fire.generate(64, { .seed = (42 + (uint64{ 1 } << 32)), .stylization = 1 }) != anime);
	CHECK(fire.generate(64, { .stylization = 1 }) == anime);
	Image large{ 257, 19, Color{ 255 } };
	REQUIRE(fire.generate(large, { .phase = -0.125, .width = 1, .bend = 1, .turbulence = 1 }));
	CHECK(std::ranges::all_of(large, [](Color c) { return ((c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a)); }));
	REQUIRE(fire.generate(large, { .width = 0 }));
	CHECK(large == Image{ large.size(), Color{ 0, 0 } });
	fire.release();
	CHECK(fire.generate(64, { .stylization = 0 }) == natural);
}

TEST_CASE("ProceduralImage.smoke_shape_mix_and_reuse")
{
	using namespace ProceduralImage::v1;
	SmokeGenerator smoke;
	const Image puff = smoke.generate(32);
	CHECK(smoke.generate(32, { .advection = -1 }) == puff);
	const Image swirl = smoke.generate(32, { .advection = 1 });
	const Image mix = smoke.generate(32, { .advection = 0.25 });
	CHECK(swirl != puff);
	CHECK(mix != puff);
	CHECK(mix != swirl);
	CHECK(smoke.generate(32, { .advection = 2 }) == swirl);
	CHECK(smoke.generate(32) == puff);
	const Image faded = smoke.generate(32, { .density = 0.4, .advection = 0.25 });
	CHECK(std::ranges::equal(faded, mix, [](Color a, Color b) { return (std::abs(2 * a.a - b.a) <= 1); }));
	Image large{ 19, 257, Color{ 255 } };
	REQUIRE(smoke.generate(large, { .phase = -0.415, .density = 1, .advection = 0.65 }));
	CHECK(std::ranges::all_of(large, [](Color c) { return (c == Color{ c.a, c.a }); }));
	REQUIRE(smoke.generate(large, { .density = 0, .advection = 1 }));
	CHECK(large == Image{ large.size(), Color{ 0, 0 } });
	CHECK(smoke.generate(32, { .roughness = 0 }) != puff);
	CHECK(smoke.generate(32, { .softness = 1 }) != puff);
	CHECK(smoke.generate(32, { .seed = (42 + (uint64{ 1 } << 32)) }) != puff);
	smoke.release();
	CHECK(smoke.generate(32) == puff);
}

TEST_CASE("ProceduralImage.shockwave_scales_to_a_rectangular_cell")
{
	Image ring{ 66, 38, Color{ 255 } };
	REQUIRE(ProceduralImage::v1::Shockwave(ring, { .radius = 0.5, .roughness = 0, .spray = 0 }));
	CHECK(ring[19, 33] == Color{ 0, 0 });
	CHECK(ring[19, 49].a > 200);
	CHECK(ring[28, 33].a > 200);
	CHECK(ring[19, 60] == Color{ 0, 0 });
}
