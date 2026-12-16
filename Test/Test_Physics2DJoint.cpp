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

static_assert(not std::is_copy_constructible_v<P2PivotJoint>);
static_assert(not std::is_copy_assignable_v<P2PivotJoint>);
static_assert(std::is_nothrow_move_constructible_v<P2PivotJoint>);
static_assert(std::is_nothrow_move_assignable_v<P2PivotJoint>);
static_assert(std::is_copy_constructible_v<P2JointRef>);
static_assert(not std::is_assignable_v<P2Joint&, P2MotorJoint&&>);

namespace
{
	template <class T>
	concept PreservesJointType = requires(T& joint, const T& view)
	{
		{ joint.setCollideConnected(true) } -> std::same_as<T&>;
		{ std::move(joint).setCollideConnected(true) } -> std::same_as<T>;
		{ static_cast<bool>(view) } noexcept -> std::same_as<bool>;
	} && (not std::is_convertible_v<T, bool>)
		&& (not requires(const T& joint) { joint.setCollideConnected(true); });

	static_assert(PreservesJointType<P2PivotJoint> && PreservesJointType<P2DistanceJoint>);
	static_assert(PreservesJointType<P2SliderJoint> && PreservesJointType<P2WheelJoint>);
	static_assert(PreservesJointType<P2MotorJoint> && PreservesJointType<P2WeldJoint>);
	static_assert(PreservesJointType<P2DragJoint> && PreservesJointType<P2JointRef>);

	template <class T>
	concept HasSpringFrequency = requires(T& joint, const T& view)
	{
		{ view.getSpringFrequency() } -> std::same_as<Hertz>;
		{ joint.setSpring(3.5_Hz, 0.7) } -> std::same_as<T&>;
		{ std::move(joint).setSpring(3.5_Hz) } -> std::same_as<T>;
	} && (not requires(T& joint) { joint.setSpring(0.7, 3.5_Hz); });

	static_assert(HasSpringFrequency<P2PivotJoint> && HasSpringFrequency<P2DistanceJoint>);
	static_assert(HasSpringFrequency<P2SliderJoint> && HasSpringFrequency<P2WheelJoint>);

	static_assert(std::same_as<decltype(std::declval<const P2PivotJoint&>().draw().draw(2)), const P2JointRef&>);
	static_assert(std::same_as<decltype(std::declval<P2PivotJoint>().draw()), void>);
	static_assert(std::same_as<decltype(std::declval<P2JointRef>().draw(2)), void>);
}

TEST_CASE("Physics2DJoint.chained_owners_and_references")
{
	P2World world;
	const auto ground = world.createBody({});
	const auto body = world.createDynamicCircle({ 100, 0 }, 20);
	Array<P2PivotJoint> joints;
	CHECK_THROWS_AS(joints << world.createPivotJoint(ground, body, {})
		.setCollideConnected(true).setLimits(1, -1), Error);
	CHECK(joints.empty());
	CHECK(world.numJoints() == 0);

	joints << world.createPivotJoint(ground, body, {})
		.setCollideConnected(true).setSpring(3.5_Hz, 0.7).setLimits(-30_deg, 30_deg);
	auto& pivot = joints.front();
	REQUIRE(pivot);
	CHECK(pivot.getCollideConnected());
	CHECK(pivot.isSpringEnabled());
	CHECK(pivot.getSpringFrequency() == 3.5_Hz);
	CHECK(pivot.hasLimits());

	auto view = P2JointRef{ pivot }.setCollideConnected(false);
	CHECK_FALSE(pivot.getCollideConnected());
	auto& same = pivot.disableLimits().setCollideConnected(true);
	CHECK(&same == &pivot);
	CHECK(view.getCollideConnected());
	CHECK_THROWS_AS(pivot.setTargetAngle(20_deg).setSpring(-1), Error);
	CHECK(pivot.getTargetAngle() == Test::Approx(20_deg));
	{
		const auto moved = std::move(pivot).setCollideConnected(false).disableSpring();
		CHECK_FALSE(pivot);
		CHECK(pivot.id() == P2JointID{});
		CHECK(pivot.localID() == 0);
		joints.clear();
		REQUIRE(view);
		CHECK(view.id() == moved.id());
		CHECK(view.localID() == moved.localID());
		CHECK_FALSE(moved.isSpringEnabled());
		CHECK_FALSE(view.getCollideConnected());
	}
	CHECK_FALSE(view);
	CHECK_THROWS_AS(view.setCollideConnected(true), Error);
	CHECK_THROWS_AS(view.draw(), Error);
	CHECK(world.numJoints() == 0);
}

