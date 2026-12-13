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
	P2World world{ { .gravity = { 0, 0 }, .enableSleep = false } };
	const auto base = world.createBody({ .type = P2Static, .pos = { 1, 0 }, .angle = 90_deg });
	const auto box = world.createDynamic(RectF{ -0.5, -0.5, 1, 1 });
	auto motor = world.createMotorJoint(base, box, { 0, 0 }, {
		.linearVelocity = { 100, 0 }, .maxVelocityForce = 6,
		.angularVelocity = 100, .maxVelocityTorque = 1,
	});
	const auto id = motor.id();
	const auto ref = world.findJoint(id);
	REQUIRE(ref);

	world.step();
	REQUIRE(box.getVelocity().x == Test::Approx(0.1));
	REQUIRE(box.getAngularVelocity() == Test::Approx(0.1));
	CHECK(motor.getReactionForce().x == Test::Approx(6));
	CHECK(motor.getReactionTorque() == Test::Approx(1));

	motor.setCollideConnected(true);
	motor.setLinearVelocity({ -5, 0 }, 0);
	CHECK(motor.id() == id);
	REQUIRE(ref->isValid());
	CHECK(ref->getBodyA() == base.id());
	CHECK(ref->getBodyB() == box.id());
	CHECK(ref->getCollideConnected());
	CHECK(world.numJoints() == 1);
	// The last step's outputs remain available until the next step.
	CHECK(ref->getReactionForce().x == Test::Approx(6));
	CHECK(ref->getReactionTorque() == Test::Approx(1));
	world.step();
	CHECK(ref->getReactionForce().isZero());
	CHECK(ref->getReactionTorque() == Test::Approx(1));
	for (int32 i = 1; i < 60; ++i)
	{
		world.step();
	}
	CHECK(box.getVelocity().x == Test::Approx(0.1));
	CHECK(box.getAngularVelocity() == Test::Approx(6.1));
	CHECK(motor.getReactionForce().isZero());

	// Changing a target or leaving a drive disabled must not clear the other drive.
	motor.setAngularVelocity(50, 1);
	motor.setLinearVelocity({ 1, 0 }, 0);
	CHECK(ref->getReactionTorque() == Test::Approx(1));
	motor.setAngularVelocity(0, 0);
	world.step();
	CHECK(box.getAngularVelocity() == Test::Approx(6.1));

	// A zero target with a positive limit brakes instead of disconnecting.
	motor.setLinearVelocity({ 0, 0 }, 60);
	motor.setAngularVelocity(0, 100);
	world.step();
	CHECK(box.getVelocity().length() < 1e-5);
	CHECK(Abs(box.getAngularVelocity()) < 1e-5);
}

TEST_CASE("Physics2DMotorJoint.stop_springs_by_frequency_or_limit")
{
	for (const bool byFrequency : { true, false })
	{
		CAPTURE(byFrequency);
		P2World world{ { .gravity = { 0, 0 }, .enableSleep = false } };
		const auto base = world.createBody({ .type = P2Static, .angle = 30_deg });
		auto box = world.createDynamic(RectF{ -0.5, -0.5, 1, 1 });
		auto motor = world.createMotorJoint(base, box, { 0, 0 }, {
			.linearSpringFrequency = 3, .maxSpringForce = 6,
			.angularSpringFrequency = 3, .maxSpringTorque = 1,
		});

		box.setTransform({ 0.25, 0 }, 0.25);
		world.step();
		const double vx = box.getVelocity().x;
		const double omega = box.getAngularVelocity();
		REQUIRE(vx < -0.01);
		REQUIRE(omega < -0.01);

		motor.setLinearSpring((byFrequency ? 0 : 3), 0.5, (byFrequency ? 6 : 0));
		CHECK(motor.getAnchorA().length() < 1e-5);
		CHECK(motor.getAnchorB().distanceFrom(box.getPos()) < 1e-5);
		world.step();
		CHECK(box.getAngularVelocity() < omega);
		const auto settings = motor.getSettings();
		CHECK(settings.linearSpringDampingRatio == 0.5);
		CHECK(settings.angularSpringFrequency == 3);
		CHECK(settings.maxSpringTorque == 1);

		motor.setAngularSpring((byFrequency ? 0 : 3), 0.5, (byFrequency ? 1 : 0));
		const double stopped = box.getAngularVelocity();
		for (int32 i = 0; i < 60; ++i)
		{
			world.step();
		}
		CHECK(box.getVelocity().x == Test::Approx(vx));
		CHECK(box.getAngularVelocity() == Test::Approx(stopped));
		CHECK(motor.getReactionForce().isZero());
		CHECK(motor.getReactionTorque() == 0);

		motor.setLinearSpring(3, 1, 100);
		motor.setAngularSpring(3, 1, 100);
		for (int32 i = 0; i < 60; ++i)
		{
			world.step();
		}
		CHECK(box.getPos().length() < 0.001);
		CHECK(Abs(box.getAngle()) < 0.001);
	}
}

