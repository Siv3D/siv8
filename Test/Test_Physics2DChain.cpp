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

TEST_CASE("Physics2DChain.front_face_and_open_endpoints")
{
	LineString points{ { -200, 0 }, { 0, 0 }, { 200, 0 } };
	const auto chain = P2Chain::OneSided(points, { -300, 100 }, { 300, 100 });
	const auto both = P2Chain::TwoSided(points);
	points.clear();
	CHECK(chain.isOneSided());
	CHECK_FALSE(chain.isClosed());
	CHECK(chain.numChildren() == 2);
	CHECK_FALSE(both.isOneSided());

	P2World world;
	const auto ground = world.createStaticChain(chain, { .tag = 8 });
	CHECK(ground.getPos() == Vec2::Zero());
	CHECK(ground.shape().numChildren() == 2);
	const auto hit = world.raycast(Ray2D{ { 100, -100 }, { 0, 1 } }, 200);
	REQUIRE(hit);
	CHECK(hit->shape == ground.shape().id());
	CHECK(hit->tag == 8);
	CHECK(hit->child == 1);
	CHECK(hit->normal == Vec2(0, -1));
	CHECK_FALSE(world.raycast(Ray2D{ { 100, 100 }, { 0, -1 } }, 200));
	CHECK_FALSE(world.raycast(Ray2D{ { 250, -100 }, { 0, 1 } }, 200));

	const auto wall = world.createBody({ .type = P2Kinematic, .pos = { 0, 300 } }, both);
	for (const int32 sign : { -1, 1 })
	{
		const auto cast = world.shapeCast(Circle{ -100, (300.0 + 100 * sign), 10 }, Vec2{ 0, (-150.0 * sign) });
		REQUIRE(cast);
		CHECK(cast->shape == wall.shape().id());
		CHECK(cast->child == 0);
		CHECK(cast->normal.y == Test::Approx(sign));
	}
}

TEST_CASE("Physics2DChain.closure_preserves_winding")
{
	const LineString points{ { -100, -100 }, { 100, -100 }, { 100, 100 }, { -100, 100 }, { -100, -100 } };
	const auto chain = P2Chain::OneSided(points, CloseRing::Yes);
	CHECK(chain.isClosed());
	CHECK(chain.numChildren() == 4);
	P2World world;
	const auto body = world.createStaticChain(chain);
	CHECK(world.overlapShape(Circle{ 0, 0, 10 }).isEmpty());
	const auto outside = world.raycast(Ray2D{ { -200, 0 }, { 1, 0 } }, 200);
	REQUIRE(outside);
	CHECK(outside->child == 3);
	CHECK(outside->shape == body.shape().id());
	CHECK_FALSE(world.raycast(Ray2D{ { 0, 0 }, { -1, 0 } }, 200));

	const auto inside = world.createBody({ .pos = { 400, 0 } }, P2Chain::OneSided(points.reversed(), CloseRing::Yes));
	const auto hit = world.raycast(Ray2D{ { 400, 0 }, { -1, 0 } }, 200);
	REQUIRE(hit);
	CHECK(hit->shape == inside.shape().id());
	CHECK(hit->normal == Vec2(1, 0));
}

TEST_CASE("Physics2DChain.slides_across_segment_and_chain_joints")
{
	LineString left, right;
	for (int32 i = 0; i <= 6; ++i)
	{
		left.emplace_back(100 * i, 0);
		right.emplace_back(100 * (i + 6), 0);
	}

	P2World world;
	const auto first = world.createStaticChain(P2Chain::OneSided(std::move(left), { -100, 0 }, { 700, 0 }));
	const auto second = world.createStaticChain(P2Chain::OneSided(std::move(right), { 500, 0 }, { 1300, 0 }));
	CHECK(first.shape().numChildren() == 6);
	CHECK(second.shape().numChildren() == 6);
	auto box = world.createDynamicRect(RectF{ 75, -50, 50, 50 }, { .surface = { .friction = 0 } });
	box.setVelocity({ 400, 0 });
	for (int32 i = 0; i < (2 * P2WorldSettings{}.frequency.count()); ++i)
	{
		world.step();
	}
	CHECK(Abs(box.getPos().x - 900) < 1);
	CHECK(Abs(box.getAngle()) < 0.01);
}

TEST_CASE("Physics2DChain.filter_contact_and_retired_child")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	world.setCustomFilter([](const P2FilterContext& pair) noexcept
	{
		const auto& ground = ((pair.a.tag == 42) ? pair.a : pair.b);
		return (ground.child == 1);
	});

	auto ground = world.createStaticChain(P2Chain::OneSided({ { -200, 0 }, { 0, 0 }, { 200, 0 } }),
		{ .events = P2EventMask::Contact, .tag = 42, .enableCustomFiltering = true });
	const auto id = ground.shape().id();
	const auto rejected = world.createDynamicCircle(Circle{ -100, -25, 25 });
	const auto accepted = world.createDynamicCircle(Circle{ 100, -25, 25 });
	const auto behind = world.createDynamicCircle(Circle{ 160, 25, 25 });
	const auto begins = world.step().contactBegins();
	REQUIRE(begins.size() == 1);
	CHECK(begins.front().isPair(ground.id(), accepted.id()));
	CHECK_FALSE(begins.front().isPair(ground.id(), rejected.id()));
	CHECK_FALSE(begins.front().isPair(ground.id(), behind.id()));
	ground.reset();
	const auto ends = world.step().contactEnds();
	REQUIRE(ends.size() == 1);
	const auto& end = ends.front();
	const auto& part = ((end.a.shape == id) ? end.a : end.b);
	CHECK(part.shape == id);
	CHECK(part.tag == 42);
	CHECK(part.child == 1);
}

