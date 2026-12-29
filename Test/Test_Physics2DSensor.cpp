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
# include <algorithm>
# include <array>

TEST_CASE("Physics2DSensor.distinct_visitors_in_creation_order")
{
	P2World world{ 0 };
	const auto zone = world.createStaticRectSensor(RectF{ -50, -50, 4'200, 100 });
	const auto sensor = zone.shape();
	P2SensorTracker visits{ sensor };
	auto spare = world.createDynamicCircle({ -200, 0 }, 10);
	Array<P2Body> carts;
	Array<P2BodyID> expected;
	for (int32 i = 0; i < 40; ++i)
	{
		carts << world.createDynamicCircle({ (100.0 * i), 0 }, 10).addCircle({ 30, 0 }, 10);
		expected << carts.back().id();
	}
	// Reuse an early slot for the last visitor so slot order differs from creation order.
	spare.reset();
	const auto last = world.createDynamicCircle({ 4'000, 0 }, 10);
	expected << last.id();
	const auto silent = world.createDynamicCircle({ 4'100, 0 }, 10, { .enableSensorEvents = false });
	CHECK_FALSE(sensor.isOverlapping());
	world.step();
	visits.update();
	CHECK(sensor.isOverlapping());
	CHECK(sensor.isOverlapping(carts[20]));
	CHECK(sensor.isOverlapping(last));
	CHECK_FALSE(sensor.isOverlapping(silent));
	CHECK_FALSE(sensor.isOverlapping(zone));
	CHECK(sensor.getOverlapBodyIDs() == expected);
	CHECK(std::ranges::equal(visits.entered(), expected));
	CHECK(std::ranges::equal(visits.current(), expected));
	CHECK(visits.exited().empty());

	Array<P2ShapeInfo> overlaps;
	const auto raw = sensor.getOverlaps(overlaps);
	REQUIRE(raw.size() == (2 * carts.size() + 1));
	CHECK(raw.data() == overlaps.data());
	const size_t overlapCapacity = overlaps.capacity();
	Array<P2BodyID> ids{ zone.id() };
	const auto visitors = sensor.getOverlapBodyIDs(ids);
	CHECK(visitors.data() == ids.data());
	CHECK(std::ranges::equal(visitors, expected));
	const size_t capacity = ids.capacity();
	const auto removed = carts.back().id();
	carts.clear();
	const auto replacement = world.createDynamicCircle({ -200, 0 }, 10);
	CHECK(sensor.isOverlapping(removed));
	CHECK_FALSE(sensor.isOverlapping(replacement));
	world.step();
	visits.update();
	expected.pop_back();
	CHECK(std::ranges::equal(visits.exited(), expected));
	CHECK(visits.entered().empty());
	for (const auto& visitor : sensor.getOverlaps())
	{
		CHECK(visitor.body == last.id());
	}
	CHECK(sensor.getOverlaps(overlaps).size() == 1);
	CHECK(overlaps.capacity() == overlapCapacity);
	sensor.getOverlapBodyIDs(ids);
	CHECK(ids == Array<P2BodyID>{ last.id() });
	CHECK(ids.capacity() == capacity);
}

TEST_CASE("Physics2DSensor.independent_sensors_and_late_tracking")
{
	P2World world{ 0 };
	const auto gates = world.createStaticCircleSensor({ -100, 0 }, 40).addCircleSensor({ 200, 0 }, 40);
	auto a = world.createDynamicCircle({ -100, 0 }, 10).addCircleSensor(15);
	auto b = world.createDynamicCircle({ 100, 0 }, 10);
	const auto events = world.step();
	// The two sensors report each other in opposite directions.
	CHECK(std::ranges::distance(events.sensorBegins(gates)) == 3);
	CHECK(std::ranges::distance(events.sensorBegins(gates.shape(0), a)) == 2);
	CHECK(std::ranges::distance(events.sensorBegins(a, gates.shape(0))) == 1);
	CHECK(events.sensorBegins(gates.shape(0), b).empty());
	CHECK(events.sensorBegins(a.shape(0)).empty());
	const auto reverse = events.sensorBegins(a.shape(1));
	REQUIRE_FALSE(reverse.empty());
	CHECK(reverse.front().sensor.shape == a.shape(1).id());
	CHECK(reverse.front().visitor.shape == gates.shape(0).id());
	P2SensorTracker left{ gates.shape(0) };
	P2SensorTracker right{ gates.shape(1) };
	CHECK(left.entered().empty());
	CHECK(left.exited().empty());
	CHECK(std::ranges::equal(left.current(), std::array{ a.id() }));
	CHECK(std::ranges::equal(right.current(), std::array{ b.id() }));
	CHECK(a.shape(1).isOverlapping(gates));

	a.setPos(100, 0);
	b.setPos(-100, 0);
	CHECK(gates.shape(0).isOverlapping(a));
	world.step();
	left.update();
	CHECK(std::ranges::equal(left.exited(), std::array{ a.id() }));
	CHECK(std::ranges::equal(left.entered(), std::array{ b.id() }));
	CHECK(std::ranges::equal(right.current(), std::array{ b.id() }));
	right.update();
	CHECK(std::ranges::equal(right.entered(), std::array{ a.id() }));
	CHECK(std::ranges::equal(right.exited(), std::array{ b.id() }));
	left.update();
	CHECK(left.entered().empty());
	CHECK(left.exited().empty());
	CHECK(std::ranges::equal(left.current(), std::array{ b.id() }));
}

TEST_CASE("Physics2DSensor.multiple_trackers_on_one_sensor")
{
	P2World world{ 0 };
	const auto gates = world.createStaticCircleSensor({ -100, 0 }, 40).addCircleSensor({ 200, 0 }, 40);
	auto ball = world.createDynamicCircle({ -100, 0 }, 10);
	world.step();
	P2SensorTracker left{ gates.shape(0) };
	P2SensorTracker alsoLeft{ gates.shape(0) };
	P2SensorTracker right{ gates.shape(1) };

	ball.setPos(100, 0);
	world.step();
	left.update();
	CHECK(std::ranges::equal(left.exited(), std::array{ ball.id() }));
	left.update();
	CHECK(left.exited().empty());
	right.update();
	CHECK(std::ranges::equal(right.entered(), std::array{ ball.id() }));
	alsoLeft.update();
	CHECK(std::ranges::equal(alsoLeft.exited(), std::array{ ball.id() }));

	ball.setPos(200, 0);
	world.step();
	alsoLeft.update();
	CHECK(alsoLeft.exited().empty());
	CHECK(alsoLeft.current().empty());
	right.update();
	CHECK(std::ranges::equal(right.exited(), std::array{ ball.id() }));
}

TEST_CASE("Physics2DSensor.collect_once_and_release_during_iteration")
{
	P2World world{ 0 };
	const auto player = world.createDynamicCircle({ 0, 0 }, 10).addCircle({ 30, 0 }, 10);
	HashMap<P2BodyID, P2Body> coins;
	auto coin = world.createStaticCircleSensor({ 15, 0 }, 40);
	const auto coinID = coin.id();
	coins.emplace(coinID, std::move(coin));
	const auto events = world.step();
	const auto collected = events.sensorBegins(coins.at(coinID), player);
	size_t score = 0;
	int32 count = 0;
	for (const auto& e : collected)
	{
		score += coins.erase(e.sensor.body);
		++count;
	}
	CHECK(count == 2);
	CHECK(score == 1);
	CHECK_FALSE(world.findBody(coinID));
	CHECK(std::ranges::distance(world.step().sensorEnds(coinID, player)) == 2);
}

TEST_CASE("Physics2DSensor.both_children_change_in_one_step")
{
	P2World world{ 0 };
	const MultiPolygon islands{ RectF{ -210, -40, 80, 80 }.asPolygon(), RectF{ 130, -40, 80, 80 }.asPolygon() };
	const auto zone = world.createStaticMultiPolygonSensor(islands);
	auto cart = world.createDynamicCircle({ -170, 0 }, 10).addCircle({ 60, 0 }, 10);
	world.step();
	P2SensorTracker visits{ zone.shape() };
	// Change both the island and the part of the cart touching it.
	cart.setPos(110, 0);
	const auto events = world.step();
	REQUIRE(events.sensorBegins().size() == 1);
	REQUIRE(events.sensorEnds().size() == 1);
	CHECK(events.sensorBegins().front().sensor.child != events.sensorEnds().front().sensor.child);
	CHECK(events.sensorBegins().front().visitor.shape != events.sensorEnds().front().visitor.shape);
	visits.update();
	CHECK(visits.entered().empty());
	CHECK(visits.exited().empty());
	CHECK(std::ranges::equal(visits.current(), std::array{ cart.id() }));
	CHECK(zone.shape().isOverlapping(cart));
}

TEST_CASE("Physics2DSensor.fast_pass_and_skipped_updates")
{
	P2World world{ 0 };
	const auto gate = world.createStaticRectSensor({ 0, 0 }, SizeF{ 25, 100 });
	const auto sensor = gate.shape();
	P2SensorTracker everyStep{ sensor };
	P2SensorTracker skipped{ sensor };
	const auto ball = world.createDynamicCircle({ -100, 0 }, 25).setVelocity({ (200.0 * P2WorldSettings{}.frequency.count()), 0 });
	world.step();
	REQUIRE(ball.getPos().x > 50);
	CHECK(sensor.isOverlapping(ball.id()));
	everyStep.update();
	CHECK(std::ranges::equal(everyStep.entered(), std::array{ ball.id() }));
	world.step();
	everyStep.update();
	skipped.update();
	CHECK(std::ranges::equal(everyStep.exited(), std::array{ ball.id() }));
	CHECK(skipped.entered().empty());
	CHECK(skipped.exited().empty());
	CHECK(skipped.current().empty());

	// A skipped change must be seen even when the most recent step has no events.
	auto parked = world.createDynamicCircle({ 0, 0 }, 5);
	world.step();
	REQUIRE(world.step().sensorBegins().empty());
	skipped.update();
	CHECK(std::ranges::equal(skipped.entered(), std::array{ parked.id() }));
	parked.setEnabled(false);
	world.step();
	skipped.update();
	CHECK(std::ranges::equal(skipped.exited(), std::array{ parked.id() }));
}

TEST_CASE("Physics2DSensor.visitor_replacement_and_foreign_id")
{
	P2World world{ 0 };
	auto ball = world.createDynamicCircle({ 0, 0 }, 10);
	const auto zone = world.createStaticCircleSensor({ 0, 0 }, 40);
	const auto sensor = zone.shape();
	P2World other{ 0 };
	const auto foreign = other.createDynamicCircle({ 0, 0 }, 10);
	REQUIRE(ball.localID() == foreign.localID());
	world.step();
	P2SensorTracker visits{ sensor };
	CHECK_FALSE(sensor.isOverlapping(foreign));
	CHECK_FALSE(sensor.isOverlapping(P2BodyID{}));
	const auto old = ball.id();
	ball.reset();
	ball = world.createDynamicCircle({ 0, 0 }, 10);
	CHECK(sensor.isOverlapping(old));
	CHECK_FALSE(sensor.isOverlapping(ball));
	CHECK(sensor.getOverlapBodyIDs() == Array<P2BodyID>{ old });
	world.step();
	visits.update();
	CHECK_FALSE(sensor.isOverlapping(old));
	CHECK(sensor.isOverlapping(ball));
	CHECK(std::ranges::equal(visits.exited(), std::array{ old }));
	CHECK(std::ranges::equal(visits.entered(), std::array{ ball.id() }));
}

TEST_CASE("Physics2DSensor.expired_sensor_and_non_sensor")
{
	for (const bool clearWorld : { false, true })
	{
		CAPTURE(clearWorld);
		P2World world{ 0 };
		auto zone = world.createStaticCircleSensor({ 0, 0 }, 40);
		const auto sensor = zone.shape();
		const auto ball = world.createDynamicCircle({ 0, 0 }, 10);
		const auto visitor = ball.id();
		world.step();
		const auto solid = ball.shape();
		Array<P2BodyID> ids{ zone.id() };
		CHECK(solid.getOverlaps().isEmpty());
		solid.getOverlapBodyIDs(ids);
		CHECK(ids.isEmpty());
		CHECK_FALSE(solid.isOverlapping());
		CHECK_THROWS_AS((void)P2SensorTracker{ solid }, Error);

		P2SensorTracker visits{ sensor };
		if (clearWorld)
		{
			world.clear();
		}
		else
		{
			zone.reset();
		}
		REQUIRE_FALSE(sensor.isValid());
		CHECK_THROWS_AS((void)sensor.isOverlapping(), Error);
		CHECK_THROWS_AS((void)sensor.getOverlapBodyIDs(), Error);
		CHECK_THROWS_AS((void)P2SensorTracker{ sensor }, Error);
		visits.update();
		CHECK(std::ranges::equal(visits.exited(), std::array{ visitor }));
		CHECK(visits.entered().empty());
		CHECK(visits.current().empty());
		visits.update();
		CHECK(visits.exited().empty());
	}
}
