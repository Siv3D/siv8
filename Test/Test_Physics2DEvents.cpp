//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

namespace
{
	template <class F>
	concept ContactRule = requires(P2World& world, F f) { world.setContactRule(f); };

	template <class F>
	concept CustomFilter = requires(P2World& world, F f) { world.setCustomFilter(f); };

	template <class T>
	concept HitTarget = requires(const P2StepEvents& events, const T& target) { events.hits(target); };

	static_assert(P2ShapeDef{}.events == P2EventMask::None);

	using Hits = decltype(std::declval<const P2StepEvents&>().hits(P2BodyID{}));
	static_assert(std::ranges::forward_range<const Hits> && std::ranges::borrowed_range<Hits>);
	static_assert(std::same_as<std::ranges::range_reference_t<Hits>, const P2HitEvent&>);
	static_assert(not HitTarget<uint64> && not HitTarget<P2JointID>);

	static_assert(ContactRule<decltype([](const P2ContactContext&) noexcept { return true; })>);
	static_assert(not ContactRule<decltype([](const P2ContactContext&) { return true; })>);
	static_assert(not ContactRule<decltype([allow = true](const P2ContactContext&) mutable noexcept { return allow; })>);
	static_assert(not CustomFilter<decltype([](const P2FilterContext&) { return true; })>);
}

TEST_CASE("Physics2DEvents.contact_hit_and_local_queries")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto obstacle = world.createStaticCircle(Circle{ 1000, 300, 50 }, { .tag = 11 });
	auto ball = world.createBody({ .type = P2Dynamic, .pos = { 700, 300 }, .velocity = { 400, 0 } },
		Circle{ 200, 0, 50 }, { .events = P2EventMask::Contact | P2EventMask::Hit, .tag = 22 });

	const auto events = world.step();
	REQUIRE(events.contactBegins().size() == 1);
	REQUIRE(events.hits().size() == 1);
	const auto begin = events.contactBegins().front();
	HashMap<P2BodyID, P2ShapeID> shapes;
	shapes.emplace(begin.a.body, begin.a.shape);
	shapes.emplace(begin.b.body, begin.b.shape);
	CHECK(shapes.at(ball.id()) == ball.shape().id());
	HashSet<P2ShapeID> obstacles{ obstacle.shape().id() };
	CHECK(obstacles.contains(shapes.at(obstacle.id())));
	HashSet<P2ContactID> touching{ begin.contactID };
	CHECK(touching.contains(events.hits().front().contactID));
	const String label = Format(begin.contactID);
	CHECK(label.starts_with(U'C'));
	CHECK(label != Format(P2ContactID{}));
	CHECK(begin.isPair(obstacle.id(), ball.id()));
	CHECK(begin.isPair(ball.id(), obstacle.id()));
	CHECK_FALSE(begin.isPair(ball.id(), ball.id()));
	CHECK((begin.a.tag + begin.b.tag) == 33);
	CHECK(begin.isPair(ball, obstacle.shape()));
	CHECK(begin.isPair(obstacle.id(), ball.shape().id()));
	CHECK_FALSE(begin.isPair(ball, ball.shape()));
	CHECK(begin.isTagPair(22, 11));
	const auto opposite = begin.other(ball);
	REQUIRE(opposite);
	CHECK(opposite->tag == 11);
	CHECK(opposite->body == obstacle.id());
	CHECK(opposite->shape == obstacle.shape().id());
	CHECK(begin.otherBody(obstacle.shape()) == ball.id());
	CHECK_FALSE(begin.other(P2ShapeID{}));

	int32 hits = 0;
	events.forEachHit([&](const P2HitEvent& hit)
	{
		++hits;
		CHECK(hit.contactID == begin.contactID);
		CHECK(hit.approachSpeed == Test::Approx(400.0));
		CHECK(hit.point.x == Test::Approx(950.0));
		CHECK(hit.normalFrom(ball.id()).x == Test::Approx(1.0));
		CHECK(hit.normalFrom(obstacle.id()).x == Test::Approx(-1.0));
		CHECK(hit.normalFrom(ball) == -hit.normalFrom(obstacle.shape()));
		CHECK(hit.normalFrom({}) == Vec2::Zero());
	});
	CHECK(hits == 1);

	const auto contact = world.getContact(begin.contactID);
	REQUIRE(contact);
	const auto points = contact->getPoints();
	REQUIRE(points.size() == 1);
	CHECK(points.front().point.x == Test::Approx(950.0));
	CHECK(points.front().totalNormalImpulse == Test::Approx(ball.getMass() * (400 - ball.getVelocity().x)));

	Array<P2Contact> contacts;
	const auto bodyContacts = ball.getContacts(contacts);
	REQUIRE(bodyContacts.size() == 1);
	CHECK(bodyContacts.data() == contacts.data());
	CHECK(bodyContacts.front().contactID == begin.contactID);
	const auto bodyPoints = bodyContacts.front().getPoints();
	REQUIRE(bodyPoints.size() == 1);
	CHECK(bodyPoints.data() != points.data());
	CHECK(bodyPoints.front().point == points.front().point);
	CHECK(bodyPoints.front().totalNormalImpulse == points.front().totalNormalImpulse);
	const size_t capacity = contacts.capacity();
	for (const auto& c : obstacle.shape().getContacts(contacts))
	{
		CHECK(c.contactID == begin.contactID);
	}
	CHECK(contacts.size() == 1);
	CHECK(contacts.capacity() == capacity);

	P2World other;
	CHECK_FALSE(other.getContact(begin.contactID));
	CHECK_FALSE(world.getContact({}));
	events.forEachHit([&](const P2HitEvent& hit)
	{
		ball.reset();
		CHECK_FALSE(world.getContact(hit.contactID));
		CHECK(hit.totalNormalImpulse == points.front().totalNormalImpulse);
	});
	CHECK(Format(begin.contactID) == label);
	CHECK(obstacle.getContacts(contacts).empty());
	CHECK(contacts.isEmpty());
}

