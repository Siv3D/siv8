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

namespace
{
	void Advance(P2World& world, const int32 count)
	{
		for (int32 i = 0; i < count; ++i)
		{
			world.step();
		}
	}

	template <class Joint, class Speed>
	void CheckDriveStop(P2World& world, Joint& joint, Speed speed)
	{
		joint.setSpring(3, 0.7);
		CHECK(joint.isSpringEnabled());
		CHECK(joint.getSpringFrequency() == 3);
		CHECK(joint.getSpringDampingRatio() == Test::Approx(0.7));
		world.step();
		const double afterSpring = speed();
		REQUIRE(Abs(afterSpring) > 0.01);
		joint.setSpring(0);
		CHECK_FALSE(joint.isSpringEnabled());
		Advance(world, 60);
		CHECK(speed() == Test::Approx(afterSpring));

		joint.setMotor(100, 6);
		world.step();
		const double afterMotor = speed();
		REQUIRE(afterSpring < afterMotor);
		if constexpr (std::is_same_v<Joint, P2SliderJoint>)
		{
			CHECK(joint.getMotorForce() == Test::Approx(6));
			CHECK(joint.getMaxMotorForce() == 6);
		}
		else
		{
			CHECK(joint.getMotorTorque() == Test::Approx(6));
			CHECK(joint.getMaxMotorTorque() == 6);
		}
		joint.setMotor(100, 0);
		CHECK_FALSE(joint.isMotorEnabled());
		Advance(world, 60);
		CHECK(speed() == Test::Approx(afterMotor));
	}
}

TEST_CASE("Physics2DAxisJoint.pivot_reference_limits_and_sleep")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const Vec2 center{ 3, 4 };
	const auto base = world.createBody({ .angle = 0.8 }, Circle{ 0, 0, 0.1 });
	auto disk = world.createBody({ .type = P2Dynamic, .pos = center, .angle = -0.6 }, Circle{ 0, 0, 0.5 });
	auto pivot = world.createPivotJoint(base, disk, center);
	CHECK(pivot.getAngle() == Test::Approx(0));
	CHECK(pivot.getAnchorA().distanceFrom(center) < 1e-5);
	CHECK(pivot.getAnchorB().distanceFrom(center) < 1e-5);
	pivot.setLimits(-Math::Pi, Math::Pi);
	CHECK(pivot.getLowerLimit() == Test::Approx(-0.99 * Math::Pi));
	CHECK(pivot.getUpperLimit() == Test::Approx(0.99 * Math::Pi));
	pivot.setLimits(-0.3, 0.45);
	disk.setAwake(false);
	pivot.setLimits(-0.3, 0.45);
	CHECK_FALSE(disk.isAwake());
	pivot.setMotor(2, 10);
	CHECK(disk.isAwake());
	CHECK(pivot.isMotorEnabled());
	CHECK(pivot.getMotorSpeed() == 2);
	Advance(world, 60);
	CHECK(Abs(pivot.getAngle() - 0.45) < 0.02);
	pivot.disableLimits();
	CHECK_FALSE(pivot.hasLimits());
	Advance(world, 5);
	CHECK(pivot.getAngularVelocity() == Test::Approx(2));
	pivot.disableMotor();
	CHECK_FALSE(pivot.isMotorEnabled());
	pivot.setTargetAngle(Math::TwoPi + 0.1);
	CHECK(pivot.getTargetAngle() == Test::Approx(0.1));
	pivot.setSpring(3);
	Advance(world, 90);
	CHECK(Abs(pivot.getAngle() - 0.1) < 0.005);
}

