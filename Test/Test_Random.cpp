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

namespace
{
	template <class Type>
	concept AcceptsAnyRandomBound = requires(Type x) { Random(x); }
		|| requires(Type x, DefaultRNG& rng) { Random(x, rng); }
		|| requires(Type x) { Random(x, x); }
		|| requires(Type x, DefaultRNG& rng) { Random(x, x, rng); }
		|| requires(Type x) { RandomOpen(x, x); }
		|| requires(Type x, DefaultRNG& rng) { RandomOpen(x, x, rng); }
		|| requires(Type x) { RandomClosed(x, x); }
		|| requires(Type x, DefaultRNG& rng) { RandomClosed(x, x, rng); }
		|| requires(Type x) { RandomOpenClosed(x, x); }
		|| requires(Type x, DefaultRNG& rng) { RandomOpenClosed(x, x, rng); }
		|| requires(Type x) { RandomClosedOpen(x, x); }
		|| requires(Type x, DefaultRNG& rng) { RandomClosedOpen(x, x, rng); };

	template <class Type>
	concept HasUniformDistribution = requires { typename UniformDistribution<Type>; };

	template <class Type>
	concept HasUniformIntDistribution = requires { typename UniformIntDistribution<Type>; };

	static_assert(not AcceptsAnyRandomBound<bool>);
	static_assert(not HasUniformDistribution<bool>);
	static_assert(not HasUniformIntDistribution<bool>);
	static_assert(not HasUniformIntDistribution<double>);

	static_assert(std::same_as<UniformDistribution<int32>, UniformIntDistribution<>>);
	static_assert(std::same_as<UniformDistribution<float>, UniformRealDistribution<float>>);
	static_assert(std::same_as<decltype(Random(1.0f)), float>);
	static_assert(std::same_as<decltype(RandomBool()), bool>);
}

TEST_CASE("Random.numeric bounds")
{
	DefaultRNG rng{ uint64{ 12345 } };
	CHECK(Random(0, rng) == 0);
	CHECK(Random(U'a', U'a', rng) == U'a');
	CHECK(RandomOpen(1, 3, rng) == 2);
	CHECK(RandomClosed(2, 2, rng) == 2);
	CHECK(RandomOpenClosed(1, 2, rng) == 2);
	CHECK(RandomClosedOpen(2, 3, rng) == 2);

	const double value = Random(0.0, 1.0, rng);
	CHECK(0.0 <= value);
	CHECK(value < 1.0);
	CHECK_FALSE(RandomBool(0.0, rng));
	CHECK(RandomBool(1.0, rng));
}
