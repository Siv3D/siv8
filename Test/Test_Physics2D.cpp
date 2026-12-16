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

static_assert(not std::is_copy_constructible_v<P2World>);
static_assert(not std::is_copy_constructible_v<P2Body>);
static_assert(not std::is_copy_assignable_v<P2Body>);
static_assert(std::is_nothrow_move_constructible_v<P2Body>);
static_assert(std::is_nothrow_move_assignable_v<P2Body>);
static_assert(std::is_copy_constructible_v<P2BodyRef>);
static_assert(std::is_constructible_v<P2World, double>);
static_assert(not std::is_constructible_v<P2World, bool>);
static_assert(not std::is_convertible_v<double, P2World>);
static_assert(not std::is_convertible_v<Vec2, P2World>);
static_assert(not std::is_convertible_v<P2Body, bool>);
static_assert(not std::is_convertible_v<P2BodyRef, bool>);

namespace
{
	template <class T>
	concept CanSetGravity = requires(P2World& world, T gravity) { world.setGravity(gravity); };

	static_assert(CanSetGravity<int32> && CanSetGravity<Vec2> && not CanSetGravity<bool>);

	template <class T>
	concept BodyChain = requires(T&& body, Vec2 v)
	{
		{ std::forward<T>(body).setPos(v) } -> std::same_as<T>;
		{ std::forward<T>(body).setPos(1, 2) } -> std::same_as<T>;
		{ std::forward<T>(body).setAngle(0) } -> std::same_as<T>;
		{ std::forward<T>(body).setTransform(v, 0) } -> std::same_as<T>;
		{ std::forward<T>(body).setTransform(1, 2, 0) } -> std::same_as<T>;
		{ std::forward<T>(body).setTargetTransform(v, 0) } -> std::same_as<T>;
		{ std::forward<T>(body).stopTarget() } -> std::same_as<T>;
		{ std::forward<T>(body).setVelocity(v) } -> std::same_as<T>;
		{ std::forward<T>(body).setVelocityX(1) } -> std::same_as<T>;
		{ std::forward<T>(body).setVelocityY(2) } -> std::same_as<T>;
		{ std::forward<T>(body).approachVelocity(v, 300) } -> std::same_as<T>;
		{ std::forward<T>(body).approachVelocityX(1, 300) } -> std::same_as<T>;
		{ std::forward<T>(body).approachVelocityY(2, 300) } -> std::same_as<T>;
		{ std::forward<T>(body).setAngularVelocity(0) } -> std::same_as<T>;
		{ std::forward<T>(body).setLinearDamping(1) } -> std::same_as<T>;
		{ std::forward<T>(body).setAngularDamping(1) } -> std::same_as<T>;
		{ std::forward<T>(body).setFixedRotation(true) } -> std::same_as<T>;
		{ std::forward<T>(body).applyForce(v) } -> std::same_as<T>;
		{ std::forward<T>(body).applyAcceleration(v) } -> std::same_as<T>;
		{ std::forward<T>(body).applyForceAt(v, v) } -> std::same_as<T>;
		{ std::forward<T>(body).applyTorque(1) } -> std::same_as<T>;
		{ std::forward<T>(body).applyLinearImpulse(v) } -> std::same_as<T>;
		{ std::forward<T>(body).applyVelocityChange(v) } -> std::same_as<T>;
		{ std::forward<T>(body).applyLinearImpulseAt(v, v) } -> std::same_as<T>;
		{ std::forward<T>(body).applyAngularImpulse(1) } -> std::same_as<T>;
		{ std::forward<T>(body).setAwake(true) } -> std::same_as<T>;
		{ std::forward<T>(body).setEnabled(true) } -> std::same_as<T>;
	};

	template <class T>
	concept CanSetAngle = requires(T&& body) { std::forward<T>(body).setAngle(0); };

	static_assert(BodyChain<P2Body&> && BodyChain<P2Body>);
	static_assert(BodyChain<P2BodyRef&> && BodyChain<P2BodyRef>);
	static_assert(not CanSetAngle<const P2Body&> && not CanSetAngle<const P2Body>);
	static_assert(not CanSetAngle<const P2BodyRef&> && not CanSetAngle<const P2BodyRef>);
}

