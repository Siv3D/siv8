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
# include "ThirdParty/nanobench/nanobench.h"
# include <random>

TEST_CASE("PRNG.PCG64.integer_seed")
{
	DefaultRNG literal{ 12345 };
	DefaultRNG typed{ uint64{ 12345 } };
	DefaultRNG reseeded{ 42 };
	reseeded.seed(12345);

	for (int32 i = 0; i < 8; ++i)
	{
		const uint64 expected = typed();
		CHECK(literal() == expected);
		CHECK(reseeded() == expected);
	}
}

TEST_CASE("PRNG.PCG64.copy_and_restore")
{
	DefaultRNG source{ uint64{ 42 } };
	source();
	const auto state = source.serialize();
	DefaultRNG copy{ source };
	CHECK(source.serialize() == state);

	const DefaultRNG& constSource = source;
	DefaultRNG constCopy{ constSource };
	DefaultRNG restored{ state };
	CHECK(source.serialize() == state);

	for (int32 i = 0; i < 8; ++i)
	{
		const uint64 expected = source();
		CHECK(copy() == expected);
		CHECK(constCopy() == expected);
		CHECK(restored() == expected);
	}
}

TEST_CASE("PRNG.PCG64.seed_sequence")
{
	std::seed_seq seeds{ 1, 2, 3, 4 };
	DefaultRNG rng{ seeds };
	DefaultRNG reseeded{ 42 };
	reseeded.seed(seeds);
	CHECK(rng == reseeded);
}

TEST_CASE("PRNG.Benchmark", "[.benchmark]")
{
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;
	const ScopedLogSilencer logSilencer;
	const DefaultRNG savedDefault = GetDefaultRNG();
	const ScopeExit restore = [&]() { GetDefaultRNG() = savedDefault; };

	{
		HardwareRNG hardwareRNG{};
		std::mt19937_64 stdMT;
		PRNG::SplitMix64 splitMix;
		PRNG::Xoshiro256PlusPlus xoshiro;
		PRNG::PCG64 pcg;

		Bench{}.title("rng()").run("HardwareRNG", [&]()
			{
				auto r = hardwareRNG();
				doNotOptimizeAway(r);
			});

		Bench{}.title("rng()").run("std::mt19937_64", [&]()
			{
				auto r = stdMT();
				doNotOptimizeAway(r);
			});

		Bench{}.title("rng()").run("PRNG::SplitMix64", [&]()
			{
				auto r = splitMix();
				doNotOptimizeAway(r);
			});

		Bench{}.title("rng()").run("PRNG::Xoshiro256PlusPlus", [&]()
			{
				auto r = xoshiro();
				doNotOptimizeAway(r);
			});

		Bench{}.title("rng()").run("PRNG::PCG64", [&]()
			{
				auto r = pcg();
				doNotOptimizeAway(r);
			});

		Bench{}.title("rng()").run("GetDefaultRNG()", [&]()
			{
				auto r = GetDefaultRNG()();
				doNotOptimizeAway(r);
			});
	}
}
