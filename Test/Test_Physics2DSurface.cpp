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

TEST_CASE("Physics2DSurface.reusable_shape_settings")
{
	constexpr P2ShapeDef solid{ .density = 2, .surface = { .friction = 0.25 }, .filter = { .category = 4 },
		.events = P2Event::Hit, .tag = 17 };
	constexpr P2Surface rubber{ .restitution = 0.75, .materialID = 5 };
	constexpr auto heavy = solid.withDensity(3);
	constexpr auto ball = solid.withSurface(rubber);
	static_assert(heavy.surface.friction == solid.surface.friction && heavy.events == solid.events);
	static_assert(ball.surface.friction == P2Surface{}.friction && ball.tag == solid.tag);
	static_assert(not heavy.withDensity(none).density);

	P2World world;
	const auto box = world.createDynamicRect({ 0, 0 }, 100, heavy);
	auto circle = world.createDynamicCircle({ 200, 0 }, 20, ball);
	CHECK(box.getMass() == Test::Approx(3));
	CHECK(circle.shape().getDensity() == Test::Approx(2));
	CHECK(circle.shape().getSurface().restitution == 0.75);
	CHECK(circle.shape().getFilter().category == 4);
	circle.addCircleSensor(25, ball.withDensity(none));
	CHECK(circle.shape(1).getDensity() == 0);
	CHECK(circle.shape(1).getSurface().materialID == rubber.materialID);
	CHECK_THROWS_AS((void)world.createDynamicCircle({ 0, 0 }, 20, solid.withDensity(-1)), Error);
}

TEST_CASE("Physics2DSurface.round_trip_and_validation")
{
	P2World world;
	const Circle circle{ 0, 0, 50 };
	auto body = world.createDynamicCircle(circle, { .surface = { .friction = 0.25 } });
	auto shape = body.shape();
	CHECK(shape.getSurface().friction == 0.25);
	constexpr uint64 id = (uint64{ 1 } << 55) + 9;
	shape.setSurface({ .friction = 0, .restitution = 0.75, .rollingResistance = 0.125, .tangentSpeed = -200, .materialID = id });
	const auto material = shape.getSurface();
	CHECK(material.friction == 0);
	CHECK(material.restitution == 0.75);
	CHECK(material.rollingResistance == 0.125);
	CHECK(material.tangentSpeed == -200);
	CHECK(material.materialID == id);

	for (const auto invalid : { P2Surface{ .friction = -1 }, P2Surface{ .restitution = -1 }, P2Surface{ .rollingResistance = -1 } })
	{
		CHECK_THROWS_AS(shape.setSurface(invalid), Error);
		CHECK_THROWS_AS((void)world.createStaticCircle(circle, { .surface = invalid }), Error);
	}
	CHECK(world.numBodies() == 1);
	CHECK(shape.getSurface().materialID == id);
	body.reset();
	CHECK_THROWS_AS((void)shape.getSurface(), Error);
	CHECK_THROWS_AS(shape.setSurface({}), Error);
}

TEST_CASE("Physics2DSurface.conveyor_preserves_contact")
{
	P2World world;
	const auto floor = world.createStaticRect(RectF{ -1000, 0, 2000, 100 });
	auto belt = floor.shape();
	const auto box = world.createDynamicRect(RectF{ -50, -100, 100, 100 }, { .events = P2Event::Contact });
	const auto begins = world.step().contactBegins();
	REQUIRE(begins.size() == 1);
	const auto contact = begins.front().contactID;
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	REQUIRE_FALSE(box.isAwake());
	CHECK_THROWS_AS(belt.setSurface({ .friction = -1 }), Error);
	belt.setSurface({});
	CHECK_FALSE(box.isAwake());
	belt.setSurface({ .tangentSpeed = 125 });
	CHECK(box.isAwake());
	const auto events = world.step();
	CHECK(events.contactEnds().empty());
	CHECK(events.contactBegins().empty());
	CHECK(world.getContact(contact));
	CHECK(box.getVelocity().x < 0);

	for (int32 i = 0; i < 60; ++i)
	{
		world.step();
	}
	CHECK(box.getVelocity().x == Test::Approx(-125));
	belt.setSurface({ .tangentSpeed = -125 });
	for (int32 i = 0; i < 60; ++i)
	{
		world.step();
	}
	CHECK(box.getVelocity().x == Test::Approx(125));
}

TEST_CASE("Physics2DSurface.compound_terrain_wakes_only_edited_part")
{
	P2World world;
	auto terrain = world.createStaticRect(RectF{ -1000, 0, 800, 100 });
	const auto right = terrain.addShape(RectF{ 800, -50, 800, 100 });
	const auto sensor = terrain.addSensor(Circle{ 0, -100, 10 });
	const auto leftBox = world.createDynamicRect(RectF{ -650, -100, 100, 100 });
	const auto rightBox = world.createDynamicRect(RectF{ 550, -100, 100, 100 });
	const auto farBox = world.createDynamicRect(RectF{ 800, -100, 100, 100 });
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	REQUIRE_FALSE(leftBox.isAwake());
	REQUIRE_FALSE(rightBox.isAwake());
	REQUIRE_FALSE(farBox.isAwake());

	terrain.shape(sensor).setSurface({ .materialID = 1 });
	CHECK(terrain.shape(sensor).getSurface().materialID == 1);
	CHECK_FALSE(leftBox.isAwake());

	auto part = terrain.shape(right);
	part.setSurface({ .tangentSpeed = 125 });
	CHECK_FALSE(leftBox.isAwake());
	CHECK(rightBox.isAwake());
	CHECK(farBox.isAwake());
	CHECK(part.getSurface().tangentSpeed == 125);
	CHECK(terrain.shape().getSurface().tangentSpeed == 0);
	world.step();
	CHECK(rightBox.getVelocity().x < 0);
	CHECK(farBox.getVelocity().x < 0);
	CHECK_FALSE(leftBox.isAwake());
}

TEST_CASE("Physics2DSurface.material_id_change_remixes_existing_contact")
{
	constexpr uint64 grip = (uint64{ 1 } << 59);
	P2World world{ P2WorldSettings{
		.mixFriction = [](float, const uint64 a, float, const uint64 b) noexcept
		{
			return ((a == grip) || (b == grip)) ? 1.0f : 0.0f;
		} } };
	const auto floor = world.createStaticRect(RectF{ -1000, 0, 2000, 100 }, { .surface = { .tangentSpeed = -100 } });
	const auto box = world.createDynamicRect(RectF{ -50, -100, 100, 100 });
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	REQUIRE_FALSE(box.isAwake());
	box.shape().setSurface({ .materialID = grip });
	CHECK(box.isAwake());
	world.step();
	CHECK(box.getVelocity().x > 10);
}
