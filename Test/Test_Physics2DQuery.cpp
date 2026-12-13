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

TEST_CASE("Physics2DQuery.nearest_uses_shape_distance_and_current_pose")
{
	P2World world;
	CHECK_FALSE(world.findNearest({ 0, 0 }, 100));
	CHECK_THROWS_AS((void)world.findNearest({ 0, 0 }, -1), Error);

	const auto ball = world.createStaticCircle({ -30, 0 }, 10).addCircleSensor({ 34, 0 }, 10);
	const auto sensor = ball.shape(1);
	auto wall = world.createKinematicRect(RectF{ 10, -20, 300, 40 }, { .filter = { .category = 2, .mask = 4 }, .tag = 42 });
	const Vec2 inside{ 0.1, 1.2 };
	const auto hit = world.findNearest(inside, 0);
	REQUIRE(hit);
	CHECK(hit->shape == sensor.id());
	CHECK(hit->point == inside);
	CHECK(hit->distance == 0);

	// The wall has a more distant center than the ball, but a closer edge.
	constexpr P2QueryFilter solids{ .target = P2QueryTarget::Solids };
	const auto edge = world.findNearest({ 0, 0 }, 200, solids);
	REQUIRE(edge);
	CHECK(edge->body == wall.id());
	CHECK(edge->tag == 42);
	CHECK(edge->distance == Test::Approx(10));
	CHECK(edge->point.distanceFrom(Vec2{ 10, 0 }) < 1e-4);
	CHECK_FALSE(world.findNearest({ 0, 0 }, 9.99, solids));
	CHECK_FALSE(world.findNearest({ -22, 8 }, 1, solids)); // Inside the circle's AABB, outside the disk.
	CHECK(world.findNearest({ 0, 0 }, 10, { .excludeBody = ball.id() }));
	CHECK_FALSE(world.findNearest({ 0, 0 }, 10, { .category = 1, .mask = 2 }));
	CHECK(world.findNearest({ 0, 0 }, 10, { .category = 4, .mask = 2 }));
	CHECK_FALSE(world.findNearest({ 0, 0 }, 200, { .target = P2QueryTarget::Sensors, .excludeShape = sensor.id() }));

	wall.setAngle(90_deg);
	const auto next = world.findNearest({ 0, 0 }, 20, { .excludeShape = sensor.id() });
	REQUIRE(next);
	CHECK(next->shape == ball.shape().id());
	CHECK(next->point.distanceFrom(Vec2{ -20, 0 }) < 1e-4);
}

TEST_CASE("Physics2DQuery.nearest_in_a_hole_and_on_both_sides_of_a_chain")
{
	P2World world;
	const auto frame = world.createStaticPolygon(Polygon{
		{ { -64, -64 }, { 64, -64 }, { 64, 64 }, { -64, 64 } },
		Array<Array<Vec2>>{ { { -32, -32 }, { -32, 32 }, { 32, 32 }, { 32, -32 } } }
	});
	CHECK_FALSE(world.findNearest({ 12, 0 }, 19));
	const auto inner = world.findNearest({ 12, 0 }, 21);
	REQUIRE(inner);
	CHECK(inner->body == frame.id());
	CHECK(inner->point.distanceFrom(Vec2{ 32, 0 }) < 1e-4);
	CHECK(inner->distance == Test::Approx(20));
	CHECK_FALSE(world.findNearest({ 12, 0 }, 200, { .excludeShape = frame.shape().id() }));

	const auto chain = world.createStaticChain(P2Chain::OneSided({ { -64, 200 }, { 0, 200 }, { 64, 200 } }));
	for (const double dy : { -10.0, 0.0, 10.0 })
	{
		// The adjacent segment's expanded bounds also contain this point.
		const auto hit = world.findNearest({ 1.1, (200 + dy) }, Abs(dy));
		REQUIRE(hit);
		CHECK(hit->shape == chain.shape().id());
		CHECK(hit->child == 1);
		CHECK(hit->point == Vec2(1.1, 200));
		CHECK(hit->distance == Abs(dy));
	}
}

