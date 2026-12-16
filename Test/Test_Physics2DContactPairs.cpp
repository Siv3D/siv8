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

TEST_CASE("Physics2DContactPairs.tags_in_either_order")
{
	constexpr uint64 tag = (uint64{ 1 } << 63);
	constexpr P2FilterContext mixed{ { .tag = tag }, { .tag = 0 } };
	static_assert(mixed.hasTag(tag) && mixed.hasTag(0) && !mixed.hasTag(1));
	static_assert(mixed.isTagPair(tag, 0) && mixed.isTagPair(0, tag));
	static_assert(!mixed.isTagPair(tag, tag) && !mixed.isTagPair(0, 0));
	static_assert(P2FilterContext{}.isTagPair(0, 0));
	static_assert(P2FilterContext{ mixed.a, mixed.a }.isTagPair(tag, tag));

	P2World world{ 0 };
	const auto floor = world.createStaticCircle({ 0, 0 }, 50, { .tag = tag });
	const auto ball = world.createDynamicCircle({ 100, 0 }, 50, { .events = P2EventMask::Contact });
	const auto begins = world.step().contactBegins();
	REQUIRE(begins.size() == 1);
	CHECK(begins.front().isTagPair(0, tag));
	CHECK(begins.front().hasTag(tag));
}

TEST_CASE("Physics2DContactPairs.sleep_and_speculative_contacts_without_notifications")
{
	P2World world{ 0 };
	CHECK(world.getContactBodyPairs().isEmpty());
	const auto center = world.createStaticCircle({ 0, 0 }, 50);
	auto left = world.createDynamicCircle({ -100, 0 }, 50);
	auto right = world.createDynamicCircle({ 101, 0 }, 50);
	CHECK(world.getContactBodyPairs().isEmpty());
	REQUIRE(world.step().contactBegins().empty());

	left.setAwake(false);
	world.step();
	REQUIRE_FALSE(left.isAwake());
	REQUIRE(right.isAwake());
	const auto pairs = world.getContactBodyPairs();
	REQUIRE(pairs.size() == 2);
	CHECK(pairs.contains(P2BodyIDPair{ center.id(), left.id() }));
	CHECK(pairs.contains(P2BodyIDPair{ center.id(), right.id() }));
	for (const auto& pair : pairs)
	{
		const auto& [a, b] = pair;
		CHECK(a.localID() < b.localID());
		CHECK(pair != P2BodyIDPair{ b, a });
		CHECK(pair.isPair(b, a));
		CHECK(pair.otherBody(a) == b);
		CHECK(pair.otherBody(b) == a);
	}
	CHECK_FALSE(left.isAwake());

	right.setAwake(false);
	CHECK(world.getContactBodyPairs().size() == 2);
	right.setAwake(true).setPos(300, 0);
	CHECK(world.getContactBodyPairs().size() == 2);
	world.step();
	CHECK(world.getContactBodyPairs() == Array<P2BodyIDPair>{ { center.id(), left.id() } });
}

TEST_CASE("Physics2DContactPairs.sleeping_neighbors_and_vacant_contacts")
{
	P2World world{ 0 };
	const auto floor = world.createStaticRect(RectF{ -100, 0, 500, 20 });
	auto ball = world.createDynamicCircle({ 0, -20 }, 20);
	auto cart = world.createDynamicCircle({ 100, -20 }, 20).addCircle({ 60, 0 }, 20);
	auto near = world.createDynamicCircle({ 300, -24 }, 20);
	world.step();
	REQUIRE_FALSE(near.isTouching(floor));
	ball.setAwake(false);
	cart.setAwake(false);
	near.setAwake(false);
	const auto pairs = world.getContactBodyPairs();
	REQUIRE(pairs.size() == 2);
	CHECK(pairs.contains(P2BodyIDPair{ floor.id(), ball.id() }));
	CHECK(pairs.contains(P2BodyIDPair{ floor.id(), cart.id() }));

	// Additional isolated bodies make a walk of the contact slots cheaper than visiting every island.
	Array<P2Body> isolated;
	for (int32 i = 0; i < 8; ++i)
	{
		isolated << world.createDynamicCircle({ (100.0 * i), -300 }, 20);
	}
	ball.setEnabled(false);
	CHECK(world.getContactBodyPairs() == Array<P2BodyIDPair>{ { floor.id(), cart.id() } });
	CHECK_FALSE(near.isAwake());
	cart.reset();
	CHECK(world.getContactBodyPairs().isEmpty());
	ball.setEnabled(true);
	world.step();
	CHECK(world.getContactBodyPairs() == Array<P2BodyIDPair>{ { floor.id(), ball.id() } });
}

TEST_CASE("Physics2DContactPairs.compound_contacts_in_both_shape_orders")
{
	P2World world{ 0 };
	auto floor = world.createBody({});
	auto cart = world.createDynamicCircle({ 0, -10 }, 10);
	floor.addRect({ 0, 10 }, 20);
	// Box2D puts the rectangle first in a rectangle-circle contact.
	for (int32 i = 1; i < 32; ++i)
	{
		const double x = (40.0 * i);
		if (i % 2)
		{
			floor.addCircle({ x, 10 }, 10);
			cart.addRect({ x, 0 }, 20);
		}
		else
		{
			floor.addRect({ x, 10 }, 20);
			cart.addCircle({ x, 0 }, 10);
		}
	}
	world.step();
	Array<P2Contact> contacts;
	cart.getContacts(contacts);
	REQUIRE(contacts.size() == 32);
	HashMap<P2BodyIDPair, size_t> counts;
	for (const auto& contact : contacts)
	{
		++counts[contact.bodyPair()];
	}
	REQUIRE(counts.size() == 1);
	CHECK(counts.at(P2BodyIDPair::Ordered(cart.id(), floor.id())) == contacts.size());
	CHECK(world.getContactBodyPairs() == Array<P2BodyIDPair>{ { floor.id(), cart.id() } });
}

