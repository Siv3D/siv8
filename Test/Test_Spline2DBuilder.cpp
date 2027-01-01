//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("Spline2DBuilder.ConnectedSegments")
{
	const Vec2 a{ 1, 2 }, b{ 13, 2 }, c{ 9, 11 }, d{ 0, 13 };
	const Vec2 q{ 16, 7 }, u{ 7, 12 }, v{ 3, 14 };
	Spline2DBuilder builder{ a };
	builder.reserve(4);
	const auto path = builder.lineTo(b).quadTo(q, c).cubicTo(u, v, d).build(CloseRing::Yes);
	REQUIRE(path.isClosed());
	REQUIRE(path.segmentCount() == 4);
	CHECK(path.segment(0).p0 == a);
	CHECK(path.segment(0).pointAt(0.25) == a.lerp(b, 0.25));
	CHECK(path.segment(0).p3 == b);
	CHECK(path.segment(1).p0 == b);
	CHECK(path.segment(1).pointAt(0.5).distanceFrom(Bezier2{ b, q, c }.pointAt(0.5)) < 1e-12);
	CHECK(path.segment(1).p3 == c);
	CHECK(path.segment(2).p0 == c);
	CHECK(path.segment(2).p1 == u);
	CHECK(path.segment(2).p2 == v);
	CHECK(path.segment(2).p3 == d);
	CHECK(path.segment(3).p0 == d);
	CHECK(path.segment(3).p3 == a);

	CHECK(builder.build(CloseRing::Yes).isEmpty());
	const auto next = builder.lineTo(c).build();
	REQUIRE(next.segmentCount() == 1);
	CHECK_FALSE(next.isClosed());
	CHECK(next.segment(0).p0 == a);
	CHECK(next.segment(0).p3 == c);
	CHECK(path.segment(0).p3 == b);
}

TEST_CASE("Spline2DBuilder.ClosingEdge")
{
	const Vec2 start{ 2, 3 };
	const auto exact = Spline2DBuilder{ start }.lineTo({ 12, 3 })
		.quadTo({ 10, 17 }, start).build(CloseRing::Yes);
	REQUIRE(exact.segmentCount() == 2);
	CHECK(exact.isClosed());
	CHECK(exact.segment(1).p3 == start);
	const auto points = exact.toLineStringAdaptive();
	REQUIRE(points.size() > 2);
	CHECK(points.front() != points.back());

	const Vec2 nearStart{ 2, 3.000000001 };
	const auto close = Spline2DBuilder{ start }.lineTo({ 12, 3 })
		.quadTo({ 10, 17 }, nearStart).build(CloseRing::Yes);
	REQUIRE(close.segmentCount() == 3);
	CHECK(close.segment(2).p0 == nearStart);
	CHECK(close.segment(2).p3 == start);
	const auto outline = close.toLineStringAdaptive();
	REQUIRE(outline.size() > 2);
	CHECK(outline.front() == start);
	CHECK(outline.back() == nearStart);
}