TEST_CASE("Physics2DJoint.chained_temporary_lifetime")
{
	P2World world;
	const auto ground = world.createBody({});
	const auto body = world.createDynamicCircle({ 100, 0 }, 20);
	auto&& distance = world.createDistanceJoint(ground, body, {}, body.getPos())
		.setSpring(4_Hz).setSpringForceRange(-100, 0).resetSpringForceRange();
	REQUIRE(distance);
	CHECK(distance.isSpringEnabled());
	CHECK(distance.getSpringForceRange().second > 0);
	auto& same = distance.disableSpring().resetSpringForceRange();
	CHECK(&same == &distance);
	CHECK_FALSE(distance.isSpringEnabled());
}

TEST_CASE("Physics2DJoint.owners_and_connected_bodies")
{
	P2World world;
	Array<P2Body> bodies;
	Array<P2PivotJoint> joints;
	bodies << world.createDynamicCircle(Circle{ 0, 0, 25 });
	for (int32 i = 1; i <= 64; ++i)
	{
		bodies << world.createDynamicCircle(Circle{ (100 * i), 0, 25 });
		auto& a = bodies.front();
		auto& b = bodies.back();
		joints << ((i % 2) ? world.createPivotJoint(a, b, b.getPos()) : world.createPivotJoint(b, a, b.getPos()));
	}
	REQUIRE(world.numJoints() == 64);
	const auto id = joints[29].id();
	const auto view = world.findJoint(id);
	REQUIRE(view);
	CHECK(view->getBodyA() == bodies[30].id());
	CHECK(view->getBodyB() == bodies.front().id());
	std::reverse(joints.begin(), joints.end());
	joints.erase_all_if([&](const P2PivotJoint& j) { return (j.id() == id); });
	CHECK_FALSE(world.findJoint(id));
	CHECK_FALSE(view->isValid());
	CHECK_THROWS_AS((void)view->getAnchorA(), Error);
	auto replacement = world.createPivotJoint(bodies[1], bodies[2], { 150, 0 });
	CHECK(replacement.id() != id);
	CHECK_FALSE(world.findJoint(id));
	bodies[12].reset();
	CHECK(world.numJoints() == 63);
	bodies.front().reset();
	REQUIRE(world.numJoints() == 1);
	CHECK(std::none_of(joints.begin(), joints.end(), [](const P2PivotJoint& j) { return j.isValid(); }));
	joints.clear();
	CHECK(replacement.isValid());
	auto& same = replacement;
	replacement = std::move(same);
	CHECK(replacement.isValid());
	replacement.reset();
	replacement.reset();
	CHECK(world.numJoints() == 0);
}

