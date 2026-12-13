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
	[[nodiscard]]
	MultiPolygon Platforms()
	{
		return{ RectF{ -300, 0, 200, 100 }.asPolygon(), RectF{ 100, 0, 200, 100 }.asPolygon() };
	}
}

TEST_CASE("Physics2DParts.query_and_exclusion")
{
	P2World world;
	const auto prepared = P2PreparedShape::Prepare(Platforms());
	REQUIRE(prepared);
	for (int32 i = 0; i < 3; ++i)
	{
		const auto body = world.createBody({}, *prepared, { .tag = 123 });
		const auto id = body.shape().id();
		const auto left = world.overlapShape(Circle{ -200, 50, 10 });
		REQUIRE(left.size() == 1);
		CHECK(left.front().shape == id);
		CHECK(left.front().child == 0);
		CHECK(left.front().tag == 123);
		const Circle start{ -400, 50, 10 };
		const Vec2 delta{ 800, 0 };
		const auto hits = world.shapeCastAll(start, delta);
		REQUIRE(hits.size() == 2);
		CHECK(hits[0].shape == id);
		CHECK(hits[1].shape == id);
		CHECK(hits[0].child != hits[1].child);
		CHECK_FALSE(world.shapeCast(start, delta, { .excludeShape = id }));
		body.shape().setFilter({ .mask = 0 });
		CHECK(world.overlapShape(Circle{ 0, 0, 400 }).isEmpty());
	}
}

TEST_CASE("Physics2DParts.sensor_events_survive_replacement")
{
	P2World world{ { .gravity = { 0, 0 } } };
	auto sensor = world.createBody({}, Platforms(), { .tag = 11, .isSensor = true });
	auto visitor = world.createBody({ .type = P2Dynamic }, Platforms(), { .tag = 22 });
	const auto sensorID = sensor.shape().id();
	const auto old = visitor.shape();
	REQUIRE(world.step().sensorBegins().size() == 2);

	Array<P2ShapeInfo> overlaps;
	sensor.shape().getOverlaps(overlaps);
	REQUIRE(overlaps.size() == 2);
	CHECK(overlaps[0].child != overlaps[1].child);
	visitor.reset();
	CHECK_FALSE(old.isValid());
	visitor = world.createBody({ .type = P2Dynamic }, Platforms(), { .tag = 33 });
	sensor.shape().getOverlaps(overlaps);
	REQUIRE(overlaps.size() == 2);
	CHECK(overlaps[0].shape == old.id());
	CHECK(overlaps[1].shape == old.id());

	const auto events = world.step();
	REQUIRE(events.sensorEnds().size() == 2);
	REQUIRE(events.sensorBegins().size() == 2);
	for (const auto& e : events.sensorEnds())
	{
		CHECK(e.sensor.shape == sensorID);
		CHECK(e.visitor.shape == old.id());
		CHECK(e.visitor.tag == 22);
		CHECK(e.visitor.child == e.sensor.child);
	}
	for (const auto& e : events.sensorBegins())
	{
		CHECK(e.visitor.shape == visitor.shape().id());
		CHECK(e.visitor.tag == 33);
		CHECK(e.visitor.child == e.sensor.child);
	}

	sensor.reset();
	const auto ends = world.step().sensorEnds();
	REQUIRE(ends.size() == 2);
	CHECK(ends[0].sensor.shape == sensorID);
	CHECK(ends[1].sensor.shape == sensorID);
	CHECK(ends[0].sensor.child != ends[1].sensor.child);
}

TEST_CASE("Physics2DParts.surface_and_contact_subset")
{
	P2World world;
	auto floor = world.createBody({}, Platforms(), { .events = P2Event::Contact });
	const auto center = floor.addShape(RectF{ -50, 0, 100, 100 });
	const auto left = world.createDynamicRect(RectF{ -225, -50, 50, 50 });
	const auto right = world.createDynamicRect(RectF{ 175, -50, 50, 50 });
	const auto middle = world.createDynamicRect(RectF{ -25, -50, 50, 50 });
	REQUIRE(world.step().contactBegins().size() == 2);
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	Array<P2Contact> contacts;
	floor.getContacts(contacts);
	CHECK(contacts.size() == 3);
	auto part = floor.shape();
	part.getContacts(contacts);
	REQUIRE(contacts.size() == 2);
	for (const auto& contact : contacts)
	{
		const auto& side = ((contact.a.body == floor.id()) ? contact.a : contact.b);
		CHECK(side.shape == part.id());
		CHECK(side.child == (contact.isPair(floor.id(), left.id()) ? 0 : 1));
	}
	CHECK(floor.shape(center).numChildren() == 1);
	REQUIRE_FALSE(left.isAwake());
	REQUIRE_FALSE(right.isAwake());
	part.setSurface({ .tangentSpeed = 125 });
	CHECK(left.isAwake());
	CHECK(right.isAwake());
	CHECK_FALSE(middle.isAwake());
	CHECK(world.step().contactBegins().empty());
	CHECK(left.getVelocity().x < 0);
	CHECK(right.getVelocity().x < 0);
	part.setFilter({ .mask = 0 });
	CHECK(world.step().contactEnds().size() == 2);
	part.getContacts(contacts);
	CHECK(contacts.isEmpty());
}

