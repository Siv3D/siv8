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

TEST_CASE("Subdivision2D.findNearestVertex")
{
	Subdivision2D subdivision{ RectF{ 0, 0, 100, 100 } };
	CHECK_FALSE(subdivision.findNearestVertex({ 20, 20 }));

	const auto a = subdivision.addPoint({ 10, 10 });
	const auto b = subdivision.addPoint({ 90, 10 });
	const auto c = subdivision.addPoint({ 10, 90 });

	const auto checkNearest = [&](const Vec2 query, const Subdivision2D::VertexID expected)
	{
		CAPTURE(query);
		const auto nearest = subdivision.findNearestVertex(query);
		REQUIRE(nearest);
		CHECK(nearest->id == expected);
		CHECK(nearest->pos == subdivision.getVertex(expected));
	};

	checkNearest({ 67, 19 }, b);
	checkNearest({ 10, 75 }, c);
	checkNearest({ 16, 14 }, a);
	checkNearest({ 10, 10 }, a);
	CHECK_FALSE(subdivision.findNearestVertex({ -1, 20 }));

	const auto d = subdivision.addPoint({ 60, 20 });
	checkNearest({ 67, 19 }, d);
}
