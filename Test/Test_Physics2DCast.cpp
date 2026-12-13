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

TEST_CASE("Physics2DCast.point_selection_and_aabb_candidates")
{
	P2World world;
	const auto disk = world.createStaticCircle(Circle{ 400, 300, 100 }, { .tag = 42 });
	const auto zone = world.createKinematicRect(RectF{ 300, 200, 200, 200 }, { .isSensor = true });
	const auto edge = world.createStaticLine(Line{ 300, 300, 500, 300 });
	const RectF corner{ 480, 380, 10, 10 };
	const P2QueryFilter solids{ .target = P2QueryTarget::Solids };
	CHECK(world.overlapShape(corner, solids).isEmpty());
	CHECK(world.overlapPoint(corner.center(), solids).isEmpty());
	CHECK_FALSE(world.hasOverlap(corner, solids));
	CHECK_FALSE(world.pick(corner.center(), solids));
	const auto candidates = world.overlapAABB(corner, solids);
	REQUIRE(candidates.size() == 1);
	CHECK(candidates.front().body == disk.id());
	CHECK(candidates.front().tag == 42);
	const Vec2 center{ 400, 300 };
	const auto choices = world.overlapPoint(center);
	REQUIRE(choices.size() == 2);
	const auto picked = world.pick(center);
	REQUIRE(picked);
	CHECK(choices.any([&](const P2ShapeInfo& choice) { return (choice.shape == picked->shape); }));
	const auto hit = world.pick(center, solids);
	REQUIRE(hit);
	CHECK(hit->body == disk.id());
	CHECK(hit->tag == 42);
	CHECK_FALSE(world.pick(center, { .target = P2QueryTarget::Solids, .excludeBody = disk.id() }));
	const auto other = world.pick(center, { .excludeShape = disk.shape().id() });
	REQUIRE(other);
	CHECK(other->body == zone.id());
	CHECK(world.overlapAABB(RectF{ 400, 300, 0, 0 }).size() == 3);
	CHECK(world.overlapPoint({ 400, 300 }, { .excludeBody = zone.id() }).size() == 1);

	Array<P2ShapeInfo> dst;
	const auto boxHits = world.overlapAABB(RectF{ 300, 200, 200, 200 }, dst, { .excludeShape = edge.shape().id() });
	CHECK(boxHits.data() == dst.data());
	REQUIRE(dst.size() == 2);
	const auto points = world.overlapPoint({ 400, 300 }, dst, { .target = P2QueryTarget::Sensors });
	CHECK(points.data() == dst.data());
	REQUIRE(dst.size() == 1);
	CHECK(dst.front().body == zone.id());
	CHECK_THROWS_AS((void)world.overlapAABB(RectF{ 0, 0, -100, 100 }), Error);
}

TEST_CASE("Physics2DCast.ray_distance_and_accepted_hits")
{
	constexpr uint64 category = (uint64{ 1 } << 62);
	constexpr uint64 mask = (uint64{ 1 } << 59);
	P2World world;
	const auto self = world.createStaticCircle(Circle{ 200, 300, 50 });
	const auto zone = world.createStaticCircle(Circle{ 300, 300, 25 }, { .isSensor = true });
	const auto wall = world.createKinematicRect(RectF{ 500, 200, 100, 200 }, { .filter = { category, mask }, .tag = 23 });
	const auto far = world.createDynamicCircle(Circle{ 900, 300, 50 });
	const Ray2D ray{ { 200, 300 }, { 4, 0 } };
	const auto first = world.raycast(ray, 1000);
	REQUIRE(first);
	CHECK(first->body == zone.id());
	CHECK(first->distance == Test::Approx(75));
	const auto hit = world.raycast(ray, 1000, { .target = P2QueryTarget::Solids });
	REQUIRE(hit);
	CHECK(hit->body == wall.id());
	CHECK(hit->tag == 23);
	CHECK(hit->fraction == Test::Approx(0.3));
	CHECK(hit->distance == Test::Approx(300));
	CHECK(hit->point.distanceFrom(Vec2{ 500, 300 }) < 1e-3);
	CHECK(hit->normal == Vec2(-1, 0));

	const P2QueryFilter filter{ .category = mask, .mask = category };
	CHECK_FALSE(world.raycast(ray, 299, filter));
	CHECK(world.raycast(ray, 300, filter));
	CHECK_FALSE(world.raycast(ray, 300, { .category = 1, .mask = category }));
	CHECK_FALSE(world.raycast(ray, 0));
	CHECK_THROWS_AS((void)world.raycast(ray, -100), Error);
	CHECK(world.raycastAll(ray, 1000).size() == 3);
	Array<P2RaycastHit> dst;
	dst.reserve(4);
	const auto capacity = dst.capacity();
	const auto hits = world.raycastAll(ray, 1000, dst, { .target = P2QueryTarget::Solids, .excludeBody = wall.id() });
	CHECK(hits.data() == dst.data());
	CHECK(hits.size() == 1);
	REQUIRE(dst.size() == 1);
	CHECK(dst.front().body == far.id());
	world.raycastAll(ray, 0, dst);
	CHECK(dst.isEmpty());
	CHECK(dst.capacity() == capacity);
}

TEST_CASE("Physics2DCast.ray_initial_overlap_is_per_child")
{
	P2World world;
	const auto body = world.createBody({}, MultiPolygon{
		RectF{ 0, 0, 100, 100 }.asPolygon(), RectF{ 200, 0, 100, 100 }.asPolygon() });
	const Ray2D ray{ { 50, 50 }, { 1, 0 } };
	const auto hits = world.raycastAll(ray, 400);
	REQUIRE(hits.size() == 1);
	CHECK(hits.front().shape == body.shape().id());
	CHECK(hits.front().child == 1);
	CHECK(hits.front().distance == Test::Approx(150));
	CHECK_FALSE(world.raycast(ray, 400, { .excludeShape = body.shape().id() }));
	CHECK_FALSE(world.raycast(Ray2D{ { 200, 50 }, { 1, 0 } }, 400));
}

