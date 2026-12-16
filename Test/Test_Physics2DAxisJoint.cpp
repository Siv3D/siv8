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
	constexpr int32 DefaultStepsPerSecond = static_cast<int32>(P2WorldSettings{}.frequency.count());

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
		joint.setSpring(3_Hz, 0.7);
		CHECK(joint.isSpringEnabled());
		CHECK(joint.getSpringFrequency() == 3);
		CHECK(joint.getSpringDampingRatio() == Test::Approx(0.7));
		world.step();
		const double afterSpring = speed();
		constexpr bool Slider = std::is_same_v<Joint, P2SliderJoint>;
		REQUIRE(Abs(afterSpring) > (Slider ? 1.0 : 0.01));
		joint.setSpring(0_Hz);
		CHECK_FALSE(joint.isSpringEnabled());
		Advance(world, 60);
		CHECK(speed() == Test::Approx(afterSpring));

		constexpr double MotorSpeed = (Slider ? 10'000 : 100);
		joint.setMotor(MotorSpeed, (Slider ? 600 : 60'000));
		world.step();
		const double afterMotor = speed();
		REQUIRE(afterSpring < afterMotor);
		if constexpr (Slider)
		{
			CHECK(joint.getMotorForce() == Test::Approx(600));
			CHECK(joint.getMaxMotorForce() == 600);
		}
		else
		{
			CHECK(joint.getMotorTorque() == Test::Approx(60'000));
			CHECK(joint.getMaxMotorTorque() == 60'000);
		}
		joint.setMotor(MotorSpeed, 0);
		CHECK_FALSE(joint.isMotorEnabled());
		Advance(world, 60);
		CHECK(speed() == Test::Approx(afterMotor));
	}
}

TEST_CASE("Physics2DAxisJoint.pivot_reference_limits_and_sleep")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const Vec2 center{ 300, 400 };
	const auto base = world.createBody({ .angle = 0.8 }, Circle{ 0, 0, 10 });
	auto disk = world.createBody({ .type = P2Dynamic, .pos = center, .angle = -0.6 }, Circle{ 0, 0, 50 });
	auto pivot = world.createPivotJoint(base, disk, center);
	CHECK(pivot.getAngle() == Test::Approx(0));
	CHECK(pivot.getAnchorA().distanceFrom(center) < 0.001);
	CHECK(pivot.getAnchorB().distanceFrom(center) < 0.001);
	pivot.setLimits(-Math::Pi, Math::Pi);
	CHECK(pivot.getLowerLimit() == Test::Approx(-0.99 * Math::Pi));
	CHECK(pivot.getUpperLimit() == Test::Approx(0.99 * Math::Pi));
	pivot.setLimits(-0.3, 0.45);
	disk.setAwake(false);
	pivot.setLimits(-0.3, 0.45);
	CHECK_FALSE(disk.isAwake());
	pivot.setMotor(2, 100'000);
	CHECK(disk.isAwake());
	CHECK(pivot.isMotorEnabled());
	CHECK(pivot.getMotorSpeed() == 2);
	Advance(world, 60);
	CHECK(Abs(pivot.getAngle() - 0.45) < 0.02);
	pivot.disableLimits();
	CHECK_FALSE(pivot.hasLimits());
	Advance(world, 5);
	CHECK(pivot.getAngularVelocity() == Test::Approx(2));
	pivot.setMotorEnabled(false);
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
	const auto box = world.createDynamicRect(RectF{ -50, -50, 100, 100 });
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

TEST_CASE("Physics2DAxisJoint.slider_spring_reaction_force")
{
	// One substep, no external forces. The reaction includes both axial and transverse impulses.
	constexpr int32 frequency = 240;
	P2World world{ { .gravity = { 0, 0 }, .frequency = frequency, .subSteps = 1 } };
	const auto base = world.createBody({ .angle = 30_deg });
	auto box = world.createDynamicRect({ 0, 0 }, 100);
	auto slider = world.createSliderJoint(base, box, {}, { 3, 4 });
	slider.setSpring(3, 0.7);
	for (const double target : { 50.0, -50.0 })
	{
		slider.setTargetTranslation(target);
		if (target < 0)
		{
			slider.setMotor(100, 600);
			box.setVelocity({ 4, -3 });
		}
		const Vec2 before = box.getVelocity();
		world.step();
		const Vec2 expected = ((box.getVelocity() - before) * (box.getMass() * frequency));
		REQUIRE((expected.dot(slider.getAxis()) * target) > 0);
		const Vec2 force = slider.getReactionForce();
		CHECK(force.x == Test::Approx(expected.x));
		CHECK(force.y == Test::Approx(expected.y));
	}
}

TEST_CASE("Physics2DAxisJoint.pendulum")
{
	P2World world;
	const auto base = world.createStaticCircle(Circle{ 0, 0, 10 });
	const auto bob = world.createDynamicCircle(Circle{ 100, 0, 10 });
	const auto pivot = world.createPivotJoint(base, bob, { 0, 0 });
	Advance(world, (DefaultStepsPerSecond / 3));
	CHECK(bob.getPos().y > 30);
	CHECK(pivot.getAngularVelocity() > 0);
	CHECK(pivot.getAnchorA().distanceFrom(pivot.getAnchorB()) < 1);
}

TEST_CASE("Physics2DAxisJoint.slider_on_rotated_base")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto base = world.createBody({ .angle = 90_deg }, Circle{ 0, 0, 10 });
	const auto block = world.createBody({ .type = P2Dynamic, .pos = { 200, 100 }, .angle = -0.4 }, RectF{ -50, -50, 100, 100 });
	auto slider = world.createSliderJoint(base, block, { 200, 100 }, { 0, 4 });
	CHECK(slider.getAxis().distanceFrom(Vec2{ 0, 1 }) < 1e-5);
	CHECK(slider.getTranslation() == Test::Approx(0));
	slider.setLimits(-50, 50);
	slider.setMotor(100, 1000);
	Advance(world, DefaultStepsPerSecond);
	CHECK(Abs(slider.getTranslation() - 50) < 1);
	CHECK(Abs(block.getPos().x - 200) < 0.1);
	CHECK(Abs(block.getAngle() + 0.4) < 0.001);
	slider.disableLimits();
	slider.setMotorEnabled(false);
	slider.setTargetTranslation(-25);
	slider.setSpring(3, 0.8);
	Advance(world, 90);
	CHECK(slider.getTargetTranslation() == -25);
	CHECK(Abs(slider.getTranslation() + 25) < 0.5);
}

TEST_CASE("Physics2DAxisJoint.wheel_vertical_suspension")
{
	P2World world;
	const auto base = world.createBody({ .angle = 90_deg }, Circle{ 0, 0, 10 });
	const auto tire = world.createBody({ .type = P2Dynamic, .pos = { 100, 200 }, .angle = 0.7 }, Circle{ 0, 0, 50 });
	auto wheel = world.createWheelJoint(base, tire, { 100, 200 }, { 0, 2 });
	CHECK(wheel.isSpringEnabled());
	CHECK(wheel.getSpringFrequency() == 1);
	CHECK(wheel.getSpringDampingRatio() == Test::Approx(0.7));
	CHECK(wheel.getAngle() == Test::Approx(0));
	CHECK(wheel.getAxis().distanceFrom(Vec2{ 0, 1 }) < 1e-5);
	wheel.setSpring(2_Hz, 0.8);
	wheel.setLimits(-10, 20);
	wheel.setMotor(3, 100'000);
	Advance(world, 120);
	CHECK(Abs(tire.getPos().x - 100) < 0.1);
	CHECK(wheel.getTranslation() > 2);
	CHECK(wheel.getTranslation() < 12);
	CHECK(Abs(wheel.getSpeed()) < 1);
	CHECK(wheel.getAngularVelocity() == Test::Approx(3));
	wheel.disableSpring();
	CHECK_FALSE(wheel.isSpringEnabled());
	CHECK(wheel.getSpringFrequency() == 2);
	Advance(world, 60);
	CHECK(Abs(wheel.getTranslation() - 20) < 1);
	CHECK(wheel.getAngularVelocity() == Test::Approx(3));
}

TEST_CASE("Physics2DAxisJoint.wheel_speed_in_rotating_frame")
{
	P2World world;
	const auto support = world.createBody({ .type = P2Kinematic, .angularVelocity = 2 }, Circle{ 0, 0, 10 });
	auto wheel = world.createBody({ .type = P2Dynamic, .pos = { 0, -100 }, .angularVelocity = 3 }, Circle{ 0, 0, 50 });
	const auto joint = world.createWheelJoint(support, wheel, { 0, 0 }, { 1, 0 });
	wheel.setPos({ 0, 0 });
	CHECK(joint.getAngularVelocity() == Test::Approx(1));
	// B's offset attachment moves at −300 cm/s. The rotating axis contributes +200 cm/s.
	CHECK(joint.getSpeed() == Test::Approx(-100));
}

TEST_CASE("Physics2DAxisJoint.zero_does_not_reapply_cached_impulses")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .enableSleep = false } };
	const auto base = world.createStaticCircle(Circle{ 0, 0, 10 });
	auto body = world.createDynamicRect(RectF{ -50, -50, 100, 100 });
	SECTION("Pivot")
	{
		auto pivot = world.createPivotJoint(base, body, {});
		pivot.setTargetAngle(0.01);
		CheckDriveStop(world, pivot, [&] { return pivot.getAngularVelocity(); });
	}
	SECTION("Slider")
	{
		auto slider = world.createSliderJoint(base, body, {}, { 1, 0 });
		slider.setTargetTranslation(1);
		CheckDriveStop(world, slider, [&] { return slider.getSpeed(); });
	}
	SECTION("Wheel")
	{
		auto wheel = world.createWheelJoint(base, body, {}, { 0, 1 });
		body.setPos({ 0, -1 });
		wheel.setSpring(3, 0.7);
		world.step();
		const double vertical = wheel.getSpeed();
		REQUIRE(vertical > 1);
		wheel.setSpring(0);
		wheel.setMotor(100, 60'000);
		world.step();
		const double spin = wheel.getAngularVelocity();
		REQUIRE(spin > 0);
		wheel.setMotor(100, 0);
		Advance(world, 60);
		CHECK(wheel.getSpeed() == Test::Approx(vertical));
		CHECK(wheel.getAngularVelocity() == Test::Approx(spin));
	}
}

TEST_CASE("Physics2DAxisJoint.motor_speed_and_enabled_are_independent")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto base = world.createBody({});
	auto body = world.createDynamicRect({ 0, 0 }, 100);
	const auto check = [&](auto joint)
	{
		body.setAwake(false);
		CHECK_THROWS_AS(joint.setMotorEnabled(true), Error);
		CHECK_FALSE(joint.isMotorEnabled());
		CHECK_FALSE(body.isAwake());

		joint.setMotor(3, 60'000).setMotorEnabled(false).setMotorSpeed(-2.1);
		CHECK_FALSE(joint.isMotorEnabled());
		CHECK(joint.getMotorSpeed() == Test::Approx(-2.1));

		body.setAwake(false);
		joint.setMotorSpeed(-2.1).setMotorEnabled(false);
		CHECK_FALSE(body.isAwake());
		joint.setMotorEnabled(true);
		CHECK(body.isAwake());
		world.step();
		if constexpr (std::is_same_v<decltype(joint), P2SliderJoint>)
		{
			CHECK(joint.getMaxMotorForce() == 60'000);
			CHECK(joint.getSpeed() < 0);
		}
		else
		{
			CHECK(joint.getMaxMotorTorque() == 60'000);
			CHECK(joint.getAngularVelocity() < 0);
		}

		joint.setMotorSpeed(1);
		CHECK(joint.isMotorEnabled());
		joint.setMotorEnabled(false);
		CHECK_FALSE(joint.isMotorEnabled());
		CHECK(joint.getMotorSpeed() == 1);
		joint.setMotor(-3, 0);
		body.setAwake(false);
		CHECK_THROWS_AS(joint.setMotorEnabled(true), Error);
		CHECK_FALSE(joint.isMotorEnabled());
		CHECK(joint.getMotorSpeed() == -3);
		CHECK_FALSE(body.isAwake());
	};
	SECTION("Pivot")
	{
		check(world.createPivotJoint(base, body, {}));
	}
	SECTION("Slider")
	{
		check(world.createSliderJoint(base, body, {}, { 1, 0 }));
	}
	SECTION("Wheel")
	{
		check(world.createWheelJoint(base, body, {}, { 0, 1 }));
	}
}

TEST_CASE("Physics2DAxisJoint.fixed_rotation_clears_motor_torque_without_stopping_drive")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto base = world.createBody({});
	auto body = world.createDynamicRect({ 0, 0 }, 100);
	const auto check = [&](auto joint)
	{
		joint.setMotor(10, 3'000);
		world.step();
		REQUIRE(joint.getMotorTorque() > 0);

		body.setFixedRotation(true);
		CHECK(joint.getMotorTorque() == 0);
		CHECK(joint.getReactionTorque() == 0);
		joint.setMotor(-10, 10);
		world.step();
		CHECK(joint.isMotorEnabled());
		CHECK(joint.getMotorTorque() == 0);
		CHECK(joint.getReactionTorque() == 0);

		body.setFixedRotation(false);
		world.step();
		CHECK(joint.getMotorTorque() == Test::Approx(-10));
		CHECK(joint.getReactionTorque() == Test::Approx(-10));
		CHECK(joint.getAngularVelocity() < 0);
	};
	SECTION("Pivot")
	{
		check(world.createPivotJoint(base, body, {}));
	}
	SECTION("Wheel")
	{
		check(world.createWheelJoint(base, body, {}, { 0, 1 }));
	}
}

TEST_CASE("Physics2DAxisJoint.fixed_rotation_only_clears_fully_constrained_angular_impulses")
{
	P2World world{ { .gravity = { 0, 0 } } };
	const auto base = world.createBody({});
	auto a = world.createDynamicRect({ 0, 0 }, 100);
	auto b = world.createDynamicRect({ 0, 0 }, 100);
	const auto pivot = world.createPivotJoint(a, b, {}).setSpring(3, 0.7).setTargetAngle(0.5);
	const auto wheel = world.createWheelJoint(base, a, {}, { 0, 1 }).setMotor(10, 3'000);
	a.setPos({ 0, 10 });
	world.step();
	const auto force = wheel.getReactionForce();
	const double torque = pivot.getReactionTorque();
	REQUIRE(not force.isZero());
	REQUIRE(torque != 0);
	REQUIRE(wheel.getMotorTorque() != 0);

	a.setFixedRotation(true);
	CHECK(wheel.getReactionForce() == force);
	CHECK(wheel.getMotorTorque() == 0);
	CHECK(pivot.getReactionTorque() == torque);
	b.setFixedRotation(true);
	CHECK(pivot.getReactionTorque() == 0);
	CHECK(pivot.isSpringEnabled());
}

TEST_CASE("Physics2DAxisJoint.invalid_settings_preserve_state")
{
	P2World world;
	const auto a = world.createStaticCircle(Circle{ 0, 0, 10 });
	const auto b = world.createDynamicCircle(Circle{ 100, 0, 10 });
	CHECK_THROWS_AS((void)world.createSliderJoint(a, b, {}, {}), Error);
	CHECK_THROWS_AS((void)world.createWheelJoint(a, b, {}, {}), Error);
	CHECK(world.numJoints() == 0);
	auto joint = world.createPivotJoint(a, b, {});
	joint.setLimits(-0.1, 0.2);
	joint.setMotor(2, 10'000);
	joint.setSpring(4);
	CHECK_THROWS_AS(joint.setLimits(-4, 0), Error);
	CHECK_THROWS_AS(joint.setLimits(1, -1), Error);
	CHECK_THROWS_AS(joint.setMotor(3, -10'000), Error);
	CHECK_THROWS_AS(joint.setSpring(-1), Error);
	CHECK_THROWS_AS(joint.setSpring(3, -1), Error);
	CHECK(joint.getLowerLimit() == Test::Approx(-0.1));
	CHECK(joint.getMotorSpeed() == 2);
	CHECK(joint.getSpringFrequency() == 4);
}
