//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------
# include "Siv3DTest.hpp"
# include <algorithm>
# include <cmath>

namespace
{
	struct ValidationCase
	{
		PolygonFailureType expected;
		Array<Vec2> outer;
		Array<Array<Vec2>> holes;
	};

	const Array<Vec2> Square{ { 0, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } };

	Array<ValidationCase> MakeCases()
	{
		using enum PolygonFailureType;
		return {
			{ Ok, Square, {} },
			{ Ok, { { 0, 0 }, { 5, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } }, {} }, // straight subdivision
			{ WrongOrientation, Square.reversed(), {} },
			{ Spikes, { { 0, 0 }, { 10, 0 }, { 5, 0 }, { 5, 10 } }, {} },
			{ Spikes, { { 0, 0 }, { 5, 5 }, { 10, 10 } }, {} },
			{ SelfIntersections, { { 0, 0 }, { 12, 0 }, { 0, 10 }, { 10, 12 } }, {} },
			{ SelfIntersections, { { 0, 0 }, { 10, 0 }, { 10, 10 }, { 5, 0 }, { 0, 10 } }, {} }, // vertex on an edge

			{ Ok, Square, { { { 2, 2 }, { 2, 4 }, { 4, 4 }, { 4, 2 } } } },
			{ WrongOrientation, Square, { { { 2, 2 }, { 4, 2 }, { 4, 4 }, { 2, 4 } } } },
			{ Ok, Square, { { { 0, 5 }, { 3, 6 }, { 3, 4 } } } }, // vertex on the outer edge
			{ Ok, Square, { { { 0, 0 }, { 2, 4 }, { 4, 2 } } } }, // shared outer vertex
			// Three holes touching the outer ring at one point do not separate the interior.
			{ Ok, Square, { { { 0, 5 }, { 3, 8 }, { 3, 7 } }, { { 0, 5 }, { 3, 6 }, { 3, 4 } }, { { 0, 5 }, { 3, 3 }, { 3, 2 } } } },
			{ DisconnectedInterior, Square, { { { 0, 5 }, { 5, 6 }, { 10, 5 }, { 5, 4 } } } },
			{ SelfIntersections, Square, { { { 0, 2 }, { 0, 4 }, { 3, 3 } } } }, // overlapping edges
			{ SelfIntersections, Square, { { { 8, 2 }, { 8, 4 }, { 12, 4 }, { 12, 2 } } } },
			{ InteriorRingsOutside, Square, { { { 12, 2 }, { 12, 4 }, { 14, 4 }, { 14, 2 } } } },

			{ Ok, Square, { { { 1, 5 }, { 3, 7 }, { 5, 5 }, { 3, 3 } }, { { 5, 5 }, { 7, 7 }, { 9, 5 }, { 7, 3 } } } },
			{ DisconnectedInterior, Square, { { { 0, 5 }, { 3, 7 }, { 5, 5 }, { 3, 3 } }, { { 5, 5 }, { 7, 7 }, { 10, 5 }, { 7, 3 } } } },
			{ DisconnectedInterior, Square, {
				{ { 3, 3 }, { 5, 4 }, { 7, 3 }, { 5, 2 } }, { { 7, 3 }, { 6, 5 }, { 7, 7 }, { 8, 5 } },
				{ { 7, 7 }, { 5, 6 }, { 3, 7 }, { 5, 8 } }, { { 3, 7 }, { 4, 5 }, { 3, 3 }, { 2, 5 } } } },
			{ SelfIntersections, Square, { { { 2, 2 }, { 2, 6 }, { 6, 6 }, { 6, 2 } }, { { 4, 4 }, { 4, 8 }, { 8, 8 }, { 8, 4 } } } },
			{ NestedInteriorRings, Square, { { { 2, 2 }, { 2, 8 }, { 8, 8 }, { 8, 2 } }, { { 4, 4 }, { 4, 6 }, { 6, 6 }, { 6, 4 } } } },
		};
	}
}

TEST_CASE("PolygonValidation.classification")
{
	const auto cases = MakeCases();
	for (size_t i = 0; i < cases.size(); ++i)
	{
		CAPTURE(i);
		CHECK(Polygon::Validate(cases[i].outer, cases[i].holes) == cases[i].expected);
	}
}