TEST_CASE("Physics2DAxisJoint.pivot_spring_reaction_torque")
{
	// With one substep and a centered pivot the torque equals I * Δω / Δt.
	constexpr int32 frequency = 240;
	P2World world{ { .gravity = { 0, 0 }, .frequency = frequency, .subSteps = 1 } };
	const auto support = world.createBody({ .type = P2Static });
	const auto box = world.createDynamic(RectF{ -0.5, -0.5, 1, 1 });
	auto pivot = world.createPivotJoint(support, box, { 0, 0 });
	pivot.setSpring(3, 0.7);
	for (const double target : { 0.5, -0.5 })
	{
		pivot.setTargetAngle(target);
		const double before = box.getAngularVelocity();
		world.step();
		const double delta = (box.getAngularVelocity() - before);
		REQUIRE((delta * target) > 0);
		CHECK(pivot.getReactionTorque() == Test::Approx(box.getInertia() * delta * frequency));
	}
	pivot.disableSpring();
	world.step();
	CHECK(pivot.getReactionTorque() == 0);
}

TEST_CASE("Physics2DAxisJoint.pendulum")
{
	P2World world;
	const auto base = world.createStatic(Circle{ 0, 0, 0.1 });
	const auto bob = world.createDynamic(Circle{ 1, 0, 0.1 });
	const auto pivot = world.createPivotJoint(base, bob, { 0, 0 });
	Advance(world, 20);
	CHECK(bob.getPos().y > 0.3);
	CHECK(pivot.getAngularVelocity() > 0);
	CHECK(pivot.getAnchorA().distanceFrom(pivot.getAnchorB()) < 0.01);
}

TEST_CASE("Physics2DAxisJoint.slider_on_rotated_base")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto base = world.createBody({ .angle = 90_deg }, Circle{ 0, 0, 0.1 });
	const auto block = world.createBody({ .type = P2Dynamic, .pos = { 2, 1 }, .angle = -0.4 }, RectF{ -0.5, -0.5, 1, 1 });
	auto slider = world.createSliderJoint(base, block, { 2, 1 }, { 0, 4 });
	CHECK(slider.getAxis().distanceFrom(Vec2{ 0, 1 }) < 1e-5);
	CHECK(slider.getTranslation() == Test::Approx(0));
	slider.setLimits(-0.5, 0.5);
	slider.setMotor(1, 10);
	Advance(world, 60);
	CHECK(Abs(slider.getTranslation() - 0.5) < 0.01);
	CHECK(Abs(block.getPos().x - 2) < 0.001);
	CHECK(Abs(block.getAngle() + 0.4) < 0.001);
	slider.disableLimits();
	slider.disableMotor();
	slider.setTargetTranslation(-0.25);
	slider.setSpring(3, 0.8);
	Advance(world, 90);
	CHECK(slider.getTargetTranslation() == -0.25);
	CHECK(Abs(slider.getTranslation() + 0.25) < 0.005);
}

TEST_CASE("Physics2DAxisJoint.wheel_vertical_suspension")
{
	P2World world;
	const auto base = world.createBody({ .angle = 90_deg }, Circle{ 0, 0, 0.1 });
	const auto tire = world.createBody({ .type = P2Dynamic, .pos = { 1, 2 }, .angle = 0.7 }, Circle{ 0, 0, 0.5 });
	auto wheel = world.createWheelJoint(base, tire, { 1, 2 }, { 0, 2 });
	CHECK(wheel.isSpringEnabled());
	CHECK(wheel.getSpringFrequency() == 1);
	CHECK(wheel.getSpringDampingRatio() == Test::Approx(0.7));
	CHECK(wheel.getAngle() == Test::Approx(0));
	CHECK(wheel.getAxis().distanceFrom(Vec2{ 0, 1 }) < 1e-5);
	wheel.setSpring(2, 0.8);
	wheel.setLimits(-0.1, 0.2);
	wheel.setMotor(3, 10);
	Advance(world, 120);
	CHECK(Abs(tire.getPos().x - 1) < 0.001);
	CHECK(wheel.getTranslation() > 0.02);
	CHECK(wheel.getTranslation() < 0.12);
	CHECK(Abs(wheel.getSpeed()) < 0.01);
	CHECK(wheel.getAngularVelocity() == Test::Approx(3));
	wheel.disableSpring();
	CHECK_FALSE(wheel.isSpringEnabled());
	CHECK(wheel.getSpringFrequency() == 2);
	Advance(world, 60);
	CHECK(Abs(wheel.getTranslation() - 0.2) < 0.01);
	CHECK(wheel.getAngularVelocity() == Test::Approx(3));
}

