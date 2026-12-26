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
	template <class T>
	concept PartChain = requires(T&& body, const P2PreparedShape& prepared)
	{
		{ std::forward<T>(body).addCircle(20) } -> std::same_as<T>;
		{ std::forward<T>(body).addRect(20, 40) } -> std::same_as<T>;
		{ std::forward<T>(body).addRectSensor({ 0, 20 }, { 24, 4 }) } -> std::same_as<T>;
		{ std::forward<T>(body).addPreparedShape(prepared) } -> std::same_as<T>;
	};

	template <class T>
	concept CanGetAddedShapeID = requires(T&& body) { std::forward<T>(body).addShape(Circle{ 10 }); };

	template <class T>
	concept CanGetAddedSensorID = requires(T&& body) { std::forward<T>(body).addSensor(Rect{ 20, 10 }, {}); };

	template <class Body, class... Args>
	concept CanAddRectangle = requires(Body&& body, Args... args) { std::forward<Body>(body).addRect(args...); };

	template <class Body, class... Args>
	concept CanAddRectangleSensor = requires(Body&& body, Args... args) { std::forward<Body>(body).addRectSensor(args...); };

	static_assert(CanAddRectangle<P2Body&, int32, double> && CanAddRectangleSensor<P2Body, float, uint32>);
	static_assert(not CanAddRectangle<P2Body&, bool> && not CanAddRectangleSensor<P2Body, bool>);
	static_assert(not CanAddRectangle<P2Body, int32, bool> && not CanAddRectangleSensor<P2BodyRef&, bool, int32>);

	static_assert(PartChain<P2Body&> && PartChain<P2Body>);
	static_assert(PartChain<P2BodyRef&> && PartChain<P2BodyRef>);
	static_assert(not PartChain<const P2Body&> && not PartChain<const P2BodyRef&>);
	static_assert(CanGetAddedShapeID<P2Body&> && CanGetAddedSensorID<P2Body&>);
	static_assert(CanGetAddedShapeID<P2BodyRef&> && CanGetAddedSensorID<P2BodyRef&>);
	static_assert(CanGetAddedShapeID<P2BodyRef> && CanGetAddedSensorID<P2BodyRef>);
	static_assert(not CanGetAddedShapeID<P2Body> && not CanGetAddedSensorID<P2Body>);
	static_assert(std::ranges::input_range<P2ShapeRange>);
	static_assert(std::same_as<std::ranges::range_value_t<P2ShapeRange>, P2ShapeRef>);
	static_assert(std::same_as<decltype(std::declval<const P2BodyRef&>().shape()), P2ShapeRef>);

	[[nodiscard]]
	MultiPolygon Platforms()
	{
		return{ RectF{ -300, 0, 200, 100 }.asPolygon(), RectF{ 100, 0, 200, 100 }.asPolygon() };
	}
}

TEST_CASE("Physics2DParts.chained_local_offsets_and_settings")
{
	P2World world;
	const P2ShapeDef sensor{ .density = 4, .filter = { .category = 8 }, .tag = 42 };
	const auto body = world.createDynamicRect({ 300, 200 }, 100).setAngle(90_deg)
		.addRect({ 100, 0 }, { 100, 50 }, { .density = 2 })
		.addCircleSensor(20)
		.addRectSensor({ 200, 0 }, 50, sensor);
	REQUIRE(body.numShapes() == 4);
	CHECK(body.getPos() == Vec2(300, 200));
	CHECK(body.getMass() == Test::Approx(3.0));
	CHECK(body.getLocalCenter().distanceFrom(Vec2{ 100, 0 }) < 1e-4);
	CHECK(body.getWorldCenter().distanceFrom(Vec2{ 300, 300 }) < 1e-4);
	CHECK(body.shape(2).getDensity() == 0);
	CHECK_FALSE(sensor.isSensor);
	CHECK(body.shape(3).isSensor());
	CHECK(body.shape(3).getFilter().category == 8);
	const auto hits = world.overlapPoint({ 300, 400 });
	REQUIRE(hits.size() == 1);
	CHECK(hits.front().shape == body.shape(3).id());
	CHECK(hits.front().tag == 42);
}

