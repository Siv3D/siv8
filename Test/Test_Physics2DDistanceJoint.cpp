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

static_assert(not std::is_copy_constructible_v<P2DistanceJoint>);
static_assert(std::is_nothrow_move_constructible_v<P2DistanceJoint>);
static_assert(std::is_nothrow_move_assignable_v<P2DistanceJoint>);

namespace
{
	void Step(P2World& world, const int32 count)
	{
		for (int32 i = 0; i < count; ++i)
		{
			world.step();
		}
	}
}

TEST_CASE("Physics2DDistanceJoint.world_anchors_follow_rotated_bodies")
{
	P2World world;
	auto a = world.createBody({ .pos = { 2, 3 }, .angle = 90_deg }, Circle{ 0, 0, 0.5 });
	auto b = world.createBody({ .type = P2Dynamic, .pos = { 5, 3 }, .angle = -90_deg }, Circle{ 0, 0, 0.5 });
	auto joint = world.createDistanceJoint(a, b, { 2, 4 }, { 5, 4 }, { .collideConnected = true });
	CHECK(joint.getCollideConnected());
	CHECK(joint.getAnchorA().distanceFrom(Vec2{ 2, 4 }) < 1e-5);
	CHECK(joint.getAnchorB().distanceFrom(Vec2{ 5, 4 }) < 1e-5);
	CHECK(joint.isFixedLength());
	CHECK(joint.getLength() == Test::Approx(3));
	a.setTransform(a.getPos(), 0);
	b.setTransform(b.getPos(), 0);
	CHECK(joint.getLength() == Test::Approx(1));
	CHECK(joint.getRestLength() == Test::Approx(3));
	joint.setRestLength(1);
	CHECK(joint.isFixedLength());
	CHECK(joint.getRestLength() == 1);

	const auto id = joint.id();
	auto moved = std::move(joint);
	CHECK_FALSE(joint.isValid());
	CHECK(moved.id() == id);
	b.reset();
	CHECK_FALSE(moved.isValid());
	CHECK_THROWS_AS((void)moved.getLength(), Error);
	CHECK_THROWS_AS(moved.setMotor(1, 1), Error);
}

TEST_CASE("Physics2DDistanceJoint.motor_limits_and_fixed_length")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto a = world.createStatic(Circle{ 0, 0, 0.1 });
	const auto b = world.createDynamic(RectF{ 0.5, -0.5, 1, 1 });
	auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
	const auto id = joint.id();
	joint.setLimits(0.75, 1.25);
	CHECK(joint.hasLimits());
	CHECK(joint.getLowerLimit() == 0.75);
	CHECK(joint.getUpperLimit() == 1.25);
	CHECK_FALSE(joint.isFixedLength());
	CHECK_FALSE(joint.isSpringEnabled());
	joint.setMotor(3, 30);
	Step(world, 60);
	CHECK(Abs(joint.getLength() - 1.25) < 0.005);
	joint.setMotor(-3, 30);
	Step(world, 60);
	CHECK(Abs(joint.getLength() - 0.75) < 0.005);

	joint.setSpring(3);
	CHECK(joint.hasLimits());
	CHECK(joint.isMotorEnabled());
	CHECK(joint.isSpringEnabled());
	CHECK(joint.getSpringDampingRatio() == 1);
	joint.setLimits(2, 2);
	CHECK(joint.isFixedLength());
	CHECK(joint.getRestLength() == 2);
	CHECK_FALSE(joint.hasLimits());
	CHECK_FALSE(joint.isSpringEnabled());
	CHECK_FALSE(joint.isMotorEnabled());
	Step(world, 60);
	CHECK(joint.getLength() == Test::Approx(2));
	CHECK(joint.id() == id);
}