TEST_CASE("Physics2D.chained_owners_and_references")
{
	P2World world;
	Array<P2Body> boxes;
	boxes << world.createDynamicRect(RectF{ 0, 0, 100, 100 }).setAngle(30_deg).setVelocity({ 200, -100 });
	auto& box = boxes.front();
	REQUIRE(box);
	CHECK(box.getAngle() == Test::Approx(30_deg));
	CHECK(box.getVelocity() == Vec2(200, -100));

	auto view = P2BodyRef{ box }.setTransform(100, 200, 45_deg);
	REQUIRE(view);
	auto& same = view.setPos(300, 400).setAngularVelocity(2);
	CHECK(&same == &view);
	CHECK(box.getPos() == Vec2(300, 400));
	CHECK(box.getAngle() == Test::Approx(45_deg));
	CHECK(box.getAngularVelocity() == 2);
	CHECK_THROWS_AS(box.setPos(500, 600).setTargetTransform({ 0, 0 }, 0), Error);
	CHECK(view.getPos() == Vec2(500, 600));
	boxes.clear();
	CHECK_FALSE(view);
	CHECK_THROWS_AS(view.setAngle(0), Error);
	CHECK(world.numBodies() == 0);

	CHECK_THROWS_AS(boxes << world.createDynamicCircle(Circle{ 0, 0, 50 })
		.setAngle(30_deg).setTargetTransform({ 100, 0 }, 0), Error);
	CHECK(boxes.empty());
	CHECK(world.numBodies() == 0);

	const auto ball = world.createDynamicCircle(Circle{ 0, 0, 50 })
		.setPos(100, 200).setLinearDamping(1).setAngularDamping(2).setFixedRotation(true);
	CHECK(ball.getPos() == Vec2(100, 200));
	CHECK(ball.getLinearDamping() == 1);
	CHECK(ball.getAngularDamping() == 2);
	CHECK(ball.isFixedRotation());
	CHECK(world.numBodies() == 1);
}

TEST_CASE("Physics2D.moving_a_chained_owner_preserves_existing_references")
{
	P2World world;
	auto source = world.createDynamicCircle(Circle{ 0, 0, 50 });
	const P2BodyRef view{ source };
	const auto id = source.id();
	const auto destination = std::move(source).setAngle(30_deg).setAwake(false);

	CHECK_FALSE(source);
	CHECK(source.id() == P2BodyID{});
	CHECK(source.localID() == 0);
	CHECK(destination.id() == id);
	REQUIRE(view);
	CHECK(view.id() == id);
	CHECK(view.localID() == destination.localID());
	CHECK(view.getAngle() == Test::Approx(30_deg));
	CHECK_FALSE(view.isAwake());
	CHECK(world.numBodies() == 1);
}

TEST_CASE("Physics2D.chained_target_and_manual_rotation")
{
	P2World world;
	auto&& mover = world.createKinematicCircle(Circle{ 0, 0, 50 }).setTargetTransform({ 1200, 0 }, 90_deg);
	REQUIRE(mover.hasTarget());
	world.step();
	REQUIRE(mover.getVelocity().x > 0);
	REQUIRE(mover.getAngularVelocity() > 0);
	const Vec2 pos = mover.getPos();
	auto& same = mover.setAngle(30_deg);
	CHECK(&same == &mover);
	CHECK(mover.getPos() == pos);
	CHECK(mover.getAngle() == Test::Approx(30_deg));
	CHECK_FALSE(mover.hasTarget());
	CHECK(mover.getVelocity().isZero());
	CHECK(mover.getAngularVelocity() == 0);
}