TEST_CASE("Physics2DParts.default_center_and_settings")
{
	P2World world;
	auto body = world.createDynamicRect({ 100, 200 }, 100)
		.addRect(50, {}).addRect(100, 50)
		.addRect({}, 20).addRect({}, { 20, 30 });
	CHECK(body.getMass() == Test::Approx(1.85));
	body.addCircle(20, {}).addCircle({}, 20);
	CHECK(body.getMass() == Test::Approx(1.85 + Math::Pi * 0.08));
	CHECK(body.getLocalCenter().length() < 1e-4);
}

TEST_CASE("Physics2DParts.chained_ownership_and_failure")
{
	P2World world;
	Array<P2Body> bodies;
	CHECK_THROWS_AS(bodies << world.createDynamicCircle({ 0, 0 }, 20).addRect(40, 0), Error);
	CHECK(bodies.isEmpty());
	CHECK(world.numBodies() == 0);

	bodies << world.createDynamicRect({ 0, 0 }, 100).addRectSensor(50, {});
	auto& body = bodies.front();
	auto view = P2BodyRef{ body }.addRectSensor({}, { 20, 30 });
	auto& same = view.addCircleSensor({ 0, 100 }, 10);
	CHECK(&same == &view);
	CHECK_THROWS_AS(body.addCircle(10).addRectSensor(10, -1), Error);
	REQUIRE(view.numShapes() == 5);
	CHECK(view.shape(1).isSensor());
	CHECK_FALSE(view.shape(4).isSensor());
	CHECK(body.getMass() == Test::Approx(1.0 + Math::Pi * 0.01));

	const auto id = world.findBody(body.id()).value().addSensor(Rect{ 12, 6 }, { .density = 0 });
	CHECK(body.shape(id).isSensor());
	CHECK(body.shape(5).id() == id);
	bodies.clear();
	CHECK_FALSE(view);
	CHECK_THROWS_AS(view.addCircle(10), Error);
	CHECK_THROWS_AS((void)view.shapes(), Error);
}

TEST_CASE("Physics2DParts.named_solids_and_sensors")
{
	P2World world;
	const Line line{ 0, 0, 100, 0 };
	const P2Capsule capsule{ line, 10 };
	const RoundRect rounded{ 0, 0, 100, 20, 4 };
	const Triangle triangle{ { 0, 0 }, { 100, 0 }, { 0, 100 } };
	const RectF rect{ 0, 0, 100, 100 };
	const auto chain = P2Chain::TwoSided({ { 0, 0 }, { 100, 0 }, { 100, 100 } });
	const auto islands = Platforms();
	const auto prepared = P2PreparedShape::Prepare(islands, { 0, -300 });
	REQUIRE(prepared);

	auto body = world.createBody({});
	CHECK(body.shapes().empty());
	auto& same = body.addCircle(Circle{ 10 }).addCircleSensor(Circle{ 10 })
		.addRect(Rect{ 20, 10 }).addRectSensor(rect)
		.addCapsule(capsule).addCapsuleSensor(capsule)
		.addRoundRect(rounded).addRoundRectSensor(rounded)
		.addTriangle(triangle).addTriangleSensor(triangle)
		.addQuad(rect.asQuad()).addQuadSensor(rect.asQuad())
		.addLine(line).addLineSensor(line)
		.addChain(chain).addChainSensor(chain)
		.addPolygon(rect.asPolygon()).addPolygonSensor(rect.asPolygon())
		.addMultiPolygon(islands).addMultiPolygonSensor(islands)
		.addPreparedShape(*prepared).addPreparedShapeSensor(*prepared);
	CHECK(&same == &body);
	REQUIRE(body.numShapes() == 22);
	size_t i = 0;
	for (const auto& part : body.shapes())
	{
		CAPTURE(i);
		CHECK(part.isSensor() == (i % 2 == 1));
		CHECK(part.id() == body.shape(i).id());
		++i;
	}
	CHECK(i == body.numShapes());
	const auto hits = world.overlapPoint({ -200, 350 }, { .target = P2QueryTarget::Sensors });
	REQUIRE(hits.size() == 1);
	CHECK(hits.front().shape == body.shape(21).id());
	CHECK(body.shape(21).numChildren() == 2);
}

