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
	concept CanBorrowPoints = requires(T&& contact)
	{
		{ std::forward<T>(contact).getPoints() } noexcept -> std::same_as<std::span<const P2ContactPoint>>;
	};

	static_assert(CanBorrowPoints<P2Contact&> && CanBorrowPoints<const P2Contact&>);
	static_assert(not CanBorrowPoints<P2Contact> && not CanBorrowPoints<const P2Contact>);
	static_assert([] { constexpr P2Contact empty{}; return empty.getPoints().empty(); }());
}

TEST_CASE("Physics2DContact.sleep_and_disable_without_notifications")
{
	P2World world;
	const auto floor = world.createStaticRect(RectF{ -100, 0, 200, 20 });
	auto box = world.createDynamicRect(RectF{ -20, -40, 40, 40 });
	CHECK_FALSE(box.isTouching());
	CHECK_FALSE(floor.shape().isTouching(box));
	REQUIRE(world.step().contactBegins().empty());
	REQUIRE(box.isTouching(floor));
	box.setAwake(false);
	world.step();
	REQUIRE_FALSE(box.isAwake());
	CHECK(box.isTouching());
	CHECK(floor.isTouching(box.id()));
	CHECK(box.shape().isTouching(floor.id()));
	CHECK(floor.shape().getContactBodyIDs() == Array<P2BodyID>{ box.id() });
	CHECK_FALSE(box.isAwake());

	box.setEnabled(false);
	CHECK_FALSE(floor.isTouching());
	CHECK_FALSE(box.shape().isTouching(floor));
	CHECK(box.getContactBodyIDs().isEmpty());
	box.setEnabled(true);
	CHECK_FALSE(box.isTouching());
	world.step();
	CHECK(box.isTouching(floor.id()));
	box.shape().setFilter({ .mask = 0 });
	CHECK_FALSE(floor.isTouching(box));
	world.step();
	CHECK_FALSE(box.shape().isTouching());
}

TEST_CASE("Physics2DContact.speculative_contacts_and_teleport")
{
	P2World world{ 0 };
	const auto obstacle = world.createStaticCircle({ 0, 0 }, 50);
	auto ball = world.createDynamicCircle({ 101, 0 }, 50);
	world.step();
	size_t points = 0;
	for (const auto& contact : ball.getContacts())
	{
		for (const auto& point : contact.getPoints())
		{
			CHECK(point.separation > 0);
			++points;
		}
	}
	REQUIRE(points == 1);
	CHECK(ball.isTouching(obstacle));
	CHECK(obstacle.shape().isTouching(ball));
	CHECK(ball.getContactBodyIDs() == Array<P2BodyID>{ obstacle.id() });

	// The solver's contact list is not recomputed by a transform change.
	ball.setPos(300, 0);
	CHECK(obstacle.isTouching(ball));
	world.step();
	CHECK_FALSE(obstacle.isTouching(ball));
	CHECK(ball.shape().getContactBodyIDs().isEmpty());
}

TEST_CASE("Physics2DContact.compound_part_filters_both_sides")
{
	P2World world{ 0 };
	const MultiPolygon pillars{ RectF{ -220, 0, 100, 40 }.asPolygon(), RectF{ 120, 0, 100, 40 }.asPolygon() };
	auto terrain = world.createBody({}, pillars).addRect(RectF{ -40, 100, 80, 40 });
	const auto bridge = world.createDynamicRect(RectF{ -210, -30, 420, 30 });
	auto middle = world.createDynamicCircle({ 0, 80 }, 20);
	const auto below = world.createDynamicCircle({ -160, 60 }, 20);
	world.step();

	const auto pair = terrain.shape(0);
	const auto center = terrain.shape(1);
	Array<P2Contact> contacts;
	const auto view = pair.getContacts(contacts);
	REQUIRE(view.size() == 3);
	CHECK(view.data() == contacts.data());
	CHECK(pair.getContacts().size() == view.size());
	CHECK(terrain.getContactBodyIDs().size() == 3);
	const auto ids = pair.getContactBodyIDs();
	REQUIRE(ids.size() == 2);
	CHECK(ids.contains(bridge.id()));
	CHECK(ids.contains(below.id()));
	CHECK(bridge.shape().getContactBodyIDs() == Array<P2BodyID>{ terrain.id() });
	CHECK(center.getContactBodyIDs() == Array<P2BodyID>{ middle.id() });

	// Each target has fewer contacts than the terrain. The requested part must still match.
	CHECK(pair.isTouching(bridge));
	CHECK(pair.isTouching(below.id()));
	CHECK_FALSE(pair.isTouching(middle));
	CHECK_FALSE(center.isTouching(bridge.id()));
	CHECK(center.isTouching(middle));
	CHECK(bridge.shape().isTouching(terrain));
	middle.reset();
	CHECK(pair.isTouching());
	CHECK_FALSE(center.isTouching());
	CHECK(center.getContactBodyIDs().isEmpty());
}