TEST_CASE("Physics2DEvents.filtered_hit_keeps_shape_tags")
{
	P2World world{ 0 };
	constexpr P2ShapeDef bumper{ .surface = { .friction = 0 } };
	constexpr P2ShapeDef steel{ .events = P2EventMask::Hit };
	const auto target = world.createStaticCircle({ 100, 0 }, 50, bumper.withFilter({ .category = 2 }).withTag(11));
	const auto ignored = world.createStaticCircle({ 0, 100 }, 50, bumper.withTag(12));
	const auto ball = world.createDynamicCircle({ 0, 0 }, 50, steel.withTag(22).withFilter({ .mask = 2 }))
		.setVelocity({ 400, 400 });

	const auto events = world.step();
	REQUIRE(events.hits().size() == 1);
	CHECK(events.hits(ball, ignored).empty());
	const auto& hit = events.hits().front();
	CHECK(hit.isTagPair(11, 22));
	const auto other = hit.other(ball);
	REQUIRE(other);
	CHECK(other->body == target.id());
	CHECK(other->tag == 11);
	CHECK(ball.getVelocity().y == Test::Approx(400.0));
}

TEST_CASE("Physics2DEvents.hit_sums_both_points_across_substeps_and_restitution")
{
	for (const int32 subSteps : { 1, 2, 4, 8 })
	{
		CAPTURE(subSteps);
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .subSteps = subSteps } };
		const auto floor = world.createStaticRect(RectF{ -300, 0, 600, 20 }, { .events = P2EventMask::Hit });
		const auto box = world.createDynamicRect({ 0, -50 }, 100,
			{ .density = 4, .surface = { .friction = 0, .restitution = 0.5 } }).setVelocity({ 0, 400 });
		const auto hits = world.step().hits();
		REQUIRE(hits.size() == 1);
		const auto& hit = hits.front();
		REQUIRE(hit.isPair(box.id(), floor.id()));
		const auto contact = world.getContact(hit.contactID);
		REQUIRE(contact);
		const auto points = contact->getPoints();
		REQUIRE(points.size() == 2);
		const auto& a = points[0];
		const auto& b = points[1];
		REQUIRE(a.totalNormalImpulse > 0);
		REQUIRE(b.totalNormalImpulse > 0);
		CHECK(hit.totalNormalImpulse == Test::Approx(a.totalNormalImpulse + b.totalNormalImpulse));
		CHECK(box.getVelocity().y < 0);
		CHECK(hit.totalNormalImpulse == Test::Approx(box.getMass() * (400 - box.getVelocity().y)));
	}
}