TEST_CASE("Physics2DQuery.overlap_uses_current_geometry_and_both_masks")
{
	P2World world;
	constexpr uint64 layer = (uint64{ 1 } << 62);
	constexpr uint64 visitor = (uint64{ 1 } << 59);
	auto body = world.createStaticCircle(Circle{ 0, 0, 50 }, { .filter = { .category = layer, .mask = visitor }, .tag = 42 });
	const auto sensor = body.addSensor(Circle{ 0, 0, 25 });
	const auto hidden = world.createStaticCircle(Circle{ 0, 0, 50 }, { .filter = { .mask = 0 } });
	const Circle area{ 0, 0, 10 };
	CHECK(world.overlapShape(area).size() == 2);
	CHECK(world.overlapShape(area, { .excludeBody = body.id() }).isEmpty());
	CHECK(world.overlapShape(area, { .category = 1, .mask = layer }).isEmpty());
	CHECK_FALSE(world.hasOverlap(area, { .category = 1, .mask = layer }));
	CHECK_FALSE(world.hasOverlap(area, { .excludeBody = body.id() }));
	CHECK(world.hasOverlap(area, { .category = visitor, .mask = layer }));
	const auto picked = world.pick(area.center, { .category = visitor, .mask = layer });
	REQUIRE(picked);
	CHECK(picked->shape == body.shape().id());
	const auto lowLayer = world.overlapShape(area, { .category = visitor, .mask = 1 });
	REQUIRE(lowLayer.size() == 1);
	CHECK(lowLayer.front().shape == sensor);
	const auto solid = world.overlapShape(area, { .category = visitor, .mask = layer });
	REQUIRE(solid.size() == 1);
	CHECK(solid.front().tag == 42);
	CHECK(solid.front().shape == body.shape().id());
	const auto sensors = world.overlapShape(area, { .excludeShape = body.shape().id() });
	REQUIRE(sensors.size() == 1);
	CHECK(sensors.front().shape == sensor);

	Array<P2ShapeInfo> dst;
	dst.reserve(4);
	const auto capacity = dst.capacity();
	const auto overlaps = world.overlapShape(Circle{ 100.04, 0, 50 }, dst);
	CHECK(overlaps.data() == dst.data());
	CHECK(overlaps.size() == 1);
	REQUIRE(dst.size() == 1);
	CHECK(dst.front().body == body.id());
	world.overlapShape(Circle{ 100.06, 0, 50 }, dst);
	CHECK(dst.isEmpty());
	CHECK(world.hasOverlap(Circle{ 100.04, 0, 50 }));
	CHECK_FALSE(world.hasOverlap(Circle{ 100.06, 0, 50 }));
	body.setPos({ 300, 0 });
	CHECK(world.overlapShape(area).isEmpty());
	CHECK_FALSE(world.hasOverlap(area));
	CHECK_FALSE(world.pick(area.center));
	world.overlapShape(Circle{ 300, 0, 10 }, dst, { .target = P2QueryTarget::Sensors });
	REQUIRE(dst.size() == 1);
	CHECK(dst.front().shape == sensor);
	CHECK(dst.capacity() == capacity);
	CHECK_THROWS_AS((void)world.overlapShape(Circle{ 0, 0, 0 }), Error);
	CHECK_THROWS_AS((void)world.hasOverlap(Circle{ 0, 0, 0 }), Error);
}

TEST_CASE("Physics2DQuery.overlap_bodies_once_per_matching_body")
{
	P2World world;
	auto cart = world.createDynamicCircle({ 0, 0 }, 10).addCircle({ 30, 0 }, 10).addCircleSensor(40);
	const auto ball = world.createDynamicCircle({ -50, 0 }, 10);
	const auto outside = world.createDynamicCircle({ 200, 0 }, 10);
	const Circle area{ 0, 0, 80 };
	for (auto& body : world.overlapBodies(area))
	{
		body.applyVelocityChange((body.getWorldCenter() - area.center).withLength(100));
	}
	CHECK(cart.getVelocity().x == Test::Approx(100));
	CHECK(ball.getVelocity().x == Test::Approx(-100));
	CHECK(outside.getVelocity().isZero());

	Array<P2BodyRef> dst;
	dst.reserve(4);
	const auto capacity = dst.capacity();
	const auto solids = world.overlapBodies(area, dst, { .target = P2QueryTarget::Solids });
	REQUIRE(solids.size() == 2);
	CHECK(solids.data() == dst.data());
	const RectF bounds{ -80, -80, 160, 160 };
	const auto filtered = world.overlapBodies(bounds, { .target = P2QueryTarget::Solids,
		.excludeBody = ball.id(), .excludeShape = cart.shape().id() });
	REQUIRE(filtered.size() == 1);
	CHECK(filtered.front().id() == cart.id());

	const auto sensors = world.overlapBodies(bounds, dst, { .target = P2QueryTarget::Sensors });
	REQUIRE(sensors.size() == 1);
	CHECK(sensors.front().id() == cart.id());
	cart.reset();
	const auto other = world.createDynamicCircle({ 0, 0 }, 10);
	CHECK_FALSE(sensors.front());
	CHECK(world.overlapBodies(area, dst, { .target = P2QueryTarget::Sensors }).empty());
	CHECK(dst.isEmpty());
	CHECK(dst.capacity() == capacity);
	CHECK_THROWS_AS((void)world.overlapBodies(Circle{ 0, 0, 0 }), Error);
}