TEST_CASE("PolygonValidation.start_vertex")
{
	const auto cases = MakeCases();
	for (size_t i = 0; i < cases.size(); ++i)
	{
		CAPTURE(i);
		for (size_t shift = 1; shift < cases[i].outer.size(); ++shift)
		{
			auto outer = cases[i].outer;
			auto holes = cases[i].holes;
			std::rotate(outer.begin(), (outer.begin() + shift), outer.end());
			for (auto& hole : holes)
			{
				std::rotate(hole.begin(), (hole.begin() + (shift % hole.size())), hole.end());
			}
			CHECK(Polygon::Validate(outer, holes) == cases[i].expected);
		}
	}
}

TEST_CASE("PolygonValidation.rotated_contacts")
{
	// Rotation rounds contacts slightly off the edge without changing the intended shape.
	const auto cases = MakeCases();
	for (size_t i = 0; i < cases.size(); ++i)
	{
		for (const Vec2 offset : { Vec2{ 0, 0 }, Vec2{ 300, 200 }, Vec2{ 1e5, -1e5 } })
		{
			for (int32 degree = 7; degree < 360; degree += 36)
			{
				CAPTURE(i, offset, degree);
				const auto transform = [&](const Vec2& p) { return (p.rotated(Math::ToRadians(degree)) + offset); };
				const auto outer = cases[i].outer.map(transform);
				const auto holes = cases[i].holes.map([&](const Array<Vec2>& hole) { return hole.map(transform); });
				CHECK(Polygon::Validate(outer, holes) == cases[i].expected);
			}
		}
	}
}

TEST_CASE("PolygonValidation.contact_rounding")
{
	Array<Vec2> hole{ { std::nextafter(10.0, 11.0), 5 }, { 7, 4 }, { 7, 6 } };
	for (size_t i = 0; i < hole.size(); ++i)
	{
		CHECK(Polygon::Validate(Square, { hole }) == PolygonFailureType::Ok);
		std::rotate(hole.begin(), (hole.begin() + 1), hole.end());
	}
	hole.front().x = (10.0 + 1e-10);
	CHECK(Polygon::Validate(Square, { hole }) == PolygonFailureType::SelfIntersections);
}

TEST_CASE("PolygonValidation.thin_triangle")
{
	// Translating along the base does not reduce the precision of the height.
	for (const double x : { 0.0, 1e9 })
	{
		CHECK(Polygon::Validate(Array<Vec2>{ { x, 0 }, { x + 10, 0 }, { x + 5, 1e-7 } }) == PolygonFailureType::Ok);
	}
}

TEST_CASE("PolygonValidation.invalid_coordinate")
{
	CHECK(Polygon::Validate(Array<Vec2>{ { 0, 0 }, { Inf<double>, 0 }, { 0, 10 } }) == PolygonFailureType::InvalidCoordinate);
}

TEST_CASE("PolygonValidation.dense_contours")
{
	// Crossings must be detected even between edges far apart in the original vertex order.
	for (const uint32 count : { 255u, 256u, 1024u })
	{
		CAPTURE(count);
		auto outer = Circle{ 100 }.outer(PointsPerCircle{ count });
		const auto hole = Circle{ 50 }.outer(PointsPerCircle{ count }).reversed();
		CHECK(Polygon::Validate(outer) == PolygonFailureType::Ok);
		CHECK(Polygon::Validate(outer, { hole }) == PolygonFailureType::Ok);
		std::swap(outer[3], outer[count / 2]);
		CHECK(Polygon::Validate(outer) == PolygonFailureType::SelfIntersections);
	}

	// Many changes of direction along both axes.
	Array<Vec2> star;
	for (int32 i = 0; i < 512; ++i)
	{
		star.push_back(Circular{ ((i % 2) ? 50.0 : 100.0), (Math::TwoPi * i / 512) });
	}
	CHECK(Polygon::Validate(star) == PolygonFailureType::Ok);
	std::swap(star[0], star[256]);
	CHECK(Polygon::Validate(star) == PolygonFailureType::SelfIntersections);
}
