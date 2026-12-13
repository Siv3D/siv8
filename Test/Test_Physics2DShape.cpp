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

TEST_CASE("Physics2DShape.pick_sensor_and_follow_owner")
{
	P2World world, other;
	auto body = world.createDynamicRect({ 200, 300 }, 40).addCircleSensor({ 70, 10 }, 15);
	const auto hits = world.overlapPoint({ 270, 310 }, { .target = P2QueryTarget::Sensors });
	REQUIRE(hits.size() == 1);
	const auto id = hits.front().shape;
	const auto sensor = std::as_const(world).findShape(id);
	REQUIRE(sensor);
	CHECK(sensor->id() == body.shape(1).id());
	CHECK(sensor->isSensor());
	CHECK(sensor->getType() == P2ShapeType::Circle);
	CHECK_FALSE(world.findShape(P2ShapeID{}));
	CHECK_FALSE(other.findShape(id));

	const auto original = sensor->getCircle();
	other = std::move(world);
	CHECK_FALSE(world.findShape(id));
	CHECK(other.findShape(id));
	body.setTransform({ 400, 500 }, 90_deg);
	CHECK(sensor->getCircle().center.distanceFrom(Vec2{ 390, 570 }) < 1e-4);
	CHECK(sensor->getCircle().r == 15);
	CHECK(original.center == Vec2(270, 310));
	CHECK_THROWS_AS((void)sensor->getQuad(), Error);

	body.reset();
	const auto replacement = other.createStaticCircleSensor({ 200, 300 }, 15);
	CHECK(other.findShape(replacement.shape().id()));
	CHECK_FALSE(other.findShape(id));
	CHECK_FALSE(sensor->isValid());
	CHECK_THROWS_AS((void)sensor->getType(), Error);
	CHECK_THROWS_AS((void)sensor->getCircle(), Error);
}

