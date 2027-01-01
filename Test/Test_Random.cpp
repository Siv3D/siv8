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
# include <cmath>
# include <iterator>
# include <random>
# include <ranges>
# include <sstream>
# include "../Siv3D/src/ThirdParty/stduuid/uuid.h"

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

TEST_CASE("Choice.default_engine")
{
	const DefaultRNG savedDefault = GetDefaultRNG();
	const ScopeExit restore = [&]() { GetDefaultRNG() = savedDefault; };
	Reseed(uint64{ 12345 });
	DefaultRNG rng{ uint64{ 12345 } };

	Array<int32> values{ 10, 20, 30, 40 };
	const auto& readOnly = values;
	static_assert(std::same_as<decltype(Choice(values.begin(), values.end())), int32&>);
	static_assert(std::same_as<decltype(Choice(readOnly.begin(), readOnly.end())), const int32&>);
	static_assert(std::same_as<decltype(Choice(Array<int32>{ values })), int32>);

	CHECK(&Choice(values) == &Choice(values, rng));
	CHECK(&Choice(readOnly) == &Choice(readOnly, rng));
	CHECK(Choice(Array<int32>{ values }) == Choice(Array<int32>{ values }, rng));
	CHECK(Choice({ 1, 2, 3 }) == Choice({ 1, 2, 3 }, rng));
	CHECK(&Choice(values.begin(), values.end()) == &Choice(values.begin(), values.end(), rng));
	CHECK(GetDefaultRNG() == rng);
}

TEST_CASE("Shuffle.default_engine")
{
	const DefaultRNG savedDefault = GetDefaultRNG();
	const ScopeExit restore = [&]() { GetDefaultRNG() = savedDefault; };
	Reseed(uint64{ 12345 });
	DefaultRNG rng{ uint64{ 12345 } };

	Array<int32> actual{ 1, 2, 3, 4, 5, 6 };
	auto expected = actual;
	Shuffle(actual.begin(), actual.begin());
	Shuffle(actual.begin(), actual.begin() + 1);
	CHECK(actual == expected);
	CHECK(GetDefaultRNG() == rng);

	Shuffle(actual);
	Shuffle(expected, rng);
	CHECK(actual == expected);
	Shuffle(actual.begin() + 1, actual.end());
	Shuffle(expected.begin() + 1, expected.end(), rng);
	CHECK(actual == expected);
	CHECK(GetDefaultRNG() == rng);
}

TEST_CASE("UUIDValue.GenerateFromRNG")
{
	const DefaultRNG savedDefault = GetDefaultRNG();
	const ScopeExit restore = [&]() { GetDefaultRNG() = savedDefault; };
	constexpr uint64 seed = 12345;
	DefaultRNG rng{ seed };
	DefaultRNG reference{ seed };
	uuids::basic_uuid_random_generator legacy{ reference };

	Reseed(seed);
	for (int32 i = 0; i < 16; ++i)
	{
		const UUIDValue id = UUIDValue::GenerateFromRNG(rng);
		CHECK(uuids::uuid{ id.bytes() } == legacy());
		CHECK(rng == reference);
		CHECK(id.version() == UUIDValue::Version::Random);
		CHECK(id.variant() == UUIDValue::Variant::RFC);
		CHECK(UUIDValue::GenerateFromRNG() == id);
		CHECK(GetDefaultRNG() == rng);
	}
}

TEST_CASE("DiscreteSample.single_pass_iterator")
{
	std::mt19937_64 rng{ 12345 };
	DiscreteDistribution weights{ 0.0, 1.0, 0.0 };
	std::istringstream input{ "abc" };
	using Iterator = std::istreambuf_iterator<char>;

	CHECK(DiscreteSample(Iterator{ input }, Iterator{}, weights, rng) == 'b');
	CHECK(input.peek() == 'b');
}

TEST_CASE("DiscreteSample.forward_iterator_distance_check")
{
	std::mt19937_64 rng{ 12345 };
	DiscreteDistribution weights{ 1.0, 0.0, 0.0 };
	const int32 values[] = { 10, 20, 30 };
	int32 visits = 0;
	auto range = values | std::views::filter([&](int32) { ++visits; return true; });
	const auto first = range.begin();
	visits = 0;

	// Selecting the first element needs no traversal beyond the optional size check.
	CHECK(DiscreteSample(first, range.end(), weights, rng) == 10);
	CHECK(visits == (SIV3D_LIBRARY_BUILD_DEBUG ? 2 : 0));
}

TEST_CASE("RandomVec2.component_ranges")
{
	std::mt19937_64 rng{ 12345 };
	const std::pair narrow{ 1.0, std::nextafter(1.0, 2.0) };
	CHECK(RandomVec2(narrow, narrow, rng) == Vec2::One());
	CHECK(RandomVec2({ -2.0, -2.0 }, { 5.0, 5.0 }, rng) == Vec2{ -2.0, 5.0 });
	CHECK(RandomVec2(0.0, 0.0, rng) == Vec2::Zero());
}

TEST_CASE("RandomVec4.component_ranges")
{
	std::mt19937_64 rng{ 12345 };
	// Only the lower endpoint is representable in this half-open interval.
	const std::pair narrow{ 1.0, std::nextafter(1.0, 2.0) };
	for (int32 i = 0; i < 16; ++i)
	{
		REQUIRE(RandomVec4(narrow, narrow, narrow, narrow, rng) == Vec4::One());
		const Vec4 v = RandomVec4({ -3.0, -2.0 }, { 5.0, 5.0 }, { 1.0, 3.0 }, { 6.0, 8.0 }, rng);
		CHECK((-3.0 <= v.x && v.x < -2.0));
		CHECK(v.y == 5.0);
		CHECK((1.0 <= v.z && v.z < 3.0));
		CHECK((6.0 <= v.w && v.w < 8.0));
	}
	CHECK(RandomVec4(0.0, 0.0, 0.0, 0.0, rng) == Vec4::Zero());
}

TEST_CASE("RandomVec4.default_engine")
{
	const DefaultRNG savedDefault = GetDefaultRNG();
	const ScopeExit restore = [&]() { GetDefaultRNG() = savedDefault; };
	Reseed(uint64{ 89012 });
	DefaultRNG rng{ uint64{ 89012 } };

	// Upper bounds alone must sample the same ranges starting at zero.
	CHECK(RandomVec4(2.0, 0.0, 4.0, 8.0) == RandomVec4({ 0.0, 2.0 }, { 0.0, 0.0 }, { 0.0, 4.0 }, { 0.0, 8.0 }, rng));
	CHECK(RandomVec4({ 0.0, 1.0 }, { 0.0, 3.0 }, { 0.0, 5.0 }, { 0.0, 7.0 }) == RandomVec4(1.0, 3.0, 5.0, 7.0, rng));
	CHECK(GetDefaultRNG() == rng);
}
