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
		.events = P2EventMask::Hit, .tag = 17 };
	constexpr P2Surface rubber{ .restitution = 0.75, .materialID = 5, .restitutionThreshold = 10 };
	constexpr auto heavy = solid.withDensity(3);
	constexpr auto ball = solid.withSurface(rubber);
	static_assert(heavy.surface.friction == solid.surface.friction && heavy.events == solid.events);
	static_assert(ball.surface.friction == P2Surface{}.friction && ball.tag == solid.tag);
	static_assert(not heavy.withDensity(none).density);

	constexpr P2ShapeDef sensor{ .filter = { .category = 4, .mask = 2, .group = -1 }, .tag = 7,
		.isSensor = true, .enableSensorEvents = false, .enableCustomFiltering = true };
	constexpr auto filtered = sensor.withFilter({ .category = 8 });
	static_assert(sensor.filter.category == 4 && sensor.filter.mask == 2 && sensor.filter.group == -1);
	static_assert(filtered.filter.category == 8 && filtered.filter.mask == P2Filter{}.mask && filtered.filter.group == 0);
	static_assert(filtered.tag == 7 && filtered.isSensor && not filtered.enableSensorEvents && filtered.enableCustomFiltering);

	constexpr auto tagged = ball.withFilter(filtered.filter).withTag(~uint64{ 0 });
	static_assert(ball.filter.category == 4 && ball.tag == 17);
	static_assert(tagged.filter.category == 8 && tagged.tag == ~uint64{ 0 });
	static_assert(tagged.density == 2 && tagged.surface.materialID == rubber.materialID && tagged.events == P2EventMask::Hit);
	static_assert(tagged.withTag(0).tag == 0);

	P2World world;
	const auto box = world.createDynamicRect({ 0, 0 }, 100, heavy);
	auto circle = world.createDynamicCircle({ 200, 0 }, 20, ball);
	CHECK(box.getMass() == Test::Approx(3));
	CHECK(circle.shape().getDensity() == Test::Approx(2));
	CHECK(circle.shape().getSurface().restitution == 0.75);
	CHECK(circle.shape().getSurface().restitutionThreshold == 10);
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
	CHECK_FALSE(shape.getSurface().restitutionThreshold);
	constexpr uint64 id = (uint64{ 1 } << 55) + 9;
	shape.setSurface({ .friction = 0, .restitution = 0.75, .rollingResistance = 0.125, .tangentSpeed = -200,
		.materialID = id, .restitutionThreshold = 0 });
	const auto material = shape.getSurface();
	CHECK(material.friction == 0);
	CHECK(material.restitution == 0.75);
	CHECK(material.rollingResistance == 0.125);
	CHECK(material.tangentSpeed == -200);
	CHECK(material.materialID == id);
	CHECK(material.restitutionThreshold == 0);

	for (const auto invalid : { P2Surface{ .friction = -1 }, P2Surface{ .restitution = -1 },
		P2Surface{ .rollingResistance = -1 }, P2Surface{ .restitutionThreshold = -1 } })
	{
		CHECK_THROWS_AS(shape.setSurface(invalid), Error);
		CHECK_THROWS_AS((void)world.createStaticCircle(circle, { .surface = invalid }), Error);
	}
	CHECK(world.numBodies() == 1);
	CHECK(shape.getSurface().materialID == id);
	CHECK(shape.getSurface().restitutionThreshold == 0);
	body.reset();
	const auto replacement = world.createDynamicCircle(circle);
	CHECK_FALSE(replacement.shape().getSurface().restitutionThreshold);
	CHECK_THROWS_AS((void)shape.getSurface(), Error);
	CHECK_THROWS_AS(shape.setSurface({}), Error);
}

TEST_CASE("Physics2DSurface.restitution_threshold_mixing")
{
	const auto outgoingSpeed = [](const Optional<double> a, const Optional<double> b)
	{
		P2World world{ 0 };
		const auto bumper = world.createStaticCircle({ 100, 0 }, 50,
			{ .surface = { .restitution = 1, .restitutionThreshold = a } });
		const auto ball = world.createDynamicCircle({ 0, 0 }, 50,
			{ .surface = { .restitutionThreshold = b } }).setVelocity({ 150, 0 });
		world.step();
		return -ball.getVelocity().x;
	};

	CHECK(outgoingSpeed(none, none) == Test::Approx(150));
	CHECK(outgoingSpeed(300, none) == Test::Approx(0));
	CHECK(outgoingSpeed(none, 300) == Test::Approx(0));
	CHECK(outgoingSpeed(300, 100) == Test::Approx(150));
	CHECK(outgoingSpeed(0, 300) == Test::Approx(150));
	CHECK(outgoingSpeed(300, 200) == Test::Approx(0));
}