TEST_CASE("Physics2DChain.sensor_and_visitor")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const LineString points{ { -200, 0 }, { 0, 0 }, { 200, 0 } };
	auto ground = world.createStaticChain(P2Chain::OneSided(points));
	ground.addShape(P2Chain::OneSided(points), { .enableSensorEvents = false });
	const auto trigger = ground.addSensor(P2Chain::TwoSided(points.movedBy(0, -200)));
	auto ball = world.createDynamicCircle(Circle{ 100, -200, 20 });
	const auto detector = ball.addSensor(Circle{ 0, 200, 20 });
	const auto events = world.step();
	REQUIRE(events.sensorBegins().size() == 2);
	Array<P2ShapeInfo> overlaps;
	ground.shape(trigger).getOverlaps(overlaps);
	REQUIRE(overlaps.size() == 1);
	CHECK(overlaps.front().shape == ball.shape().id());
	ball.shape(detector).getOverlaps(overlaps);
	REQUIRE(overlaps.size() == 1);
	CHECK(overlaps.front().shape == ground.shape().id());
	CHECK(overlaps.front().child == 1);
}

TEST_CASE("Physics2DChain.body_type_and_mass_requirements")
{
	const LineString points{ { -100, 0 }, { 0, 100 }, { 100, 0 } };
	const auto one = P2Chain::OneSided(points);
	const auto both = P2Chain::TwoSided(points, CloseRing::Yes);
	P2World world;
	CHECK_THROWS_AS((void)world.createStaticChain(one, { .isSensor = true }), Error);
	CHECK_THROWS_AS((void)world.createStaticChain(both, { .density = 1 }), Error);
	CHECK_THROWS_AS((void)world.createKinematicChain(one), Error);
	CHECK_THROWS_AS((void)world.createBody({ .type = P2Dynamic }, both), Error);
	CHECK(world.numBodies() == 0);

	auto mover = world.createKinematicChain(both);
	mover.setVelocity({ 100, 0 });
	world.step();
	CHECK(mover.getPos().x > 0);
	CHECK(mover.shape().numChildren() == 3);

	auto body = world.createDynamicRect(RectF{ 0, 0, 100, 100 });
	CHECK_THROWS_AS(body.addShape(one), Error);
	CHECK_THROWS_AS(body.addSensor(one), Error);
	const auto id = body.addShape(both);
	CHECK(body.shape(id).numChildren() == 3);
	CHECK(body.shape(id).getDensity() == 0);
	CHECK_THROWS_AS(body.shape(id).setDensity(1), Error);
	CHECK_THROWS_AS(body.shape().setDensity(0), Error);
	CHECK(body.getMass() == Test::Approx(1));
}

TEST_CASE("Physics2DChain.invalid_vertices_and_ghosts")
{
	CHECK_THROWS_AS((void)P2Chain::OneSided({ { 0, 0 } }), Error);
	CHECK_THROWS_AS((void)P2Chain::TwoSided({ { 0, 0 }, { 100, 0 }, { 0, 0 } }, CloseRing::Yes), Error);
	CHECK_THROWS_AS((void)P2Chain::OneSided({ { 0, 0 }, { 0.5, 0 } }), Error);
	CHECK_THROWS_AS((void)P2Chain::OneSided({ { 0, 0 }, { 100, 0 }, { 100, 100 }, { 0, 0.4 } }), Error);
	CHECK_THROWS_AS((void)P2Chain::TwoSided({ { 0, 0 }, { 100, 0 }, { 50, 0 } }), Error);
	CHECK_THROWS_AS((void)P2Chain::OneSided({ { 0, 0 }, { 100, 100 }, { 100, 0 }, { 0, 100 } }), Error);
	CHECK_THROWS_AS((void)P2Chain::TwoSided({ { 0, 100 }, { 200, 100 }, { 200, 200 }, { 100, 100.000001 } }), Error);
	CHECK_THROWS_AS((void)P2Chain::OneSided({ { 0, 0 }, { 100, 0 } }, { 0, 0 }, { 200, 0 }), Error);
	CHECK_THROWS_AS((void)P2Chain::OneSided({ { 0, 0 }, { 100, 0 } }, { -100, 0 }, { 50, 0 }), Error);
	CHECK(P2Chain::OneSided({ { 0, 0 }, { 0.6, 0 } }).numChildren() == 1);
}