TEST_CASE("Physics2DEvents.compound_hits_keep_separate_impulses")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .hitEventThreshold = 50 } };
	const auto floor = world.createStaticRect(RectF{ -300, 0, 600, 20 }, { .events = P2EventMask::Hit | P2EventMask::Contact });
	const auto cart = world.createDynamicCircle({ -100, -50 }, 50, { .density = 4 })
		.addCircle({ 200, 0 }, 50, { .density = 4 }).setVelocity({ 0, 80 });
	const auto ball = world.createDynamicCircle({ 240, -20 }, 20).setVelocity({ 0, 80 });
	const auto events = world.step();
	REQUIRE(events.hits().size() == 3);
	const auto hits = events.hits(cart);
	REQUIRE(std::ranges::distance(hits) == 2);
	CHECK(std::ranges::distance(events.hits(floor, cart.id())) == 2);
	REQUIRE(std::ranges::distance(events.hits(cart.shape(0), floor)) == 1);
	CHECK(events.hits(cart, ball).empty());
	CHECK(events.hits(cart, cart.shape(0)).empty());
	CHECK(events.hits(cart.shape(1).id(), cart.shape(0)).empty());
	const auto left = events.hits(cart.shape(0)).begin();
	REQUIRE(left != std::default_sentinel);
	CHECK(left->otherBody(cart) == floor.id());
	const auto first = std::ranges::find_if(events.hits(), [&](const auto& hit) { return hit.isPair(floor, cart); });
	REQUIRE(first != events.hits().end());
	CHECK(&hits.front() == &*first);
	auto it = hits.begin();
	const auto previous = it++;
	REQUIRE(it != hits.end());
	CHECK(previous->contactID != it->contactID);
	CHECK(previous == hits.begin());
	CHECK(++it == hits.end());
	int32 score = 0;
	if (events.contactBegins(cart, floor)) { ++score; }
	if (events.contactBegins(cart, ball)) { ++score; }
	CHECK(score == 1);
	CHECK(std::ranges::distance(events.contactBegins(cart)) == 2);
	HashMap<P2BodyIDPair, double> impulses;
	for (const auto& hit : events.hits())
	{
		impulses[hit.bodyPair()] += hit.totalNormalImpulse;
	}
	REQUIRE(impulses.size() == 2);
	double total = 0.0;
	for (const auto& hit : hits)
	{
		CHECK(hit.isPair(cart.id(), floor.id()));
		CHECK(hit.approachSpeed == Test::Approx(80.0));
		CHECK(hit.totalNormalImpulse > 0);
		total += hit.totalNormalImpulse;
	}
	CHECK(total == Test::Approx(cart.getMass() * (80 - cart.getVelocity().y)));
	CHECK(impulses.at(P2BodyIDPair::Ordered(cart.id(), floor.id())) == Test::Approx(total));

	P2World other;
	const auto foreign = other.createStaticRect(RectF{ -300, 0, 600, 20 });
	REQUIRE(foreign.localID() == floor.localID());
	CHECK(events.hits(foreign).empty());
	CHECK(events.hits(foreign.shape()).empty());
	CHECK(events.contactBegins(cart, foreign).empty());
}

