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

TEST_CASE("Physics2DMotion.damping")
{
	P2World world;
	auto body = world.createBody({ .type = P2Dynamic, .velocity = { 100, 0 }, .angularVelocity = 4,
		.linearDamping = 0.25, .angularDamping = 0.5 }, Circle{ 0, 0, 50 });
	CHECK(body.getLinearDamping() == 0.25);
	CHECK(body.getAngularDamping() == 0.5);
	body.setLinearDamping(0).setAngularDamping(0);
	world.step();
	CHECK(body.getVelocity().x == 100);
	CHECK(body.getAngularVelocity() == 4);

	body.setLinearDamping(1).setAngularDamping(2);
	CHECK_THROWS_AS(body.setLinearDamping(-1), Error);
	CHECK_THROWS_AS(body.setAngularDamping(-1), Error);
	CHECK(body.getLinearDamping() == 1);
	CHECK(body.getAngularDamping() == 2);
	world.step();
	CHECK(body.getVelocity().x > 0);
	CHECK(body.getVelocity().x < 100);
	CHECK(body.getAngularVelocity() > 0);
	CHECK(body.getAngularVelocity() < 4);

	body.setAwake(false).setLinearDamping(0).setAngularDamping(0);
	CHECK_FALSE(body.isAwake());
}

TEST_CASE("Physics2DMotion.fixed_rotation_preserves_translation_locks")
{
	P2World world;
	for (const bool lockX : { false, true })
	{
		auto body = world.createBody({ .type = P2Dynamic, .angularVelocity = 4, .lockX = lockX, .lockY = !lockX },
			Circle{ 0, 0, 50 });
		const double inertia = body.getInertia();
		REQUIRE(inertia > 0);
		CHECK_FALSE(body.isFixedRotation());
		body.setFixedRotation(true);
		CHECK(body.isFixedRotation());
		CHECK(body.getAngularVelocity() == 0);
		CHECK(body.getInertia() == 0);
		body.setAngularVelocity(4);
		world.step();
		CHECK(body.getAngle() == 0);

		body.setFixedRotation(false).setAngularVelocity(4).setVelocity({ 100, 100 });
		CHECK_FALSE(body.isFixedRotation());
		CHECK(body.getInertia() == Test::Approx(inertia));
		world.step();
		CHECK(body.getAngle() > 0);
		const Vec2 pos = body.getPos();
		CHECK((lockX ? pos.x : pos.y) == 0);
		CHECK((lockX ? pos.y : pos.x) > 0);
	}
}

TEST_CASE("Physics2DMotion.motion_settings_during_a_query")
{
	P2World world;
	const Circle area{ 0, 0, 50 };
	auto body = world.createDynamicCircle(area);
	bool visited = false;
	world.forEachOverlap(area, [&](const P2ShapeInfo&)
	{
		visited = true;
		CHECK_THROWS_AS(body.setLinearDamping(1), Error);
		CHECK_THROWS_AS(body.setAngularDamping(2), Error);
		CHECK_THROWS_AS(body.setFixedRotation(true), Error);
		return false;
	});
	CHECK(visited);
	CHECK(body.getLinearDamping() == 0);
	CHECK(body.getAngularDamping() == 0);
	CHECK_FALSE(body.isFixedRotation());
}

TEST_CASE("Physics2DMotion.follows_the_origin_at_the_world_frequency")
{
	constexpr int32 frequency = 90;
	P2World world{ P2WorldSettings{ .frequency = frequency, .subSteps = 3 } };
	auto floor = world.createBody({ .type = P2Kinematic, .angle = 10_deg }, RectF{ 50, -50, 100, 100 });
	CHECK_FALSE(floor.hasTarget());
	floor.setTargetTransform({ 1000, 0 }, 100_deg);
	CHECK(floor.getPos() == Vec2::Zero());
	world.step();
	CHECK(floor.getPos().x > 0);
	CHECK(floor.getPos().x < 1000);
	CHECK(floor.getAngle() > 10_deg);
	CHECK(floor.getAngle() < 100_deg);

	for (int32 i = 0; i < frequency; ++i)
	{
		world.step();
	}
	CHECK(floor.hasTarget());
	CHECK_FALSE(floor.isAwake());
	CHECK(floor.getPos().x == Test::Approx(1000));
	CHECK(floor.getPos().y == Test::Approx(0));
	CHECK(floor.getAngle() == Test::Approx(100_deg));
	CHECK(floor.getVelocity().isZero());
	CHECK(floor.getAngularVelocity() == 0);

	floor.setTargetTransform({ 1100, 0 }, 100_deg);
	world.step();
	CHECK(floor.getPos().x == Test::Approx(1100));
	world.step();
	CHECK(floor.getPos().x == Test::Approx(1100));
	CHECK(floor.getVelocity().isZero());
}

