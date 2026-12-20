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
# include <Siv3D/ParticleImageLight.hpp>

namespace PI = s3d::ParticleImage;

TEST_CASE("ParticleImage.light_views_and_alpha")
{
	const auto check = [](const auto generate)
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
		CHECK(std::ranges::all_of(image, [](Color c)
		{
			return (c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a) && (c.a <= 128);
		}));
		cell.fill(marker);
		CHECK(std::ranges::all_of(atlas, [=](Color c) { return (c == marker); }));

		const auto rectangle = atlas(5, 7, 53, 23);
		Image expected{ rectangle.size(), Palette::Yellow };
		REQUIRE(generate(rectangle));
		REQUIRE(generate(MutableImageView{ expected }));
		CHECK(rectangle.cloned() == expected);
	};

	check([](auto dst) { return PI::Sparkle(dst, { .color = ColorF{ 1.0, 0.5 } }); });
	check([](auto dst) { return PI::Lightning(dst, { .color = ColorF{ 1.0, 0.5 }, .width = 3 }); });
	check([](auto dst) { return PI::Bubble(dst, { .color = ColorF{ 1.0, 0.5 } }); });
	check([](auto dst) { return PI::Shard(dst, { .color = ColorF{ 1.0, 0.5 } }); });
}

TEST_CASE("ParticleImage.sparkle_rays")
{
	const Image cross = PI::Sparkle(81);
	CHECK(cross[40, 40] == Palette::White);
	CHECK(cross[40, 62].a > cross[54, 57].a);
	const Image line = PI::Sparkle(81, { .rayPairs = 1 });
	CHECK(line[18, 40].a > line[40, 62].a);
	const Image rotated = PI::Sparkle(81, { .rayPairs = 1, .angle = 90_deg });
	CHECK(rotated[40, 62].a > rotated[18, 40].a);
	CHECK(PI::Sparkle(81, { .rayPairs = 0 }) == line);

	const Image glow = PI::Sparkle(81, { .width = 0 });
	const Image core = PI::Sparkle(81, { .width = 0, .glow = 0 });
	CHECK(glow[40, 62].a == glow[18, 40].a);
	CHECK(glow[40, 62].a > core[40, 62].a);
	const Image wide = PI::Sparkle(81, { .width = 2 });
	CHECK(wide[39, 62].a > cross[39, 62].a);
}

TEST_CASE("ParticleImage.bubble_film_and_reflection")
{
	const Image bubble = PI::Bubble(101);
	CHECK(bubble[50, 50].a < 32);
	CHECK(bubble[50, 95].a > 160);
	CHECK(bubble[50, 100] == Color{ 0, 0 });
	const Image rotated = PI::Bubble(101, { .angle = 180_deg });
	CHECK(rotated != bubble);
	const Image clear = PI::Bubble(101, { .color = Palette::White, .iridescence = 0 });
	CHECK(std::ranges::all_of(clear, [](Color c) { return (c.r == c.g) && (c.g == c.b); }));
	const Image rainbow = PI::Bubble(101, { .color = Palette::White, .iridescence = 1 });
	CHECK(std::ranges::any_of(rainbow, [](Color c) { return (c.r + 60 < c.b); }));
}

TEST_CASE("ParticleImage.shard_seed_and_width")
{
	const DefaultRNG saved = GetDefaultRNG();
	const Image crystal = PI::Shard(96, { .seed = 87 });
	CHECK(crystal == PI::Shard(96, { .seed = 87 }));
	CHECK(crystal != PI::Shard(96, { .seed = 88 }));
	CHECK(GetDefaultRNG() == saved);
	CHECK(crystal[48, 48].a == 255);
	CHECK(crystal[48, 8].a == 0);
	CHECK(PI::Shard(96, { .width = 0 }) == Image{ 96, Color{ 0, 0 } });
}

TEST_CASE("ParticleImage.lightning_fixed_endpoints_and_cycle")
{
	const auto bolt = PI::Lightning(101);
	REQUIRE(bolt);
	CHECK(bolt == PI::Lightning(101, { .phase = 1.0 }));
	CHECK(bolt != PI::Lightning(101, { .phase = 0.25 }));
	CHECK(bolt != PI::Lightning(101, { .seed = 88 }));
	CHECK(bolt != PI::Lightning(101, { .branches = 0 }));
	CHECK(PI::Lightning(48, { .width = 0 }) == Image{ 48, Color{ 0, 0 } });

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