TEST_CASE("Physics2DMotorJoint.validation_and_wake")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto base = world.createBody({ .type = P2Static });
	auto box = world.createDynamic(RectF{ -0.5, -0.5, 1, 1 });
	CHECK_THROWS_AS((void)world.createMotorJoint(base, box, { 0, 0 }, {}), Error);
	CHECK_THROWS_AS((void)world.createMotorJoint(base, box, { 0, 0 }, { .linearVelocity = { 1, 0 } }), Error);
	CHECK_THROWS_AS((void)world.createMotorJoint(base, box, { 0, 0 }, { .maxSpringTorque = 10 }), Error);
	CHECK_THROWS_AS((void)world.createMotorJoint(base, box, { 0, 0 }, { .maxVelocityForce = 1, .maxSpringForce = -1 }), Error);
	CHECK(world.numJoints() == 0);

	auto motor = world.createMotorJoint(base, box, { 0, 0 }, { .maxVelocityForce = 1 });
	box.setAwake(false);
	REQUIRE_FALSE(box.isAwake());
	motor.setLinearVelocity({ 0, 0 }, 1.000000001);
	motor.setAngularVelocity(0, 0);
	motor.setLinearSpring(0, 1, 0);
	motor.setAngularSpring(0, 1, 0);
	CHECK_FALSE(box.isAwake()); // The stored settings did not change at simulation precision.
	CHECK_THROWS_AS(motor.setLinearVelocity({ 2, 0 }, -1), Error);
	CHECK_THROWS_AS(motor.setAngularVelocity(3, -1), Error);
	CHECK_THROWS_AS(motor.setLinearSpring(-1, 1, 3), Error);
	CHECK_THROWS_AS(motor.setAngularSpring(1, -1, 3), Error);
	CHECK_FALSE(box.isAwake());
	CHECK(motor.getSettings().linearVelocity.isZero());
	CHECK(motor.getSettings().maxVelocityForce == 1);

	motor.setLinearVelocity({ -1, 0 }, 100);
	CHECK(box.isAwake());
	world.step();
	CHECK(box.getVelocity().x == Test::Approx(-1));
	box.reset();
	CHECK_FALSE(motor.isValid());
	CHECK_THROWS_AS(motor.setLinearVelocity({ 0, 0 }, 0), Error);
}

TEST_CASE("Physics2DMotorJoint.weld_rotated_frames_and_softness")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto base = world.createBody({ .type = P2Static, .angle = 90_deg });
	auto box = world.createBody({ .type = P2Dynamic, .pos = { 2, 1 }, .angle = -30_deg }, RectF{ -0.5, -0.5, 1, 1 });
	auto weld = world.createWeldJoint(base, box, { 1, 1 });
	CHECK(weld.getAnchorA().distanceFrom(Vec2{ 1, 1 }) < 1e-5);
	CHECK(weld.getAnchorB().distanceFrom(Vec2{ 1, 1 }) < 1e-5);
	CHECK(weld.getLinearSpringFrequency() == 0);
	CHECK(weld.getAngularSpringFrequency() == 0);
	CHECK_THROWS_AS(weld.setLinearSpring(-1), Error);
	CHECK_THROWS_AS(weld.setAngularSpring(1, -1), Error);

	box.setAwake(false);
	weld.setLinearSpring(0, 0);
	weld.setAngularSpring(0, 0);
	CHECK_FALSE(box.isAwake());
	weld.setLinearSpring(2, 0.5);
	CHECK(box.isAwake());
	weld.setAngularSpring(3);
	CHECK(weld.getLinearSpringFrequency() == 2);
	CHECK(weld.getLinearSpringDampingRatio() == 0.5);
	CHECK(weld.getAngularSpringFrequency() == 3);
	CHECK(weld.getAngularSpringDampingRatio() == 1);
	box.setTransform({ 2.1, 1 }, -20_deg);
	world.step();
	CHECK(weld.getAnchorA().distanceFrom(weld.getAnchorB()) > 0.01);

	weld.setLinearSpring(0);
	weld.setAngularSpring(0);
	for (int32 i = 0; i < 60; ++i)
	{
		world.step();
	}
	CHECK(box.getPos().distanceFrom(Vec2{ 2, 1 }) < 0.001);
	CHECK(Abs(box.getAngle() + 30_deg) < 0.001);
}