TEST_CASE("Physics2DShape.world_coordinates_for_primitive_parts")
{
	P2World world;
	const auto body = world.createBody({ .pos = { 200, 300 }, .angle = 90_deg })
		.addLine(Line{ 10, 20, 70, 40 })
		.addCapsule(P2Capsule{ Line{ -30, 10, 50, 10 }, 8 })
		.addTriangle(Triangle{ { 0, 0 }, { 0, 60 }, { 90, 0 } })
		.addRect(RectF{ 20, 10, 80, 30 });
	CHECK(body.shape().getType() == P2ShapeType::Line);
	const auto line = body.shape().getLine();
	CHECK(line.start.distanceFrom(Vec2{ 180, 310 }) < 1e-4);
	CHECK(line.end.distanceFrom(Vec2{ 160, 370 }) < 1e-4);
	CHECK(body.shape(1).getType() == P2ShapeType::Capsule);
	const auto capsule = body.shape(1).getCapsule();
	CHECK(capsule.line.start.distanceFrom(Vec2{ 190, 270 }) < 1e-4);
	CHECK(capsule.line.end.distanceFrom(Vec2{ 190, 350 }) < 1e-4);
	CHECK(capsule.r == 8);
	CHECK(body.shape(2).getType() == P2ShapeType::Triangle);
	const auto triangle = body.shape(2).getTriangle();
	CHECK(triangle.centroid().distanceFrom(Vec2{ 180, 330 }) < 1e-4);
	CHECK(triangle.area() == Test::Approx(2'700));
	CHECK(body.shape(3).getType() == P2ShapeType::Quad);
	const auto box = body.shape(3).getQuad().boundingRect();
	CHECK(box.center().distanceFrom(Vec2{ 175, 360 }) < 1e-4);
	CHECK(box.w == Test::Approx(30));
	CHECK(box.h == Test::Approx(80));
}

TEST_CASE("Physics2DShape.rounded_geometry_and_degenerate_cores")
{
	P2World world;
	const auto body = world.createBody({ .pos = { 200, 300 }, .angle = -90_deg })
		.addRoundRect(RoundRect{ 20, 10, 80, 30, 5 })
		.addRoundRect(RoundRect{ 20, 10, 80, 30, 0 })
		.addRoundRect(RoundRect{ 20, 10, 80, 30, 15 })
		.addRoundRect(RoundRect{ 20, 10, 30, 30, 25 })
		.addCapsule(P2Capsule{ Line{ 10, 20, 10, 20 }, 8 });
	CHECK(body.shape().getType() == P2ShapeType::RoundRect);
	const auto rounded = body.shape().getRoundRect();
	CHECK(rounded.rect.center().distanceFrom(Vec2{ 225, 240 }) < 1e-4);
	CHECK(rounded.rect.w == 80);
	CHECK(rounded.rect.h == 30);
	CHECK(rounded.rect.r == 5);
	CHECK(rounded.angle == Test::Approx(-90_deg));
	CHECK_THROWS_AS((void)body.shape().getQuad(), Error);
	CHECK(body.shape(1).getType() == P2ShapeType::Quad);
	CHECK(body.shape(2).getType() == P2ShapeType::Capsule);
	CHECK(body.shape(2).getCapsule().line.length() == Test::Approx(50));
	CHECK(body.shape(3).getType() == P2ShapeType::Circle);
	CHECK(body.shape(3).getCircle().r == 15);
	CHECK(body.shape(4).getType() == P2ShapeType::Circle);
	CHECK_THROWS_AS((void)body.shape(4).getCapsule(), Error);
}

TEST_CASE("Physics2DShape.chains_keep_topology_without_ghost_points")
{
	P2World world;
	auto body = world.createBody({ .pos = { 200, 300 }, .angle = 90_deg })
		.addChain(P2Chain::OneSided({ { 0, 0 }, { 50, 0 } }, { -20, 0 }, { 100, 0 }))
		.addChain(P2Chain::TwoSided({ { 0, 0 }, { 100, 0 }, { 0, 50 }, { 0, 0 } }, CloseRing::Yes))
		.addLine(Line{ 0, 0, 50, 0 });
	const auto open = body.shape();
	CHECK(open.getType() == P2ShapeType::Chain);
	CHECK_THROWS_AS((void)open.getLine(), Error);
	auto path = open.getChain();
	CHECK(path.oneSided);
	CHECK_FALSE(path.closed);
	REQUIRE(path.points.size() == 2);
	CHECK(path.points.front() == Vec2(200, 300));
	CHECK(path.points.back().distanceFrom(Vec2{ 200, 350 }) < 1e-4);
	body.shape(1).getChain(path);
	CHECK_FALSE(path.oneSided);
	CHECK(path.closed);
	REQUIRE(path.points.size() == 3);
	CHECK(path.points.back().distanceFrom(Vec2{ 150, 300 }) < 1e-4);
	CHECK_THROWS_AS(body.shape(2).getChain(path), Error);
	body.reset();
	CHECK_THROWS_AS(open.getChain(path), Error);
	CHECK(path.closed);
	CHECK(path.points.size() == 3);
}

TEST_CASE("Physics2DShape.polygon_islands_and_holes_are_independent_of_collision_pieces")
{
	const Polygon frame{
		{ { 0, 0 }, { 100, 0 }, { 100, 80 }, { 0, 80 } },
		Array<Array<Vec2>>{ { { 10, 20 }, { 10, 60 }, { 50, 60 }, { 50, 20 } } }
	};
	P2World world;
	auto body = world.createBody({ .pos = { 200, 300 }, .angle = 90_deg })
		.addMultiPolygon(MultiPolygon{ frame, RectF{ 150, 0, 20, 30 }.asPolygon() })
		.addQuad(Quad{ { 0, 0 }, { 300, 0 }, { 100, 100 }, { 0, 300 } })
		.addPolygon(RectF{ 10, 20, 50, 50 }.asPolygon())
		.addRect(20);
	const auto part = body.shape();
	CHECK(part.getType() == P2ShapeType::Polygon);
	REQUIRE(part.numPolygons() == 2);
	CHECK(part.numChildren() > part.numPolygons());
	const auto first = part.getPolygon();
	CHECK(first.hasHoles());
	CHECK_FALSE(first.contains(Vec2{ 160, 330 }));
	CHECK(first.contains(Vec2{ 160, 380 }));
	CHECK(part.getPolygon(1).contains(Vec2{ 185, 460 }));
	CHECK_THROWS_AS((void)part.getPolygon(2), Error);
	auto islands = part.getMultiPolygon();
	REQUIRE(islands.size() == 2);
	CHECK(islands[0].area() == Test::Approx(6'400));
	CHECK(islands[1].area() == Test::Approx(600));
	CHECK(body.shape(1).getType() == P2ShapeType::Polygon);
	CHECK(body.shape(1).getPolygon().area() == Test::Approx(30'000));
	CHECK_THROWS_AS((void)body.shape(1).getQuad(), Error);
	CHECK(body.shape(2).numChildren() == 1);
	CHECK(body.shape(2).getType() == P2ShapeType::Polygon);
	body.shape(2).getMultiPolygon(islands);
	REQUIRE(islands.size() == 1);
	CHECK_THROWS_AS(body.shape(3).getMultiPolygon(islands), Error);
	body.reset();
	CHECK_THROWS_AS(part.getMultiPolygon(islands), Error);
	REQUIRE(islands.size() == 1);
	CHECK(islands[0].contains(Vec2{ 155, 335 }));
}
