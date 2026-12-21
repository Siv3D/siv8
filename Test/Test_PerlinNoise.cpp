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
# include <tuple>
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
	CHECK(restored.noiseWithGradient(-0.375, 255.875, -0.625).gradient == seeded.noiseWithGradient(-0.375, 255.875, -0.625).gradient);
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
	const auto gradientA = noise.noiseWithGradient(-0.375, 255.875).gradient;
	const auto gridA = grid(noise);

	noise.reseed(seedB);
	const Noise freshB{ seedB };
	CHECK(noise.serialize() != stateA);
	CHECK(noise.serialize() == freshB.serialize());
	CHECK(noise.noise(-0.375, 255.875) != sampleA);
	CHECK(noise.noise(-0.375, 255.875) == freshB.noise(-0.375, 255.875));
	CHECK(noise.noiseWithGradient(-0.375, 255.875).gradient != gradientA);
	CHECK(noise.noiseWithGradient(-0.375, 255.875).gradient == freshB.noiseWithGradient(-0.375, 255.875).gradient);
	CHECK(grid(noise) != gridA);
	CHECK(grid(noise) == grid(freshB));

	noise.reseed(seedA);
	CHECK(noise.serialize() == stateA);
	CHECK(noise.noise(-0.375, 255.875) == sampleA);
	CHECK(noise.noiseWithGradient(-0.375, 255.875).gradient == gradientA);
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
	CHECK(noise.noiseWithGradient(x + 256).gradient == noise.noiseWithGradient(x).gradient);
	CHECK(noise.noiseWithGradient(x, y - 256).gradient == noise.noiseWithGradient(x, y).gradient);
	CHECK(noise.noiseWithGradient(x, y, z + 256).gradient == noise.noiseWithGradient(x, y, z).gradient);
	CHECK(noise.noise(-1, 255, 0) == 0);
	CHECK(noise.noiseWithGradient(-1, 255, 0).gradient.lengthSq() == 2);
	CHECK(noise.noise0_1(-1, 255, 0) == 0.5);
	for (const Float side : { Float{ 0 }, Float{ 2 } })
	{
		CHECK(std::abs(noise.noise(std::nextafter(Float{ 1 }, side), y) - noise.noise(1, y)) <= Tolerance<Float>);
	}
}

TEMPLATE_TEST_CASE("PerlinNoise.curl2D", "", float, double)
{
	using Noise = BasicPerlinNoise<TestType>;
	using Vector = Vector2D<TestType>;
	constexpr typename Noise::Sample2D flat{ 0, { 3, 4 } };
	constexpr typename Noise::Sample3D slice{ 0, { 3, 4, 7 } };
	static_assert(flat.curl2D() == Vector{ -4, 3 });
	static_assert(slice.curl2D() == flat.curl2D());
	static_assert(typename Noise::Sample3D{ 0, { 0, 0, 5 } }.curl2D().isZero());

	const Noise noise{ 42 };
	const auto flow = [](const auto& s) { return s.curl2D(); };
	Vector v;
	noise.batchNoiseWithGradient(&v, 1, 1, 0.25, 0.5, 1, 1, flow);
	CHECK(v == noise.noiseWithGradient(0.25, 0.5).gradient.rotated90());
	noise.batchNoiseWithGradient(&v, 1, 1, 0.25, 0.5, 1, 1, 0.75, flow);
	CHECK(v == noise.noiseWithGradient(0.25, 0.5, 0.75).gradient.xy().rotated90());
}