TEST_CASE("Physics2DContactPairs.reusable_output_matches_body_queries_after_removal")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .workerCount = 4 } };
	Array<P2Body> bodies;
	bodies << world.createStaticRect(RectF{ -50, 0, 5'200, 20 });
	// Each cart touches the floor twice, and its neighbors once each.
	for (int32 i = 0; i < 128; ++i)
	{
		bodies << world.createDynamicCircle({ (40.0 * i), -10 }, 10).addCircle({ 20, 0 }, 10);
	}
	world.step();
	Array<P2BodyIDPair> pairs;
	const auto view = world.getContactBodyPairs(pairs);
	CHECK(view.data() == pairs.data());
	CHECK(view.size() == 255);
	REQUIRE(pairs.size() == 255);
	const size_t capacity = pairs.capacity();
	HashSet<P2BodyIDPair> expected;
	for (const auto& body : bodies)
	{
		for (const auto other : body.getContactBodyIDs())
		{
			if (body.localID() < other.localID())
			{
				expected.insert(P2BodyIDPair{ body.id(), other });
			}
		}
	}
	REQUIRE(pairs.size() == expected.size());
	for (const auto& pair : pairs)
	{
		CHECK(expected.erase(pair) == 1);
	}

	bodies.erase((bodies.begin() + 1), (bodies.end() - 1));
	world.getContactBodyPairs(pairs);
	CHECK(pairs == Array<P2BodyIDPair>{ { bodies.front().id(), bodies.back().id() } });
	CHECK(pairs.capacity() == capacity);
	bodies.clear();
	CHECK(world.getContactBodyPairs(pairs).empty());
	CHECK(pairs.isEmpty());
	CHECK(pairs.capacity() == capacity);
}

TEST_CASE("Physics2DContactPairs.snapshot_during_dispatch_and_reused_body_slot")
{
	P2World world{ 0 };
	auto obstacle = world.createStaticCircle({ 0, 0 }, 50);
	const auto ball = world.createDynamicCircle({ 100, 0 }, 50, { .events = P2EventMask::Contact });
	const auto oldID = obstacle.id();
	const auto events = world.step();
	REQUIRE(events.contactBegins().size() == 1);
	Array<P2BodyIDPair> snapshot;
	events.forEachContactBegin([&](const P2ContactEvent& event)
	{
		world.getContactBodyPairs(snapshot);
		REQUIRE(snapshot.size() == 1);
		CHECK(snapshot.front().isPair(event.a.body, event.b.body));
		obstacle.reset();
		CHECK(world.getContactBodyPairs().isEmpty());
		obstacle = world.createStaticCircle({ 0, 0 }, 50);
		CHECK(world.getContactBodyPairs().isEmpty());
	});

	const auto next = world.step();
	REQUIRE(obstacle.localID() > ball.localID());
	REQUIRE(next.contactEnds().size() == 1);
	REQUIRE(next.contactBegins().size() == 1);
	CHECK(next.contactEnds().front().bodyPair() == snapshot.front());
	CHECK(next.contactBegins().front().bodyPair() == P2BodyIDPair{ ball.id(), obstacle.id() });
	P2World moved = std::move(world);
	CHECK_THROWS_AS((void)world.getContactBodyPairs(), Error);
	CHECK(moved.getContactBodyPairs() == Array<P2BodyIDPair>{ { ball.id(), obstacle.id() } });
	REQUIRE(snapshot == Array<P2BodyIDPair>{ { oldID, ball.id() } });
	CHECK_FALSE(snapshot.front().isPair(obstacle.id(), ball.id()));
	CHECK(snapshot.front().otherBody(obstacle.id()) == P2BodyID{});
	moved.clear();
	CHECK(moved.getContactBodyPairs().isEmpty());
}

TEST_CASE("Physics2DContactPairs.sensors_rules_and_filter_changes")
{
	P2World world{ 0 };
	const auto left = world.createStaticCircle({ -99, 0 }, 50);
	const auto right = world.createStaticCircle({ 99, 0 }, 50);
	const auto zone = world.createStaticCircleSensor({ 0, 0 }, 80);
	auto actor = world.createBody({ .type = P2Dynamic, .useContactRule = true }, Circle{ 50 });
	world.setContactRule([player = actor.id(), ignore = left.id()](const P2ContactContext& c) noexcept
	{
		return (c.otherBody(player) != ignore);
	});
	const auto events = world.step();
	REQUIRE_FALSE(events.sensorBegins().empty());
	CHECK(events.sensorBegins().front().sensor.body == zone.id());
	CHECK(world.getContactBodyPairs() == Array<P2BodyIDPair>{ { right.id(), actor.id() } });
	actor.shape().setFilter({ .mask = 0 });
	CHECK(world.getContactBodyPairs().isEmpty());
	world.step();
	CHECK(world.getContactBodyPairs().isEmpty());
}