TEST_CASE("Physics2DCast.visitors_across_body_types")
{
	P2World world;
	const auto a = world.createStaticCircle(Circle{ 200, 0, 25 });
	const auto b = world.createKinematicCircle(Circle{ 400, 0, 25 });
	auto c = world.createDynamicCircle(Circle{ 600, 0, 25 });
	const Ray2D ray{ { 0, 0 }, { 1, 0 } };
	for (const auto action : { P2CastAction::Continue, P2CastAction::Stop, P2CastAction::Clip })
	{
		int32 count = 0;
		world.forEachRaycastHit(ray, 1000, [&](const P2RaycastHit&)
		{
			++count;
			return action;
		});
		CHECK(count == ((action == P2CastAction::Continue) ? 3 : 1));
	}

	int32 count = 0;
	world.forEachAABBOverlap(RectF{ 0, -100, 800, 200 }, [&](const P2ShapeInfo&) { ++count; return false; });
	CHECK(count == 1);
	struct Failure {};
	const auto view = world.findBody(c.id());
	REQUIRE(view);
	CHECK_THROWS_AS(world.forEachRaycastHit(ray, 1000, [&](const P2RaycastHit&) -> P2CastAction
	{
		CHECK_THROWS_AS(world.step(), Error);
		world.forEachPointOverlap({ 600, 0 }, [&](const P2ShapeInfo&)
		{
			c.reset();
			return false;
		});
		CHECK(view->isValid());
		throw Failure{};
	}), Failure);
	CHECK_FALSE(view->isValid());
	world.step();
}

TEST_CASE("Physics2DCast.continue_preserves_an_earlier_clip")
{
	P2World world;
	const auto wall = world.createStaticRect(RectF{ 400, -100, 100, 200 });
	const auto nearBody = world.createKinematicCircle(Circle{ 200, 0, 25 });
	const auto farBody = world.createDynamicCircle(Circle{ 600, 0, 25 });
	int32 count = 0;
	const auto visit = [&](const P2ShapeInfo& info)
	{
		++count;
		CHECK(info.body != farBody.id());
		return ((info.body == wall.id()) ? P2CastAction::Clip : P2CastAction::Continue);
	};
	world.forEachRaycastHit(Ray2D{}, 1000, visit);
	CHECK(count == 2);
	count = 0;
	world.forEachShapeCastHit(Circle{ 0, 0, 10 }, { 1000, 0 }, visit);
	CHECK(count == 2);
}

TEST_CASE("Physics2DCast.convex_overlaps_and_sweeps")
{
	P2World world;
	const auto zone = world.createStaticRect(RectF{ 75, -25, 50, 50 }, { .isSensor = true });
	const auto wall = world.createStaticRect(RectF{ 500, -100, 100, 200 });
	const P2QueryFilter solids{ .target = P2QueryTarget::Solids };
	const Vec2 translation{ 1000, 0 };
	const P2QueryShape shapes[]{
		Circle{ 100, 0, 50 },
		RectF{ 50, -25, 100, 50 },
		RoundRect{ 50, -25, 100, 50, 12.5 },
		P2Capsule{ Line{ 75, 0, 125, 0 }, 25 },
		Line{ 50, 0, 150, 0 },
		Triangle{ { 50, -25 }, { 150, 0 }, { 50, 25 } },
		Quad{ { 50, -25 }, { 150, -25 }, { 150, 25 }, { 50, 25 } },
	};
	Array<P2ShapeInfo> overlaps;
	Array<P2ShapeCastHit> hits;
	for (const auto& shape : shapes)
	{
		CAPTURE(shape.index());
		world.overlapShape(shape, overlaps);
		REQUIRE(overlaps.size() == 1);
		CHECK(overlaps.front().body == zone.id());
		CHECK(world.hasOverlap(shape));
		CHECK_FALSE(world.hasOverlap(shape, solids));
		const auto hit = world.shapeCast(shape, translation, solids);
		REQUIRE(hit);
		CHECK(hit->body == wall.id());
		CHECK(Abs(hit->distance - 350) < 1);
		CHECK(Abs(hit->point.x - 500) < 1);
		world.shapeCastAll(shape, translation, hits, solids);
		REQUIRE(hits.size() == 1);
		CHECK(hits.front().distance == hit->distance);
	}

	const RectF box{ 50, -25, 100, 50 };
	const auto initial = world.shapeCastAll(box, Vec2::Zero());
	REQUIRE(initial.size() == 1);
	CHECK(initial.front().distance == 0);
	int32 count = 0;
	world.forEachOverlap(box, [&](const P2ShapeInfo&) { ++count; return true; });
	world.forEachShapeCastHit(box, translation, [&](const P2ShapeCastHit&)
	{
		++count;
		return P2CastAction::Stop;
	}, solids);
	CHECK(count == 2);
	CHECK_THROWS_AS((void)world.shapeCast(RectF{ 100, 0, 0, 100 }, translation), Error);
	const Quad concave{ { 0, 0 }, { 100, 0 }, { 25, 25 }, { 0, 100 } };
	CHECK_THROWS_AS((void)world.overlapShape(concave), Error);
	CHECK_THROWS_AS((void)world.hasOverlap(concave), Error);
}
