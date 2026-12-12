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

TEST_CASE("Physics2DQuery.overlap_uses_current_geometry_and_both_masks")
{
	P2World world;
	constexpr uint64 layer = (uint64{ 1 } << 62);
	constexpr uint64 visitor = (uint64{ 1 } << 59);
	auto body = world.createStatic(Circle{ 0, 0, 0.5 }, { .filter = { .category = layer, .mask = visitor }, .tag = 42 });
	const auto sensor = body.addSensor(Circle{ 0, 0, 0.25 });
	const auto hidden = world.createStatic(Circle{ 0, 0, 0.5 }, { .filter = { .mask = 0 } });
	const Circle area{ 0, 0, 0.1 };
	CHECK(world.overlapShape(area).size() == 2);
	CHECK(world.overlapShape(area, { .excludeBody = body.id() }).isEmpty());
	CHECK(world.overlapShape(area, { .category = 1, .mask = layer }).isEmpty());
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
	world.overlapShape(Circle{ 1.0004, 0, 0.5 }, dst);
	REQUIRE(dst.size() == 1);
	CHECK(dst.front().body == body.id());
	world.overlapShape(Circle{ 1.0006, 0, 0.5 }, dst);
	CHECK(dst.isEmpty());
	body.setPos({ 3, 0 });
	CHECK(world.overlapShape(area).isEmpty());
	world.overlapShape(Circle{ 3, 0, 0.1 }, dst, { .target = P2QueryTarget::Sensors });
	REQUIRE(dst.size() == 1);
	CHECK(dst.front().shape == sensor);
	CHECK(dst.capacity() == capacity);
	CHECK_THROWS_AS((void)world.overlapShape(Circle{ 0, 0, 0 }), Error);
}

TEST_CASE("Physics2DQuery.closest_accepted_hit_and_initial_overlap")
{
	P2World world;
	const Circle start{ 5, 1, 0.25 };
	const Vec2 delta{ 10, 0 };
	const auto self = world.createDynamic(start);
	const auto zone = world.createStatic(Circle{ 6, 1, 0.25 }, { .isSensor = true });
	const auto far = world.createStatic(RectF{ 12, 0, 0.1, 2 });
	const auto nearBody = world.createKinematic(RectF{ 8, 0, 0.1, 2 }, { .tag = 17 });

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
	CHECK(Abs(closest->point.x - 8) < 0.01);
	CHECK(Abs(closest->point.y - 1) < 0.01);
	CHECK(Abs(closest->distance - 2.75) < 0.01);
	CHECK(closest->distance == Test::Approx(closest->fraction * delta.length()));
	CHECK_FALSE(world.shapeCast(start, -delta, filter));
	CHECK_THROWS_AS((void)world.shapeCast(Circle{ 0, 0, -1 }, delta), Error);
	CHECK(world.shapeCastAll(start, delta).size() == 4);

	Array<P2ShapeCastHit> dst;
	dst.reserve(8);
	const auto capacity = dst.capacity();
	world.shapeCastAll(start, delta, dst, filter);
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
	const auto a = world.createStatic(Circle{ 2, 0, 0.25 });
	const auto b = world.createKinematic(Circle{ 4, 0, 0.25 });
	const auto c = world.createDynamic(Circle{ 6, 0, 0.25 });
	const Circle area{ 4, 0, 3 };
	const Circle start{ 0, 0, 0.25 };
	const Vec2 delta{ 10, 0 };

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
	auto first = world->createStatic(Circle{ 0, 0, 1 });
	auto second = world->createKinematic(Circle{ 0, 0, 1 });
	second.setTargetTransform({ 0.1, 0 }, 0);
	const auto view = world->findBody(second.id());
	REQUIRE(view);
	const Circle area{ 0, 0, 1 };
	world->forEachOverlap(area, [&](const P2ShapeInfo&)
	{
		CHECK_THROWS_AS(world->step(), Error);
		CHECK_THROWS_AS(world->clear(), Error);
		CHECK_THROWS_AS((void)world->createStatic(area), Error);
		CHECK_THROWS_AS(first.setPos({ 10, 0 }), Error);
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
	auto transient = world->createDynamic(area);
	struct Failure {};
	CHECK_THROWS_AS(world->forEachOverlap(area, [&](const P2ShapeInfo&) -> bool
	{
		transient.reset();
		throw Failure{};
	}), Failure);
	CHECK(world->numBodies() == 1);
	world->step();
	world->forEachShapeCastHit(area, { 1, 0 }, [&](const P2ShapeCastHit& hit)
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
		gates << world.createStatic(RectF{ (0.1 + i * 0.3), -0.3, 0.01, 0.6 },
			{ .tag = static_cast<uint64>(i), .isSensor = true });
	}
	const P2QueryFilter filter{ .target = P2QueryTarget::Sensors };
	for (const double direction : { 1.0, -1.0 })
	{
		const Circle start{ (2.0 - 2.0 * direction), 0, 0.05 };
		const auto hits = world.shapeCastAll(start, { 4 * direction, 0 }, filter);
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
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .workerCount = workers } };
		Array<P2Body> zones;
		const P2ShapeDef sensor{ .filter = { .category = 1, .mask = 2 }, .isSensor = true };
		zones << world.createStatic(Circle{ 0, 0, 0.1 }, sensor);
		for (int32 i = 0; i < 12; ++i)
		{
			zones << world.createStatic(Circle{ (0.15 * i), 0.205, 0.1 }, sensor);
		}
		auto ball = world.createDynamic(Circle{ -2, 0, 0.1 }, { .filter = { .category = 2, .mask = 1 } });
		const P2QueryFilter filter{ .category = 2, .mask = 1, .target = P2QueryTarget::Sensors };
		for (const double dx : { 4.0, -4.0 })
		{
			const Circle start{ ball.getPos(), 0.1 };
			const auto hits = world.shapeCastAll(start, { dx, 0 }, filter);
			REQUIRE(hits.size() == 1);
			CHECK(hits.front().body == zones.front().id());
			ball.setVelocity({ dx * 60, 0 });
			world.step();
			CHECK(world.overlapShape(Circle{ ball.getPos(), 0.1 }, filter).isEmpty());
		}
	}
}
