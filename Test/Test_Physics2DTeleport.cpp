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
	auto floor = world.createStaticRect(RectF{ -200, 100, 400, 100 });
	const auto box = world.createDynamicRect(RectF{ -50, 0, 100, 100 }, { .events = P2EventMask::Contact });
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	REQUIRE_FALSE(box.isAwake());

	const double y = box.getPos().y;
	floor.setPos({ 0, 450 });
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
		const Circle circle{ 0, 0, 50 };
		auto moving = world.createBody({ .type = type, .pos = { -500, 0 } }, circle, { .filter = group });
		const auto sleeping = world.createBody({ .type = P2Dynamic, .isAwake = false }, circle,
			{ .filter = group, .events = P2EventMask::Contact });
		world.step();
		REQUIRE_FALSE(sleeping.isAwake());

		moving.setPos({ -95, 0 });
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
	auto floor = world.createStaticRect(RectF{ -1200, -10, 400, 20 });
	floor.addShape(Circle{ 300, 0, 20 });
	floor.addSensor(Circle{ -300, 0, 20 });

	const auto sleeper = [&](const Vec2 pos, const P2ShapeDef& def = {})
	{
		return world.createBody({ .type = P2Dynamic, .pos = pos, .isAwake = false }, Circle{ 0, 0, 10 }, def);
	};
	const auto onBar = sleeper({ 50, 50 });
	const auto onCircle = sleeper({ 210, 210 });
	const auto onSensor = sleeper({ -210, -210 });
	const auto sensor = sleeper({ -50, -50 }, { .density = 1.0, .isSensor = true });
	const auto masked = sleeper({ 100, 100 }, { .filter = { .mask = 0 } });
	const auto inBoundsOnly = sleeper({ -100, 100 });
	const auto alongPath = sleeper({ -500, 0 });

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
	const auto sleeper = world.createBody({ .type = P2Dynamic, .isAwake = false }, Circle{ 0, 0, 50 });
	auto disabled = world.createBody({ .pos = { 500, 0 }, .isEnabled = false }, Circle{ 0, 0, 50 });
	disabled.setPos({ 0, 0 });
	CHECK_FALSE(disabled.isEnabled());
	CHECK_FALSE(sleeper.isAwake());

	auto body = world.createBody({ .type = P2Dynamic, .pos = { 500, 0 }, .velocity = { 100, 200 }, .angularVelocity = 3 },
		Circle{ 0, 0, 50 });
	body.setTransform({ 800, 200 }, 45_deg);
	CHECK(body.getVelocity() == Vec2(100, 200));
	CHECK(body.getAngularVelocity() == 3);
}
