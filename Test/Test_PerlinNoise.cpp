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

# include <Siv3D/PerlinNoise.hpp>
# include "Siv3DTestFramework.hpp"
# include <algorithm>
# include <array>
# include <cmath>
# include <iterator>
# include <type_traits>
# include <utility>
# include <vector>

using namespace s3d;

namespace
{
	template <class Float>
	constexpr double Tolerance = (std::is_same_v<Float, float> ? 1e-6 : 1e-12);

	static_assert(sizeof(PerlinNoise) == 512);
	static_assert(sizeof(PerlinNoiseF) == 512);
	static_assert(PerlinNoise{}.serialize() == PerlinNoiseF{}.serialize());
}

TEST_CASE("PerlinNoise.seed_and_state")
{
	const PerlinNoise seeded{ 54 };
	const auto state = seeded.serialize();
	CHECK(state.front() == 37);
	CHECK(state.back() == 116);
	CHECK(PerlinNoiseF{ 54 }.serialize() == state);

	DefaultRNG rng{ uint64{ 54 } };
	CHECK(PerlinNoise{ rng }.serialize() == state);

	PerlinNoise restored;
	restored.deserialize(state);
	CHECK(restored.serialize() == state);
	// Each axis crosses from the last lattice point to the start of the next period.
	CHECK(restored.noise(-0.375, 255.875, -0.625) == seeded.noise(-0.375, 255.875, -0.625));
}

TEMPLATE_TEST_CASE("PerlinNoise.reseed_updates_samples", "", float, double)
{
	using Float = TestType;
	using Noise = BasicPerlinNoise<Float>;
	constexpr uint64 seedA = 54;
	constexpr uint64 seedB = (seedA + (uint64{ 1 } << 32));
	const auto grid = [](const Noise& noise)
	{
		std::array<Float, 8> values{};
		noise.batchOctaveSum(values.begin(), 4, 2, -0.125, 255.875, 0.125, 0.25, { 3 }, [](Float n) { return n; });
		return values;
	};

	Noise noise{ seedA };
	const auto stateA = noise.serialize();
	const Float sampleA = noise.noise(-0.375, 255.875);
	const auto gridA = grid(noise);

	noise.reseed(seedB);
	const Noise freshB{ seedB };
	CHECK(noise.serialize() != stateA);
	CHECK(noise.serialize() == freshB.serialize());
	CHECK(noise.noise(-0.375, 255.875) != sampleA);
	CHECK(noise.noise(-0.375, 255.875) == freshB.noise(-0.375, 255.875));
	CHECK(grid(noise) != gridA);
	CHECK(grid(noise) == grid(freshB));

	noise.reseed(seedA);
	CHECK(noise.serialize() == stateA);
	CHECK(noise.noise(-0.375, 255.875) == sampleA);
	CHECK(grid(noise) == gridA);
}

TEMPLATE_TEST_CASE("PerlinNoise.slices_and_period", "", float, double)
{
	using Float = TestType;
	const BasicPerlinNoise<Float> noise{ 54 };
	constexpr Float x = -0.375, y = 255.875, z = -0.625;
	constexpr Float fixedY = static_cast<Float>(0.34567890123456789012);
	constexpr Float fixedZ = static_cast<Float>(0.12345678901234567890);

	CHECK(noise.noise(x) == Test::Approx(0.45730945135137036).epsilon(Tolerance<Float>));
	CHECK(noise.noise(x, y) == Test::Approx(0.35956653339680583).epsilon(Tolerance<Float>));
	CHECK(noise.noise(x, y, z) == Test::Approx(0.67284582609107702).epsilon(Tolerance<Float>));
	CHECK(std::abs(noise.noise(x) - noise.noise(x, fixedY, fixedZ)) <= Tolerance<Float>);
	CHECK(std::abs(noise.noise(x, y) - noise.noise(x, y, fixedZ)) <= Tolerance<Float>);

	CHECK(noise.noise(x + 256) == noise.noise(x));
	CHECK(noise.noise(x, y - 256) == noise.noise(x, y));
	CHECK(noise.noise(x, y, z + 256) == noise.noise(x, y, z));
	CHECK(noise.noise(-1, 255, 0) == 0);
	CHECK(noise.noise0_1(-1, 255, 0) == 0.5);
	for (const Float side : { Float{ 0 }, Float{ 2 } })
	{
		CHECK(std::abs(noise.noise(std::nextafter(Float{ 1 }, side), y) - noise.noise(1, y)) <= Tolerance<Float>);
	}
}