TEST_CASE("Physics2DDistanceJoint.release_loaded_rope")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 10 } } };
	const auto a = world.createStatic(Circle{ 0, 0, 0.1 });
	const auto b = world.createDynamic(RectF{ -0.5, 0.25, 1, 1 });
	auto rope = world.createRopeJoint(a, b, a.getPos(), b.getPos(), 1);
	CHECK(rope.getLength() == Test::Approx(0.75));
	CHECK(rope.getRestLength() == 1);
	CHECK_FALSE(rope.isFixedLength());
	CHECK_FALSE(rope.isSpringEnabled());
	CHECK(rope.hasLimits());
	CHECK(rope.getLowerLimit() == Test::Approx(0.005));
	CHECK(rope.getUpperLimit() == 1);
	world.step();
	CHECK(b.getVelocity().y == Test::Approx(10.0 / 60));
	Step(world, 120);
	CHECK(Abs(rope.getLength() - 1) < 0.005);
	CHECK(rope.getReactionForce().y == Test::Approx(-10).epsilon(1e-3));
	rope.disableLimits();
	CHECK_FALSE(rope.hasLimits());
	CHECK(b.isAwake());
	Step(world, 60);
	CHECK(rope.getReactionForce().length() < 1e-5);
	CHECK(b.getVelocity().y == Test::Approx(10));
	rope.setFixedLength(rope.getLength());
	CHECK(rope.isFixedLength());
	Step(world, 120);
	CHECK(Abs(b.getVelocity().y) < 0.001);
	CHECK(rope.getReactionForce().y == Test::Approx(-10).epsilon(1e-3));
	CHECK(rope.getSpringForce() == 0);
}

TEST_CASE("Physics2DDistanceJoint.unchanged_settings_allow_sleep")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto a = world.createStatic(Circle{ 0, 0, 0.1 });
	const auto b = world.createDynamic(RectF{ 0.5, -0.5, 1, 1 });
	auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
	Step(world, 120);
	REQUIRE_FALSE(b.isAwake());
	joint.setFixedLength(1.000000001);
	CHECK_FALSE(b.isAwake());

	joint.setLimits(0, 2.1);
	joint.setSpring(3.1, 0.7);
	joint.setMotor(0, 1.1);
	Step(world, 120);
	REQUIRE_FALSE(b.isAwake());
	joint.setRestLength(1.000000001);
	joint.setLimits(0, 2.1);
	joint.setSpring(3.1, 0.7);
	joint.setMotor(0, 1.1);
	CHECK_FALSE(b.isAwake());
	joint.setMotor(1, 1.1);
	CHECK(b.isAwake());
	joint.disableMotor();
	joint.setMotor(1, 1.1);
	CHECK(joint.isMotorEnabled());
	joint.setFixedLength(1);
	CHECK(joint.isFixedLength());
}

TEST_CASE("Physics2DDistanceJoint.stopped_spring_leaves_no_force")
{
	for (const bool zeroFrequency : { false, true })
	{
		CAPTURE(zeroFrequency);
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .enableSleep = false } };
		const auto a = world.createStatic(Circle{ 0, 0, 0.1 });
		const auto b = world.createDynamic(RectF{ 0.5, -0.5, 1, 1 });
		auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
		joint.setRestLength(1.01);
		joint.setSpring(3, 0.7);
		CHECK(joint.getSpringFrequency() == 3);
		CHECK(joint.getSpringDampingRatio() == Test::Approx(0.7));
		world.step();
		const double speed = b.getVelocity().x;
		CHECK(speed > 0);
		CHECK(joint.getSpringForce() > 0);
		CHECK(joint.getReactionForce().x == Test::Approx(joint.getSpringForce()));
		if (zeroFrequency)
		{
			joint.setSpring(0);
		}
		else
		{
			joint.disableSpring();
		}
		CHECK_FALSE(joint.isFixedLength());
		CHECK_FALSE(joint.isSpringEnabled());
		CHECK(joint.getSpringForce() == 0);
		Step(world, 60);
		CHECK(b.getVelocity().x == Test::Approx(speed));
		CHECK(joint.getSpringForce() == 0);
	}
}