TEST_CASE("Physics2DQuery.closest_accepted_hit_and_initial_overlap")
{
	P2World world;
	const Circle start{ 500, 100, 25 };
	const Vec2 delta{ 1000, 0 };
	const auto self = world.createDynamicCircle(start);
	const auto zone = world.createStaticCircle(Circle{ 600, 100, 25 }, { .isSensor = true });
	const auto far = world.createStaticRect(RectF{ 1200, 0, 10, 200 });
	const auto nearBody = world.createKinematicRect(RectF{ 800, 0, 10, 200 }, { .tag = 17 });

	const auto initial = world.shapeCast(start, delta);
	REQUIRE(initial);
	CHECK(initial->body == self.id());
	CHECK(initial->distance == 0);
	CHECK(initial->normal == Vec2::Zero());
	CHECK(world.shapeCastAll(start, Vec2::Zero()).size() == 1);
	CHECK_FALSE(world.shapeCast(start, Vec2::Zero(), { .excludeBody = self.id() }));
	const auto first = world.shapeCast(start, delta, { .excludeBody = self.id() });
	REQUIRE(first);
	CHECK(first->body == zone.id());

	const P2QueryFilter filter{ .target = P2QueryTarget::Solids, .excludeBody = self.id() };
	const auto closest = world.shapeCast(start, delta, filter);
	REQUIRE(closest);
	CHECK(closest->body == nearBody.id());
	CHECK(closest->tag == 17);
	CHECK(closest->normal.distanceFrom(Vec2{ -1, 0 }) < 1e-6);
	CHECK(Abs(closest->point.x - 800) < 1);
	CHECK(Abs(closest->point.y - 100) < 1);
	CHECK(Abs(closest->distance - 275) < 1);
	CHECK(closest->distance == Test::Approx(closest->fraction * delta.length()));
	CHECK_FALSE(world.shapeCast(start, -delta, filter));
	CHECK_THROWS_AS((void)world.shapeCast(Circle{ 0, 0, -100 }, delta), Error);
	CHECK(world.shapeCastAll(start, delta).size() == 4);

	Array<P2ShapeCastHit> dst;
	dst.reserve(8);
	const auto capacity = dst.capacity();
	const auto hits = world.shapeCastAll(start, delta, dst, filter);
	CHECK(hits.data() == dst.data());
	CHECK(hits.size() == 2);
	REQUIRE(dst.size() == 2);
	CHECK(dst[0].body != dst[1].body);
	CHECK((dst[0].body == far.id() || dst[1].body == far.id()));
	world.shapeCastAll(start, -delta, dst, filter);
	CHECK(dst.isEmpty());
	CHECK(dst.capacity() == capacity);
}

TEST_CASE("Physics2DQuery.stop_clip_and_throw_across_trees")
{
	P2World world;
	const auto a = world.createStaticCircle(Circle{ 200, 0, 25 });
	const auto b = world.createKinematicCircle(Circle{ 400, 0, 25 });
	const auto c = world.createDynamicCircle(Circle{ 600, 0, 25 });
	const Circle area{ 400, 0, 300 };
	const Circle start{ 0, 0, 25 };
	const Vec2 delta{ 1000, 0 };

	int32 count = 0;
	world.forEachOverlap(area, [&](const P2ShapeInfo&) { ++count; return false; });
	CHECK(count == 1);
	for (const auto action : { P2CastAction::Continue, P2CastAction::Stop, P2CastAction::Clip })
	{
		count = 0;
		world.forEachShapeCastHit(start, delta, [&](const P2ShapeCastHit&)
		{
			++count;
			return action;
		});
		CHECK(count == ((action == P2CastAction::Continue) ? 3 : 1));
	}

	struct Failure {};
	count = 0;
	CHECK_THROWS_AS(world.forEachOverlap(area, [&](const P2ShapeInfo&) -> bool
	{
		++count;
		throw Failure{};
	}), Failure);
	CHECK(count == 1);
	count = 0;
	CHECK_THROWS_AS(world.forEachShapeCastHit(start, delta, [&](const P2ShapeCastHit&) -> P2CastAction
	{
		++count;
		throw Failure{};
	}), Failure);
	CHECK(count == 1);
	world.step();
}