TEST_CASE("Physics2DParts.sensor_transitions_across_internal_edges_and_hole")
{
	const auto frame = P2PreparedShape::Prepare(Polygon{
		{ { -50, -50 }, { 50, -50 }, { 50, 50 }, { -50, 50 } },
		Array<Array<Vec2>>{ { { -25, -25 }, { -25, 25 }, { 25, 25 }, { 25, -25 } } }
	});
	REQUIRE(frame);
	for (const double y : { 37.5, 0.0 })
	{
		CAPTURE(y);
		P2World world{ { .gravity = { 0, 0 } } };
		auto carrier = world.createBody({}, Circle{ 0, -200, 10 });
		const auto sensor = carrier.addSensor(*frame);
		auto ball = world.createDynamicCircle(Circle{ -100, y, 4 });
		ball.setVelocity({ 100, 0 });
		int32 active = 0;
		int32 entries = 0;
		int32 childEntries = 0;
		Array<P2ShapeInfo> overlaps;
		for (int32 i = 0; i < 120; ++i)
		{
			const auto events = world.step();
			const int32 previous = active;
			for (const auto& e : events.sensorBegins())
			{
				CHECK(e.sensor.shape == sensor);
				CHECK(e.visitor.body == ball.id());
				++childEntries;
				++active;
			}
			active -= static_cast<int32>(events.sensorEnds().size());
			entries += ((previous == 0) && (0 < active));
			carrier.shape(sensor).getOverlaps(overlaps);
			REQUIRE(active == static_cast<int32>(overlaps.size()));
		}
		CHECK(active == 0);
		CHECK(entries == ((y == 0) ? 2 : 1));
		if (y != 0)
		{
			CHECK(childEntries > entries);
		}
	}
}

TEST_CASE("Physics2DParts.filter_by_child")
{
	P2World world;
	const auto terrain = world.createStaticMultiPolygon(Platforms(), { .events = P2Event::Contact, .enableCustomFiltering = true });
	const auto left = world.createDynamicCircle(Circle{ -200, -50, 50 });
	const auto right = world.createDynamicCircle(Circle{ 200, -50, 50 });
	world.setCustomFilter([part = terrain.shape().id()](const P2FilterContext& c) noexcept
	{
		const auto& info = ((c.a.shape == part) ? c.a : c.b);
		return (info.child == 1);
	});
	const auto begins = world.step().contactBegins();
	REQUIRE(begins.size() == 1);
	CHECK(begins.front().isPair(terrain.id(), right.id()));
	CHECK(left.getVelocity().y > right.getVelocity().y);
}

TEST_CASE("Physics2DParts.sensor_mass_and_zero_density")
{
	P2World world;
	auto body = world.createDynamicCircle(Circle{ 100, 200, 25 });
	const double mass = body.getMass();
	auto part = body.shape(body.addSensor(Platforms()));
	CHECK(part.numChildren() == 2);
	CHECK(part.isSensor());
	CHECK(part.getDensity() == 0);
	CHECK(body.getMass() == mass);
	CHECK(body.getLocalCenter().isZero());
	part.setDensity(1);
	CHECK(body.getMass() == Test::Approx(mass + 4));
	body.shape().setDensity(0);
	CHECK(body.getLocalCenter() == Vec2(0, 50));
	CHECK_THROWS_AS(part.setDensity(0), Error);
	CHECK(body.getMass() == Test::Approx(4));
	CHECK(part.getDensity() == Test::Approx(1));
}

TEST_CASE("Physics2DParts.collinear_floor")
{
	P2World world;
	Array<Vec2> points;
	for (int32 x = 0; x <= 12; ++x)
	{
		points.emplace_back(100 * x, 0);
	}
	points.emplace_back(1200, 100);
	points.emplace_back(0, 100);
	const auto floor = world.createStaticPolygon(Polygon{ points }, { .surface = { .friction = 0 } });
	REQUIRE(floor.shape().numChildren() == 1);
	auto box = world.createDynamicRect(RectF{ 75, -50, 50, 50 });
	box.setVelocity({ 400, 0 });
	for (int32 i = 0; i < 120; ++i)
	{
		world.step();
	}
	CHECK(box.getPos().x == Test::Approx(900));
	CHECK(Abs(box.getAngle()) < 0.001);
}

TEST_CASE("Physics2DParts.reuse_after_failure_and_density_shift")
{
	P2World world;
	auto result = P2PreparedShape::Prepare(Platforms());
	REQUIRE(result);
	const P2PreparedShape prepared = std::move(*result);
	CHECK_THROWS_AS((void)world.createBody({}, *result), Error);
	CHECK_THROWS_AS((void)world.createBody({ .type = P2Dynamic }, prepared, { .density = 0 }), Error);
	CHECK(world.numBodies() == 0);
	auto body = world.createBody({ .type = P2Dynamic, .angularVelocity = 2 }, prepared);
	const auto id = body.addShape(RectF{ 350, 0, 100, 100 });
	const Vec2 originVelocity = body.getVelocityAt(body.getPos());
	body.shape().setDensity(2);
	CHECK(body.getVelocityAt(body.getPos()).distanceFrom(originVelocity) < 1e-4);
	CHECK(body.shape(id).getDensity() == Test::Approx(1));
	CHECK(body.getMass() == Test::Approx(9));
	CHECK_THROWS_AS(body.addShape(*result), Error);
	CHECK(body.getMass() == Test::Approx(9));
}