TEST_CASE("Physics2D.array_owns_bodies")
{
	P2World world;
	Array<P2Body> balls;
	balls << world.createDynamicCircle(Circle{ 400, 700, 20 });
	const auto selected = balls.front().id();
	const auto view = world.findBody(selected);
	const auto shape = balls.front().shape();
	REQUIRE(view);
	for (int32 i = 0; i < 128; ++i)
	{
		balls << world.createDynamicCircle(Circle{ (i * 100), 100, 20 });
	}
	REQUIRE(world.numBodies() == 129);
	CHECK(view->getPos() == Vec2(400, 700));

	balls.erase_all_if([](const P2Body& b) { return (b.getPos().y > 600); });
	REQUIRE(world.numBodies() == 128);
	CHECK_FALSE(world.findBody(selected));
	CHECK_FALSE(view->isValid());
	CHECK_FALSE(shape.isValid());
	CHECK_THROWS_AS((void)view->getPos(), Error);
	CHECK_THROWS_AS((void)shape.isSensor(), Error);

	const auto survivor = balls.front().id();
	std::reverse(balls.begin(), balls.end());
	CHECK(balls.back().id() == survivor);
	balls.front() = std::move(balls.back());
	CHECK(world.numBodies() == 127);
	CHECK(balls.front().id() == survivor);
	CHECK_FALSE(balls.back().isValid());
	CHECK_FALSE(balls.back());
	auto& same = balls.front();
	balls.front() = std::move(same);
	CHECK(world.findBody(survivor));

	auto replacement = world.createDynamicCircle(Circle{ 400, 700, 20 });
	CHECK(replacement.id() != selected);
	CHECK_FALSE(world.findBody(selected));
	CHECK_THROWS_AS((void)replacement.shape(shape.id()), Error);
	balls.clear();
	CHECK(world.numBodies() == 1);
	replacement.reset();
	replacement.reset();
	CHECK(world.numBodies() == 0);
}

TEST_CASE("Physics2D.world_move_clear_and_early_destruction")
{
	P2Body retained;
	{
		P2World first;
		P2World second;
		auto old = second.createDynamicRect(RectF{ 0, 0, 100, 100 });
		auto body = first.createStaticRect(RectF{ 100, 200, 400, 600 });
		const auto id = body.id();
		const auto shapeID = body.shape().id();
		CHECK(old.localID() == id.localID());
		CHECK(old.id().worldID() != id.worldID());
		CHECK_FALSE(second.findBody(id));
		CHECK_FALSE(second.findShape(shapeID));
		CHECK_THROWS_AS((void)body.shape(old.shape().id()), Error);
		second = std::move(first);
		CHECK_FALSE(old.isValid());
		CHECK_FALSE(first.findBody(id));
		CHECK(second.findBody(id));
		CHECK(second.createBody({}).localID() == 2);
		CHECK(body.getPos() == Vec2(300, 500));
		second.setGravity({ 0, -500 });
		second.clear();
		CHECK_FALSE(body.isValid());
		CHECK_FALSE(second.findBody(id));
		CHECK(second.numBodies() == 0);
		CHECK(second.getGravity() == Vec2(0, -500));

		retained = second.createDynamicCircle(Circle{ 0, 0, 50 });
		CHECK(retained.isValid());
		CHECK(retained.id() != id);
		CHECK(retained.id().worldID() != id.worldID());
		CHECK(retained.localID() == 1);
		CHECK(retained.shape().localID() == 1);
		CHECK_FALSE(second.findBody(id));
		CHECK_FALSE(second.findShape(shapeID));
	}
	CHECK_FALSE(retained.isValid());
	CHECK_THROWS_AS(retained.setVelocity({ 100, 0 }), Error);
	retained.reset();
	CHECK(retained.id() == P2BodyID{});
}