TEST_CASE("Physics2DContact.distinct_bodies_and_reusable_output")
{
	P2World world{ 0 };
	const auto floor = world.createStaticRect(RectF{ -50, 0, 4'000, 20 });
	Array<P2Body> carts;
	for (int32 i = 0; i < 40; ++i)
	{
		carts << world.createDynamicCircle({ (100.0 * i), -10 }, 10).addCircle({ 30, 0 }, 10);
	}
	world.step();
	Array<P2BodyID> ids{ floor.id() };
	const auto contacts = floor.getContactBodyIDs(ids);
	CHECK(contacts.data() == ids.data());
	REQUIRE(ids.size() == carts.size());
	const size_t capacity = ids.capacity();
	for (const auto& cart : carts)
	{
		CHECK(ids.contains(cart.id()));
	}
	carts.pop_back();
	const auto remaining = floor.shape().getContactBodyIDs(ids);
	REQUIRE(remaining.size() == carts.size());
	CHECK(remaining.data() == ids.data());
	CHECK(ids.capacity() == capacity);
	carts.clear();
	CHECK(floor.getContactBodyIDs(ids).empty());
	CHECK(ids.isEmpty());
	CHECK(ids.capacity() == capacity);
}

TEST_CASE("Physics2DContact.rules_sensors_and_event_dispatch")
{
	P2World world{ 0 };
	const auto left = world.createStaticCircle({ -99, 0 }, 50);
	const auto right = world.createStaticCircle({ 99, 0 }, 50);
	const auto zone = world.createStaticCircleSensor({ 0, 0 }, 80);
	auto actor = world.createBody({ .type = P2Dynamic, .useContactRule = true },
		Circle{ 50 }, { .events = P2EventMask::Contact }).addCircleSensor(80);
	world.setContactRule([player = actor.id(), ignore = left.id()](const P2ContactContext& c) noexcept
	{
		return (c.otherBody(player) != ignore);
	});
	const auto events = world.step();
	REQUIRE(events.contactBegins().size() == 1);
	REQUIRE_FALSE(events.sensorBegins().empty());
	CHECK_FALSE(actor.isTouching(left));
	CHECK_FALSE(left.isTouching());
	CHECK_FALSE(zone.shape().isTouching());
	CHECK(zone.getContactBodyIDs().isEmpty());
	CHECK_FALSE(actor.shape(1).isTouching(right));
	CHECK(actor.shape(1).getContactBodyIDs().isEmpty());
	CHECK(actor.getContactBodyIDs() == Array<P2BodyID>{ right.id() });

	const auto player = actor.id();
	events.forEachContactBegin([&](const P2ContactEvent& event)
	{
		CHECK(event.otherBody(player) == right.id());
		CHECK(event.otherBody(right.id()) == player);
		CHECK(event.otherBody(left.id()) == P2BodyID{});
		CHECK(right.isTouching(actor));
		actor.reset();
		CHECK_FALSE(right.isTouching(player));
		CHECK(event.otherBody(right.id()) == player);
	});
}

TEST_CASE("Physics2DContact.stale_and_foreign_ids")
{
	P2World world{ 0 };
	P2World other;
	const auto foreign = other.createStaticCircle({ 0, 0 }, 50);
	auto obstacle = world.createStaticCircle({ 0, 0 }, 50);
	const auto ball = world.createDynamicCircle({ 100, 0 }, 50);
	const P2BodyRef old = obstacle;
	const auto part = obstacle.shape();
	world.step();
	REQUIRE(ball.isTouching(obstacle));
	CHECK_FALSE(ball.isTouching(ball));
	CHECK_FALSE(ball.shape().isTouching(P2BodyID{}));
	CHECK_FALSE(ball.isTouching(foreign));
	CHECK_FALSE(ball.shape().isTouching(foreign.id()));

	obstacle.reset();
	obstacle = world.createStaticCircle({ 0, 0 }, 50);
	world.step();
	REQUIRE(ball.isTouching(obstacle));
	CHECK_FALSE(ball.isTouching(old.id()));
	CHECK_FALSE(ball.shape().isTouching(old));
	CHECK_THROWS_AS((void)old.isTouching(), Error);
	CHECK_THROWS_AS((void)old.isTouching(ball), Error);
	CHECK_THROWS_AS((void)part.isTouching(ball.id()), Error);
	CHECK_THROWS_AS((void)part.getContactBodyIDs(), Error);
	Array<P2BodyID> ids;
	CHECK_THROWS_AS(old.getContactBodyIDs(ids), Error);
}
