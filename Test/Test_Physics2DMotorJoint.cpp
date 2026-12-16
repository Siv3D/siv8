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

TEST_CASE("Physics2DMotorJoint.stop_one_drive_and_restart")
{
	// Reproduce the upstream warm-start case with a 6 N drive at 60 Hz.
	P2World world{ { .gravity = { 0, 0 }, .frequency = 60, .subSteps = 4, .enableSleep = false } };
	const auto base = world.createBody({ .type = P2Static, .pos = { 100, 0 }, .angle = 90_deg });
	const auto box = world.createDynamicRect(RectF{ -50, -50, 100, 100 });
	auto motor = world.createMotorJoint(base, box, { 0, 0 }, {
		.linearVelocity = { 10'000, 0 }, .maxVelocityForce = 600,
		.angularVelocity = 100, .maxVelocityTorque = 10'000,
	});
	const auto id = motor.id();
	const auto ref = world.findJoint(id);
	REQUIRE(ref);

	world.step();
	REQUIRE(box.getVelocity().x == Test::Approx(10));
	REQUIRE(box.getAngularVelocity() == Test::Approx(0.1));
	CHECK(motor.getReactionForce().x == Test::Approx(600));
	CHECK(motor.getReactionTorque() == Test::Approx(10'000));

	motor.setCollideConnected(true);
	motor.setLinearVelocity({ -500, 0 }, 0);
	CHECK(motor.id() == id);
	REQUIRE(ref->isValid());
	CHECK(ref->getBodyA() == base.id());
	CHECK(ref->getBodyB() == box.id());
	CHECK(ref->getCollideConnected());
	CHECK(world.numJoints() == 1);
	// The last step's outputs remain available until the next step.
	CHECK(ref->getReactionForce().x == Test::Approx(600));
	CHECK(ref->getReactionTorque() == Test::Approx(10'000));
	world.step();
	CHECK(ref->getReactionForce().isZero());
	CHECK(ref->getReactionTorque() == Test::Approx(10'000));
	for (int32 i = 1; i < 60; ++i)
	{
		world.step();
	}
	CHECK(box.getVelocity().x == Test::Approx(10));
	CHECK(box.getAngularVelocity() == Test::Approx(6.1));
	CHECK(motor.getReactionForce().isZero());

	// Changing a target or leaving a drive disabled must not clear the other drive.
	motor.setAngularVelocity(50, 10'000);
	motor.setLinearVelocity({ 100, 0 }, 0);
	CHECK(ref->getReactionTorque() == Test::Approx(10'000));
	motor.setAngularVelocity(0, 0);
	world.step();
	CHECK(box.getAngularVelocity() == Test::Approx(6.1));

	// A zero target with a positive limit brakes instead of disconnecting.
	motor.setLinearVelocity({ 0, 0 }, 6000);
	motor.setAngularVelocity(0, 1'000'000);
	world.step();
	CHECK(box.getVelocity().length() < 0.001);
	CHECK(Abs(box.getAngularVelocity()) < 1e-5);
}

TEST_CASE("Physics2DMotorJoint.stop_springs_by_frequency_or_limit")
{
	constexpr int32 stepsPerSecond = static_cast<int32>(P2WorldSettings{}.frequency.count());
	for (const bool byFrequency : { true, false })
	{
		CAPTURE(byFrequency);
		P2World world{ { .gravity = { 0, 0 }, .enableSleep = false } };
		const auto base = world.createBody({ .type = P2Static, .angle = 30_deg });
		auto box = world.createDynamicRect(RectF{ -50, -50, 100, 100 });
		auto motor = world.createMotorJoint(base, box, { 0, 0 }, {
			.linearSpringFrequency = 3_Hz, .maxSpringForce = 600,
			.angularSpringFrequency = 3, .maxSpringTorque = 10'000,
		});

		box.setTransform({ 25, 0 }, 0.25);
		world.step();
		const double vx = box.getVelocity().x;
		const double omega = box.getAngularVelocity();
		REQUIRE(vx < -1);
		REQUIRE(omega < -0.01);

		const Hertz frequency = (byFrequency ? 0_Hz : 3_Hz);
		motor.setLinearSpring(frequency, 0.5, (byFrequency ? 600 : 0));
		CHECK(motor.getAnchorA().length() < 0.001);
		CHECK(motor.getAnchorB().distanceFrom(box.getPos()) < 0.001);
		world.step();
		CHECK(box.getAngularVelocity() < omega);
		const auto settings = motor.getSettings();
		CHECK(settings.linearSpringFrequency == frequency);
		CHECK(settings.linearSpringDampingRatio == 0.5);
		CHECK(settings.angularSpringFrequency == 3_Hz);
		CHECK(settings.maxSpringTorque == 10'000);

		motor.setAngularSpring(frequency, 0.5, (byFrequency ? 10'000 : 0));
		const double stopped = box.getAngularVelocity();
		for (int32 i = 0; i < stepsPerSecond; ++i)
		{
			world.step();
		}
		CHECK(box.getVelocity().x == Test::Approx(vx));
		CHECK(box.getAngularVelocity() == Test::Approx(stopped));
		CHECK(motor.getReactionForce().isZero());
		CHECK(motor.getReactionTorque() == 0);

		motor.setLinearSpring(3_Hz, 1, 10'000);
		motor.setAngularSpring(settings.angularSpringFrequency, 1, 1'000'000);
		for (int32 i = 0; i < stepsPerSecond; ++i)
		{
			world.step();
		}
		CHECK(box.getPos().length() < 0.1);
		CHECK(Abs(box.getAngle()) < 0.001);
	}
}

TEST_CASE("Physics2DMotorJoint.validation_and_wake")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto base = world.createBody({ .type = P2Static });
	auto box = world.createDynamicRect(RectF{ -50, -50, 100, 100 });
	CHECK_THROWS_AS((void)world.createMotorJoint(base, box, { 0, 0 }, {}), Error);
	CHECK_THROWS_AS((void)world.createMotorJoint(base, box, { 0, 0 }, { .linearVelocity = { 100, 0 } }), Error);
	CHECK_THROWS_AS((void)world.createMotorJoint(base, box, { 0, 0 }, { .maxSpringTorque = 100'000 }), Error);
	CHECK_THROWS_AS((void)world.createMotorJoint(base, box, { 0, 0 }, { .maxVelocityForce = 100, .maxSpringForce = -100 }), Error);
	CHECK(world.numJoints() == 0);

	auto motor = world.createMotorJoint(base, box, { 0, 0 }, { .maxVelocityForce = 100 });
	box.setAwake(false);
	REQUIRE_FALSE(box.isAwake());
	motor.setLinearVelocity({ 0, 0 }, 100.0000001);
	motor.setAngularVelocity(0, 0);
	motor.setLinearSpring(0, 1, 0);
	motor.setAngularSpring(0, 1, 0);
	CHECK_FALSE(box.isAwake()); // The stored settings did not change at simulation precision.
	CHECK_THROWS_AS(motor.setLinearVelocity({ 200, 0 }, -100), Error);
	CHECK_THROWS_AS(motor.setAngularVelocity(3, -10'000), Error);
	CHECK_THROWS_AS(motor.setLinearSpring(-1, 1, 300), Error);
	CHECK_THROWS_AS(motor.setAngularSpring(1, -1, 30'000), Error);
	CHECK_FALSE(box.isAwake());
	CHECK(motor.getSettings().linearVelocity.isZero());
	CHECK(motor.getSettings().maxVelocityForce == 100);

	motor.setLinearVelocity({ -100, 0 }, 20'000);
	CHECK(box.isAwake());
	world.step();
	CHECK(box.getVelocity().x == Test::Approx(-100));
	box.reset();
	CHECK_FALSE(motor.isValid());
	CHECK_THROWS_AS(motor.setLinearVelocity({ 0, 0 }, 0), Error);
}

TEST_CASE("Physics2DMotorJoint.fixed_rotation_preserves_linear_reaction")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto base = world.createBody({});
	auto box = world.createDynamicRect({ 0, 0 }, 100);
	const auto check = [&](const P2JointRef& joint)
	{
		box.applyTorque(3'000).applyForce({ 0, 600 });
		world.step();
		box.setAwake(false);
		const auto force = joint.getReactionForce();
		REQUIRE(not force.isZero());
		REQUIRE(joint.getReactionTorque() != 0);

		box.setFixedRotation(true);
		CHECK(joint.getReactionTorque() == 0);
		CHECK(joint.getReactionForce() == force);
	};
	SECTION("Motor")
	{
		check(world.createMotorJoint(base, box, {}, { .maxVelocityForce = 600, .angularVelocity = 10, .maxVelocityTorque = 3'000 }));
	}
	SECTION("Slider")
	{
		check(world.createSliderJoint(base, box, {}, { 1, 0 }));
	}
	SECTION("Weld")
	{
		check(world.createWeldJoint(base, box, {}));
	}
}

TEST_CASE("Physics2DMotorJoint.weld_rotated_frames_and_softness")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto base = world.createBody({ .type = P2Static, .angle = 90_deg });
	auto box = world.createBody({ .type = P2Dynamic, .pos = { 200, 100 }, .angle = -30_deg }, RectF{ -50, -50, 100, 100 });
	auto weld = world.createWeldJoint(base, box, { 100, 100 });
	CHECK(weld.getAnchorA().distanceFrom(Vec2{ 100, 100 }) < 0.001);
	CHECK(weld.getAnchorB().distanceFrom(Vec2{ 100, 100 }) < 0.001);
	CHECK(weld.getLinearSpringFrequency() == 0);
	CHECK(weld.getAngularSpringFrequency() == 0);
	CHECK_THROWS_AS(weld.setLinearSpring(-1), Error);
	CHECK_THROWS_AS(weld.setAngularSpring(1, -1), Error);

	box.setAwake(false);
	weld.setLinearSpring(0, 0);
	weld.setAngularSpring(0, 0);
	CHECK_FALSE(box.isAwake());
	weld.setLinearSpring(2_Hz, 0.5);
	CHECK(box.isAwake());
	weld.setAngularSpring(3);
	CHECK(weld.getLinearSpringFrequency() == 2_Hz);
	CHECK(weld.getLinearSpringDampingRatio() == 0.5);
	CHECK(weld.getAngularSpringFrequency() == 3_Hz);
	CHECK(weld.getAngularSpringDampingRatio() == 1);
	box.setTransform({ 210, 100 }, -20_deg);
	world.step();
	CHECK(weld.getAnchorA().distanceFrom(weld.getAnchorB()) > 1);

	weld.setLinearSpring(0_Hz);
	weld.setAngularSpring(0_Hz);
	for (int32 i = 0; i < 60; ++i)
	{
		world.step();
	}
	CHECK(box.getPos().distanceFrom(Vec2{ 200, 100 }) < 0.1);
	CHECK(Abs(box.getAngle() + 30_deg) < 0.001);
}
