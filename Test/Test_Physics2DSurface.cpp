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

TEST_CASE("Physics2DSurface.round_trip_and_validation")
{
	P2World world;
	const Circle circle{ 0, 0, 0.5 };
	auto body = world.createDynamic(circle, { .surface = { .friction = 0.25 } });
	auto shape = body.shape();
	CHECK(shape.getSurface().friction == 0.25);
	constexpr uint64 id = (uint64{ 1 } << 55) + 9;
	shape.setSurface({ .friction = 0, .restitution = 0.75, .rollingResistance = 0.125, .tangentSpeed = -2, .materialID = id });
	const auto material = shape.getSurface();
	CHECK(material.friction == 0);
	CHECK(material.restitution == 0.75);
	CHECK(material.rollingResistance == 0.125);
	CHECK(material.tangentSpeed == -2);
	CHECK(material.materialID == id);

	for (const auto invalid : { P2Surface{ .friction = -1 }, P2Surface{ .restitution = -1 }, P2Surface{ .rollingResistance = -1 } })
	{
		CHECK_THROWS_AS(shape.setSurface(invalid), Error);
		CHECK_THROWS_AS((void)world.createStatic(circle, { .surface = invalid }), Error);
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
	const auto floor = world.createStatic(RectF{ -10, 0, 20, 1 });
	auto belt = floor.shape();
	const auto box = world.createDynamic(RectF{ -0.5, -1, 1, 1 }, { .events = P2Event::Contact });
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
	belt.setSurface({ .tangentSpeed = 1.25 });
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
	CHECK(box.getVelocity().x == Test::Approx(-1.25));
	belt.setSurface({ .tangentSpeed = -1.25 });
	for (int32 i = 0; i < 60; ++i)
	{
		world.step();
	}
	CHECK(box.getVelocity().x == Test::Approx(1.25));
}

TEST_CASE("Physics2DSurface.compound_terrain_wakes_only_edited_part")
{
	P2World world;
	auto terrain = world.createStatic(RectF{ -10, 0, 8, 1 });
	const auto right = terrain.addShape(RectF{ 8, -0.5, 8, 1 });
	const auto sensor = terrain.addSensor(Circle{ 0, -1, 0.1 });
	const auto leftBox = world.createDynamic(RectF{ -6.5, -1, 1, 1 });
	const auto rightBox = world.createDynamic(RectF{ 5.5, -1, 1, 1 });
	const auto farBox = world.createDynamic(RectF{ 8, -1, 1, 1 });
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
	part.setSurface({ .tangentSpeed = 1.25 });
	CHECK_FALSE(leftBox.isAwake());
	CHECK(rightBox.isAwake());
	CHECK(farBox.isAwake());
	CHECK(part.getSurface().tangentSpeed == 1.25);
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
	const auto floor = world.createStatic(RectF{ -10, 0, 20, 1 }, { .surface = { .tangentSpeed = -1 } });
	const auto box = world.createDynamic(RectF{ -0.5, -1, 1, 1 });
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	REQUIRE_FALSE(box.isAwake());
	box.shape().setSurface({ .materialID = grip });
	CHECK(box.isAwake());
	world.step();
	CHECK(box.getVelocity().x > 0.1);
}
