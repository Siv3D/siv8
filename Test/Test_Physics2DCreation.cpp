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

TEST_CASE("Physics2DCreation.centers_dimensions_and_existing_rectangles")
{
	P2World world;
	Array<P2Body> balls;
	balls << world.createDynamicCircle({ 400, 100 }, 20).setVelocity({ 300, -300 });
	CHECK(balls.front().getPos() == Vec2(400, 100));
	CHECK(balls.front().getVelocity() == Vec2(300, -300));
	CHECK(balls.front().getMass() == Test::Approx(Math::Pi * 0.04));

	const auto floor = world.createStaticRect({ 400, 560 }, { 800, 40 });
	CHECK(floor.getPos() == Vec2(400, 560));
	CHECK(world.overlapPoint({ 1, 541 }).size() == 1);
	CHECK(world.overlapPoint({ 799, 581 }).isEmpty());
	const auto square = world.createDynamicRect({ 200, 100 }, 50, { .density = 2 }).setAngle(30_deg);
	CHECK(square.getMass() == Test::Approx(0.5));
	CHECK(square.getAngle() == Test::Approx(30_deg));

	const Rect rect{ 10, 20, 41, 21 };
	const auto lift = world.createKinematicRect(rect, {});
	CHECK(lift.getType() == P2Kinematic);
	CHECK(lift.getPos() == Vec2(30.5, 30.5));
	const auto box = world.createRect(P2Dynamic, RectF{ 10.5, 20.5, 40, 20 });
	CHECK(box.getPos() == lift.getPos());
	CHECK(box.getMass() == Test::Approx(0.08));
}

TEST_CASE("Physics2DCreation.local_geometry_keeps_the_specified_pivot")
{
	P2World world;
	const Vec2 pivot{ 300, 200 };
	const auto lever = world.createDynamicRect(pivot, RectF{ 0, -10, 80, 20 }).setAngle(90_deg);
	CHECK(lever.getPos() == pivot);
	CHECK(lever.getLocalCenter().distanceFrom(Vec2{ 40, 0 }) < 1e-4);
	CHECK(lever.getWorldCenter().distanceFrom(Vec2{ 300, 240 }) < 1e-4);

	const Circle circle{ 50, 20, 10 };
	const auto ball = world.createCircle(P2Dynamic, pivot, circle);
	CHECK(ball.getPos() == pivot);
	CHECK(ball.getWorldCenter() == (pivot + circle.center));
	const auto anchor = world.createBody({}, circle);
	CHECK(anchor.getPos() == Vec2::Zero());

	const MultiPolygon islands{ RectF{ 0, 0, 20, 20 }.asPolygon(), RectF{ 40, 0, 20, 20 }.asPolygon() };
	const auto centered = world.createMultiPolygon(P2Dynamic, islands);
	const auto offset = world.createDynamicMultiPolygon(pivot, islands);
	CHECK(centered.getPos() == Vec2(30, 10));
	CHECK(offset.getPos() == pivot);
	CHECK(offset.getWorldCenter().distanceFrom(Vec2{ 330, 210 }) < 1e-4);
	CHECK(offset.getMass() == Test::Approx(centered.getMass()));
	const auto sensor = world.createStaticMultiPolygonSensor(pivot, islands);
	CHECK(sensor.shape().isSensor());
	CHECK(sensor.shape().numChildren() == 2);
}

TEST_CASE("Physics2DCreation.sensor_settings_and_notifications")
{
	P2World world{ { .gravity = { 0, 0 } } };
	P2ShapeDef def{ .density = 2, .filter = { .category = 4, .mask = 8 }, .tag = 71 };
	const auto zone = world.createRectSensor(P2Dynamic, { 100, 200 }, { 100, 50 }, def);
	CHECK_FALSE(def.isSensor);
	CHECK(zone.getType() == P2Dynamic);
	CHECK(zone.getMass() == Test::Approx(1));
	CHECK(zone.shape().isSensor());
	CHECK(zone.shape().getFilter().category == 4);
	CHECK(zone.shape().getFilter().mask == 8);

	const auto visitor = world.createStaticCircle({ 100, 200 }, 10, { .filter = { .category = 8 }, .tag = 9 });
	const auto silent = world.createStaticRectSensor(Rect{ 0, 0, 200, 400 }, { .enableSensorEvents = false });
	CHECK(silent.shape().isSensor());
	CHECK(silent.shape().getDensity() == 0);
	const auto events = world.step();
	REQUIRE(events.sensorBegins().size() == 1);
	const auto& begin = events.sensorBegins().front();
	CHECK(begin.sensor.body == zone.id());
	CHECK(begin.sensor.tag == 71);
	CHECK(begin.visitor.body == visitor.id());
	CHECK(begin.visitor.tag == 9);

	const auto ball = world.createDynamicCircle({ 300, 400 }, 50, { .density = 1, .isSensor = true });
	CHECK(ball.shape().isSensor());
	CHECK(ball.getMass() == Test::Approx(Math::Pi * 0.25));
}

TEST_CASE("Physics2DCreation.sensor_geometry_and_origin")
{
	P2World world;
	const Vec2 pos{ 200, 300 };
	const auto check = [](const P2Body& sensor, const P2BodyType type, const Vec2 origin)
	{
		CHECK(sensor.getType() == type);
		CHECK(sensor.getPos() == origin);
		CHECK(sensor.shape().isSensor());
		CHECK(sensor.shape().getDensity() == 0);
	};
	check(world.createKinematicCircleSensor(pos, 20), P2Kinematic, pos);
	check(world.createStaticRectSensor({ 200, 300 }, { 40, 20 }), P2Static, pos);
	check(world.createCapsuleSensor(P2Static, pos, P2Capsule{ Line{ 0, 0, 100, 0 }, 10 }), P2Static, pos);
	check(world.createKinematicRoundRectSensor(RoundRect{ 180, 290, 40, 20, 4 }), P2Kinematic, pos);
	check(world.createStaticTriangleSensor(pos, Triangle{ { 0, 0 }, { 0, 60 }, { 60, 0 } }), P2Static, pos);
	check(world.createQuadSensor(P2Kinematic, RectF{ 180, 290, 40, 20 }.asQuad()), P2Kinematic, pos);
	check(world.createPolygonSensor(P2Static, RectF{ 180, 290, 40, 20 }.asPolygon()), P2Static, pos);
	check(world.createStaticLineSensor(Line{ 100, 300, 300, 300 }), P2Static, pos);
	check(world.createKinematicChainSensor(pos, P2Chain::TwoSided({ { 0, 0 }, { 100, 0 } })), P2Kinematic, pos);
}

TEST_CASE("Physics2DCreation.invalid_geometry_or_mass_leaves_world_unchanged")
{
	P2World world;
	CHECK_THROWS_AS((void)world.createStaticCircle({ 0, 0 }, 0), Error);
	CHECK_THROWS_AS((void)world.createRect(P2Dynamic, { 0, 0 }, { 40, 0 }), Error);
	CHECK_THROWS_AS((void)world.createCircleSensor(P2Dynamic, Circle{ 100, 100, 20 }), Error);
	CHECK_THROWS_AS((void)world.createLine(P2Dynamic, Line{ 0, 0, 100, 0 }), Error);
	CHECK_THROWS_AS((void)world.createStaticChainSensor(P2Chain::OneSided({ { 0, 0 }, { 100, 0 } })), Error);
	CHECK(world.numBodies() == 0);
}