TEST_CASE("Physics2DMotion.wakes_when_the_target_or_rotation_lock_changes")
{
	P2World world;
	auto floor = world.createBody({ .type = P2Kinematic, .lockRotation = true, .isAwake = false }, Circle{ 0, 0, 100 });
	REQUIRE_FALSE(floor.isAwake());
	// Request 3 cm/s, below Box2D's default sleep threshold.
	constexpr double offset = (3.0 / P2WorldSettings{}.frequency.count());
	floor.setTargetTransform({ offset, 0 }, 0);
	CHECK(floor.isAwake());
	world.step();
	CHECK(floor.getPos().x == Test::Approx(offset));

	// The rotation lock prevents reaching this target. Repeated requests should still allow sleep.
	for (int32 i = 0; i < 120; ++i)
	{
		floor.setTargetTransform({ 100, 0 }, 90_deg);
		world.step();
	}
	CHECK_FALSE(floor.isAwake());
	CHECK(floor.getAngle() == 0);
	CHECK(floor.getPos().x == Test::Approx(100));

	SECTION("new position")
	{
		floor.setTargetTransform({ (100 + offset), 0 }, 90_deg);
		CHECK(floor.isAwake());
		world.step();
		CHECK(floor.getPos().x == Test::Approx(100 + offset));
	}
	SECTION("release rotation lock")
	{
		floor.setAngularDamping(2).setFixedRotation(true);
		CHECK_FALSE(floor.isAwake());
		floor.setFixedRotation(false);
		CHECK(floor.hasTarget());
		CHECK(floor.isAwake());
		world.step();
		CHECK(floor.getAngle() > 0);
	}
}

TEST_CASE("Physics2DMotion.cancelling_clears_both_target_velocities")
{
	P2World world;
	auto mover = world.createKinematicCircle(Circle{ 0, 0, 50 });
	mover.setTargetTransform({ 1200, 0 }, 90_deg);
	world.step();
	REQUIRE(mover.getVelocity().x > 0);
	REQUIRE(mover.getAngularVelocity() > 0);

	SECTION("stop")
	{
		mover.stopTarget();
	}
	SECTION("position")
	{
		mover.setPos({ -200, 400 });
		CHECK(mover.getPos() == Vec2(-200, 400));
	}
	SECTION("transform")
	{
		mover.setTransform({ 0, 100 }, 0);
		CHECK(mover.getAngle() == 0);
	}
	SECTION("disable")
	{
		mover.setEnabled(false);
		CHECK_FALSE(mover.hasTarget());
		mover.setEnabled(true);
	}
	SECTION("linear velocity")
	{
		mover.setVelocity({ 200, 100 });
		CHECK_FALSE(mover.hasTarget());
		mover.stopTarget();
		CHECK(mover.getVelocity() == Vec2(200, 100));
		CHECK(mover.getAngularVelocity() == 0);
		return;
	}
	SECTION("angular velocity")
	{
		mover.setAngularVelocity(-1);
		CHECK_FALSE(mover.hasTarget());
		CHECK(mover.getVelocity().isZero());
		CHECK(mover.getAngularVelocity() == -1);
		return;
	}
	CHECK_FALSE(mover.hasTarget());
	CHECK(mover.getVelocity().isZero());
	CHECK(mover.getAngularVelocity() == 0);
	const Vec2 pos = mover.getPos();
	world.step();
	CHECK(mover.getPos() == pos);
}

TEST_CASE("Physics2DMotion.removing_a_target_and_reusing_the_body_slot")
{
	P2World world;
	auto first = world.createKinematicCircle(Circle{ 0, 0, 50 });
	auto second = world.createKinematicCircle(Circle{ 400, 0, 50 });
	first.setTargetTransform({ 100, 0 }, 0);
	second.setTargetTransform({ 500, 0 }, 0);
	auto view = world.findBody(first.id());
	REQUIRE(view);
	first.reset();
	auto replacement = world.createKinematicCircle(Circle{ 200, 0, 50 });
	CHECK_FALSE(replacement.hasTarget());
	CHECK_THROWS_AS(view->setTargetTransform({ 700, 0 }, 0), Error);
	second.setTargetTransform({ 600, 0 }, 0);
	world.step();
	CHECK(replacement.getPos() == Vec2(200, 0));
	CHECK(second.getPos().x == Test::Approx(600));
	second.stopTarget();
	world.step();
	CHECK(second.getPos().x == Test::Approx(600));
}

TEST_CASE("Physics2DMotion.rejects_nonkinematic_and_disabled_bodies")
{
	P2World world;
	auto floor = world.createStaticRect(RectF{ 0, 0, 100, 100 });
	auto ball = world.createDynamicCircle(Circle{ 0, 300, 50 });
	auto disabled = world.createBody({ .type = P2Kinematic, .isEnabled = false }, Circle{ 100, 100, 50 });
	CHECK_THROWS_AS(floor.setTargetTransform({ 100, 200 }, 0), Error);
	CHECK_THROWS_AS(ball.setTargetTransform({ 100, 200 }, 0), Error);
	CHECK_THROWS_AS(disabled.setTargetTransform({ 100, 200 }, 0), Error);
	CHECK_FALSE(disabled.hasTarget());
}
