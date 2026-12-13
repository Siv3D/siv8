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
static_assert(not std::is_constructible_v<P2World, double>);

TEST_CASE("Physics2D.array_owns_bodies")
{
	P2World world;
	Array<P2Body> balls;
	balls << world.createDynamic(Circle{ 4, 7, 0.2 });
	const auto selected = balls.front().id();
	const auto view = world.findBody(selected);
	const auto shape = balls.front().shape();
	REQUIRE(view);
	for (int32 i = 0; i < 128; ++i)
	{
		balls << world.createDynamic(Circle{ i, 1, 0.2 });
	}
	REQUIRE(world.numBodies() == 129);
	CHECK(view->getPos() == Vec2(4, 7));

	balls.erase_all_if([](const P2Body& b) { return (b.getPos().y > 6.0); });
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
	auto& same = balls.front();
	balls.front() = std::move(same);
	CHECK(world.findBody(survivor));

	auto replacement = world.createDynamic(Circle{ 4, 7, 0.2 });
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
		auto old = second.createDynamic(RectF{ 0, 0, 1, 1 });
		auto body = first.createStatic(RectF{ 1, 2, 4, 6 });
		const auto id = body.id();
		CHECK_FALSE(second.findBody(id));
		CHECK_THROWS_AS((void)body.shape(old.shape().id()), Error);
		second = std::move(first);
		CHECK_FALSE(old.isValid());
		CHECK_FALSE(first.findBody(id));
		CHECK(second.findBody(id));
		CHECK(body.getPos() == Vec2(3, 5));
		second.setGravity({ 0, -5 });
		second.clear();
		CHECK_FALSE(body.isValid());
		CHECK_FALSE(second.findBody(id));
		CHECK(second.numBodies() == 0);
		CHECK(second.getGravity() == Vec2(0, -5));

		retained = second.createDynamic(Circle{ 0, 0, 0.5 });
		CHECK(retained.isValid());
		CHECK(retained.id() != id);
	}
	CHECK_FALSE(retained.isValid());
	CHECK_THROWS_AS(retained.setVelocity({ 1, 0 }), Error);
	retained.reset();
	CHECK(retained.id() == P2BodyID{});
}

TEST_CASE("Physics2D.mass_impulses_and_fixed_step")
{
	P2World world{ P2WorldSettings{ .gravity = { 0, 0 }, .frequency = 120 } };
	auto box = world.createDynamic(RectF{ 0, 0, 1, 1 });
	CHECK(box.getType() == P2Dynamic);
	CHECK(box.getMass() == Test::Approx(1.0));
	CHECK(box.getInertia() == Test::Approx(1.0 / 6));
	box.applyLinearImpulseAt({ 0, 1 }, { 1, 0.5 });
	CHECK(box.getVelocity() == Vec2(0, 1));
	CHECK(box.getAngularVelocity() == Test::Approx(3));
	box.applyAngularImpulse(-0.5);
	box.applyLinearImpulse({ 0, -1 });
	box.applyForce({ 120, 0 });
	const auto frame = world.makeClock().advance(1.0 / 60);
	REQUIRE(frame.count == 2);
	for (int32 i = 0; i < frame.count; ++i)
	{
		world.step();
	}
	CHECK(box.getVelocity().x == Test::Approx(1));
	CHECK(box.getAngularVelocity() == Test::Approx(0));
	CHECK(box.getPos().x > 0.5);
}

TEST_CASE("Physics2D.offset_geometry_and_rotation")
{
	P2World world;
	auto body = world.createBody({ .type = P2Dynamic, .pos = { 2, 3 }, .velocity = { 3, 4 }, .angularVelocity = 2 },
		RectF{ 0.5, -0.5, 1, 1 });
	CHECK(body.getLocalCenter() == Vec2(1, 0));
	CHECK(body.getWorldCenter() == Vec2(3, 3));
	CHECK(body.getVelocity() == Vec2(3, 4));
	CHECK(body.getVelocityAt(body.getPos()) == Vec2(3, 2));

	const auto sensor = body.addSensor(Circle{ 0, 3, 1 });
	CHECK(body.shape(sensor).isSensor());
	CHECK_FALSE(body.shape().isSensor());
	CHECK(body.getMass() == 1.0);
	CHECK(body.getLocalCenter() == Vec2(1, 0));
	body.addShape(RectF{ -0.5, -0.5, 1, 1 });
	CHECK(body.getMass() == 2.0);
	CHECK(body.getVelocity() == Vec2(3, 3));

	body.setTransform({ 1, 0 }, 10_deg);
	const double initial = body.getAngle();
	CHECK(initial == Test::Approx(10_deg));
	for (int32 i = 0; i < 600; ++i)
	{
		body.setPos({ i * 0.01, 2 });
	}
	CHECK(body.getAngle() == initial);
	const auto local = body.getLocalPoint(body.getWorldPoint({ 1, 2 }));
	CHECK(local.x == Test::Approx(1));
	CHECK(local.y == Test::Approx(2));
}