TEMPLATE_TEST_CASE("PerlinNoise.gradients_match_central_differences", "", float, double)
{
	using Float = TestType;
	using Noise = BasicPerlinNoise<Float>;
	const Noise noise{ 54 };
	// Use the existing value-only path in double precision even for float samples.
	const PerlinNoise reference{ 54 };
	constexpr double h = (1.0 / 1048576);
	constexpr double tolerance = (std::is_same_v<Float, float> ? 1e-5 : 1e-8);
	const auto check = [&](const auto... coords)
	{
		const std::array<double, sizeof...(coords)> p{ coords... };
		const auto verify = [&](const char* method, const auto sample, const auto evaluate)
		{
			CAPTURE(method, p);
			CHECK(sample.value == Test::Approx(std::apply(evaluate, p)).epsilon(Tolerance<Float>));
			for (size_t axis = 0; axis < p.size(); ++axis)
			{
				CAPTURE(axis);
				auto a = p, b = p;
				a[axis] -= h;
				b[axis] += h;
				const double derivative = ((std::apply(evaluate, b) - std::apply(evaluate, a)) / (2 * h));
				if constexpr (sizeof...(coords) == 1)
				{
					CHECK(std::abs(sample.gradient - derivative) < tolerance);
				}
				else
				{
					CHECK(std::abs(sample.gradient.elem(axis) - derivative) < tolerance);
				}
			}
		};
		verify("noise", noise.noiseWithGradient(coords...), [&](auto... q) { return reference.noise(q...); });
		verify("noise0_1", noise.noise0_1WithGradient(coords...), [&](auto... q) { return reference.noise0_1(q...); });
		verify("octaveSum", noise.octaveSumWithGradient(coords..., { 4, 0.625 }), [&](auto... q) { return reference.octaveSum(q..., { 4, 0.625 }); });
		verify("octaveMean", noise.octaveMeanWithGradient(coords..., { 4, 0.625 }), [&](auto... q) { return reference.octaveMean(q..., { 4, 0.625 }); });
		verify("octaveMean0_1", noise.octaveMean0_1WithGradient(coords..., { 4, 0.625 }), [&](auto... q) { return reference.octaveMean0_1(q..., { 4, 0.625 }); });
	};
	constexpr Float x = -0.375, y = 255.875, z = -0.625;
	check(x);
	check(x, y);
	check(x, y, z);
	check(Float{ -1 }, Float{ 255 }, Float{ 0 });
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
			const auto sumSample = noise.octaveSumWithGradient(coords..., { layers });
			const auto meanSample = noise.octaveMeanWithGradient(coords..., { layers });
			const auto scaledSample = noise.octaveMean0_1WithGradient(coords..., { layers });
			const decltype(sumSample.gradient) zero{};
			CHECK(sumSample.value == 0);
			CHECK(sumSample.gradient == zero);
			CHECK(meanSample.value == 0);
			CHECK(meanSample.gradient == zero);
			CHECK(scaledSample.value == 0.5);
			CHECK(scaledSample.gradient == zero);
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
		const auto peak = noise.noise0_1WithGradient(p);
		CHECK(peak.value == scaled);
		CHECK(peak.gradient.distanceFrom(noise.noiseWithGradient(p).gradient * static_cast<Float>(0.5 / 1.04)) <= Tolerance<Float>);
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
		const auto saturated = noise.octaveMean0_1WithGradient(p, alternating);
		CHECK(saturated.value == endpoint);
		CHECK(saturated.gradient.isZero());
		typename BasicPerlinNoise<Float>::Sample3D sample{};
		noise.batchOctaveMean0_1WithGradient(&sample, 1, 1, p.x, p.y, 0, 0, p.z, alternating, [](auto s) { return s; });
		CHECK(sample.value == endpoint);
		CHECK(sample.gradient.isZero());
		noise.batchOctaveMean0_1(&value, 1, 1, p.x, p.y, 0, 0, p.z, alternating, [](Float n) { return n + 2; });
		CHECK(value == endpoint + 2);
	}

	// Here the layer values are 0.5 and 0.0, so the mean reaches the mapping boundary of 1.04.
	const auto boundary = noise.octaveMean0_1WithGradient(1.5, 0, 0, { 2, static_cast<Float>(-27.0 / 52.0) });
	CHECK(boundary.value == 1);
	CHECK(boundary.gradient.isZero());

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

namespace
{
	// Keep the optional Z coordinate on a function template. MSVC can fail to
	// compile nested lambdas that capture a generic lambda's parameter pack.
	template <class Float, class... Z>
	void CheckBatchSlice(const BasicPerlinNoise<Float>& noise, const Float dx, const Float dy, const int32 layers, const Z... z)
	{
		constexpr Size size{ 19, 3 };
		constexpr Float x = -0.125, y = 255.875;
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
	}

