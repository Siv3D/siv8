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
# include <Siv3D/ParticleImageShapes.hpp>

namespace PI = s3d::ParticleImage;

namespace
{
	int64 Coverage(const Image& image)
	{
		int64 sum = 0;
		for (const Color c : image)
		{
			sum += c.a;
		}
		return sum;
	}
}

TEST_CASE("ParticleImage.shape_masks_and_views")
{
	const auto check = [](const auto generate)
	{
		CHECK_FALSE(generate(-1));
		CHECK_FALSE(generate(0));
		CHECK_FALSE(generate(Image::MaxWidth + 1));
		CHECK_FALSE(generate(MutableImageView{}));
		CHECK(generate(1).size() == Size{ 1, 1 });

		const Color marker{ 123, 45, 67 };
		Image atlas{ 111, 97, marker };
		const auto tile = atlas(9, 6, 79);
		REQUIRE(generate(tile));
		const Image image = generate(79);
		CHECK(tile.cloned() == image);
		CHECK(image[0, 0] == Color{ 0, 0 });
		CHECK(std::ranges::all_of(image, [](Color c) { return (c == Color{ c.a, c.a }); }));
		CHECK(std::ranges::any_of(image, [](Color c) { return (0 < c.a) && (c.a < 255); }));
		CHECK(std::ranges::any_of(image, [](Color c) { return (c.a == 255); }));
		tile.fill(marker);
		const auto strip = atlas(10, 5, 86, 37);
		REQUIRE(generate(strip));
		CHECK(std::ranges::count(atlas, marker) == (atlas.size().area() - strip.size().area()));
		const auto bounds = ImageProcessing::AlphaBounds(strip);
		REQUIRE(bounds);
		CHECK(bounds->h > 16);
		CHECK(bounds->h < strip.height());
	};
	const DefaultRNG saved = GetDefaultRNG();
	check([](auto dst) { return PI::Star(dst, { .roughness = 0.8, .seed = 8 }); });
	check([](auto dst) { return PI::Petal(dst); });
	check([](auto dst) { return PI::Leaf(dst, { .roughness = 0.55 }); });
	check([](auto dst) { return PI::Feather(dst); });
	check([](auto dst) { return PI::Ink(dst); });
	check([](auto dst) { return PI::Blob(dst); });
	check([](auto dst) { return PI::Dust(dst, { .count = 1024, .grainSize = 0.1, .spread = 0.85 }); });
	CHECK(saved == GetDefaultRNG());
}

TEST_CASE("ParticleImage.star_curvature")
{
	const PI::StarOptions straight{ .bulge = 0, .tipRoundness = 0, .valleyRoundness = 0 };
	const Image star = PI::Star(128, straight);
	CHECK(star[13, 64].a == 255);
	CHECK(star[64, 64].a == 255);
	PI::StarOptions options = straight;
	options.bulge = -1;
	CHECK(Coverage(PI::Star(128, options)) < Coverage(star));
	options.bulge = 1;
	CHECK(Coverage(star) < Coverage(PI::Star(128, options)));
	options = straight;
	options.tipRoundness = 1;
	CHECK(PI::Star(128, options)[13, 64].a == 0);
	options = straight;
	options.valleyRoundness = 1;
	CHECK(Coverage(star) < Coverage(PI::Star(128, options)));
	CHECK(PI::Star(96, { .points = 1, .innerRadius = 0 }) == PI::Star(96, { .points = 3, .innerRadius = 0.05 }));
	CHECK(PI::Star(96, { .points = 48 }) == PI::Star(96, { .points = 32 }));
	CHECK(PI::Star(96, { .seed = 3 }) == PI::Star(96, { .seed = 4 }));
	CHECK(PI::Star(96, { .roughness = 1, .seed = 3 }) != PI::Star(96, { .roughness = 1, .seed = 4 }));
}

TEST_CASE("ParticleImage.petal_leaf_and_feather")
{
	const Image empty{ 48, Color{ 0, 0 } };
	CHECK(PI::Petal(48, { .width = 0 }) == empty);
	CHECK(PI::Leaf(48, { .width = -1, .roughness = 1 }) == empty);
	CHECK(PI::Feather(48, { .width = 0 }) == empty);
	const Image petal = PI::Petal(128, { .bend = 0, .notch = 1 });
	CHECK(petal[22, 64].a == 0);
	CHECK(petal[22, 85].a == 255);
	CHECK(PI::Petal(128, { .bend = 0, .notch = 0 })[22, 64].a == 255);
	CHECK(PI::Leaf(128, { .bend = 1 })[20, 80].a == 255);
	CHECK(PI::Leaf(128, { .bend = -1 })[20, 80].a == 0);
	const Image smooth = PI::Feather(128, { .bend = 0, .splits = 0 });
	CHECK(smooth[110, 64].a > 0);
	CHECK(Coverage(PI::Feather(128, { .bend = 0, .splits = 12 })) < Coverage(smooth));
	CHECK(PI::Feather(128, { .seed = 17 }) != PI::Feather(128, { .seed = 42 }));
}

