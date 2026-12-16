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

TEST_CASE("Physics2DGround.sleeping_on_a_floor_and_jumping")
{
	P2World world;
	const auto floor = world.createStaticRect(RectF{ -200, 0, 400, 20 }, { .tag = 42 });
	auto player = world.createDynamicCircle({ 50, -20 }, 20);
	CHECK_FALSE(player.isGrounded());
	CHECK_FALSE(player.getGroundContact());
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	REQUIRE_FALSE(player.isAwake());
	CHECK(player.isGrounded({ .maxSlope = 0 }));
	const auto ground = player.getGroundContact();
	REQUIRE(ground);
	CHECK(ground->body == floor.id());
	CHECK(ground->shape == floor.shape().id());
	CHECK(ground->tag == 42);
	CHECK(ground->child == 0);
	CHECK(ground->point.distanceFrom(Vec2{ 50, 0 }) < 0.5);
	CHECK(ground->normal == Vec2::Up());
	CHECK(ground->velocity.isZero());
	CHECK(ground->relativeVelocity.isZero());
	CHECK_FALSE(player.isAwake());

	player.setVelocity({ 0, -400 });
	REQUIRE(player.isTouching(floor));
	CHECK_FALSE(player.isGrounded());
	CHECK_FALSE(player.shape().getGroundContact());
}

TEST_CASE("Physics2DGround.separation_at_the_end_of_the_step")
{
	P2World world{ 0 };
	const auto floor = world.createStaticRect(RectF{ -200, 0, 400, 20 });
	auto player = world.createDynamicCircle({ 0, -21 }, 20);
	world.step();
	REQUIRE(player.isTouching(floor));
	CHECK_FALSE(player.isGrounded());
	CHECK(player.isGrounded({ .maxSeparation = 1 }));

	// The speculative contact starts 1 cm above the floor and moves 0.75 cm.
	player.setVelocity({ 0, (0.75 * P2WorldSettings{}.frequency.count()) });
	world.step();
	const auto ground = player.getGroundContact();
	REQUIRE(ground);
	CHECK(ground->separation == Test::Approx(0.25));
	CHECK_FALSE(player.isGrounded({ .maxSeparation = 0.2 }));
	player.setVelocity({ 0, -10 });
	CHECK_FALSE(player.isGrounded());
	CHECK(player.isGrounded({ .maxSeparatingSpeed = 10 }));
}

TEST_CASE("Physics2DGround.wall_ceiling_and_custom_up")
{
	P2World world{ 0 };
	const auto wall = world.createStaticRect(RectF{ 20, -100, 20, 200 });
	const auto ceiling = world.createStaticRect(RectF{ -100, -40, 200, 20 });
	const auto player = world.createDynamicCircle({ 0, 0 }, 20);
	world.step();
	REQUIRE(player.isTouching(wall));
	REQUIRE(player.isTouching(ceiling));
	CHECK_FALSE(player.isGrounded());
	CHECK_FALSE(player.isGrounded({ .maxSlope = 89.9999_deg }));
	const auto sideways = player.getGroundContact({ .up = { -4, 0 } });
	REQUIRE(sideways);
	CHECK(sideways->body == wall.id());
	CHECK(sideways->normal == Vec2::Left());
	const auto inverted = player.getGroundContact({ .up = { 0, 0.25 } });
	REQUIRE(inverted);
	CHECK(inverted->body == ceiling.id());
	CHECK(inverted->normal == Vec2::Down());
}

TEST_CASE("Physics2DGround.slope_and_best_support")
{
	P2World world{ 0 };
	const Vec2 normal = Vec2::Up().rotated(60_deg);
	const auto slope = world.createStaticRect({ 0, 0 }, RectF{ -100, 0, 200, 20 }).setAngle(60_deg);
	const auto player = world.createDynamicCircle((normal * 20), 20);
	world.step();
	REQUIRE(player.isTouching(slope));
	CHECK_FALSE(player.isGrounded());
	constexpr P2GroundFilter steep{ .maxSlope = 65_deg };
	const auto tilted = player.getGroundContact(steep);
	REQUIRE(tilted);
	CHECK(tilted->normal.distanceFrom(normal) < 1e-4);

	const auto floor = world.createStaticRect(RectF{ -100, (player.getPos().y + 20), 200, 20 });
	world.step();
	REQUIRE(player.isTouching(slope));
	const auto best = player.getGroundContact(steep);
	REQUIRE(best);
	CHECK(best->body == floor.id());
}

TEST_CASE("Physics2DGround.rolling_at_the_slope_limit")
{
	const P2ShapeDef material{ .surface = { .friction = 1.4 } };
	for (const int32 frequency : { 60, 120 })
	{
		for (const bool line : { false, true })
		{
			CAPTURE(frequency, line);
			P2World world{ P2WorldSettings{ .frequency = frequency } };
			const Vec2 normal = Vec2::Up().rotated(45_deg);
			const Vec2 end = Vec2{ 1200, 0 }.rotated(45_deg);
			const auto slope = line ? world.createStaticLine(Line{ -end, end }, material)
				: world.createStaticRect({ 0, 0 }, RectF{ -1200, 0, 2400, 20 }, material).setAngle(45_deg);
			const auto wheel = world.createDynamicCircle((normal * 20), 20, material);
			for (int32 i = 0; i < frequency; ++i)
			{
				world.step();
				REQUIRE(wheel.isGrounded());
				REQUIRE_FALSE(wheel.isGrounded({ .maxSlope = 44.99_deg }));
			}
			REQUIRE(1.0 < Abs(wheel.getAngularVelocity()));
			CHECK(wheel.isGrounded({ .up = normal, .maxSlope = 0 }));
			CHECK_FALSE(wheel.isGrounded({ .up = normal.rotated(0.01_deg), .maxSlope = 0 }));
			const auto ground = wheel.getGroundContact();
			REQUIRE(ground);
			CHECK(ground->body == slope.id());
			// Rolling contributes only tangential velocity at the contact point.
			CHECK(Abs((ground->relativeVelocity - wheel.getVelocity()).dot(ground->normal)) < 0.01);
			CHECK(Abs(ground->point.dot(normal)) < 0.01);
		}
	}
}

