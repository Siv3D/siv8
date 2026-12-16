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
	constexpr int32 DefaultStepsPerSecond = static_cast<int32>(P2WorldSettings{}.frequency.count());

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
	auto a = world.createBody({ .pos = { 200, 300 }, .angle = 90_deg }, Circle{ 0, 0, 50 });
	auto b = world.createBody({ .type = P2Dynamic, .pos = { 500, 300 }, .angle = -90_deg }, Circle{ 0, 0, 50 });
	auto joint = world.createDistanceJoint(a, b, { 200, 400 }, { 500, 400 }, { .collideConnected = true });
	CHECK(joint.getCollideConnected());
	CHECK(joint.getAnchorA().distanceFrom(Vec2{ 200, 400 }) < 0.001);
	CHECK(joint.getAnchorB().distanceFrom(Vec2{ 500, 400 }) < 0.001);
	CHECK(joint.isFixedLength());
	CHECK(joint.getLength() == Test::Approx(300));
	a.setTransform(a.getPos(), 0);
	b.setTransform(b.getPos(), 0);
	CHECK(joint.getLength() == Test::Approx(100));
	CHECK(joint.getRestLength() == Test::Approx(300));
	joint.setRestLength(100);
	CHECK(joint.isFixedLength());
	CHECK(joint.getRestLength() == 100);

	const auto id = joint.id();
	auto moved = std::move(joint);
	CHECK_FALSE(joint.isValid());
	CHECK(moved.id() == id);
	b.reset();
	CHECK_FALSE(moved.isValid());
	CHECK_THROWS_AS((void)moved.getLength(), Error);
	CHECK_THROWS_AS(moved.setMotor(100, 100), Error);
}

TEST_CASE("Physics2DDistanceJoint.motor_limits_and_fixed_length")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto a = world.createStaticCircle(Circle{ 0, 0, 10 });
	const auto b = world.createDynamicRect(RectF{ 50, -50, 100, 100 });
	auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
	const auto id = joint.id();
	joint.setLimits(75, 125);
	CHECK(joint.hasLimits());
	CHECK(joint.getLowerLimit() == 75);
	CHECK(joint.getUpperLimit() == 125);
	CHECK_FALSE(joint.isFixedLength());
	CHECK_FALSE(joint.isSpringEnabled());
	joint.setMotor(300, 3000);
	Step(world, 60);
	CHECK(Abs(joint.getLength() - 125) < 0.5);
	joint.setMotorSpeed(-300);
	CHECK(joint.getMaxMotorForce() == 3000);
	CHECK(joint.hasLimits());
	Step(world, 60);
	CHECK(Abs(joint.getLength() - 75) < 0.5);

	joint.setSpring(3);
	CHECK(joint.hasLimits());
	CHECK(joint.isMotorEnabled());
	CHECK(joint.isSpringEnabled());
	CHECK(joint.getSpringDampingRatio() == 1);
	joint.setLimits(200, 200);
	CHECK(joint.isFixedLength());
	CHECK(joint.getRestLength() == 200);
	CHECK_FALSE(joint.hasLimits());
	CHECK_FALSE(joint.isSpringEnabled());
	CHECK_FALSE(joint.isMotorEnabled());
	Step(world, 60);
	CHECK(joint.getLength() == Test::Approx(200));
	CHECK(joint.id() == id);

	joint.setMotorSpeed(100);
	CHECK(joint.isFixedLength());
	CHECK_FALSE(joint.isMotorEnabled());
	joint.setMotorEnabled(true);
	CHECK_FALSE(joint.isFixedLength());
	CHECK(joint.isMotorEnabled());
	CHECK(joint.getMotorSpeed() == 100);
	CHECK(joint.getMaxMotorForce() == 3000);
	world.step();
	CHECK(joint.getLength() > 200);
}