	template <class Float, class... Z>
	void CheckGradientSlice(const BasicPerlinNoise<Float>& noise, const Float dx, const Float dy, const int32 layers, const Z... z)
	{
		using Noise = BasicPerlinNoise<Float>;
		constexpr Size size{ 7, 2 };
		constexpr Float x = -0.125, y = 255.875;
		CAPTURE(dx, dy, layers, sizeof...(z));
		using Sample = std::conditional_t<sizeof...(z) == 0, typename Noise::Sample2D, typename Noise::Sample3D>;
		using Vec = decltype(Sample::gradient);
		const typename Noise::Parameters params{ layers, 0.625 };
		std::vector<std::pair<Float, Vec>> values;
		const auto out = std::back_inserter(values);
		const auto convert = [](const Sample& s) { return std::pair{ s.value, s.gradient }; };
		const auto compare = [&](const char* method, const auto sample)
		{
			CAPTURE(method);
			REQUIRE(values.size() == size.area<size_t>());
			for (size_t i = 0; i < values.size(); ++i)
			{
				CAPTURE(i);
				const Vec p{ x + static_cast<Float>(i % size.x) * dx, y + static_cast<Float>(i / size.x) * dy, z... };
				const auto expected = sample(p);
				REQUIRE(values[i].first == Test::Approx(expected.value).epsilon(Tolerance<Float>));
				REQUIRE(values[i].second.distanceFrom(expected.gradient) <= Tolerance<Float>);
			}
			values.clear();
		};
		noise.batchNoiseWithGradient(out, size, x, y, dx, dy, z..., convert);
		compare("noise", [&](Vec p) { return noise.noiseWithGradient(p); });
		noise.batchNoise0_1WithGradient(out, size.x, size.y, x, y, dx, dy, z..., convert);
		compare("noise0_1", [&](Vec p) { return noise.noise0_1WithGradient(p); });
		noise.batchOctaveSumWithGradient(out, size, x, y, dx, dy, z..., params, convert);
		compare("octaveSum", [&](Vec p) { return noise.octaveSumWithGradient(p, params); });
		noise.batchOctaveMeanWithGradient(out, size.x, size.y, x, y, dx, dy, z..., params, convert);
		compare("octaveMean", [&](Vec p) { return noise.octaveMeanWithGradient(p, params); });
		noise.batchOctaveMean0_1WithGradient(out, size, x, y, dx, dy, z..., params, convert);
		compare("octaveMean0_1", [&](Vec p) { return noise.octaveMean0_1WithGradient(p, params); });
	}
}

TEMPLATE_TEST_CASE("PerlinNoise.batch_matches_scalar_in_row_order", "", float, double)
{
	using Float = TestType;
	const BasicPerlinNoise<Float> noise{ 54 };
	for (const int32 layers : { -1, 0, 1, 4 })
	{
		CheckBatchSlice<Float>(noise, 0.0625, 0.125, layers);
		CheckBatchSlice<Float>(noise, -0.125, -0.25, layers, Float{ -0.625 });
	}
	CheckBatchSlice<Float>(noise, static_cast<Float>(-0.033), static_cast<Float>(0.1), 4);
	CheckBatchSlice<Float>(noise, 0, 0, 3);
	CheckBatchSlice<Float>(noise, 1.25, static_cast<Float>(-0.1), 3, Float{ 1.5 });
}

TEMPLATE_TEST_CASE("PerlinNoise.batch_gradients_match_scalar_in_input_coordinates", "", float, double)
{
	using Float = TestType;
	const BasicPerlinNoise<Float> noise{ 54 };
	CheckGradientSlice<Float>(noise, 0.0625, 0.125, 4);
	CheckGradientSlice<Float>(noise, -0.125, -0.25, 4, Float{ -0.625 });
	CheckGradientSlice<Float>(noise, 0, 0, 3);
	CheckGradientSlice<Float>(noise, 1.25, 0, 0, Float{ 1.5 });
}

TEST_CASE("PerlinNoise.empty_batch")
{
	const PerlinNoise noise;
	std::vector<double> values;
	int32 calls = 0;
	const auto convert = [&](double x) { ++calls; return x; };
	noise.batchNoise(std::back_inserter(values), 0, 2, 0, 0, 1, 1, convert);
	noise.batchOctaveMean0_1(std::back_inserter(values), Size{ 3, -1 }, 0, 0, 1, 1, 1, { 3 }, convert);
	noise.batchNoiseWithGradient(std::back_inserter(values), 0, 2, 0, 0, 1, 1, [&](auto s) { return convert(s.value); });
	noise.batchOctaveMean0_1WithGradient(std::back_inserter(values), Size{ 3, -1 }, 0, 0, 1, 1, 1, { 3 }, [&](auto s) { return convert(s.value); });
	CHECK(calls == 0);
	CHECK(values.empty());
}