TEST_CASE("Physics2DGround.velocities_at_the_contact_point")
{
	P2World world{ 0 };
	auto platform = world.createKinematicRect(RectF{ -200, 0, 400, 20 }, { .surface = { .tangentSpeed = 75 } });
	auto player = world.createDynamicCircle({ 50, -20 }, 20);
	world.step();
	REQUIRE(player.isGrounded());
	// The platform's center rises while its right side moves down at 50 cm/s.
	platform.setVelocity({ 20, -50 }).setAngularVelocity(2);
	CHECK_FALSE(player.isGrounded());
	player.setVelocity({ 30, 50 }).setAngularVelocity(-1);
	const auto ground = player.getGroundContact();
	REQUIRE(ground);
	CHECK(ground->velocity.distanceFrom(Vec2{ 40, 50 }) < 1e-4);
	CHECK(ground->velocity == platform.getVelocityAt(ground->point));
	CHECK(ground->relativeVelocity == (player.getVelocityAt(ground->point) - ground->velocity));
	CHECK(ground->relativeVelocity.distanceFrom(Vec2{ 10, 0 }) < 1e-4);
}

TEST_CASE("Physics2DGround.only_the_solid_feet_are_supported")
{
	P2World world{ 0 };
	const auto floor = world.createStaticRect(RectF{ -200, 0, 400, 20 });
	auto player = world.createDynamicCircle({ 0, -60 }, 20)
		.addRect({ 0, 50 }, { 30, 20 }).addRectSensor({ 0, 60 }, { 30, 20 });
	const auto feet = player.shape(1);
	const auto sensor = player.shape(2);
	world.step();
	CHECK(player.isGrounded());
	CHECK_FALSE(player.shape(0).isGrounded());
	REQUIRE(feet.isGrounded());
	const auto ground = feet.getGroundContact();
	REQUIRE(ground);
	CHECK(ground->body == floor.id());
	REQUIRE(sensor.isOverlapping(floor));
	CHECK_FALSE(sensor.isGrounded());
	CHECK_FALSE(sensor.getGroundContact());

	player.reset();
	CHECK_THROWS_AS((void)feet.isGrounded(), Error);
	CHECK_THROWS_AS((void)player.getGroundContact(), Error);
}

TEST_CASE("Physics2DGround.invalid_filter")
{
	P2World world;
	const auto body = world.createDynamicCircle({ 0, 0 }, 20);
	CHECK_THROWS_AS((void)body.isGrounded({ .up = { 0, 0 } }), Error);
	CHECK_THROWS_AS((void)body.isGrounded({ .maxSlope = -1_deg }), Error);
	CHECK_THROWS_AS((void)body.getGroundContact({ .maxSlope = Math::HalfPi }), Error);
	CHECK_THROWS_AS((void)body.shape().isGrounded({ .maxSeparation = -1 }), Error);
	CHECK_THROWS_AS((void)body.shape().getGroundContact({ .maxSeparatingSpeed = -1 }), Error);
}

TEST_CASE("Physics2DGround.shape_pairs_from_both_sides")
{
	// All five surfaces touch the bottom of each player at local y = 0.
	const P2BodyPartDef floors[]{
		{ Circle{ 0, 50, 50 } },
		{ P2Capsule{ Line{ -60, 20, 60, 20 }, 20 } },
		{ RectF{ -80, 0, 160, 20 } },
		{ Line{ -80, 0, 80, 0 } },
		{ P2Chain::OneSided({ { -160, 0 }, { -80, 0 }, { 80, 0 } }) }
	};
	const P2BodyPartDef players[]{
		{ Circle{ 0, -20, 20 } },
		{ P2Capsule{ Line{ -10, -20, 10, -20 }, 20 } },
		{ RectF{ -20, -40, 40, 40 } }
	};
	for (const auto& surface : floors)
	{
		for (const auto& part : players)
		{
			CAPTURE(surface.geometry.index(), part.geometry.index());
			P2World world{ 0 };
			const Vec2 origin{ 300, 240 };
			const auto floor = world.createBody({ .pos = origin }, { surface });
			const auto player = world.createBody({ .type = P2Dynamic, .pos = origin }, { part });
			world.step();

			const auto ground = player.getGroundContact();
			REQUIRE(ground);
			CHECK(ground->shape == floor.shape().id());
			CHECK(ground->child == (floor.shape().numChildren() - 1));
			CHECK(ground->normal.distanceFrom(Vec2::Up()) < 1e-5);
			CHECK(ground->point.y == Test::Approx(origin.y));
			CHECK(ground->separation == Test::Approx(0));
			const auto reverse = floor.getGroundContact({ .up = Vec2::Down() });
			REQUIRE(reverse);
			CHECK(reverse->shape == player.shape().id());
			CHECK(reverse->normal == -ground->normal);
		}
	}
}