TEST_CASE("Physics2DEvents.default_hit_and_restitution_thresholds_in_cm_per_second")
{
	for (const double speed : { 100.0, 101.0 })
	{
		CAPTURE(speed);
		P2World world{ { .gravity = { 0, 0 } } };
		const auto obstacle = world.createStaticCircle(Circle{ 100, 0, 50 });
		const auto ball = world.createBody({ .type = P2Dynamic, .velocity = { speed, 0 } },
			Circle{ 0, 0, 50 }, { .surface = { .restitution = 1 }, .events = P2EventMask::Hit });
		const auto events = world.step();
		CHECK(events.hits().size() == (speed > 100 ? 1u : 0u));
		CHECK(ball.getVelocity().x == Test::Approx(speed > 100 ? -speed : 0.0));
	}
}

TEST_CASE("Physics2DEvents.registration_and_dispatch_lifetime")
{
	auto world = std::make_unique<P2World>();
	bool (*rule)(const P2ContactContext&) noexcept = nullptr;
	bool (*filter)(const P2FilterContext&) noexcept = nullptr;
	CHECK_THROWS_AS(world->setContactRule(rule), Error);
	CHECK_THROWS_AS(world->setCustomFilter(filter), Error);
	const auto ground = world->createStaticRect(RectF{ 0, 100, 400, 100 }, { .events = P2EventMask::Contact });
	const auto left = world->createDynamicCircle(Circle{ 100, 50, 50 });
	const auto right = world->createDynamicCircle(Circle{ 300, 50, 50 });
	int32 count = 0;
	world->step().forEachContactBegin([&](const P2ContactEvent& event)
	{
		world.reset();
		CHECK((event.isPair(ground.id(), left.id()) || event.isPair(ground.id(), right.id())));
		++count;
	});
	CHECK(count == 2);
	CHECK_FALSE(left.isValid());
	CHECK_FALSE(right.isValid());
}

TEST_CASE("Physics2DEvents.snapshot_survives_edits_and_exceptions")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto obstacle = world.createStaticCircle(Circle{ 0, 0, 50 });
	auto ball = world.createDynamicCircle(Circle{ 99, 0, 50 }, { .events = P2EventMask::Contact });
	const auto oldID = ball.id();
	const auto oldShape = ball.shape().id();
	const auto events = world.step();
	REQUIRE(events.contactBegins().size() == 1);
	const auto oldContact = events.contactBegins().front().contactID;
	const auto savedBegins = events.contactBegins(ball);
	const P2BodyRef savedBody{ ball };

	CHECK_THROWS_AS(events.forEachContactBegin([&](const P2ContactEvent&) { world.step(); }), Error);
	CHECK_THROWS_AS(events.forEachContactBegin([&](const P2ContactEvent&) { world.clear(); }), Error);

	events.forEachContactBegin([&](const P2ContactEvent& event)
	{
		ball.reset();
		ball = world.createDynamicCircle(Circle{ 99, 0, 50 }, { .events = P2EventMask::Contact });
		CHECK(event.isPair(obstacle.id(), oldID));
		CHECK_FALSE(world.findBody(oldID));
		CHECK_FALSE(world.findShape(oldShape));
		CHECK(ball.localID() > oldID.localID());
		CHECK(ball.shape().localID() > oldShape.localID());
	});
	CHECK(events.contactBegins().front().contactID == oldContact);
	REQUIRE_FALSE(savedBegins.empty());
	CHECK(savedBegins.front().contactID == oldContact);
	CHECK(events.contactBegins(ball).empty());
	CHECK_FALSE(events.contactBegins(savedBody).empty());
	CHECK(events.contactEnds().empty());

	const auto next = world.step();
	REQUIRE(next.contactBegins().size() == 1);
	REQUIRE(next.contactEnds().size() == 1);
	CHECK(next.contactBegins().front().isPair(obstacle.id(), ball.id()));
	CHECK_FALSE(next.contactEnds(savedBody, obstacle).empty());
	CHECK_FALSE(next.contactEnds(oldShape).empty());
	CHECK(next.contactEnds(ball).empty());
	CHECK(next.contactBegins(oldID).empty());
	next.forEachContactEnd([&](const P2ContactEvent& end)
	{
		CHECK(end.isPair(obstacle.id(), oldID));
		const auto other = end.other(obstacle);
		REQUIRE(other);
		CHECK(other->shape == oldShape);
		CHECK(end.contactID == oldContact);
	});
	CHECK(world.step().contactEnds().empty());
}