TEST_CASE("Physics2DDistanceJoint.motor_wakes_and_releases")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto a = world.createStatic(Circle{ 0, 0, 0.1 });
	const auto b = world.createDynamic(RectF{ 0.5, -0.5, 1, 1 });
	auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
	Step(world, 120);
	REQUIRE_FALSE(b.isAwake());
	joint.setMotor(100, 6);
	CHECK(b.isAwake());
	CHECK_FALSE(joint.isFixedLength());
	CHECK(joint.getMotorSpeed() == 100);
	CHECK(joint.getMaxMotorForce() == 6);
	world.step();
	CHECK(joint.getMotorForce() == Test::Approx(6));
	CHECK(b.getVelocity().x == Test::Approx(0.1));
	joint.setMotor(100, 0);
	CHECK_FALSE(joint.isMotorEnabled());
	Step(world, 60);
	CHECK(b.getVelocity().x == Test::Approx(0.1));
	CHECK(joint.getMotorForce() == 0);
	joint.setLimits(0, 2);
	joint.setSpring(3);
	joint.setMotor(0, 6);
	joint.disableMotor();
	CHECK_FALSE(joint.isMotorEnabled());
	CHECK(joint.hasLimits());
	CHECK(joint.isSpringEnabled());
}

TEST_CASE("Physics2DDistanceJoint.tension_only_spring")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto a = world.createBody({});
	auto b = world.createDynamic(RectF{ 0.5, -0.5, 1, 1 });
	auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
	const auto defaults = joint.getSpringForceRange();
	joint.setSpring(5);
	joint.setSpringForceRange(-6, 0);
	CHECK_THROWS_AS(joint.setSpringForceRange(3, 1), Error);
	CHECK(joint.getSpringForceRange() == std::pair{ -6.0, 0.0 });
	b.setPos({ 2, 0 });
	world.step();
	CHECK(joint.getSpringForce() == Test::Approx(-6));
	CHECK(b.getVelocity().x == Test::Approx(-0.1));
	b.setPos({ 0.5, 0 });
	b.setVelocity({ 0, 0 });
	world.step();
	CHECK(joint.getSpringForce() == 0);
	CHECK(Abs(b.getVelocity().x) < 1e-6);
	joint.resetSpringForceRange();
	CHECK(joint.getSpringForceRange() == defaults);
	world.step();
	CHECK(joint.getSpringForce() > 0);
}

TEST_CASE("Physics2DDistanceJoint.invalid_settings_preserve_constraints")
{
	P2World world;
	const auto a = world.createStatic(Circle{ 0, 0, 0.1 });
	const auto b = world.createDynamic(RectF{ 0.5, -0.5, 1, 1 });
	CHECK_THROWS_AS((void)world.createDistanceJoint(a, b, { 0, 0 }, { 0.004, 0 }), Error);
	CHECK_THROWS_AS((void)world.createRopeJoint(a, b, a.getPos(), b.getPos(), 0.005), Error);
	CHECK(world.numJoints() == 0);
	auto joint = world.createDistanceJoint(a, b, { 0, 0 }, { 0.005, 0 });
	CHECK(joint.getRestLength() == Test::Approx(0.005));
	joint.setSpring(0);
	joint.setMotor(1, 0);
	CHECK(joint.isFixedLength());
	joint.setLimits(0, 2);
	CHECK_THROWS_AS(joint.setFixedLength(0), Error);
	CHECK_THROWS_AS(joint.setRestLength(-1), Error);
	CHECK_THROWS_AS(joint.setLimits(2, 1), Error);
	CHECK_THROWS_AS(joint.setLimits(0, 0.005), Error);
	CHECK_THROWS_AS(joint.setMotor(1, -1), Error);
	CHECK_THROWS_AS(joint.setSpring(-1), Error);
	CHECK_THROWS_AS(joint.setSpring(1, -1), Error);
	CHECK(joint.hasLimits());
	CHECK(joint.getUpperLimit() == 2);
	CHECK(joint.getRestLength() == Test::Approx(0.005));
	CHECK_FALSE(joint.isMotorEnabled());
	CHECK_FALSE(joint.isSpringEnabled());
}