TEMPLATE_TEST_CASE("PerlinNoise.octave_sum_and_mean", "", float, double)
{
	using Float = TestType;
	const BasicPerlinNoise<Float> noise{ 54 };
	constexpr Float x = -0.375, y = 255.875, z = -0.625;
	constexpr typename BasicPerlinNoise<Float>::Parameters params{ 3, 0.25 };

	// Scale only the coordinates supplied by the caller.
	const auto check = [&](const auto... coords)
	{
		const Float sum = (noise.noise(coords...)
			+ Float{ 0.25 } * noise.noise((coords * 2)...)
			+ Float{ 0.0625 } * noise.noise((coords * 4)...));
		const Float mean = (sum / Float{ 1.3125 });
		const Float clamped = std::clamp((sum + 1) / 2, Float{ 0 }, Float{ 1 });
		CHECK(std::abs(noise.noise0_1(coords...) - (1 + noise.noise(coords...) / 1.04) / 2) <= Tolerance<Float>);
		CHECK(std::abs(noise.octaveSum(coords..., params) - sum) <= Tolerance<Float>);
		CHECK(std::abs(noise.octaveSumClamped0_1(coords..., params) - clamped) <= Tolerance<Float>);
		CHECK(std::abs(noise.octaveMean(coords..., params) - mean) <= Tolerance<Float>);
		CHECK(std::abs(noise.octaveMean0_1(coords..., params) - (1 + mean / 1.04) / 2) <= Tolerance<Float>);
		for (const int32 layers : { 0, -1 })
		{
			CHECK(noise.octaveSum(coords..., { layers }) == 0);
			CHECK(noise.octaveMean(coords..., { layers }) == 0);
			CHECK(noise.octaveSumClamped0_1(coords..., { layers }) == 0.5);
			CHECK(noise.octaveMean0_1(coords..., { layers }) == 0.5);
		}
	};
	check(x);
	check(x, y);
	check(x, y, z);
}

TEMPLATE_TEST_CASE("PerlinNoise.scaled_extrema_and_clamped_sum", "", float, double)
{
	using Float = TestType;
	using Vec = Vector3D<Float>;
	const BasicPerlinNoise<Float> noise;
	const auto identity = [](Float n) { return n; };
	for (const Vec p : { Vec{ 12.375, 187.5, 5.5 }, Vec{ 162.5, 241.5, 81.375 } })
	{
		const Float raw = noise.noise(p);
		REQUIRE(1 < std::abs(raw));
		const Float scaled = noise.noise0_1(p);
		CHECK(0 < scaled);
		CHECK(scaled < 1);
		CHECK(std::abs(scaled - (1 + raw / 1.04) / 2) <= Tolerance<Float>);
		CHECK(noise.octaveMean0_1(p, { 4, 0 }) == scaled);
		const Float endpoint = (raw < 0 ? Float{ 0 } : Float{ 1 });
		CHECK(noise.octaveSumClamped0_1(p, {}) == endpoint);

		Float value = 0;
		noise.batchOctaveSumClamped0_1(&value, 1, 1, p.x, p.y, 0, 0, p.z, {}, identity);
		CHECK(value == endpoint);
		noise.batchOctaveMean0_1(&value, 1, 1, p.x, p.y, 0, 0, p.z, { 4, 0 }, identity);
		CHECK(value == scaled);

		// A negative persistence can amplify the mean beyond the single-layer bound.
		constexpr typename BasicPerlinNoise<Float>::Parameters alternating{ 2, -0.875 };
		REQUIRE(1.04 < std::abs(noise.octaveMean(p, alternating)));
		CHECK(noise.octaveMean0_1(p, alternating) == endpoint);
		noise.batchOctaveMean0_1(&value, 1, 1, p.x, p.y, 0, 0, p.z, alternating, [](Float n) { return n + 2; });
		CHECK(value == endpoint + 2);
	}

	// All three points would map to 1 if the peak were clipped.
	std::array<Float, 3> ridge{};
	noise.batchNoise0_1(ridge.begin(), Size{ 3, 1 }, 12.125, 187.5, 0.125, 0, 5.5, identity);
	CHECK(ridge[0] < ridge[1]);
	CHECK(ridge[1] < ridge[2]);
	CHECK(ridge[2] == noise.noise0_1(12.375, 187.5, 5.5));

	const BasicPerlinNoise<Float> seeded{ 10 };
	constexpr Vector2D<Float> point{ 169.5, 49.5 };
	REQUIRE(1 < seeded.noise(point));
	CHECK(std::abs(seeded.noise0_1(point) - (1 + seeded.noise(point) / 1.04) / 2) <= Tolerance<Float>);
	Float height = 0;
	seeded.batchNoise0_1(&height, 1, 1, point.x, point.y, 0, 0, identity);
	CHECK(std::abs(height - seeded.noise0_1(point)) <= Tolerance<Float>);
}