TEST_CASE("Physics2DEvents.recreated_contact_keeps_shape_identity")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto obstacle = world.createStaticCircle(Circle{ 0, 0, 50 });
	auto ball = world.createDynamicCircle(Circle{ 99, 0, 50 }, { .events = P2EventMask::Contact });
	const auto first = world.step();
	REQUIRE(first.contactBegins().size() == 1);
	const auto previous = first.contactBegins().front().contactID;

	ball.shape().setFilter({ .mask = 1 });
	const auto events = world.step();
	REQUIRE(events.contactBegins().size() == 1);
	REQUIRE(events.contactEnds().size() == 1);
	const auto& begin = events.contactBegins().front();
	const auto& end = events.contactEnds().front();
	CHECK(begin.isPair(obstacle.id(), ball.id()));
	CHECK(end.isPair(obstacle.id(), ball.id()));
	CHECK(begin.contactID != previous);
	CHECK(end.contactID == previous);
}

TEST_CASE("Physics2DEvents.sensor_visitor_id_wrap_and_deferred_end")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	auto zone = world.createStaticCircle(Circle{ 0, 0, 100 }, { .tag = 71, .isSensor = true });
	const auto zoneID = zone.id();
	const Circle circle{ 0, 0, 20 };
	auto ball = world.createDynamicCircle(circle, { .tag = 9 });
	const auto original = ball.id();
	const auto originalShape = ball.shape().id();
	REQUIRE(world.step().sensorBegins().size() == 1);

	// Reuse the same native slot for an entire 16-bit generation cycle, without stepping.
	for (int32 i = 0; i < 65'536; ++i)
	{
		ball.reset();
		ball = world.createDynamicCircle(circle);
	}
	CHECK(ball.localID() == (original.localID() + 65'536));
	CHECK(ball.shape().localID() == (originalShape.localID() + 65'536));
	CHECK_FALSE(world.findBody(original));
	CHECK_FALSE(world.findShape(originalShape));
	Array<P2ShapeInfo> overlaps;
	zone.shape().getOverlaps(overlaps);
	REQUIRE(overlaps.size() == 1);
	CHECK(overlaps.front().body == original);
	CHECK(overlaps.front().shape == originalShape);

	const auto events = world.step();
	REQUIRE(events.sensorBegins().size() == 1);
	REQUIRE(events.sensorEnds().size() == 1);
	CHECK_FALSE(events.sensorBegins(zone, ball).empty());
	CHECK(events.sensorBegins(zone, original).empty());
	CHECK(events.sensorBegins(ball, zone).empty());
	CHECK_FALSE(events.sensorEnds(zone.shape(), originalShape).empty());
	CHECK(events.sensorEnds(zone, ball).empty());
	events.forEachSensorBegin([&](const P2SensorEvent& begin)
	{
		CHECK(begin.sensor.body == zoneID);
		CHECK(begin.sensor.tag == 71);
		CHECK(begin.visitor.body == ball.id());
		CHECK(begin.visitor.shape == ball.shape().id());
	});
	events.forEachSensorEnd([&](const P2SensorEvent& end)
	{
		CHECK(end.visitor.body == original);
		CHECK(end.visitor.shape == originalShape);
		CHECK(end.visitor.tag == 9);
	});
	zone.shape().getOverlaps(overlaps);
	REQUIRE(overlaps.size() == 1);
	CHECK(overlaps.front().body == ball.id());

	zone.reset();
	const auto ends = world.step().sensorEnds(zoneID);
	REQUIRE(std::ranges::distance(ends) == 1);
	CHECK(ends.front().sensor.body == zoneID);
	CHECK(ends.front().visitor.body == ball.id());
	ball.shape().getOverlaps(overlaps);
	CHECK(overlaps.isEmpty());
}

TEST_CASE("Physics2DEvents.filter_and_sensor_participation")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	constexpr uint64 layer = (uint64{ 1 } << 59);
	constexpr P2Filter filter{ .category = layer, .mask = layer };
	const auto rejected = world.createStaticCircle(Circle{ 0, 0, 50 }, { .filter = filter, .tag = 11, .enableSensorEvents = false });
	const auto accepted = world.createStaticCircle(Circle{ 0, 0, 100 }, { .filter = filter, .isSensor = true });
	const auto silent = world.createStaticCircle(Circle{ 0, 0, 100 },
		{ .filter = filter, .isSensor = true, .enableSensorEvents = false });
	const auto ball = world.createDynamicCircle(Circle{ 99, 0, 50 },
		{ .filter = filter, .events = P2EventMask::Contact, .enableCustomFiltering = true });
	world.setCustomFilter([](const P2FilterContext& pair) noexcept
	{
		return not pair.hasTag(11);
	});

	const auto events = world.step();
	CHECK(events.contactBegins().empty());
	Array<P2Contact> contacts;
	ball.getContacts(contacts);
	CHECK(contacts.isEmpty());
	Array<P2ShapeInfo> visitors;
	accepted.shape().getOverlaps(visitors);
	REQUIRE(visitors.size() == 1);
	CHECK(visitors.front().body == ball.id());
	silent.shape().getOverlaps(visitors);
	CHECK(visitors.isEmpty());
	CHECK_THROWS_AS(world.setCustomFilter([](const P2FilterContext&) noexcept { return true; }), Error);
}

TEST_CASE("Physics2DEvents.drop_through_sleeping_contact")
{
	for (const auto& [frequency, workers] : { std::pair{ 60, 1 }, std::pair{ 60, 4 }, std::pair{ 120, 4 } })
	{
		CAPTURE(frequency, workers);
		P2World world{ P2WorldSettings{ .frequency = frequency, .workerCount = workers } };
		const auto upper = world.createStaticRect(RectF{ 250, 390, 300, 20 });
		const auto lower = world.createStaticRect(RectF{ 250, 590, 300, 20 });
		auto player = world.createBody({ .type = P2Dynamic, .pos = { 400, 200 }, .useContactRule = true },
			Circle{ 0, 0, 18 }, { .events = P2EventMask::Contact | P2EventMask::Hit });
		bool drop = false;
		world.setContactRule([&drop, floor = upper.id(), actor = player.id()](const P2ContactContext& c) noexcept
		{
			return !(drop && c.isPair(floor, actor));
		});

		size_t hitCount = 0;
		for (int32 i = 0; i < (3 * frequency); ++i)
		{
			hitCount += world.step().hits().size();
		}
		REQUIRE_FALSE(player.isAwake());
		CHECK(hitCount == 1);
		REQUIRE(player.getPos().y < 400);

		drop = true;
		player.setAwake(true);
		// Queries still see the accepted contact until the rule runs in step().
		CHECK(player.isGrounded());
		const auto ends = world.step().contactEnds();
		REQUIRE(ends.size() == 1);
		CHECK(ends.front().isPair(upper.id(), player.id()));
		CHECK_FALSE(player.isGrounded());

		// Keep the rule until the circle also clears Box2D's 2 cm speculative contact margin.
		constexpr double clearY = (410 + 18 + 2);
		int32 landings = 0;
		int32 upperBegins = 0;
		for (int32 i = 0; i < (3 * frequency); ++i)
		{
			drop = (player.getPos().y <= clearY);
			const auto events = world.step();
			if (events.contactBegins(player, lower)) { ++landings; }
			if (events.contactBegins(player, upper)) { ++upperBegins; }
		}
		CHECK(upperBegins == 0);
		CHECK(landings == 1);
		CHECK(player.getPos().y > 568);
		CHECK(player.getPos().y < 576);
		const auto ground = player.getGroundContact();
		REQUIRE(ground);
		CHECK(ground->body == lower.id());
	}
}

TEST_CASE("Physics2DEvents.continuous_contact_rule_and_move_output")
{
	for (const bool allow : { false, true })
	{
		CAPTURE(allow);
		// At 60 Hz the unobstructed sweep goes from -200 to +200 cm in one step.
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .frequency = 60, .subSteps = 4 } };
		const auto obstacle = world.createStaticRect(RectF{ -12.5, -100, 25, 200 });
		const auto ball = world.createBody({ .type = P2Dynamic, .pos = { -200, 0 }, .velocity = { 24'000, 0 }, .useContactRule = true },
			Circle{ 0, 0, 50 }, { .events = P2EventMask::Contact | P2EventMask::Hit });
		world.setContactRule([allow, id = obstacle.id()](const P2ContactContext& c) noexcept
		{
			return (allow || !c.isContinuous() || (c.normalFrom(id).x >= 0.0));
		});

		Array<P2MoveEvent> moves;
		const auto first = world.step(moves);
		REQUIRE(moves.size() == 1);
		CHECK(moves.front().body == ball.id());
		CHECK(moves.front().pos == ball.getPos());
		CHECK(first.contactBegins().empty());
		CHECK(first.hits().empty());
		CHECK((ball.getPos().x < 0.0) == allow);
		const auto next = world.step();
		CHECK(next.contactBegins().size() == static_cast<size_t>(allow));
		CHECK(next.hits().size() == static_cast<size_t>(allow));
		CHECK_THROWS_AS(world.setContactRule([](const P2ContactContext&) noexcept { return true; }), Error);
	}
}

TEST_CASE("Physics2DEvents.sleep_immediately_after_reenable")
{
	// The disabled body's previous move slot is either reused or past the end.
	for (const bool first : { true, false })
	{
		CAPTURE(first);
		P2World world;
		auto a = world.createDynamicCircle(Circle{ 0, 0, 50 });
		auto b = world.createDynamicCircle(Circle{ 200, 0, 50 });
		auto& paused = (first ? a : b);
		const auto& active = (first ? b : a);
		Array<P2MoveEvent> moves;
		world.step(moves);
		REQUIRE(moves.size() == 2);
		paused.setEnabled(false);
		world.step(moves);
		paused.setEnabled(true);
		paused.setAwake(false);
		CHECK_FALSE(paused.isAwake());
		CHECK(active.isAwake());
		world.step(moves);
		REQUIRE(moves.size() == 1);
		CHECK(moves.front().body == active.id());
		CHECK_FALSE(moves.front().fellAsleep);
	}
}

TEST_CASE("Physics2DEvents.worker_count_preserves_events_and_sleep")
{
	// Motor brakes slow counter-rotating pairs before they reach the sensors and floor.
	constexpr uint32 ballCount = 256;
	using ShapeKey = std::array<uint64, 4>;
	struct Trace
	{
		using Pair = std::tuple<int32, ShapeKey, ShapeKey>;
		Array<Pair> contactBegins, contactEnds, sensorBegins, sensorEnds;
		Array<std::tuple<int32, ShapeKey, ShapeKey, Vec2, Vec2, double, double>> hits;
		Array<std::tuple<int32, uint64, Vec2, double>> moves;
		Array<std::pair<int32, uint64>> sleeps;
		Array<uint64> stateHashes;
		P2WorldCapacity capacity;
	};

	const auto simulate = [](const int32 workers, const P2WorldCapacity& hint)
	{
		const P2WorldSettings settings{ .workerCount = workers, .capacity = hint };
		P2World world{ settings };
		const auto ground = world.createStaticRect(RectF{ -100, 400, (ballCount + 1) * 100, 100 });
		Array<P2Body> sensors, balls;
		Array<P2MotorJoint> brakes;
		for (uint32 i = 0; i < ballCount; ++i)
		{
			const double x = (100.0 * i);
			sensors << world.createStaticRect(RectF{ x - 25, 200, 50, 10 }, { .tag = ballCount + i + 1, .isSensor = true });
			balls << world.createBody({ .type = P2Dynamic, .pos = { x, (i % 4) * 25.0 },
				.angularVelocity = ((i % 2) ? 0.5 : -0.5), .useContactRule = true },
				Circle{ 0, 0, 25 }, { .surface = { .restitution = 0.25 }, .events = P2EventMask::Contact | P2EventMask::Hit, .tag = i + 1 });
			if (i % 2)
			{
				brakes << world.createMotorJoint(balls[i - 1], balls[i], { x, 0 }, { .maxVelocityTorque = 100 });
			}
		}
		world.setContactRule([](const P2ContactContext& c) noexcept { return (c.a.tag != c.b.tag); });

		// Compare creation numbers in event order across independent worlds.
		const auto key = [](const P2ShapeInfo& s)
		{
			return ShapeKey{ s.body.localID(), s.shape.localID(), s.child, s.tag };
		};
		Trace trace;
		Array<P2MoveEvent> moves;
		// After the bounce Box2D can split only one island per step before putting it to sleep.
		for (int32 step = 0; step < (4 * settings.frequency.count()); ++step)
		{
			const auto events = world.step(moves);
			for (const auto& e : events.contactBegins())
			{
				trace.contactBegins.emplace_back(step, key(e.a), key(e.b));
			}
			for (const auto& e : events.contactEnds())
			{
				trace.contactEnds.emplace_back(step, key(e.a), key(e.b));
			}
			for (const auto& e : events.sensorBegins())
			{
				trace.sensorBegins.emplace_back(step, key(e.sensor), key(e.visitor));
			}
			for (const auto& e : events.sensorEnds())
			{
				trace.sensorEnds.emplace_back(step, key(e.sensor), key(e.visitor));
			}
			for (const auto& e : events.hits())
			{
				trace.hits.emplace_back(step, key(e.a), key(e.b), e.point, e.normal, e.approachSpeed, e.totalNormalImpulse);
			}
			for (const auto& move : moves)
			{
				const uint64 id = move.body.localID();
				trace.moves.emplace_back(step, id, move.pos, move.angle);
				if (move.fellAsleep)
				{
					trace.sleeps.emplace_back(step, id);
				}
			}

			uint64 hash = 0;
			for (const auto& ball : balls)
			{
				const Vec2 p = ball.getPos();
				const Vec2 v = ball.getVelocity();
				const double state[]{ p.x, p.y, v.x, v.y, ball.getAngle(), ball.getAngularVelocity(), (ball.isAwake() ? 1.0 : 0.0) };
				hash = xxHash3::BitwiseHash(state, sizeof(state), hash);
			}
			trace.stateHashes << hash;
		}
		trace.capacity = world.getCapacityHint();
		return trace;
	};

	const auto reference = simulate(1, {});
	REQUIRE(reference.contactBegins.size() >= ballCount);
	REQUIRE_FALSE(reference.contactEnds.isEmpty());
	REQUIRE(reference.hits.size() >= ballCount);
	REQUIRE(reference.sensorBegins.size() == ballCount);
	REQUIRE(reference.sensorEnds.size() == ballCount);
	REQUIRE(reference.sleeps.size() == ballCount);
	for (const int32 workers : { 1, 2, 4 })
	{
		CAPTURE(workers);
		const auto actual = simulate(workers, reference.capacity);
		CHECK(actual.contactBegins == reference.contactBegins);
		CHECK(actual.contactEnds == reference.contactEnds);
		CHECK(actual.sensorBegins == reference.sensorBegins);
		CHECK(actual.sensorEnds == reference.sensorEnds);
		CHECK(actual.hits == reference.hits);
		CHECK(actual.moves == reference.moves);
		CHECK(actual.sleeps == reference.sleeps);
		CHECK(actual.stateHashes == reference.stateHashes);
	}
}
