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

TEST_CASE("Physics2DMotion.follows_the_origin_at_the_world_frequency")
{
	P2World world{ P2WorldSettings{ .frequency = 120 } };
	auto floor = world.createBody({ .type = P2Kinematic, .angle = 10_deg }, RectF{ 50, -50, 100, 100 });
	CHECK_FALSE(floor.hasTarget());
	floor.setTargetTransform({ 1000, 0 }, 100_deg);
	CHECK(floor.getPos() == Vec2::Zero());
	world.step();
	CHECK(floor.getPos().x > 0);
	CHECK(floor.getPos().x < 1000);
	CHECK(floor.getAngle() > 10_deg);
	CHECK(floor.getAngle() < 100_deg);

	for (int32 i = 0; i < 120; ++i)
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

TEST_CASE("Physics2DMotion.wakes_only_when_the_target_changes")
{
	P2World world;
	auto floor = world.createBody({ .type = P2Kinematic, .lockRotation = true, .isAwake = false }, Circle{ 0, 0, 100 });
	REQUIRE_FALSE(floor.isAwake());
	// The requested speed is below Box2D's default sleep threshold.
	floor.setTargetTransform({ 0.05, 0 }, 0);
	CHECK(floor.isAwake());
	world.step();
	CHECK(floor.getPos().x == Test::Approx(0.05));

	// The rotation lock prevents reaching this target. Repeated requests should still allow sleep.
	for (int32 i = 0; i < 120; ++i)
	{
		floor.setTargetTransform({ 100, 0 }, 90_deg);
		world.step();
	}
	CHECK_FALSE(floor.isAwake());
	CHECK(floor.getAngle() == 0);
	CHECK(floor.getPos().x == Test::Approx(100));
	floor.setTargetTransform({ 100.05, 0 }, 90_deg);
	CHECK(floor.isAwake());
	world.step();
	CHECK(floor.getPos().x == Test::Approx(100.05));
}

TEST_CASE("Physics2DMotion.cancelling_clears_both_target_velocities")
{
	P2World world;
	auto mover = world.createKinematic(Circle{ 0, 0, 50 });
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
	auto first = world.createKinematic(Circle{ 0, 0, 50 });
	auto second = world.createKinematic(Circle{ 400, 0, 50 });
	first.setTargetTransform({ 100, 0 }, 0);
	second.setTargetTransform({ 500, 0 }, 0);
	auto view = world.findBody(first.id());
	REQUIRE(view);
	first.reset();
	auto replacement = world.createKinematic(Circle{ 200, 0, 50 });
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
	auto floor = world.createStatic(RectF{ 0, 0, 100, 100 });
	auto ball = world.createDynamic(Circle{ 0, 300, 50 });
	auto disabled = world.createBody({ .type = P2Kinematic, .isEnabled = false }, Circle{ 100, 100, 50 });
	CHECK_THROWS_AS(floor.setTargetTransform({ 100, 200 }, 0), Error);
	CHECK_THROWS_AS(ball.setTargetTransform({ 100, 200 }, 0), Error);
	CHECK_THROWS_AS(disabled.setTargetTransform({ 100, 200 }, 0), Error);
	CHECK_FALSE(disabled.hasTarget());
}
