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
	const auto disk = world.createStatic(Circle{ 4, 3, 1 }, { .tag = 42 });
	const auto zone = world.createKinematic(RectF{ 3, 2, 2, 2 }, { .isSensor = true });
	const auto edge = world.createStatic(Line{ 3, 3, 5, 3 });
	const RectF corner{ 4.8, 3.8, 0.1, 0.1 };
	const P2QueryFilter solids{ .target = P2QueryTarget::Solids };
	CHECK(world.overlapShape(corner, solids).isEmpty());
	CHECK(world.overlapPoint(corner.center(), solids).isEmpty());
	const auto candidates = world.overlapAABB(corner, solids);
	REQUIRE(candidates.size() == 1);
	CHECK(candidates.front().body == disk.id());
	CHECK(candidates.front().tag == 42);
	CHECK(world.overlapPoint({ 4, 3 }).size() == 2);
	CHECK(world.overlapAABB(RectF{ 4, 3, 0, 0 }).size() == 3);
	CHECK(world.overlapPoint({ 4, 3 }, { .excludeBody = zone.id() }).size() == 1);

	Array<P2ShapeInfo> dst;
	world.overlapAABB(RectF{ 3, 2, 2, 2 }, dst, { .excludeShape = edge.shape().id() });
	REQUIRE(dst.size() == 2);
	world.overlapPoint({ 4, 3 }, dst, { .target = P2QueryTarget::Sensors });
	REQUIRE(dst.size() == 1);
	CHECK(dst.front().body == zone.id());
	CHECK_THROWS_AS((void)world.overlapAABB(RectF{ 0, 0, -1, 1 }), Error);
}

TEST_CASE("Physics2DCast.ray_distance_and_accepted_hits")
{
	constexpr uint64 category = (uint64{ 1 } << 62);
	constexpr uint64 mask = (uint64{ 1 } << 59);
	P2World world;
	const auto self = world.createStatic(Circle{ 2, 3, 0.5 });
	const auto zone = world.createStatic(Circle{ 3, 3, 0.25 }, { .isSensor = true });
	const auto wall = world.createKinematic(RectF{ 5, 2, 1, 2 }, { .filter = { category, mask }, .tag = 23 });
	const auto far = world.createDynamic(Circle{ 9, 3, 0.5 });
	const Ray2D ray{ { 2, 3 }, { 4, 0 } };
	const auto first = world.raycast(ray, 10);
	REQUIRE(first);
	CHECK(first->body == zone.id());
	CHECK(first->distance == Test::Approx(0.75));
	const auto hit = world.raycast(ray, 10, { .target = P2QueryTarget::Solids });
	REQUIRE(hit);
	CHECK(hit->body == wall.id());
	CHECK(hit->tag == 23);
	CHECK(hit->fraction == Test::Approx(0.3));
	CHECK(hit->distance == Test::Approx(3));
	CHECK(hit->point.distanceFrom(Vec2{ 5, 3 }) < 1e-5);
	CHECK(hit->normal == Vec2(-1, 0));

	const P2QueryFilter filter{ .category = mask, .mask = category };
	CHECK_FALSE(world.raycast(ray, 2.99, filter));
	CHECK(world.raycast(ray, 3, filter));
	CHECK_FALSE(world.raycast(ray, 3, { .category = 1, .mask = category }));
	CHECK_FALSE(world.raycast(ray, 0));
	CHECK_THROWS_AS((void)world.raycast(ray, -1), Error);
	CHECK(world.raycastAll(ray, 10).size() == 3);
	Array<P2RaycastHit> dst;
	dst.reserve(4);
	const auto capacity = dst.capacity();
	world.raycastAll(ray, 10, dst, { .target = P2QueryTarget::Solids, .excludeBody = wall.id() });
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
		RectF{ 0, 0, 1, 1 }.asPolygon(), RectF{ 2, 0, 1, 1 }.asPolygon() });
	const Ray2D ray{ { 0.5, 0.5 }, { 1, 0 } };
	const auto hits = world.raycastAll(ray, 4);
	REQUIRE(hits.size() == 1);
	CHECK(hits.front().shape == body.shape().id());
	CHECK(hits.front().child == 1);
	CHECK(hits.front().distance == Test::Approx(1.5));
	CHECK_FALSE(world.raycast(ray, 4, { .excludeShape = body.shape().id() }));
	CHECK_FALSE(world.raycast(Ray2D{ { 2, 0.5 }, { 1, 0 } }, 4));
}