TEST_CASE("Physics2DSurface.restitution_threshold_is_applied_per_contact_point")
{
	// The two ends approach at 50 and 150 cm/s. Reverse the spin to swap their roles.
	for (const double spin : { -1.0, 1.0 })
	{
		CAPTURE(spin);
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .restitutionThreshold = 200 } };
		const auto floor = world.createStaticRect(RectF{ -200, 0, 400, 100 },
			{ .surface = { .friction = 0, .restitution = 1, .restitutionThreshold = 50 } });
		const auto box = world.createDynamicRect({ 0, -50 }, 100).setVelocity({ 0, 100 }).setAngularVelocity(spin);
		world.step();

		const double center = box.getVelocity().y;
		const double offset = (spin * 50 * box.getAngularVelocity());
		CHECK(Abs(center - offset) < 5);
		CHECK(Abs(center + offset + 150) < 5);
	}
}

TEST_CASE("Physics2DSurface.threshold_edits_refresh_all_chain_children")
{
	P2World world{ 0 };
	const auto floor = world.createStaticChain(P2Chain::OneSided({ { -200, 0 }, { 0, 0 }, { 200, 0 } }),
		{ .surface = { .restitution = 1, .restitutionThreshold = 10 }, .events = P2EventMask::Contact });
	auto left = world.createDynamicCircle({ -100, -20 }, 20);
	auto right = world.createDynamicCircle({ 100, -20 }, 20);
	REQUIRE(world.step().contactBegins().size() == 2);
	left.setAwake(false);
	right.setAwake(false);

	auto part = floor.shape();
	part.setSurface({ .restitution = 1 });
	CHECK(left.isAwake());
	CHECK(right.isAwake());
	CHECK_FALSE(part.getSurface().restitutionThreshold);
	left.setVelocity({ 0, 50 });
	right.setVelocity({ 0, 50 });
	world.step();
	CHECK(left.getVelocity().y == Test::Approx(0));
	CHECK(right.getVelocity().y == Test::Approx(0));

	part.setSurface({ .restitution = 1, .restitutionThreshold = 10 });
	left.setVelocity({ 0, 50 });
	right.setVelocity({ 0, 50 });
	const auto events = world.step();
	CHECK(events.contactBegins().empty());
	CHECK(events.contactEnds().empty());
	CHECK(left.getVelocity().y == Test::Approx(-50));
	CHECK(right.getVelocity().y == Test::Approx(-50));
}

TEST_CASE("Physics2DSurface.restitution_thresholds_share_a_simd_batch_without_filtering_hits")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .restitutionThreshold = 40, .hitEventThreshold = 5,
		.mixRestitution = [](float, uint64, float, uint64) noexcept { return 0.5f; } } };
	// Mix defaults, lower limits, exact equality and higher limits. Leave a partial batch at both widths.
	constexpr Optional<double> limits[]{ none, 50, 10, 200 };
	Array<P2Body> floors, balls;
	for (int32 i = 0; i < 13; ++i)
	{
		const double x = (100.0 * i);
		const auto limit = limits[i % 4];
		floors << world.createStaticRect({ x, 20 }, 40, { .surface = { .restitutionThreshold = limit } });
		balls << world.createDynamicCircle({ x, -20 }, 20,
			{ .surface = { .restitutionThreshold = limit }, .events = P2EventMask::Hit })
			.setVelocity({ 0, 50 });
	}

	const auto hits = world.step().hits();
	REQUIRE(hits.size() == balls.size());
	for (const auto& hit : hits)
	{
		CHECK(hit.approachSpeed == Test::Approx(50.0));
	}
	for (size_t i = 0; i < balls.size(); ++i)
	{
		CAPTURE(i);
		CHECK(balls[i].getVelocity().y == Test::Approx((i % 2) ? 0.0 : -25.0));
	}
}

TEST_CASE("Physics2DSurface.restitution_threshold_in_overflow_contacts")
{
	P2World world{ 0 };
	// Sharing a dynamic body exhausts the graph colors. Its large mass keeps recoil negligible.
	const auto floor = world.createDynamicRect(RectF{ -100, 0, 5000, 50 },
		{ .density = 10'000, .surface = { .restitution = 1, .restitutionThreshold = 10 } }).setFixedRotation(true);
	Array<P2Body> balls;
	for (int32 i = 0; i < 48; ++i)
	{
		balls << world.createDynamicCircle({ (100.0 * i), -20 }, 20).setVelocity({ 0, 50 });
	}
	world.step();
	for (const auto& ball : balls)
	{
		CHECK(ball.getVelocity().y < -49.0);
	}
}

TEST_CASE("Physics2DSurface.conveyor_preserves_contact")
{
	P2World world;
	const auto floor = world.createStaticRect(RectF{ -1000, 0, 2000, 100 });
	auto belt = floor.shape();
	const auto box = world.createDynamicRect(RectF{ -50, -100, 100, 100 }, { .events = P2EventMask::Contact });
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

	for (int32 i = 0; i < P2WorldSettings{}.frequency.count(); ++i)
	{
		world.step();
	}
	CHECK(box.getVelocity().x == Test::Approx(-125));
	belt.setSurface({ .tangentSpeed = -125 });
	for (int32 i = 0; i < P2WorldSettings{}.frequency.count(); ++i)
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
	// Friction must accelerate the box on the first step after the material change.
	CHECK(box.getVelocity().x > (600.0 / P2WorldSettings{}.frequency.count()));
}