TEST_CASE("Physics2DJoint.world_lifetime_and_invalid_pairs")
{
	P2WeldJoint retained;
	P2Body survivor;
	{
		P2World world, other;
		auto anchor = world.createBody({});
		auto kinematic = world.createBody({ .type = P2Kinematic });
		auto body = world.createDynamicCircle(Circle{ 0, 0, 100 });
		auto outside = other.createDynamicCircle(Circle{ 0, 0, 100 });
		CHECK_THROWS_AS((void)world.createWeldJoint(body, body, {}), Error);
		CHECK_THROWS_AS((void)world.createWeldJoint(body, outside, {}), Error);
		CHECK_THROWS_AS((void)world.createWeldJoint(anchor, kinematic, {}), Error);
		CHECK_THROWS_AS((void)world.createWeldJoint(P2Body{}, body, {}), Error);
		CHECK(world.numJoints() == 0);
		retained = world.createWeldJoint(anchor, body, {});
		const auto id = retained.id();
		CHECK_FALSE(other.findJoint(id));
		other = std::move(world);
		CHECK_FALSE(world.findJoint(id));
		REQUIRE(other.findJoint(id));
		other.clear();
		CHECK_FALSE(retained.isValid());
		CHECK_FALSE(other.findJoint(id));
		CHECK(other.numJoints() == 0);
		survivor = other.createDynamicCircle(Circle{ 100, 200, 10 });
		anchor = other.createBody({});
		retained = other.createWeldJoint(anchor, survivor, {});
		CHECK(retained.id() != id);
		CHECK(retained.localID() == 1);
		CHECK(retained.id().worldID() != id.worldID());
		CHECK_FALSE(other.findJoint(id));
		// Both owners must outlive the world to exercise its early destruction.
		P2World moved = std::move(other);
	}
	CHECK_FALSE(survivor.isValid());
	CHECK_FALSE(retained.isValid());
	CHECK_THROWS_AS((void)retained.getReactionForce(), Error);
	retained.reset();
	CHECK(retained.id() == P2JointID{});
}

TEST_CASE("Physics2DJoint.collision_after_disconnect")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	const auto a = world.createStaticCircle(Circle{ 0, 0, 100 });
	const auto b = world.createDynamicCircle(Circle{ 199, 0, 100 }, { .events = P2EventMask::Contact });
	auto first = world.createPivotJoint(a, b, { 100, 0 });
	auto second = world.createWeldJoint(a, b, { 100, 0 });
	CHECK_FALSE(first.getCollideConnected());
	CHECK(world.step().contactBegins().empty());
	first.setCollideConnected(true);
	CHECK(first.getCollideConnected());
	CHECK(world.step().contactBegins().empty());
	second.reset();
	CHECK(world.step().contactBegins().size() == 1);
	first.setCollideConnected(false);
	CHECK(world.step().contactEnds().size() == 1);
	first.reset();
	CHECK(world.step().contactBegins().size() == 1);
}