TEST_CASE("Physics2DQuery.nested_visits_and_deferred_destruction")
{
	auto world = std::make_unique<P2World>();
	auto first = world->createStaticCircle(Circle{ 0, 0, 100 });
	auto second = world->createKinematicCircle(Circle{ 0, 0, 100 });
	second.setTargetTransform({ 10, 0 }, 0);
	const auto view = world->findBody(second.id());
	REQUIRE(view);
	const Circle area{ 0, 0, 100 };
	world->forEachOverlap(area, [&](const P2ShapeInfo&)
	{
		CHECK_THROWS_AS(world->step(), Error);
		CHECK_THROWS_AS(world->clear(), Error);
		CHECK_THROWS_AS((void)world->createStaticCircle(area), Error);
		CHECK_THROWS_AS(first.setPos({ 1000, 0 }), Error);
		CHECK_THROWS_AS(first.shape().setFilter({}), Error);
		CHECK_THROWS_AS(first.shape().setSurface({}), Error);
		CHECK_THROWS_AS(second.stopTarget(), Error);
		world->forEachOverlap(area, [&](const P2ShapeInfo&)
		{
			second.reset();
			return false;
		});
		CHECK(view->isValid());
		CHECK(world->overlapShape(area).size() == 2);
		return false;
	});
	CHECK_FALSE(view->isValid());
	CHECK(world->numBodies() == 1);
	auto transient = world->createDynamicCircle(area);
	struct Failure {};
	CHECK_THROWS_AS(world->forEachOverlap(area, [&](const P2ShapeInfo&) -> bool
	{
		transient.reset();
		throw Failure{};
	}), Failure);
	CHECK(world->numBodies() == 1);
	world->step();
	world->forEachShapeCastHit(area, { 100, 0 }, [&](const P2ShapeCastHit& hit)
	{
		world.reset();
		CHECK(hit.body == first.id());
		return P2CastAction::Continue;
	});
	CHECK_FALSE(first.isValid());
}

TEST_CASE("Physics2DQuery.all_checkpoints_on_both_sweeps")
{
	P2World world;
	Array<P2Body> gates;
	for (int32 i = 0; i < 12; ++i)
	{
		gates << world.createStaticRect(RectF{ (10.0 + i * 30.0), -30, 1, 60 },
			{ .tag = static_cast<uint64>(i), .isSensor = true });
	}
	const P2QueryFilter filter{ .target = P2QueryTarget::Sensors };
	for (const double direction : { 1.0, -1.0 })
	{
		const Circle start{ (200 - 200 * direction), 0, 5 };
		const auto hits = world.shapeCastAll(start, { 400 * direction, 0 }, filter);
		REQUIRE(hits.size() == gates.size());
		HashSet<P2BodyID> seen;
		for (const auto& hit : hits)
		{
			REQUIRE(hit.tag < gates.size());
			CHECK(hit.body == gates[hit.tag].id());
			CHECK(seen.insert(hit.body).second);
		}
	}
}

TEST_CASE("Physics2DQuery.fast_sensor_crossings")
{
	for (const int32 workers : { 1, 4 })
	{
		// Match the 4 m sweep in the Box2D sensor candidate limit reproduction.
		const P2WorldSettings settings{ .gravity = { 0, 0 }, .frequency = 60, .subSteps = 4, .workerCount = workers };
		P2World world{ settings };
		Array<P2Body> zones;
		const P2ShapeDef sensor{ .filter = { .category = 1, .mask = 2 }, .isSensor = true };
		zones << world.createStaticCircle(Circle{ 0, 0, 10 }, sensor);
		for (int32 i = 0; i < 12; ++i)
		{
			zones << world.createStaticCircle(Circle{ (15.0 * i), 20.5, 10 }, sensor);
		}
		auto ball = world.createDynamicCircle(Circle{ -200, 0, 10 }, { .filter = { .category = 2, .mask = 1 } });
		const P2QueryFilter filter{ .category = 2, .mask = 1, .target = P2QueryTarget::Sensors };
		for (const double dx : { 400.0, -400.0 })
		{
			const Circle start{ ball.getPos(), 10 };
			const auto hits = world.shapeCastAll(start, { dx, 0 }, filter);
			REQUIRE(hits.size() == 1);
			CHECK(hits.front().body == zones.front().id());
			ball.setVelocity({ dx * settings.frequency.count(), 0 });
			world.step();
			CHECK(ball.getPos().x == Test::Approx(start.center.x + dx));
			CHECK(world.overlapShape(Circle{ ball.getPos(), 10 }, filter).isEmpty());
		}
	}
}
