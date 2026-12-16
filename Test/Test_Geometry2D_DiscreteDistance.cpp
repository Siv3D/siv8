//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <cmath>
# include <random>

namespace
{
	LineString MakeRandomPath(std::mt19937& rng, const size_t count)
	{
		LineString path(count);
		for (auto& p : path)
		{
			p = Vec2{ (rng() % 1024) * 0.125, (rng() % 1024) * 0.125 };
		}
		return path;
	}

	// Full table with an extra border, using Euclidean distances directly.
	double ReferenceFrechetDistance(const LineString& a, const LineString& b)
	{
		Grid<double> table{ (b.size() + 1), (a.size() + 1), Math::Inf };
		table[0][0] = 0.0;
		for (size_t i = 1; i <= a.size(); ++i)
		{
			for (size_t j = 1; j <= b.size(); ++j)
			{
				const Vec2 delta = (a[i - 1] - b[j - 1]);
				const double previous = Min(table[i - 1][j], table[i][j - 1], table[i - 1][j - 1]);
				table[i][j] = Max(previous, std::hypot(delta.x, delta.y));
			}
		}
		return table[a.size()][b.size()];
	}

	double ReferenceHausdorffDistance(const LineString& a, const LineString& b)
	{
		double result = 0.0;
		for (const Vec2 p : a)
		{
			double nearest = Math::Inf;
			for (const Vec2 q : b)
			{
				nearest = Min(nearest, std::hypot(p.x - q.x, p.y - q.y));
			}
			result = Max(result, nearest);
		}
		return result;
	}
}

TEST_CASE("Geometry2D.DiscreteFrechetDistance.boundaries")
{
	using Geometry2D::DiscreteFrechetDistance;
	const LineString empty;
	const LineString point{ { 0, 0 } };
	const LineString path{ { 0, 0 }, { 3, 4 }, { 1, 0 } };
	CHECK(DiscreteFrechetDistance(empty, empty) == Math::Inf);
	CHECK(DiscreteFrechetDistance(empty, path) == Math::Inf);
	CHECK(DiscreteFrechetDistance(path, empty) == Math::Inf);
	CHECK(DiscreteFrechetDistance(point, LineString{ { 3, 4 } }) == 5.0);
	CHECK(DiscreteFrechetDistance(point, path) == 5.0);
	CHECK(DiscreteFrechetDistance(path, point) == 5.0);
	CHECK(DiscreteFrechetDistance(path, path) == 0.0);
}

TEST_CASE("Geometry2D.DiscreteFrechetDistance.vertex_order")
{
	using Geometry2D::DiscreteFrechetDistance;
	const LineString ends{ { 0, 0 }, { 4, 0 } };
	const LineString middle{ { 0, 0 }, { 2, 0 }, { 4, 0 } };
	const LineString repeated{ { 0, 0 }, { 2, 0 }, { 2, 0 }, { 4, 0 } };
	CHECK(DiscreteFrechetDistance(ends, middle) == 2.0);
	CHECK(DiscreteFrechetDistance(middle, repeated) == 0.0);
	CHECK(DiscreteFrechetDistance(middle, repeated.reversed()) == 4.0);

	// Same endpoints and vertex set, different traversal.
	const LineString ordered{ { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 } };
	const LineString backtrack{ { 0, 0 }, { 2, 0 }, { 1, 0 }, { 3, 0 } };
	CHECK(DiscreteFrechetDistance(ordered, backtrack) == 1.0);
}

TEST_CASE("Geometry2D.DiscreteFrechetDistance.full_table")
{
	std::mt19937 rng{ 9417 };
	const auto check = [&](const size_t n, const size_t m)
	{
		CAPTURE(n, m);
		const auto a = MakeRandomPath(rng, n);
		const auto b = MakeRandomPath(rng, m);
		const double expected = ReferenceFrechetDistance(a, b);
		CHECK(Geometry2D::DiscreteFrechetDistance(a, b) == Test::Approx(expected).epsilon(1e-12));
		CHECK(Geometry2D::DiscreteFrechetDistance(b, a) == Test::Approx(expected).epsilon(1e-12));
	};
	for (size_t n = 1; n <= 12; ++n)
	{
		for (size_t m = 1; m <= 12; ++m)
		{
			check(n, m);
		}
	}
	check(32, 97);
	check(33, 97);
	check(64, 64);
	check(3, 4096);
}

TEST_CASE("Geometry2D.DiscreteHausdorffDistance.boundaries")
{
	using Geometry2D::DiscreteHausdorffDistance;
	const LineString empty;
	const LineString point{ { 0, 0 } };
	const LineString path{ { 0, 0 }, { 3, 4 }, { 1, 0 } };
	CHECK(DiscreteHausdorffDistance(empty, empty) == Math::Inf);
	CHECK(DiscreteHausdorffDistance(empty, path) == Math::Inf);
	CHECK(DiscreteHausdorffDistance(path, empty) == Math::Inf);
	CHECK(DiscreteHausdorffDistance(point, LineString{ { 3, 4 } }) == 5.0);
	CHECK(DiscreteHausdorffDistance(point, path) == 0.0);
	CHECK(DiscreteHausdorffDistance(path, point) == 5.0);
	CHECK(DiscreteHausdorffDistance(path, path) == 0.0);
}

TEST_CASE("Geometry2D.DiscreteHausdorffDistance.directed_vertices")
{
	using Geometry2D::DiscreteHausdorffDistance;
	const LineString a{ { 0, 0 }, { 1, 0 } };
	const LineString b{ { 0, 0 }, { 1, 0 }, { 10, 0 } };
	CHECK(DiscreteHausdorffDistance(a, b) == 0.0);
	CHECK(DiscreteHausdorffDistance(b, a) == 9.0);
	CHECK(DiscreteHausdorffDistance(b.reversed(), a.reversed()) == 9.0);

	const LineString ends{ { 0, 0 }, { 10, 0 } };
	const LineString middle{ { 10, 0 }, { 5, 0 }, { 5, 0 }, { 0, 0 } };
	CHECK(DiscreteHausdorffDistance(middle, ends) == 5.0);
	CHECK(DiscreteHausdorffDistance(ends, middle) == 0.0);
	CHECK(DiscreteHausdorffDistance(middle, middle.reversed()) == 0.0);
}

TEST_CASE("Geometry2D.DiscreteHausdorffDistance.exhaustive_reference")
{
	std::mt19937 rng{ 1371 };
	const auto check = [](const LineString& a, const LineString& b)
	{
		CAPTURE(a.size(), b.size());
		const double expected = ReferenceHausdorffDistance(a, b);
		CHECK(Geometry2D::DiscreteHausdorffDistance(a, b) == Test::Approx(expected).epsilon(1e-12));
	};
	for (size_t n = 1; n <= 17; ++n)
	{
		const auto a = MakeRandomPath(rng, n);
		for (size_t m = 1; m <= 17; ++m)
		{
			check(a, MakeRandomPath(rng, m));
		}
	}
	const auto shortPath = MakeRandomPath(rng, 3);
	const auto longPath = MakeRandomPath(rng, 4096);
	check(shortPath, longPath);
	check(longPath, shortPath);

	// Every new maximum requires a complete search. Reversing a allows early exits.
	LineString a, b;
	for (int32 i = 1; i <= 128; ++i)
	{
		a.push_back({ static_cast<double>(i), 0 });
		b.push_back({ -static_cast<double>(i), 0 });
	}
	check(a, b);
	check(a.reversed(), b);
	check(a, b.reversed());
}
