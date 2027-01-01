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
# include <algorithm>
# include <cmath>

TEST_CASE("Geometry2D.PoleOfInaccessibility.precision")
{
	// A 5-12-13 right triangle has inradius 2.
	const Vec2 triangle[] = { { -8, -3 }, { 4, -3 }, { -8, 2 } };
	CHECK(Geometry2D::PoleOfInaccessibility(triangle, 0.0) == Geometry2D::PoleOfInaccessibility(triangle));
	for (const double precision : { 0.1, 0.001, 0.00001 })
	{
		const Vec2 p = (Geometry2D::PoleOfInaccessibility(triangle, precision) - triangle[0]);
		CAPTURE(precision, p);
		const double clearance = std::min({ p.x, p.y, (60.0 - 5.0 * p.x - 12.0 * p.y) / 13.0 });
		CHECK(clearance >= (2.0 - precision));
	}
}

TEST_CASE("Geometry2D.PoleOfInaccessibility.concave")
{
	// The L's centroid and bounding box center both lie in the cutout.
	// The largest disk touches both axes and the corner (3, 3).
	constexpr double precision = 0.001;
	const double radius = (3.0 * (2.0 - std::sqrt(2.0)));
	const auto check = [&](const Array<Vec2>& ring)
	{
		const Vec2 p = Geometry2D::PoleOfInaccessibility(ring, precision);
		CAPTURE(ring, p);
		REQUIRE(((p.x < 3.0) || (p.y < 3.0)));
		const double cutout = std::hypot(Max(0.0, 3.0 - p.x), Max(0.0, 3.0 - p.y));
		const double clearance = std::min({ p.x, p.y, 9.0 - p.x, 9.0 - p.y, cutout });
		CHECK(clearance >= (radius - precision));
	};

	Array<Vec2> ring{ { 0, 0 }, { 9, 0 }, { 9, 3 }, { 3, 3 }, { 3, 9 }, { 0, 9 } };
	check(ring);
	ring.reverse();
	check(ring);
	ring.push_back(ring.front());
	check(ring);
}

TEST_CASE("Geometry2D.PoleOfInaccessibility.multiple_solutions")
{
	// Any point along the middle of the strip with enough clearance is valid.
	const Vec2 strip[] = { { -64, 1 }, { 64, 1 }, { 64, 3 }, { -64, 3 } };
	const Vec2 p = Geometry2D::PoleOfInaccessibility(strip);
	CHECK(std::min({ 64.0 - std::abs(p.x), 1.0 - std::abs(p.y - 2.0) }) >= 0.9);
}

TEST_CASE("Geometry2D.PoleOfInaccessibility.long_axis")
{
	// Only the square at the far end of the strip fits a disk of radius 2.
	Vec2 ring[] = { { 0, 0 }, { 16, 0 }, { 16, 4 }, { 12, 4 }, { 12, 1 }, { 0, 1 } };
	CHECK(Geometry2D::PoleOfInaccessibility(ring) == Vec2{ 14, 2 });
	for (auto& p : ring)
	{
		p = p.yx();
	}
	CHECK(Geometry2D::PoleOfInaccessibility(ring) == Vec2{ 2, 14 });
}

TEST_CASE("Geometry2D.PoleOfInaccessibility.degenerate")
{
	using Geometry2D::PoleOfInaccessibility;
	const Vec2 point[] = { { 6, -2 } };
	const Vec2 horizontal[] = { { 7, -4 }, { -3, -4 }, { 2, -4 } };
	const Vec2 vertical[] = { { 1, 8 }, { 1, 5 }, { 1, -2 } };
	const Vec2 diagonal[] = { { 6, 3 }, { 8, 4 }, { 4, 2 } };
	CHECK(PoleOfInaccessibility({}) == Vec2{ 0, 0 });
	CHECK(PoleOfInaccessibility(point) == point[0]);
	CHECK(PoleOfInaccessibility(horizontal) == horizontal[1]);
	CHECK(PoleOfInaccessibility(vertical) == vertical[2]);
	CHECK(PoleOfInaccessibility(diagonal) == diagonal[0]);
}