TEST_CASE("Physics2D.capacity_hint_survives_source_and_allows_growth")
{
	P2WorldCapacity hint;
	P2BodyID old;
	{
		P2World source;
		CHECK(source.getCapacityHint() == hint);
		const auto floor = source.createStatic(RectF{ -1, 1, 2, 1 });
		const auto box = source.createDynamic(RectF{ -0.5, 0, 1, 1 }, { .events = P2Event::Contact });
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
		const auto floor = world.createStatic(RectF{ -1, 1, 66, 1 });
		Array<P2Body> boxes;
		for (int32 i = 0; i < 32; ++i)
		{
			boxes << world.createDynamic(RectF{ (2.0 * i), 0, 1, 1 }, { .events = P2Event::Contact });
		}
		CHECK(world.step().contactBegins().size() == boxes.size());
		CHECK_FALSE(world.getCapacityHint() == hint);
		world.clear();
		CHECK_FALSE(floor.isValid());
		CHECK(world.getGravity().isZero());
	}
}

TEST_CASE("Physics2D.gravity_and_camera")
{
	P2World world;
	const auto ground = world.createStatic(RectF{ 0.8, 4.85, 6.4, 0.3 });
	auto ball = world.createDynamic(Circle{ 4, 1, 0.2 });
	const BasicCamera2D camera{ { 4, 3 }, 100 };
	const auto matrix = camera.getMat3x2({ 800, 600 });
	CHECK(matrix.transformPoint(ball.getPos()) == Vec2(400, 100));
	for (int32 i = 0; i < 180; ++i)
	{
		world.step();
	}
	CHECK(Abs(ball.getPos().y - 4.65) < 0.01);
	CHECK_FALSE(ball.isAwake());
	ball.applyLinearImpulse({ 0, -0.5 });
	CHECK(ball.isAwake());
	CHECK(ball.getVelocity().y < 0);
}

TEST_CASE("Physics2D.creation_failure_keeps_existing_bodies")
{
	CHECK_THROWS_AS((void)P2World{ P2WorldSettings{ .frequency = 0 } }, Error);
	CHECK_THROWS_AS((void)P2World{ P2WorldSettings{ .subSteps = 0 } }, Error);
	CHECK_THROWS_AS((void)P2World{ P2WorldSettings{ .workerCount = 33 } }, Error);
	P2World world;
	auto body = world.createDynamic(RectF{ 0, 0, 1, 1 });
	CHECK_THROWS_AS((void)world.createDynamic(Circle{ 0, 0, 0 }), Error);
	CHECK_THROWS_AS((void)world.createStatic(RectF{ 0, 0, 0, 1 }), Error);
	CHECK_THROWS_AS((void)world.createDynamic(Circle{ 0, 0, 1 }, { .density = 0 }), Error);
	CHECK_THROWS_AS((void)world.createBody({ .type = P2Dynamic, .angularVelocity = 1, .lockRotation = true },
		Circle{ 0, 0, 1 }), Error);
	CHECK_THROWS_AS(body.addShape(Circle{ 0, 0, 1 }, { .surface = { .friction = -1 } }), Error);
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
	auto mover = world.createKinematic(RectF{ 0, 0, 1, 1 }, { .surface = { .materialID = hard } });
	mover.setVelocity({ 3, 0 });
	auto ball = world.createDynamic(Circle{ 1.5, 0.5, 0.5 }, { .surface = { .materialID = soft } });
	world.step();
	CHECK(mover.getPos().x == Test::Approx(0.55));
	CHECK(ball.getVelocity().x == Test::Approx(6));
	mover.setEnabled(false);
	CHECK_FALSE(mover.isEnabled());
	const Vec2 paused = mover.getPos();
	world.step();
	CHECK(mover.getPos() == paused);
	mover.setEnabled(true);
	CHECK(mover.isEnabled());
}

TEST_CASE("Physics2D.draw_solid_shapes_in_camera_space")
{
	P2World world;
	auto body = world.createBody({ .pos = { 0, 0 }, .angle = 90_deg }, RectF{ -0.75, -0.25, 1.5, 0.5 });
	body.addShape(Circle{ 0, 1, 0.25 });
	body.addSensor(Circle{ 0, -1, 0.25 });
	const RenderTexture texture{ Size{ 96, 96 }, Palette::Black };
	const BasicCamera2D camera{ { 0, 0 }, 32 };
	{
		const ScopedRenderTarget2D target{ texture };
		const ScopedViewport2D viewport{ none };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D transform{ camera.getMat3x2(texture.size()), Transformer2D::Target::SetCamera };
		body.draw(Palette::Red);
		body.drawFrame(0.125, Palette::White);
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