TEST_CASE("Physics2DDistanceJoint.release_loaded_rope")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 1000 } } };
	const auto a = world.createStaticCircle(Circle{ 0, 0, 10 });
	const auto b = world.createDynamicRect(RectF{ -50, 25, 100, 100 });
	auto rope = world.createRopeJoint(a, b, a.getPos(), b.getPos(), 100);
	CHECK(rope.getLength() == Test::Approx(75));
	CHECK(rope.getRestLength() == 100);
	CHECK_FALSE(rope.isFixedLength());
	CHECK_FALSE(rope.isSpringEnabled());
	CHECK(rope.hasLimits());
	CHECK(rope.getLowerLimit() == Test::Approx(0.5));
	CHECK(rope.getUpperLimit() == 100);
	world.step();
	CHECK(b.getVelocity().y == Test::Approx(1000.0 / DefaultStepsPerSecond));
	Step(world, 120);
	CHECK(Abs(rope.getLength() - 100) < 0.5);
	CHECK(rope.getReactionForce().y == Test::Approx(-1000).epsilon(1e-3));
	rope.disableLimits();
	CHECK_FALSE(rope.hasLimits());
	CHECK(b.isAwake());
	Step(world, DefaultStepsPerSecond);
	CHECK(rope.getReactionForce().length() < 0.001);
	CHECK(b.getVelocity().y == Test::Approx(1000));
	rope.setFixedLength(rope.getLength());
	CHECK(rope.isFixedLength());
	Step(world, 120);
	CHECK(Abs(b.getVelocity().y) < 0.1);
	CHECK(rope.getReactionForce().y == Test::Approx(-1000).epsilon(1e-3));
	CHECK(rope.getSpringForce() == 0);
}

TEST_CASE("Physics2DDistanceJoint.unchanged_settings_allow_sleep")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto a = world.createStaticCircle(Circle{ 0, 0, 10 });
	const auto b = world.createDynamicRect(RectF{ 50, -50, 100, 100 });
	auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
	Step(world, 120);
	REQUIRE_FALSE(b.isAwake());
	joint.setFixedLength(100.0000001);
	CHECK_FALSE(b.isAwake());
	CHECK_THROWS_AS(joint.setMotorEnabled(true), Error);
	CHECK(joint.isFixedLength());
	CHECK_FALSE(b.isAwake());

	joint.setLimits(0, 210.1);
	joint.setSpring(3.1_Hz, 0.7);
	CHECK(joint.getSpringFrequency().count() == static_cast<double>(3.1f));
	joint.setMotor(0, 110.1);
	Step(world, 120);
	REQUIRE_FALSE(b.isAwake());
	joint.setRestLength(100.0000001);
	joint.setLimits(0, 210.1);
	joint.setSpring(3.1, 0.7);
	joint.setMotor(0, 110.1);
	joint.setMotorSpeed(0).setMotorEnabled(true);
	CHECK_FALSE(b.isAwake());
	joint.setMotorSpeed(100);
	CHECK(b.isAwake());
	joint.setMotorEnabled(false);
	joint.setMotor(100, 110.1);
	CHECK(joint.isMotorEnabled());
	joint.setFixedLength(100);
	CHECK(joint.isFixedLength());
}

TEST_CASE("Physics2DDistanceJoint.stopped_spring_leaves_no_force")
{
	for (const bool zeroFrequency : { false, true })
	{
		CAPTURE(zeroFrequency);
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .enableSleep = false } };
		const auto a = world.createStaticCircle(Circle{ 0, 0, 10 });
		const auto b = world.createDynamicRect(RectF{ 50, -50, 100, 100 });
		auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
		joint.setRestLength(101);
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
			joint.setSpring(0_Hz);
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

TEST_CASE("Physics2DDistanceJoint.motor_without_force_keeps_suspended_body_fixed")
{
	P2World world;
	const auto anchor = world.createBody({});
	const auto weight = world.createDynamicRect({ 0, 100 }, 100);
	auto joint = world.createDistanceJoint(anchor, weight, {}, weight.getPos()).setMotorSpeed(75);
	CHECK_THROWS_AS(joint.setMotorEnabled(true), Error);
	CHECK(joint.isFixedLength());
	CHECK_FALSE(joint.isMotorEnabled());
	CHECK(joint.getMotorSpeed() == 75);
	Step(world, DefaultStepsPerSecond);
	CHECK(Abs(joint.getLength() - 100) < 0.1);
}