TEST_CASE("Physics2DCast.visitors_across_body_types")
{
	P2World world;
	const auto a = world.createStatic(Circle{ 2, 0, 0.25 });
	const auto b = world.createKinematic(Circle{ 4, 0, 0.25 });
	auto c = world.createDynamic(Circle{ 6, 0, 0.25 });
	const Ray2D ray{ { 0, 0 }, { 1, 0 } };
	for (const auto action : { P2CastAction::Continue, P2CastAction::Stop, P2CastAction::Clip })
	{
		int32 count = 0;
		world.forEachRaycastHit(ray, 10, [&](const P2RaycastHit&)
		{
			++count;
			return action;
		});
		CHECK(count == ((action == P2CastAction::Continue) ? 3 : 1));
	}

	int32 count = 0;
	world.forEachAABBOverlap(RectF{ 0, -1, 8, 2 }, [&](const P2ShapeInfo&) { ++count; return false; });
	CHECK(count == 1);
	struct Failure {};
	const auto view = world.findBody(c.id());
	REQUIRE(view);
	CHECK_THROWS_AS(world.forEachRaycastHit(ray, 10, [&](const P2RaycastHit&) -> P2CastAction
	{
		CHECK_THROWS_AS(world.step(), Error);
		world.forEachPointOverlap({ 6, 0 }, [&](const P2ShapeInfo&)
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
	const auto wall = world.createStatic(RectF{ 4, -1, 1, 2 });
	const auto nearBody = world.createKinematic(Circle{ 2, 0, 0.25 });
	const auto farBody = world.createDynamic(Circle{ 6, 0, 0.25 });
	int32 count = 0;
	const auto visit = [&](const P2ShapeInfo& info)
	{
		++count;
		CHECK(info.body != farBody.id());
		return ((info.body == wall.id()) ? P2CastAction::Clip : P2CastAction::Continue);
	};
	world.forEachRaycastHit(Ray2D{}, 10, visit);
	CHECK(count == 2);
	count = 0;
	world.forEachShapeCastHit(Circle{ 0, 0, 0.1 }, { 10, 0 }, visit);
	CHECK(count == 2);
}

TEST_CASE("Physics2DCast.convex_overlaps_and_sweeps")
{
	P2World world;
	const auto zone = world.createStatic(RectF{ 0.75, -0.25, 0.5, 0.5 }, { .isSensor = true });
	const auto wall = world.createStatic(RectF{ 5, -1, 1, 2 });
	const P2QueryFilter solids{ .target = P2QueryTarget::Solids };
	const Vec2 translation{ 10, 0 };
	const P2QueryShape shapes[]{
		Circle{ 1, 0, 0.5 },
		RectF{ 0.5, -0.25, 1, 0.5 },
		RoundRect{ 0.5, -0.25, 1, 0.5, 0.125 },
		P2Capsule{ Line{ 0.75, 0, 1.25, 0 }, 0.25 },
		Line{ 0.5, 0, 1.5, 0 },
		Triangle{ { 0.5, -0.25 }, { 1.5, 0 }, { 0.5, 0.25 } },
		Quad{ { 0.5, -0.25 }, { 1.5, -0.25 }, { 1.5, 0.25 }, { 0.5, 0.25 } },
	};
	Array<P2ShapeInfo> overlaps;
	Array<P2ShapeCastHit> hits;
	for (const auto& shape : shapes)
	{
		CAPTURE(shape.index());
		world.overlapShape(shape, overlaps);
		REQUIRE(overlaps.size() == 1);
		CHECK(overlaps.front().body == zone.id());
		const auto hit = world.shapeCast(shape, translation, solids);
		REQUIRE(hit);
		CHECK(hit->body == wall.id());
		CHECK(Abs(hit->distance - 3.5) < 0.01);
		CHECK(Abs(hit->point.x - 5) < 0.01);
		world.shapeCastAll(shape, translation, hits, solids);
		REQUIRE(hits.size() == 1);
		CHECK(hits.front().distance == hit->distance);
	}

	const RectF box{ 0.5, -0.25, 1, 0.5 };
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
	CHECK_THROWS_AS((void)world.shapeCast(RectF{ 1, 0, 0, 1 }, translation), Error);
	const Quad concave{ { 0, 0 }, { 1, 0 }, { 0.25, 0.25 }, { 0, 1 } };
	CHECK_THROWS_AS((void)world.overlapShape(concave), Error);
}