TEMPLATE_TEST_CASE("PerlinNoise.batch_matches_scalar_in_row_order", "", float, double)
{
	using Float = TestType;
	const BasicPerlinNoise<Float> noise{ 54 };
	constexpr Size size{ 19, 3 };
	constexpr Float x = -0.125, y = 255.875;
	const auto checkSlice = [&](const Float dx, const Float dy, const int32 layers, const auto... z)
	{
		CAPTURE(dx, dy, layers, sizeof...(z));
		const typename BasicPerlinNoise<Float>::Parameters params{ layers, 0.625 };
		std::vector<std::pair<size_t, Float>> values;
		const auto out = std::back_inserter(values);
		size_t calls = 0;
		const auto convert = [&](const Float value) { return std::pair{ calls++, value }; };
		const auto compare = [&](const char* method, const auto sample)
		{
			CAPTURE(method);
			REQUIRE(values.size() == size.area<size_t>());
			REQUIRE(calls == values.size());
			for (size_t i = 0; i < values.size(); ++i)
			{
				const Float a = (x + static_cast<Float>(i % size.x) * dx);
				const Float b = (y + static_cast<Float>(i / size.x) * dy);
				REQUIRE(values[i].first == i);
				REQUIRE(values[i].second == Test::Approx(sample(a, b)).epsilon(Tolerance<Float>));
			}
			values.clear();
			calls = 0;
		};

		noise.batchNoise(out, size, x, y, dx, dy, z..., convert);
		compare("noise", [&](Float a, Float b) { return noise.noise(a, b, z...); });
		noise.batchNoise0_1(out, size.x, size.y, x, y, dx, dy, z..., convert);
		compare("noise0_1", [&](Float a, Float b) { return noise.noise0_1(a, b, z...); });
		noise.batchOctaveSum(out, size, x, y, dx, dy, z..., params, convert);
		compare("octaveSum", [&](Float a, Float b) { return noise.octaveSum(a, b, z..., params); });
		noise.batchOctaveSumClamped0_1(out, size.x, size.y, x, y, dx, dy, z..., params, convert);
		compare("octaveSumClamped0_1", [&](Float a, Float b) { return noise.octaveSumClamped0_1(a, b, z..., params); });
		noise.batchOctaveMean(out, size, x, y, dx, dy, z..., params, convert);
		compare("octaveMean", [&](Float a, Float b) { return noise.octaveMean(a, b, z..., params); });
		noise.batchOctaveMean0_1(out, size.x, size.y, x, y, dx, dy, z..., params, convert);
		compare("octaveMean0_1", [&](Float a, Float b) { return noise.octaveMean0_1(a, b, z..., params); });
	};

	for (const int32 layers : { -1, 0, 1, 4 })
	{
		checkSlice(0.0625, 0.125, layers);
		checkSlice(-0.125, -0.25, layers, Float{ -0.625 });
	}
	checkSlice(static_cast<Float>(-0.033), static_cast<Float>(0.1), 4);
	checkSlice(0, 0, 3);
	checkSlice(1.25, static_cast<Float>(-0.1), 3, Float{ 1.5 });
}

TEST_CASE("PerlinNoise.empty_batch")
{
	const PerlinNoise noise;
	std::vector<double> values;
	int32 calls = 0;
	const auto convert = [&](double x) { ++calls; return x; };
	noise.batchNoise(std::back_inserter(values), 0, 2, 0, 0, 1, 1, convert);
	noise.batchOctaveMean0_1(std::back_inserter(values), Size{ 3, -1 }, 0, 0, 1, 1, 1, { 3 }, convert);
	CHECK(calls == 0);
	CHECK(values.empty());
}
