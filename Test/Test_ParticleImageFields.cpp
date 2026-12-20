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
# include <Siv3D/ParticleImage.hpp>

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
}

TEST_CASE("ParticleImage.repeatable_frames_and_palette")
{
	using namespace ParticleImage;
	SECTION("Smoke") { CheckField<SmokeOptions>(Smoke, Smoke); }
	SECTION("Wisp") { CheckField<WispOptions>(Wisp, Wisp); }
	SECTION("Flame") { CheckField<FlameOptions>(Flame, Flame); }
	SECTION("Shockwave") { CheckField<ShockwaveOptions>(Shockwave, Shockwave); }
}

TEST_CASE("ParticleImage.zero_size_controls_clear_the_destination")
{
	Image image{ 16, 9, Color{ 255 } };
	const Image clear{ 16, 9, Color{ 0, 0 } };
	REQUIRE(ParticleImage::Smoke(image, { .density = 0 }));
	CHECK(image == clear);
	image.fill(Color{ 255 });
	REQUIRE(ParticleImage::Wisp(image, { .width = 0 }));
	CHECK(image == clear);
	image.fill(Color{ 255 });
	REQUIRE(ParticleImage::Flame(image, { .width = 0 }));
	CHECK(image == clear);
	image.fill(Color{ 255 });
	REQUIRE(ParticleImage::Shockwave(image, { .radius = 0 }));
	CHECK(image == clear);
	image.fill(Color{ 255 });
	REQUIRE(ParticleImage::Shockwave(image, { .thickness = 0 }));
	CHECK(image == clear);
}

TEST_CASE("ParticleImage.wisp_tapers_and_keeps_fine_strands_visible")
{
	using namespace ParticleImage;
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

TEST_CASE("ParticleImage.white_smoke_and_bent_flame")
{
	const Image cloud = ParticleImage::Smoke(33, { .density = 1, .roughness = 0, .softness = 0 });
	CHECK(cloud[16, 16] == Color{ 255 });
	CHECK(cloud[0, 0] == Color{ 0, 0 });
	CHECK(std::ranges::all_of(cloud, [](Color c) { return (c == Color{ c.a, c.a }); }));

	const Image flame = ParticleImage::Flame(65, { .width = 0.25, .bend = 1, .turbulence = 0 });
	CHECK(flame[48, 33].a > 200);
	CHECK(flame[20, 32].a == 0);
	CHECK(flame[20, 41].a > 200);
}

TEST_CASE("ParticleImage.shockwave_scales_to_a_rectangular_cell")
{
	Image ring{ 66, 38, Color{ 255 } };
	REQUIRE(ParticleImage::Shockwave(ring, { .radius = 0.5, .roughness = 0, .spray = 0 }));
	CHECK(ring[19, 33] == Color{ 0, 0 });
	CHECK(ring[19, 49].a > 200);
	CHECK(ring[28, 33].a > 200);
	CHECK(ring[19, 60] == Color{ 0, 0 });
}