TEST_CASE("Physics2D.mass_impulses_and_fixed_step")
{
	P2World world{ 0 };
	auto box = world.createDynamicRect(RectF{ 0, 0, 100, 100 });
	CHECK(box.getType() == P2Dynamic);
	CHECK(box.shape().getDensity() == Test::Approx(1.0));
	CHECK(box.getMass() == Test::Approx(1.0));
	CHECK(box.getInertia() == Test::Approx(10'000.0 / 6));
	box.applyLinearImpulseAt({ 0, 100 }, { 100, 50 });
	CHECK(box.getVelocity() == Vec2(0, 100));
	CHECK(box.getAngularVelocity() == Test::Approx(3));
	box.applyAngularImpulse(-5'000);
	box.applyLinearImpulse({ 0, -100 });
	box.applyForce({ 12'000, 0 });
	const auto frame = world.makeClock().advance(1.0 / 60);
	REQUIRE(frame.count == 2);
	for (auto _ : frame)
	{
		world.step();
	}
	CHECK(box.getVelocity().x == Test::Approx(100));
	CHECK(box.getAngularVelocity() == Test::Approx(0));
	CHECK(box.getPos().x > 50);
}

TEST_CASE("Physics2D.velocity_components_and_kinematic_target")
{
	P2World world{ 0 };
	auto box = world.createDynamicRect({ 0, 0 }, 100).setVelocityX(150).setVelocityY(-500).setAngularVelocity(2);
	auto ref = P2BodyRef{ box }.setVelocityX(90);
	CHECK(box.getVelocity() == Vec2(90, -500));
	CHECK(&ref.setVelocityY(0) == &ref);
	CHECK(box.getVelocity() == Vec2(90, 0));
	CHECK(box.getAngularVelocity() == 2);

	for (const bool setX : { true, false })
	{
		CAPTURE(setX);
		auto mover = world.createKinematicCircle({ 500, 0 }, 10).setTargetTransform({ 510, 20 }, 10_deg);
		world.step();
		const Vec2 before = mover.getVelocity();
		REQUIRE(before.x > 0);
		REQUIRE(before.y > 0);
		REQUIRE(mover.getAngularVelocity() > 0);
		mover.applyAcceleration({ 120, 240 }).applyVelocityChange({ 10, 20 });
		CHECK(mover.hasTarget());
		CHECK(mover.getVelocity() == before);
		if (setX)
		{
			mover.setVelocityX(-20);
			CHECK(mover.getVelocity() == Vec2(-20, before.y));
		}
		else
		{
			mover.setVelocityY(-30);
			CHECK(mover.getVelocity() == Vec2(before.x, -30));
		}
		CHECK_FALSE(mover.hasTarget());
		CHECK(mover.getAngularVelocity() == 0);
	}
}

TEST_CASE("Physics2D.approach_velocity_per_step")
{
	for (const int32 frequency : { 60, 120 })
	{
		CAPTURE(frequency);
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .frequency = frequency } };
		auto player = world.createDynamicCircle({ 0, 0 }, 10).setVelocityY(-400);
		auto ref = P2BodyRef{ player }.approachVelocityX(200, 600);
		const double delta = (600.0 / frequency);
		CHECK(player.getVelocity() == Vec2(delta, -400));
		world.step();
		CHECK(&ref.approachVelocityX(200, 600) == &ref);
		CHECK(player.getVelocity() == Vec2(2 * delta, -400));
		ref.approachVelocityX(0, 600).approachVelocityY(-399, 600);
		CHECK(player.getVelocity() == Vec2(delta, -399));
		player.approachVelocityX(-1, 1200);
		CHECK(player.getVelocity() == Vec2(-1, -399));

		player.setVelocity({ 0, 0 });
		for (int32 i = 0; i < (frequency / 2); ++i)
		{
			player.approachVelocity({ 300, 400 }, 600);
			world.step();
		}
		CHECK(player.getVelocity().distanceFrom(Vec2{ 180, 240 }) < 0.001);
		player.approachVelocity({ 181, 242 }, 600);
		CHECK(player.getVelocity() == Vec2(181, 242));
	}
}

TEST_CASE("Physics2D.approach_velocity_while_following")
{
	P2World world{ 0 };
	auto mover = world.createKinematicCircle({ 0, 0 }, 10).setTargetTransform({ 10, 20 }, 10_deg);
	world.step();
	const Vec2 before = mover.getVelocity();
	REQUIRE(before.y > 10);
	mover.approachVelocity({}, 0).approachVelocityX(0, -10);
	CHECK(mover.hasTarget());
	CHECK(mover.getVelocity() == before);
	mover.approachVelocityY(0, 600);
	CHECK_FALSE(mover.hasTarget());
	CHECK(mover.getVelocity() == Vec2(before.x, (before.y - 5)));
	CHECK(mover.getAngularVelocity() == 0);
}

TEST_CASE("Physics2D.mass_independent_center_acceleration_and_velocity_change")
{
	for (const int32 frequency : { 60, 120 })
	{
		CAPTURE(frequency);
		P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .frequency = frequency } };
		auto light = world.createDynamicRect({ 0, 0 }, 100).setVelocity({ 60, 90 })
			.applyVelocityChange({ -20, 30 }).applyAcceleration({ 600, -1200 });
		auto heavy = world.createBody({ .type = P2Dynamic, .pos = { 300, 0 }, .velocity = { 60, 90 }, .angularVelocity = 2 },
			RectF{ 50, -50, 100, 100 }, { .density = 4 });
		REQUIRE(heavy.getMass() == Test::Approx(4 * light.getMass()));
		REQUIRE(heavy.getWorldCenter() != heavy.getPos());
		auto ref = P2BodyRef{ heavy }.applyAcceleration({ 600, -1200 });
		CHECK(&ref.applyVelocityChange({ -20, 30 }) == &ref);
		CHECK(heavy.getVelocity() == Vec2(40, 120));
		CHECK(light.getVelocity() == heavy.getVelocity());
		CHECK(heavy.getAngularVelocity() == 2);

		const Vec2 expected = (Vec2{ 40, 120 } + Vec2{ 600, -1200 } / frequency);
		for (int32 step = 0; step < 2; ++step)
		{
			world.step();
			CHECK(light.getVelocity().distanceFrom(expected) < 1e-4);
			CHECK(heavy.getVelocity().distanceFrom(expected) < 1e-4);
			CHECK(heavy.getAngularVelocity() == 2);
		}
	}
}

TEST_CASE("Physics2D.motion_edit_guards_and_sleep")
{
	P2World world{ 0 };
	auto ball = world.createDynamicCircle({ 0, 0 }, 10).setAwake(false);
	const Vec2 center = ball.getWorldCenter();
	ball.applyAcceleration((center - ball.getWorldCenter()).withLength(980))
		.applyVelocityChange((ball.getWorldCenter() - center).withLength(500));
	CHECK_FALSE(ball.isAwake());
	ball.applyVelocityChange({ 100, 0 });
	CHECK(ball.isAwake());
	ball.setAwake(false).applyAcceleration({ 0, -600 });
	CHECK(ball.isAwake());
	world.step();
	CHECK(ball.getVelocity().y == Test::Approx(-5));

	world.forEachOverlap(Circle{ center, 30 }, [&](const P2ShapeInfo&)
	{
		CHECK_THROWS_AS(ball.applyAcceleration({}), Error);
		CHECK_THROWS_AS(ball.applyVelocityChange({}), Error);
		CHECK_THROWS_AS(ball.setVelocityX(10), Error);
		CHECK_THROWS_AS(ball.setVelocityY(20), Error);
		CHECK_THROWS_AS(ball.approachVelocityX(10, 0), Error);
		CHECK_THROWS_AS(ball.approachVelocity({ 10, 0 }, 600), Error);
		return true;
	});
	auto wall = world.createStaticCircle({ 300, 0 }, 10);
	ball.setEnabled(false);
	for (auto* body : { &wall, &ball })
	{
		body->setVelocityX(10).setVelocityY(20).applyAcceleration({ 100, 0 }).applyVelocityChange({ 0, 200 });
		body->approachVelocity({ 10, 20 }, 600);
		CHECK(body->getVelocity().isZero());
	}
	ball.setEnabled(true);
	world.step();
	CHECK(ball.getVelocity().isZero());
	ball.reset();
	CHECK_THROWS_AS(ball.applyAcceleration({}), Error);
	CHECK_THROWS_AS(ball.applyVelocityChange({}), Error);
	CHECK_THROWS_AS(ball.approachVelocityY(0, 0), Error);
}

TEST_CASE("Physics2D.offset_geometry_and_rotation")
{
	P2World world;
	auto body = world.createBody({ .type = P2Dynamic, .pos = { 200, 300 }, .velocity = { 300, 400 }, .angularVelocity = 2 },
		RectF{ 50, -50, 100, 100 });
	CHECK(body.getLocalCenter() == Vec2(100, 0));
	CHECK(body.getWorldCenter() == Vec2(300, 300));
	CHECK(body.getVelocity() == Vec2(300, 400));
	CHECK(body.getVelocityAt(body.getPos()) == Vec2(300, 200));

	const auto sensor = body.addSensor(Circle{ 0, 300, 100 });
	CHECK(body.shape(sensor).isSensor());
	CHECK_FALSE(body.shape().isSensor());
	CHECK(body.getMass() == 1.0);
	CHECK(body.getLocalCenter() == Vec2(100, 0));
	body.addShape(RectF{ -50, -50, 100, 100 });
	CHECK(body.getMass() == 2.0);
	CHECK(body.getVelocity() == Vec2(300, 300));

	body.setAngle(90_deg);
	CHECK(body.getPos() == Vec2(200, 300));
	CHECK(body.getWorldCenter().x == Test::Approx(200));
	CHECK(body.getWorldCenter().y == Test::Approx(350));
	CHECK(body.getVelocity() == Vec2(300, 300));
	CHECK(body.getAngularVelocity() == 2);

	body.setTransform({ 100, 0 }, 10_deg);
	const double initial = body.getAngle();
	CHECK(initial == Test::Approx(10_deg));
	for (int32 i = 0; i < 600; ++i)
	{
		body.setPos({ i, 200 });
	}
	CHECK(body.getAngle() == initial);
	const auto local = body.getLocalPoint(body.getWorldPoint({ 100, 200 }));
	CHECK(local.x == Test::Approx(100));
	CHECK(local.y == Test::Approx(200));
}

TEST_CASE("Physics2D.capacity_hint_survives_source_and_allows_growth")
{
	P2WorldCapacity hint;
	P2BodyID old;
	{
		P2World source;
		CHECK(source.getCapacityHint() == hint);
		const auto floor = source.createStaticRect(RectF{ -100, 100, 200, 100 });
		const auto box = source.createDynamicRect(RectF{ -50, 0, 100, 100 }, { .events = P2EventMask::Contact });
		old = box.id();
		REQUIRE(source.step().contactBegins().size() == 1);
		hint = source.getCapacityHint();
		CHECK_FALSE(hint == P2WorldCapacity{});
	}

	P2World world{ { .gravity = { 0, 0 }, .capacity = hint } };
	CHECK(world.numBodies() == 0);
	CHECK_FALSE(world.findBody(old));
	for (int32 round = 0; round < 2; ++round)
	{
		const auto floor = world.createStaticRect(RectF{ -100, 100, 6600, 100 });
		Array<P2Body> boxes;
		for (int32 i = 0; i < 32; ++i)
		{
			boxes << world.createDynamicRect(RectF{ (200.0 * i), 0, 100, 100 }, { .events = P2EventMask::Contact });
		}
		CHECK(world.step().contactBegins().size() == boxes.size());
		CHECK_FALSE(world.getCapacityHint() == hint);
		world.clear();
		CHECK_FALSE(floor.isValid());
		CHECK(world.getGravity().isZero());
	}
}

TEST_CASE("Physics2D.centimeters_and_surface_density")
{
	P2World world;
	auto box = world.createDynamicRect(RectF{ 100, 200, 200, 50 }, { .density = 2.5 });
	CHECK(box.getPos() == Vec2(200, 225));
	CHECK(box.getMass() == Test::Approx(2.5));
	box.shape().setDensity(4);
	CHECK(box.shape().getDensity() == Test::Approx(4));
	CHECK(box.getMass() == Test::Approx(4));
	world.step();
	CHECK(box.getVelocity().y == Test::Approx(980.0 / 120));
}

TEST_CASE("Physics2D.gravity_overloads")
{
	constexpr Vec2 gravity{ 120, -60 };
	CHECK(P2World{ {} }.getGravity() == Vec2(0, 980));
	CHECK(P2World{ { .gravity = gravity } }.getGravity() == gravity);
	CHECK(P2World{ gravity }.getGravity() == gravity);
	CHECK(P2World{ { 120, -60 } }.getGravity() == gravity);
	CHECK(P2World{ 0 }.getGravity().isZero());

	P2World world{ 600.0 };
	auto ball = world.createDynamicCircle({ 0, 0 }, 10);
	world.step();
	CHECK(ball.getVelocity().y == Test::Approx(5));

	world.setGravity({ 120, 0 });
	ball.setAwake(false);
	world.setGravity(-300);
	CHECK(world.getGravity() == Vec2(0, -300));
	world.step();
	CHECK_FALSE(ball.isAwake());
	ball.setAwake(true);
	world.step();
	CHECK(ball.getVelocity().x == 0);
	CHECK(ball.getVelocity().y == Test::Approx(-2.5));

	world.setGravity({});
	CHECK(world.getGravity().isZero());
}

TEST_CASE("Physics2D.gravity_and_camera")
{
	P2World world;
	CHECK(world.getGravity() == Vec2(0, 980));
	const auto ground = world.createStaticRect(RectF{ 80, 485, 640, 30 });
	auto ball = world.createDynamicCircle(Circle{ 400, 100, 20 });
	CHECK(ball.getPos() == Vec2(400, 100));
	const BasicCamera2D camera{ { 400, 300 }, 1 };
	const auto matrix = camera.getMat3x2({ 800, 600 });
	CHECK(matrix.transformPoint(ball.getPos()) == Vec2(400, 100));
	for (int32 i = 0; i < 180; ++i)
	{
		world.step();
	}
	CHECK(Abs(ball.getPos().y - 465) < 1);
	CHECK_FALSE(ball.isAwake());
	ball.applyLinearImpulse({ 0, -50 });
	CHECK(ball.isAwake());
	CHECK(ball.getVelocity().y < 0);
}

TEST_CASE("Physics2D.creation_failure_keeps_existing_bodies")
{
	CHECK_THROWS_AS((void)P2World{ P2WorldSettings{ .frequency = 0 } }, Error);
	CHECK_THROWS_AS((void)P2World{ P2WorldSettings{ .subSteps = 0 } }, Error);
	CHECK_THROWS_AS((void)P2World{ P2WorldSettings{ .workerCount = 33 } }, Error);
	P2World world;
	auto body = world.createDynamicRect(RectF{ 0, 0, 100, 100 });
	CHECK_THROWS_AS((void)world.createDynamicCircle(Circle{ 0, 0, 0 }), Error);
	CHECK_THROWS_AS((void)world.createStaticRect(RectF{ 0, 0, 0, 100 }), Error);
	CHECK_THROWS_AS((void)world.createDynamicCircle(Circle{ 0, 0, 100 }, { .density = 0 }), Error);
	CHECK_THROWS_AS((void)world.createBody({ .type = P2Dynamic, .angularVelocity = 1, .lockRotation = true },
		Circle{ 0, 0, 100 }), Error);
	CHECK_THROWS_AS(body.addShape(Circle{ 0, 0, 100 }, { .surface = { .friction = -1 } }), Error);
	CHECK(world.numBodies() == 1);
	CHECK(body.getMass() == 1.0);
	CHECK(world.step().contactBegins().empty());
}

TEST_CASE("Physics2D.kinematic_motion_and_materials")
{
	constexpr uint64 soft = (uint64{ 1 } << 45);
	constexpr uint64 hard = 9;
	P2World world{ P2WorldSettings{
		.gravity = { 0, 0 },
		.mixRestitution = [](float, const uint64 a, float, const uint64 b) noexcept
		{
			return (((a == soft) && (b == hard)) || ((a == hard) && (b == soft))) ? 1.0f : 0.0f;
		} } };
	auto mover = world.createKinematicRect(RectF{ 0, 0, 100, 100 }, { .surface = { .materialID = hard } });
	mover.setVelocity({ 300, 0 });
	auto ball = world.createDynamicCircle(Circle{ 150, 50, 50 }, { .surface = { .materialID = soft } });
	world.step();
	CHECK(mover.getPos().x == Test::Approx(52.5));
	CHECK(ball.getVelocity().x == Test::Approx(600));
	mover.setEnabled(false);
	CHECK_FALSE(mover.isEnabled());
	const Vec2 paused = mover.getPos();
	world.step();
	CHECK(mover.getPos() == paused);
	mover.setEnabled(true);
	CHECK(mover.isEnabled());
}

TEST_CASE("Physics2D.draw_solid_shapes_at_scene_coordinates")
{
	P2World world;
	const auto body = world.createBody({ .pos = { 48, 48 }, .angle = 90_deg }, RectF{ -24, -8, 48, 16 })
		.addCircle({ 0, 32 }, 8)
		.addCircleSensor({ 0, -32 }, 8);
	const RenderTexture texture{ Size{ 96, 96 }, Palette::Black };
	{
		const ScopedRenderTarget2D target{ texture };
		const ScopedViewport2D viewport{ none };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D transform{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		body.draw(Palette::Red);
		body.drawFrame(4, Palette::White);
		Graphics2D::Flush();
	}
	Image image;
	REQUIRE(texture.readAsImage(image));
	CHECK(image[48][16] == Palette::Red);
	CHECK(image[32][48] == Palette::Red);
	CHECK(image[48][32] == Palette::Black);
	CHECK(image[48][80] == Palette::Black);
	CHECK(image[48][56] == Palette::White);
}