TEST_CASE("Physics2DJoint.query_defers_joint_and_body_destruction")
{
	P2World world;
	const auto anchor = world.createBody({});
	auto body = world.createDynamicCircle(Circle{ 0, 0, 50 });
	auto pivot = world.createPivotJoint(anchor, body, {});
	auto drag = world.createDragJoint(body, {});
	const P2JointRef view = pivot;
	world.forEachPointOverlap({}, [&](const P2ShapeInfo&)
	{
		CHECK_THROWS_AS(pivot.setMotor(1, 10'000), Error);
		CHECK_THROWS_AS(pivot.setMotorSpeed(0), Error);
		CHECK_THROWS_AS(pivot.setMotorEnabled(false), Error);
		CHECK_THROWS_AS(drag.setTarget({ 100, 100 }), Error);
		CHECK_THROWS_AS((void)world.createDragJoint(body, {}), Error);
		body.reset();
		world.forEachPointOverlap({}, [&](const P2ShapeInfo&)
		{
			pivot.reset();
			return false;
		});
		CHECK(view.isValid());
		CHECK(world.numJoints() == 2);
		return false;
	});
	CHECK_FALSE(view.isValid());
	CHECK_FALSE(drag.isValid());
	CHECK(world.numJoints() == 0);
	CHECK(world.numBodies() == 1);
	world.step();
}

TEST_CASE("Physics2DJoint.drag_in_zero_gravity")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	auto body = world.createDynamicRect(RectF{ -50, -50, 100, 100 }, { .density = 2 });
	const Vec2 point{ 0, 0 };
	const auto hit = world.pick(point);
	REQUIRE(hit);
	auto drag = world.createDragJoint(hit->body, point);
	CHECK(drag.getBodyA() == P2BodyID{});
	CHECK(drag.getBodyB() == body.id());
	CHECK(drag.getTarget() == Vec2::Zero());
	CHECK(world.numBodies() == 1);
	CHECK(world.numJoints() == 1);
	Array<P2MoveEvent> moves;
	drag.setTarget({ 50, 0 });
	world.step(moves);
	REQUIRE(moves.size() == 1);
	CHECK(moves.front().body == body.id());
	CHECK(drag.getAnchorA().distanceFrom({ 50, 0 }) < 0.001);
	// The first pull reaches the default limit of 2 kg × 12,000 cm/s².
	CHECK(drag.getReactionForce().x == Test::Approx(24'000));
	for (int32 i = 0; i < 180; ++i)
	{
		world.step();
	}
	CHECK(Abs(body.getPos().x - 50) < 0.1);
	CHECK_FALSE(body.isAwake());
	drag.setTarget({ 50, 0 });
	CHECK_FALSE(body.isAwake());
	drag.setTarget({ 50, 100 });
	CHECK(body.isAwake());
	for (int32 i = 0; i < 60; ++i)
	{
		world.step();
	}
	CHECK(body.getPos().distanceFrom({ 50, 100 }) < 0.1);
	// The hidden anchor of a drag joint does not consume a public body number.
	CHECK(world.createBody({}).localID() == (body.localID() + 1));
	drag.reset();
	CHECK(world.numJoints() == 0);
	CHECK(world.numBodies() == 1);
}

TEST_CASE("Physics2DJoint.drag_local_grip_and_cleanup")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 } } };
	auto floor = world.createBody({});
	auto box = world.createDynamicRect(RectF{ -50, -50, 100, 100 });
	CHECK_THROWS_AS((void)world.createDragJoint(floor, {}), Error);
	CHECK_THROWS_AS((void)world.createDragJoint(floor.id(), {}), Error);
	P2World other;
	const auto foreign = other.createDynamicCircle({ 0, 0 }, 20);
	CHECK_THROWS_AS((void)world.createDragJoint(foreign.id(), {}), Error);
	CHECK_THROWS_AS((void)world.createDragJoint(box, {}, { .frequency = 0_Hz }), Error);
	CHECK_THROWS_AS((void)world.createDragJoint(box, {}, { .maxForce = 0.0 }), Error);
	CHECK(world.numBodies() == 2);
	CHECK(world.numJoints() == 0);

	box.setTransform({ 200, 100 }, 90_deg);
	auto drag = world.createDragJoint(box, { 200, 150 }, { .frequency = 7.5_Hz, .maxForce = 600.0 });
	auto mover = world.createBody({ .type = P2Kinematic });
	mover.setTargetTransform({ 50, 0 }, 0);
	box.setTransform({ 200, 100 }, 0);
	CHECK(drag.getAnchorB().distanceFrom({ 250, 100 }) < 0.001);
	drag.setTarget({ 250, 200 });
	world.step();
	CHECK(Abs(box.getAngularVelocity()) > 0.01);
	CHECK(drag.getReactionForce().length() <= 600.1);
	const auto id = drag.id();
	const auto oldBody = box.id();
	box.reset();
	CHECK_THROWS_AS((void)world.createDragJoint(oldBody, {}), Error);
	CHECK_FALSE(world.findJoint(id));
	CHECK_FALSE(drag.isValid());
	CHECK_THROWS_AS((void)drag.getTarget(), Error);
	CHECK(world.numBodies() == 2);
	CHECK(world.numJoints() == 0);
	mover.setTargetTransform({ 100, 0 }, 0);
	Array<P2MoveEvent> moves;
	world.step(moves);
	REQUIRE(moves.size() == 1);
	CHECK(moves.front().body == mover.id());
	CHECK(mover.getPos().x == Test::Approx(100));
}
