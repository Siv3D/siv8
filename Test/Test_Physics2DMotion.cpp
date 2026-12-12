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
	auto floor = world.createBody({ .type = P2Kinematic, .angle = 10_deg }, RectF{ 0.5, -0.5, 1, 1 });
	CHECK_FALSE(floor.hasTarget());
	floor.setTargetTransform({ 10, 0 }, 100_deg);
	CHECK(floor.getPos() == Vec2::Zero());
	world.step();
	CHECK(floor.getPos().x > 0);
	CHECK(floor.getPos().x < 10);
	CHECK(floor.getAngle() > 10_deg);
	CHECK(floor.getAngle() < 100_deg);

	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	CHECK(floor.hasTarget());
	CHECK_FALSE(floor.isAwake());
	CHECK(floor.getPos().x == Test::Approx(10));
	CHECK(floor.getPos().y == Test::Approx(0));
	CHECK(floor.getAngle() == Test::Approx(100_deg));
	CHECK(floor.getVelocity().isZero());
	CHECK(floor.getAngularVelocity() == 0);

	floor.setTargetTransform({ 11, 0 }, 100_deg);
	world.step();
	CHECK(floor.getPos().x == Test::Approx(11));
	world.step();
	CHECK(floor.getPos().x == Test::Approx(11));
	CHECK(floor.getVelocity().isZero());
}

TEST_CASE("Physics2DMotion.wakes_only_when_the_target_changes")
{
	P2World world;
	auto floor = world.createBody({ .type = P2Kinematic, .lockRotation = true, .isAwake = false }, Circle{ 0, 0, 1 });
	REQUIRE_FALSE(floor.isAwake());
	// The requested speed is below Box2D's default sleep threshold.
	floor.setTargetTransform({ 0.0005, 0 }, 0);
	CHECK(floor.isAwake());
	world.step();
	CHECK(floor.getPos().x == Test::Approx(0.0005));

	// The rotation lock prevents reaching this target. Repeated requests should still allow sleep.
	for (int32 i = 0; i < 120; ++i)
	{
		floor.setTargetTransform({ 1, 0 }, 90_deg);
		world.step();
	}
	CHECK_FALSE(floor.isAwake());
	CHECK(floor.getAngle() == 0);
	CHECK(floor.getPos().x == Test::Approx(1));
	floor.setTargetTransform({ 1.0005, 0 }, 90_deg);
	CHECK(floor.isAwake());
	world.step();
	CHECK(floor.getPos().x == Test::Approx(1.0005));
}

TEST_CASE("Physics2DMotion.cancelling_clears_both_target_velocities")
{
	P2World world;
	auto mover = world.createKinematic(Circle{ 0, 0, 0.5 });
	mover.setTargetTransform({ 12, 0 }, 90_deg);
	world.step();
	REQUIRE(mover.getVelocity().x > 0);
	REQUIRE(mover.getAngularVelocity() > 0);

	SECTION("stop")
	{
		mover.stopTarget();
	}
	SECTION("position")
	{
		mover.setPos({ -2, 4 });
		CHECK(mover.getPos() == Vec2(-2, 4));
	}
	SECTION("transform")
	{
		mover.setTransform({ 0, 1 }, 0);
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
		mover.setVelocity({ 2, 1 });
		CHECK_FALSE(mover.hasTarget());
		mover.stopTarget();
		CHECK(mover.getVelocity() == Vec2(2, 1));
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
	auto first = world.createKinematic(Circle{ 0, 0, 0.5 });
	auto second = world.createKinematic(Circle{ 4, 0, 0.5 });
	first.setTargetTransform({ 1, 0 }, 0);
	second.setTargetTransform({ 5, 0 }, 0);
	auto view = world.findBody(first.id());
	REQUIRE(view);
	first.reset();
	auto replacement = world.createKinematic(Circle{ 2, 0, 0.5 });
	CHECK_FALSE(replacement.hasTarget());
	CHECK_THROWS_AS(view->setTargetTransform({ 7, 0 }, 0), Error);
	second.setTargetTransform({ 6, 0 }, 0);
	world.step();
	CHECK(replacement.getPos() == Vec2(2, 0));
	CHECK(second.getPos().x == Test::Approx(6));
	second.stopTarget();
	world.step();
	CHECK(second.getPos().x == Test::Approx(6));
}

TEST_CASE("Physics2DMotion.rejects_nonkinematic_and_disabled_bodies")
{
	P2World world;
	auto floor = world.createStatic(RectF{ 0, 0, 1, 1 });
	auto ball = world.createDynamic(Circle{ 0, 3, 0.5 });
	auto disabled = world.createBody({ .type = P2Kinematic, .isEnabled = false }, Circle{ 1, 1, 0.5 });
	CHECK_THROWS_AS(floor.setTargetTransform({ 1, 2 }, 0), Error);
	CHECK_THROWS_AS(ball.setTargetTransform({ 1, 2 }, 0), Error);
	CHECK_THROWS_AS(disabled.setTargetTransform({ 1, 2 }, 0), Error);
	CHECK_FALSE(disabled.hasTarget());
}
