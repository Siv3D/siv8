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

TEST_CASE("Physics2DTeleport.removing_support_wakes_sleeping_contacts")
{
	P2World world;
	auto floor = world.createStatic(RectF{ -2, 1, 4, 1 });
	const auto box = world.createDynamic(RectF{ -0.5, 0, 1, 1 }, { .events = P2Event::Contact });
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	REQUIRE_FALSE(box.isAwake());

	const double y = box.getPos().y;
	floor.setPos({ 0, 4.5 });
	CHECK(box.isAwake());
	const auto ends = world.step().contactEnds();
	REQUIRE(ends.size() == 1);
	CHECK(ends.front().isPair(floor.id(), box.id()));
	CHECK(box.getPos().y > y);
}

TEST_CASE("Physics2DTeleport.new_contacts_obey_solid_groups")
{
	for (const auto type : { P2Static, P2Kinematic, P2Dynamic })
	{
		CAPTURE(type);
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
		// A positive group permits this collision even though neither shape is visible to a public query.
		constexpr P2Filter group{ .category = 0, .mask = 0, .group = 3 };
		const Circle circle{ 0, 0, 0.5 };
		auto moving = world.createBody({ .type = type, .pos = { -5, 0 } }, circle, { .filter = group });
		const auto sleeping = world.createBody({ .type = P2Dynamic, .isAwake = false }, circle,
			{ .filter = group, .events = P2Event::Contact });
		world.step();
		REQUIRE_FALSE(sleeping.isAwake());

		moving.setPos({ -0.95, 0 });
		if (type == P2Static)
		{
			CHECK(sleeping.isAwake());
		}
		const auto begins = world.step().contactBegins();
		REQUIRE(begins.size() == 1);
		CHECK(begins.front().isPair(moving.id(), sleeping.id()));
		CHECK(sleeping.isAwake());
	}
}

TEST_CASE("Physics2DTeleport.rotated_compound_wakes_only_nearby_solids")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	auto floor = world.createStatic(RectF{ -12, -0.1, 4, 0.2 });
	floor.addShape(Circle{ 3, 0, 0.2 });
	floor.addSensor(Circle{ -3, 0, 0.2 });

	const auto sleeper = [&](const Vec2 pos, const P2ShapeDef& def = {})
	{
		return world.createBody({ .type = P2Dynamic, .pos = pos, .isAwake = false }, Circle{ 0, 0, 0.1 }, def);
	};
	const auto onBar = sleeper({ 0.5, 0.5 });
	const auto onCircle = sleeper({ 2.1, 2.1 });
	const auto onSensor = sleeper({ -2.1, -2.1 });
	const auto sensor = sleeper({ -0.5, -0.5 }, { .density = 1.0, .isSensor = true });
	const auto masked = sleeper({ 1, 1 }, { .filter = { .mask = 0 } });
	const auto inBoundsOnly = sleeper({ -1, 1 });
	const auto alongPath = sleeper({ -5, 0 });

	floor.setTransform({ 0, 0 }, 45_deg);
	CHECK(onBar.isAwake());
	CHECK(onCircle.isAwake());
	CHECK_FALSE(onSensor.isAwake());
	CHECK_FALSE(sensor.isAwake());
	CHECK_FALSE(masked.isAwake());
	CHECK_FALSE(inBoundsOnly.isAwake());
	CHECK_FALSE(alongPath.isAwake());
}

TEST_CASE("Physics2DTeleport.disabled_body_and_preserved_velocity")
{
	P2World world;
	const auto sleeper = world.createBody({ .type = P2Dynamic, .isAwake = false }, Circle{ 0, 0, 0.5 });
	auto disabled = world.createBody({ .pos = { 5, 0 }, .isEnabled = false }, Circle{ 0, 0, 0.5 });
	disabled.setPos({ 0, 0 });
	CHECK_FALSE(disabled.isEnabled());
	CHECK_FALSE(sleeper.isAwake());

	auto body = world.createBody({ .type = P2Dynamic, .pos = { 5, 0 }, .velocity = { 1, 2 }, .angularVelocity = 3 },
		Circle{ 0, 0, 0.5 });
	body.setTransform({ 8, 2 }, 45_deg);
	CHECK(body.getVelocity() == Vec2(1, 2));
	CHECK(body.getAngularVelocity() == 3);
}