TEST_CASE("Physics2DAxisJoint.wheel_speed_in_rotating_frame")
{
	P2World world;
	const auto support = world.createBody({ .type = P2Kinematic, .angularVelocity = 2 }, Circle{ 0, 0, 0.1 });
	auto wheel = world.createBody({ .type = P2Dynamic, .pos = { 0, -1 }, .angularVelocity = 3 }, Circle{ 0, 0, 0.5 });
	const auto joint = world.createWheelJoint(support, wheel, { 0, 0 }, { 1, 0 });
	wheel.setPos({ 0, 0 });
	CHECK(joint.getAngularVelocity() == Test::Approx(1));
	// B's offset attachment moves at −3 m/s. The rotating axis contributes +2 m/s.
	CHECK(joint.getSpeed() == Test::Approx(-1));
}

TEST_CASE("Physics2DAxisJoint.zero_does_not_reapply_cached_impulses")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .enableSleep = false } };
	const auto base = world.createStatic(Circle{ 0, 0, 0.1 });
	auto body = world.createDynamic(RectF{ -0.5, -0.5, 1, 1 });
	SECTION("Pivot")
	{
		auto pivot = world.createPivotJoint(base, body, {});
		pivot.setTargetAngle(0.01);
		CheckDriveStop(world, pivot, [&] { return pivot.getAngularVelocity(); });
	}
	SECTION("Slider")
	{
		auto slider = world.createSliderJoint(base, body, {}, { 1, 0 });
		slider.setTargetTranslation(0.01);
		CheckDriveStop(world, slider, [&] { return slider.getSpeed(); });
	}
	SECTION("Wheel")
	{
		auto wheel = world.createWheelJoint(base, body, {}, { 0, 1 });
		body.setPos({ 0, -0.01 });
		wheel.setSpring(3, 0.7);
		world.step();
		const double vertical = wheel.getSpeed();
		REQUIRE(vertical > 0.01);
		wheel.setSpring(0);
		wheel.setMotor(100, 6);
		world.step();
		const double spin = wheel.getAngularVelocity();
		REQUIRE(spin > 0);
		wheel.setMotor(100, 0);
		Advance(world, 60);
		CHECK(wheel.getSpeed() == Test::Approx(vertical));
		CHECK(wheel.getAngularVelocity() == Test::Approx(spin));
	}
}

TEST_CASE("Physics2DAxisJoint.invalid_settings_preserve_state")
{
	P2World world;
	const auto a = world.createStatic(Circle{ 0, 0, 0.1 });
	const auto b = world.createDynamic(Circle{ 1, 0, 0.1 });
	CHECK_THROWS_AS((void)world.createSliderJoint(a, b, {}, {}), Error);
	CHECK_THROWS_AS((void)world.createWheelJoint(a, b, {}, {}), Error);
	CHECK(world.numJoints() == 0);
	auto joint = world.createPivotJoint(a, b, {});
	joint.setLimits(-0.1, 0.2);
	joint.setMotor(2, 1);
	joint.setSpring(4);
	CHECK_THROWS_AS(joint.setLimits(-4, 0), Error);
	CHECK_THROWS_AS(joint.setLimits(1, -1), Error);
	CHECK_THROWS_AS(joint.setMotor(3, -1), Error);
	CHECK_THROWS_AS(joint.setSpring(-1), Error);
	CHECK_THROWS_AS(joint.setSpring(3, -1), Error);
	CHECK(joint.getLowerLimit() == Test::Approx(-0.1));
	CHECK(joint.getMotorSpeed() == 2);
	CHECK(joint.getSpringFrequency() == 4);
}