TEST_CASE("Physics2DDistanceJoint.motor_wakes_and_releases")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto a = world.createStaticCircle(Circle{ 0, 0, 10 });
	const auto b = world.createDynamicRect(RectF{ 50, -50, 100, 100 });
	auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
	Step(world, 120);
	REQUIRE_FALSE(b.isAwake());
	// Give the 1 kg box 10 cm/s in one step, above the sleep threshold.
	constexpr double MaxForce = (10.0 * DefaultStepsPerSecond);
	joint.setMotor(10'000, MaxForce);
	CHECK(b.isAwake());
	CHECK_FALSE(joint.isFixedLength());
	CHECK(joint.getMotorSpeed() == 10'000);
	CHECK(joint.getMaxMotorForce() == MaxForce);
	world.step();
	CHECK(joint.getMotorForce() == Test::Approx(MaxForce));
	CHECK(b.getVelocity().x == Test::Approx(10));
	joint.setMotorSpeed(0);
	CHECK(joint.getMotorForce() == Test::Approx(MaxForce));
	joint.setMotor(10'000, 0);
	CHECK_THROWS_AS(joint.setMotorEnabled(true), Error);
	CHECK_FALSE(joint.isMotorEnabled());
	CHECK_FALSE(joint.isFixedLength());
	CHECK(joint.getMaxMotorForce() == 0);
	CHECK(joint.getMotorSpeed() == 10'000);
	CHECK(joint.getMotorForce() == 0);
	Step(world, DefaultStepsPerSecond);
	CHECK(b.getVelocity().x == Test::Approx(10));
	CHECK(joint.getMotorForce() == 0);
	joint.setLimits(0, 200);
	joint.setSpring(3);
	joint.setMotor(0, 600);
	joint.setMotorEnabled(false);
	joint.setMotorSpeed(-100);
	CHECK_FALSE(joint.isMotorEnabled());
	joint.setMotorEnabled(true);
	CHECK(joint.isMotorEnabled());
	CHECK(joint.getMotorSpeed() == -100);
	joint.setMotorEnabled(false);
	CHECK_FALSE(joint.isMotorEnabled());
	CHECK(joint.hasLimits());
	CHECK(joint.isSpringEnabled());
}

TEST_CASE("Physics2DDistanceJoint.tension_only_spring")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto a = world.createBody({});
	auto b = world.createDynamicRect(RectF{ 50, -50, 100, 100 });
	auto joint = world.createDistanceJoint(a, b, a.getPos(), b.getPos());
	const auto defaults = joint.getSpringForceRange();
	joint.setSpring(5);
	joint.setSpringForceRange(-600, 0);
	CHECK_THROWS_AS(joint.setSpringForceRange(300, 100), Error);
	CHECK(joint.getSpringForceRange() == std::pair{ -600.0, 0.0 });
	b.setPos({ 200, 0 });
	world.step();
	CHECK(joint.getSpringForce() == Test::Approx(-600));
	CHECK(b.getVelocity().x == Test::Approx(-600.0 / DefaultStepsPerSecond));
	b.setPos({ 50, 0 });
	b.setVelocity({ 0, 0 });
	world.step();
	CHECK(joint.getSpringForce() == 0);
	CHECK(Abs(b.getVelocity().x) < 1e-4);
	joint.resetSpringForceRange();
	CHECK(joint.getSpringForceRange() == defaults);
	world.step();
	CHECK(joint.getSpringForce() > 0);
}

TEST_CASE("Physics2DDistanceJoint.invalid_settings_preserve_constraints")
{
	P2World world;
	const auto a = world.createStaticCircle(Circle{ 0, 0, 10 });
	const auto b = world.createDynamicRect(RectF{ 50, -50, 100, 100 });
	CHECK_THROWS_AS((void)world.createDistanceJoint(a, b, { 0, 0 }, { 0.4, 0 }), Error);
	CHECK_THROWS_AS((void)world.createRopeJoint(a, b, a.getPos(), b.getPos(), 0.5), Error);
	CHECK(world.numJoints() == 0);
	auto joint = world.createDistanceJoint(a, b, { 0, 0 }, { 0.5, 0 });
	CHECK(joint.getRestLength() == Test::Approx(0.5));
	joint.setSpring(0);
	joint.setMotor(100, 0);
	CHECK(joint.isFixedLength());
	joint.setLimits(0, 200);
	CHECK_THROWS_AS(joint.setFixedLength(0), Error);
	CHECK_THROWS_AS(joint.setRestLength(-100), Error);
	CHECK_THROWS_AS(joint.setLimits(200, 100), Error);
	CHECK_THROWS_AS(joint.setLimits(0, 0.5), Error);
	CHECK_THROWS_AS(joint.setMotor(100, -100), Error);
	CHECK_THROWS_AS(joint.setSpring(-1), Error);
	CHECK_THROWS_AS(joint.setSpring(1, -1), Error);
	CHECK(joint.hasLimits());
	CHECK(joint.getUpperLimit() == 200);
	CHECK(joint.getRestLength() == Test::Approx(0.5));
	CHECK_FALSE(joint.isMotorEnabled());
	CHECK_FALSE(joint.isSpringEnabled());
}
