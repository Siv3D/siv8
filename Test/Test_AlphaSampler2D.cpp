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
# include <Siv3D/AlphaSampler2D.hpp>
# include <random>
# include <utility>

TEST_CASE("AlphaSampler2D.empty_and_reset")
{
	DefaultRNG rng{ uint64{ 42 } };
	const DefaultRNG initial = rng;
	AlphaSampler2D sampler;
	CHECK(sampler.isEmpty());
	CHECK_FALSE(sampler.sample(rng));

	Image atlas{ 65, 32, Color{ 255 } };
	const auto cell = atlas(3, 4, 47, 19);
	cell.fill(Color{ 255, 0 });
	sampler.reset(cell);
	CHECK(sampler.isEmpty());
	CHECK_FALSE(sampler.sample(rng));
	CHECK(rng == initial);

	cell[18, 46] = Color{ 0, 1 };
	sampler.reset(cell);
	atlas.release();
	CHECK_FALSE(sampler.isEmpty());
	CHECK(sampler.sample(rng) == Point{ 46, 18 });

	AlphaSampler2D moved{ std::move(sampler) };
	CHECK(sampler.isEmpty());
	CHECK_FALSE(sampler.sample(rng));
	CHECK(moved.sample(rng) == Point{ 46, 18 });
	sampler = std::move(moved);
	CHECK(moved.isEmpty());
	CHECK_FALSE(moved.sample(rng));
	CHECK(sampler.sample(rng) == Point{ 46, 18 });

	sampler.reset(ImageView{});
	CHECK_FALSE(sampler.sample(rng));
}

TEST_CASE("AlphaSampler2D.reproducible_and_weighted")
{
	Image atlas{ 47, 9, Color{ 0, 255 } };
	const auto cell = atlas(2, 1, 33, 6);
	cell.fill(Color{ 0, 0 });
	cell[0, 0] = Color{ 0, 16 };
	cell[0, 19] = Color{ 255, 32 };
	cell[0, 20] = Color{ 0, 48 };
	cell[1, 6] = Color{ 0, 64 };
	cell[5, 32] = Color{ 0, 96 };
	const AlphaSampler2D sampler{ cell };

	// Compare against a dense cumulative sum in local row-major order.
	std::mt19937 rng{ 54321 }, reference{ 54321 };
	for (size_t i = 0; i < 2048; ++i)
	{
		uint64 ticket = Random(uint64{ 255 }, reference);
		Point expected{ -1, -1 };
		for (int32 y = 0; y < cell.height(); ++y)
		{
			for (int32 x = 0; x < cell.width(); ++x)
			{
				if (ticket < cell[y, x].a)
				{
					expected = Point{ x, y };
					break;
				}
				ticket -= cell[y, x].a;
			}
			if (0 <= expected.x)
			{
				break;
			}
		}
		REQUIRE(sampler.sample(rng) == expected);
	}
}

TEST_CASE("AlphaSampler2D.default_rng")
{
	const DefaultRNG saved = GetDefaultRNG();
	const ScopeExit restore = [&]() { GetDefaultRNG() = saved; };
	DefaultRNG rng = saved;
	const Image image{ 3, 29, Color{ 15, 90 } };
	const AlphaSampler2D sampler{ image };
	for (int32 i = 0; i < 64; ++i)
	{
		CHECK(sampler.sample() == sampler.sample(rng));
	}
	CHECK(rng == GetDefaultRNG());
}