TEST_CASE("Physics2DParts.range_survives_growth_and_stops_on_destruction")
{
	P2World world;
	auto body = world.createStaticMultiPolygon(Platforms()).addCircleSensor(15).addCircle(10);
	const auto parts = body.shapes();
	const Array<P2ShapeID> expected{ body.shape(0).id(), body.shape(1).id(), body.shape(2).id() };
	Array<P2ShapeID> visited;
	for (auto part : parts)
	{
		if (visited.isEmpty())
		{
			for (int32 i = 0; i < 64; ++i)
			{
				body.addCircle(20);
			}
		}
		part.setSurface({ .friction = 0.25 });
		visited << part.id();
	}
	CHECK(visited == expected);
	CHECK(body.shape(2).getSurface().friction == 0.25);
	CHECK(std::ranges::distance(body.shapes()) == 67);

	size_t count = 0;
	for (const auto& part : body.shapes())
	{
		++count;
		body.reset();
		body = world.createStaticCircle({ 0, 0 }, 20);
		CHECK_FALSE(part.isValid());
	}
	CHECK(count == 1);
	CHECK(parts.empty());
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
		const auto bodies = world.overlapBodies(Circle{ 0, 0, 400 });
		REQUIRE(bodies.size() == 1);
		CHECK(bodies.front().id() == body.id());
		CHECK_FALSE(world.shapeCast(start, delta, { .excludeShape = id }));
		body.shape().setFilter({ .mask = 0 });
		CHECK(world.overlapShape(Circle{ 0, 0, 400 }).isEmpty());
		CHECK(world.overlapBodies(Circle{ 0, 0, 400 }).isEmpty());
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
	auto floor = world.createBody({}, Platforms(), { .events = P2EventMask::Contact });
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
		CHECK(side.child == (contact.isPair(floor.id(), left.id()) ? 0u : 1u));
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
		const auto zone = carrier.shape(sensor);
		P2SensorTracker visits{ zone };
		auto ball = world.createDynamicCircle(Circle{ -100, y, 4 });
		ball.setVelocity({ 100, 0 });
		int32 active = 0;
		int32 entries = 0;
		int32 exits = 0;
		int32 childEntries = 0;
		Array<P2ShapeInfo> overlaps;
		for (int32 i = 0; i < (2 * P2WorldSettings{}.frequency.count()); ++i)
		{
			const auto events = world.step();
			visits.update();
			entries += static_cast<int32>(visits.entered().size());
			exits += static_cast<int32>(visits.exited().size());
			for (const auto& e : events.sensorBegins())
			{
				CHECK(e.sensor.shape == sensor);
				CHECK(e.visitor.body == ball.id());
				++childEntries;
				++active;
			}
			active -= static_cast<int32>(events.sensorEnds().size());
			zone.getOverlaps(overlaps);
			REQUIRE(active == static_cast<int32>(overlaps.size()));
			CHECK(visits.current().size() == (overlaps.isEmpty() ? 0u : 1u));
		}
		CHECK(active == 0);
		CHECK(entries == ((y == 0) ? 2 : 1));
		CHECK(exits == entries);
		if (y != 0)
		{
			CHECK(childEntries > entries);
		}
	}
}

TEST_CASE("Physics2DParts.filter_by_child")
{
	P2World world;
	const auto terrain = world.createStaticMultiPolygon(Platforms(), { .events = P2EventMask::Contact, .enableCustomFiltering = true });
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
	for (int32 i = 0; i < (2 * P2WorldSettings{}.frequency.count()); ++i)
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
