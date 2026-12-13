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
# include "../Siv3D/src/Siv3D/Physics2D/P2Slots.hpp"

static_assert(sizeof(P2BodyID) == 12);
static_assert(sizeof(P2ShapeID) == 12);
static_assert(sizeof(P2JointID) == 12);
static_assert(sizeof(P2ContactID) == 16);
static_assert(std::same_as<decltype(P2BodyID{}.localID()), uint64>);
static_assert(std::same_as<decltype(P2ShapeID{}.localID()), uint64>);
static_assert(std::same_as<decltype(P2JointID{}.localID()), uint64>);

TEST_CASE("Physics2D.id_formatting")
{
	CHECK(Format(P2BodyID{}, U" ", P2ShapeID{}, U" ", P2JointID{}) == U"B0:0 S0:0 J0:0");

	P2World world;
	auto ball = world.createDynamicCircle({ 400, 100 }, 20);
	const auto anchor = world.createBody({});
	const auto pivot = world.createPivotJoint(anchor, ball, {});
	const auto id = ball.id();
	const auto shape = ball.shape().id();
	const auto joint = pivot.id();
	const uint32 worldID = id.worldID();
	CHECK(worldID != 0);
	CHECK(shape.worldID() == worldID);
	CHECK(joint.worldID() == worldID);
	CHECK(Format(id, U" ", shape, U" ", joint) == Format(U"B", worldID, U":1 S", worldID, U":1 J", worldID, U":1"));
	CHECK(U"{}"_fmt(id) == Format(U"B", worldID, U":1"));
	const String label = Format(id);
	ball.reset();
	ball = world.createDynamicCircle({ 400, 100 }, 20);
	CHECK(Format(id) == label);
	CHECK(Format(ball.id()) == Format(U"B", worldID, U":3"));
}

TEST_CASE("Physics2D.local_ids_follow_creation_per_type")
{
	P2World world;
	const auto anchor = world.createBody({});
	auto ball = world.createDynamicCircle({ 100, 0 }, 20).addCircleSensor(40);
	auto pivot = world.createPivotJoint(anchor, ball, {});
	CHECK(anchor.localID() == 1);
	CHECK(ball.localID() == 2);
	CHECK(ball.id().localID() == ball.localID());
	CHECK(ball.shape().localID() == 1);
	CHECK(ball.shape(1).localID() == 2);
	CHECK(ball.shape(1).id().localID() == ball.shape(1).localID());
	CHECK(pivot.localID() == 1);
	CHECK(pivot.id().localID() == pivot.localID());

	const auto bodyID = ball.id();
	const auto shapeID = ball.shape(1).id();
	const auto jointID = pivot.id();
	ball.reset();
	ball = world.createDynamicCircle({ 100, 0 }, 20);
	pivot = world.createPivotJoint(anchor, ball, {});
	CHECK(ball.localID() == 3);
	CHECK(ball.shape().localID() == 3);
	CHECK(pivot.localID() == 2);
	CHECK_FALSE(world.findBody(bodyID));
	CHECK_FALSE(world.findShape(shapeID));
	CHECK_FALSE(world.findJoint(jointID));
	const auto body = world.findBody(ball.id());
	const auto shape = world.findShape(ball.shape().id());
	const auto joint = world.findJoint(pivot.id());
	REQUIRE(body);
	REQUIRE(shape);
	REQUIRE(joint);
	CHECK(body->localID() == ball.localID());
	CHECK(shape->localID() == ball.shape().localID());
	CHECK(joint->localID() == pivot.localID());
}

namespace
{
	struct TestSlot
	{
		using ID = P2BodyID;

		b2BodyId handle{};
	};

	using Slots = s3d::detail::P2Slots<TestSlot>;
	using Access = s3d::detail::P2IDAccess;
}

TEST_CASE("Physics2D.id_high_bits_and_deferred_release")
{
	Slots slots;
	slots.lastLocalID = UINT32_MAX;
	slots.checkCapacity();
	const uint32 index = slots.acquireUnchecked();
	auto& slot = slots.data[index];
	slot.handle = b2LoadBodyId(uint64{ 1 } << 32);
	const auto id = slots.id(7, index);
	const auto stale = Access::Make<P2BodyID>(7, (uint64{ 2 } << 32));
	CHECK(id.localID() == 4'294'967'296ULL);
	CHECK(Format(id) == U"B7:4294967296");
	CHECK(slot.nextFree() == s3d::detail::P2End);

	// A queued slot remains live until the outermost spatial query finishes.
	for (const uint32 next : { 0u, (Slots::MaxSlots - 1), s3d::detail::P2End })
	{
		slot.setNextFree(next);
		CHECK(slot.nextFree() == next);
		CHECK(slots.id(7, index) == id);
		CHECK(slots.contains(id));
		CHECK_FALSE(slots.contains(stale));
	}
	slots.release(index);
	CHECK_FALSE(slots.contains(id));
}

TEST_CASE("Physics2D.id_capacity_and_last_number")
{
	constexpr uint64 maxLocalID = 1'099'511'627'775;
	constexpr uint32 lastIndex = (Slots::MaxSlots - 1);
	constexpr auto last = Access::Make<P2BodyID>(UINT32_MAX, (static_cast<uint64>(lastIndex) << 40) | maxLocalID);
	static_assert(Access::Index(last) == 16'777'214);
	static_assert(last.localID() == maxLocalID);
	static_assert(last.worldID() == UINT32_MAX);

	Slots slots;
	slots.checkCapacity(Slots::MaxSlots);
	CHECK_THROWS_AS(slots.checkCapacity(Slots::MaxSlots + 1), Error);
	slots.lastLocalID = (maxLocalID - 1);
	CHECK_THROWS_AS(slots.checkCapacity(2), Error);
	slots.checkCapacity();
	const uint32 index = slots.acquireUnchecked();
	const auto id = slots.id(7, index);
	CHECK(id.localID() == maxLocalID);
	CHECK(Format(id) == U"B7:1099511627775");
	CHECK_FALSE(slots.contains(last));
	slots.release(index);
	CHECK_THROWS_AS(slots.checkCapacity(), Error);
	CHECK(slots.lastLocalID == maxLocalID);
	CHECK(slots.count == 0);
	slots.checkCapacity(1, true);
	CHECK(slots.acquireUnchecked(true) == index);
	CHECK(slots.id(7, index).localID() == 0);
	CHECK(slots.lastLocalID == maxLocalID);
}