TEST_CASE("ParticleImage.ink_spread")
{
	const Image ink = PI::Ink(128, { .spikes = 8, .spread = 1, .seed = 123 });
	CHECK(ink[64, 64] == Palette::White);
	CHECK(ImageProcessing::FindContours(ink).size() >= 3);
	CHECK(ink == PI::Ink(128, { .spikes = 8, .spread = 3, .seed = 123 }));
	CHECK(ink != PI::Ink(128, { .spikes = 8, .spread = 1, .seed = 124 }));
	CHECK(Coverage(ink) < Coverage(PI::Ink(128, { .spikes = 8, .spread = 0, .seed = 123 })));
}

TEST_CASE("ParticleImage.ink_spray_direction_at_small_sizes")
{
	// Outside the central pool, evenly spaced jets would cancel in the mean direction.
	const auto spray = [](const int32 size)
	{
		const Image ink = PI::Ink(size, { .spikes = 17, .spread = 0.57 });
		REQUIRE(ink.size() == Size{ size, size });
		CHECK(std::ranges::all_of(ink, [](Color c) { return (c == Color{ c.a, c.a }); }));
		Vec2 direction = Vec2::Zero();
		double weight = 0;
		for (int32 y = 0; y < size; ++y)
		{
			for (int32 x = 0; x < size; ++x)
			{
				const Vec2 offset{ x + 0.5 - size * 0.5, y + 0.5 - size * 0.5 };
				const double radius = offset.length();
				if (radius >= (0.27 * size))
				{
					const double alpha = ink[y, x].a;
					direction += offset * (alpha / radius);
					weight += alpha;
				}
			}
		}
		REQUIRE(weight > 0);
		return (direction / weight);
	};
	const Vec2 large = spray(160);
	const Vec2 small = spray(32);
	CHECK(large.length() > 0.2);
	CHECK(small.distanceFrom(large) < 0.15);
}

TEST_CASE("ParticleImage.blob_contour")
{
	const Image circle = PI::Blob(128, { .irregularity = 0 });
	CHECK(circle == PI::Blob(128, { .lobes = 2, .irregularity = -1, .seed = 13 }));
	CHECK(PI::Blob(128, { .lobes = 1 }) == PI::Blob(128, { .lobes = 2 }));
	CHECK(PI::Blob(128, { .seed = 7 }) != PI::Blob(128, { .seed = 8 }));
	const Image blob = PI::Blob(128, { .lobes = 12, .irregularity = 1 });
	CHECK(blob == PI::Blob(128, { .lobes = 13, .irregularity = 2 }));
	CHECK(blob != PI::Blob(128, { .lobes = 3, .irregularity = 1 }));
	CHECK(Coverage(blob) < Coverage(circle));
	CHECK(blob[64, 64] == Palette::White);
	CHECK(ImageProcessing::FindContours(blob).size() == 1);
}

TEST_CASE("ParticleImage.dust_density_and_small_grains")
{
	const Image empty{ 48, Color{ 0, 0 } };
	CHECK(PI::Dust(48, { .count = 0 }) == empty);
	CHECK(PI::Dust(48, { .grainSize = 0 }) == empty);
	CHECK(PI::Dust(48, { .count = 2049, .grainSize = 0.2, .spread = 2 })
		== PI::Dust(48, { .count = 2048, .grainSize = 0.12 }));

	const Image dust = PI::Dust(128);
	CHECK(dust != PI::Dust(128, { .seed = 1 }));
	CHECK(Coverage(dust) > Coverage(PI::Dust(128, { .count = 32 })));
	CHECK(Coverage(dust) > Coverage(PI::Dust(128, { .grainSize = 0.018 })));
	CHECK(Coverage(dust(32, 32, 64).cloned()) * 2 > Coverage(dust));
	const Image centered = PI::Dust(128, { .spread = 0 });
	const auto bounds = ImageProcessing::AlphaBounds(centered);
	REQUIRE(bounds);
	CHECK(bounds->w <= 6);
	CHECK(bounds->h <= 6);

	// Even a grain split over four pixels retains its integrated opacity to one alpha unit.
	const PI::DustOptions one{ .count = 1, .grainSize = 0.05, .spread = 0 };
	const Image small = PI::Dust(16, one);
	CHECK(Coverage(small) > 0);
	CHECK(std::abs(Coverage(small) * 64 - Coverage(PI::Dust(128, one))) <= 64);
	CHECK(Coverage(PI::Dust(1)) > 0);
}
