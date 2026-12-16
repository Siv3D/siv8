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

TEST_CASE("Physics2DGeometry.batch_origin_velocity_and_mass")
{
	P2World world;
	const auto prepared = P2PreparedShape::Prepare(RectF{ 100, -50, 100, 100 }.asPolygon());
	REQUIRE(prepared);
	const P2BodyDef def{ .type = P2Dynamic, .pos = { 200, 300 }, .angle = 90_deg, .velocity = { 400, -100 }, .angularVelocity = 2 };
	const Array<P2BodyPartDef> parts{
		{ Line{ -200, 0, 200, 0 }, { .isSensor = true } },
		{ RectF{ -100, -50, 100, 100 }, { .density = 3 } },
		{ *prepared, { .tag = 123 } },
		{ P2Capsule{ Line{ 0, -300, 0, -200 }, 10 }, { .isSensor = true } },
		{ P2Chain::TwoSided({ { -200, 0 }, { -200, 100 }, { 200, 100 } }) }
	};
	auto body = world.createBody(def, parts);
	REQUIRE(body.numShapes() == parts.size());
	CHECK(body.shape().id() == body.shape(0).id());
	CHECK(body.shape(0).isSensor());
	CHECK(body.shape(1).getDensity() == Test::Approx(3));
	CHECK(body.shape(3).getDensity() == 0);
	CHECK(body.shape(4).numChildren() == 2);
	CHECK_THROWS_AS((void)body.shape(5), Error);
	CHECK(body.getMass() == Test::Approx(4));
	CHECK(body.getInertia() == Test::Approx(110'000.0 / 3));
	CHECK(body.getLocalCenter().length() < 1e-4);
	CHECK(body.getVelocity() == def.velocity);
	CHECK(body.getAngularVelocity() == 2);
	const auto selected = world.overlapPoint({ 200, 450 });
	REQUIRE(selected.size() == 1);
	CHECK(selected.front().shape == body.shape(2).id());
	CHECK(selected.front().tag == 123);
	body.shape(2).setDensity(3);
	CHECK(body.getLocalCenter().distanceFrom(Vec2{ 50, 0 }) < 1e-4);
	CHECK(body.getVelocityAt(def.pos).distanceFrom(def.velocity) < 1e-3);

	const auto second = world.createBody(def, {
		{ Line{ 100, 100, 200, 100 } },
		{ Circle{ 200, 100, 25 } }
	});
	CHECK(second.getLocalCenter() == Vec2(200, 100));
	CHECK(second.getVelocity() == def.velocity);
	CHECK_THROWS_AS(second.shape(1).setDensity(0), Error);
}

TEST_CASE("Physics2DGeometry.anchors_and_failed_batches")
{
	P2World world;
	auto anchor = world.createBody({ .pos = { 200, 300 } });
	CHECK(anchor.numShapes() == 0);
	CHECK_THROWS_AS((void)anchor.shape(), Error);
	const auto first = anchor.addShape(Line{ 0, 0, 100, 0 });
	CHECK(anchor.shape().id() == first);
	CHECK(anchor.shape().getDensity() == 0);
	CHECK_THROWS_AS(anchor.shape().setDensity(1), Error);
	CHECK_THROWS_AS(anchor.addSensor(Line{ 0, 0, 0.5, 0 }), Error);
	CHECK(anchor.numShapes() == 1);
	auto mover = world.createBody({ .type = P2Kinematic, .velocity = { 100, 0 } });
	world.step();
	CHECK(mover.getPos().x > 0);
	const P2BodyDef dynamic{ .type = P2Dynamic };
	CHECK_THROWS_AS((void)world.createBody(dynamic), Error);
	CHECK_THROWS_AS((void)world.createBody(dynamic, Line{ 0, 100, 200, 300 }), Error);
	CHECK_THROWS_AS((void)world.createBody(dynamic, {
		{ Circle{ 0, 0, 100 } }, { RoundRect{ -100, -100, 200, 200, -100 } }
	}), Error);
	CHECK_THROWS_AS((void)world.createBody(dynamic, {
		{ Circle{ 0, 0, 100 }, { .isSensor = true } }, { Line{ 0, 0, 100, 0 } }
	}), Error);
	CHECK(world.numBodies() == 2);
	CHECK(world.overlapPoint({ 0, 0 }).isEmpty());
}

TEST_CASE("Physics2DGeometry.capsule_endpoints_and_zero_axis")
{
	P2World world;
	auto capsule = world.createDynamicCapsule(P2Capsule{ Line{ 100, 200, 300, 200 }, 50 }, { .density = 2 });
	CHECK(capsule.getPos() == Vec2(200, 200));
	CHECK(capsule.getMass() == Test::Approx((2.0 + Math::Pi * 0.25) * 2));
	CHECK(world.overlapPoint({ 55, 200 }).size() == 1);
	CHECK(world.overlapPoint({ 55, 245 }).isEmpty());
	capsule.setTransform({ 0, 0 }, 90_deg);
	CHECK(world.overlapPoint({ 0, 140 }).size() == 1);
	CHECK(world.overlapPoint({ 100, 0 }).isEmpty());
	const auto circle = world.createDynamicCapsule(P2Capsule{ Line{ 300, 400, 300, 400 }, 100 });
	CHECK(circle.getMass() == Test::Approx(Math::Pi));
	CHECK(circle.getInertia() == Test::Approx(Math::Pi * 5000));
	CHECK_THROWS_AS(capsule.addShape(P2Capsule{ Line{ 0, 0, 100, 100 }, 0 }), Error);
	CHECK_THROWS_AS(capsule.addShape(P2Capsule{ Line{ 0, 0, 0.1, 0 }, 100 }), Error);
}

TEST_CASE("Physics2DGeometry.rounded_extents_and_limits")
{
	P2World world;
	for (const double radius : { 0.0, 25.0, 50.0, 100.0, 150.0 })
	{
		CAPTURE(radius);
		auto rect = world.createDynamicRoundRect(RoundRect{ 100, 200, 400, 200, radius });
		CHECK(rect.getPos() == Vec2(300, 300));
		CHECK(rect.shape().numChildren() == 1);
		CHECK(world.overlapPoint({ 101, 201 }).isEmpty() == (0 < radius));
		CHECK(world.overlapPoint({ 499, 300 }).size() == 1);
		CHECK(world.overlapPoint({ 501, 300 }).isEmpty());
		CHECK(world.overlapPoint({ 300, 399 }).size() == 1);
		CHECK(world.overlapPoint({ 300, 401 }).isEmpty());
		if (radius >= 100)
		{
			CHECK(rect.getMass() == Test::Approx(4 + Math::Pi));
		}
		if (radius == 0)
		{
			CHECK(rect.getMass() == Test::Approx(8));
		}
	}
	const auto disk = world.createDynamicRoundRect(RoundRect{ 100, 200, 200, 200, 100 });
	CHECK(disk.getMass() == Test::Approx(Math::Pi));
	CHECK(disk.getPos() == Vec2(200, 300));
	CHECK_THROWS_AS((void)world.createDynamicRoundRect(RoundRect{ 0, 0, 200.4, 200, 100 }), Error);
	CHECK_THROWS_AS((void)world.createStaticRoundRect(RoundRect{ 0, 0, 100, 0, 100 }), Error);
}

TEST_CASE("Physics2DGeometry.triangle_and_reflex_quad")
{
	P2World world;
	const auto triangle = world.createDynamicTriangle(Triangle{ { 0, 0 }, { 0, 300 }, { 300, 0 } });
	CHECK(triangle.getMass() == Test::Approx(4.5));
	CHECK(triangle.getPos() == Vec2(100, 100));
	const auto box = world.createKinematicQuad(Quad{ { 400, 0 }, { 400, 200 }, { 600, 200 }, { 600, 0 } });
	CHECK(box.shape().numChildren() == 1);
	CHECK(box.getPos() == Vec2(500, 100));
	const Vec2 a{ 1000, 0 }, b{ 1300, 0 }, c{ 1100, 100 }, d{ 1000, 300 };
	for (const Quad& q : { Quad{ a, b, c, d }, Quad{ b, a, d, c } })
	{
		const auto dart = world.createDynamicQuad(q);
		CHECK(dart.shape().numChildren() == 2);
		CHECK(dart.getMass() == Test::Approx(3));
		CHECK(dart.getLocalCenter().length() < 1e-3);
		CHECK(dart.getPos().distanceFrom(Vec2{ 1000 + 500.0 / 6, 500.0 / 6 }) < 1e-3);
		CHECK(world.overlapPoint({ 1125, 125 }).isEmpty());
		CHECK_FALSE(world.overlapPoint({ 1020, 200 }).isEmpty());
	}
	CHECK_THROWS_AS((void)world.createStaticQuad(Quad{ { 0, 0 }, { 300, 200 }, { 0, 200 }, { 200, 0 } }), Error);
	CHECK_THROWS_AS((void)world.createStaticTriangle(Triangle{ { 0, 0 }, { 100, 0 }, { 200, 0 } }), Error);
}

TEST_CASE("Physics2DGeometry.rotated_compound_fill_and_frame")
{
	P2World world;
	const auto body = world.createBody({ .angle = 90_deg }, {
		{ P2Capsule{ Line{ -50, 100, 50, 100 }, 25 } },
		{ RoundRect{ -87.5, -150, 175, 100, 37.5 } },
		{ Line{ 150, -50, 150, 50 } },
		{ P2Chain::OneSided({ { -150, -50 }, { -150, 50 } }) },
		{ Triangle{ { -40, -30 }, { 40, -30 }, { 0, 40 } } },
		{ Circle{ 0, 0, 200 }, { .isSensor = true } }
	});
	const RenderTexture texture{ Size{ 128, 128 }, Palette::Black };
	{
		const BasicCamera2D camera{ { 0, 0 }, 0.32 };
		const ScopedRenderTarget2D target{ texture };
		const ScopedViewport2D viewport{ none };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D transform{ camera.getMat3x2(texture.size()), Transformer2D::Target::SetCamera };
		body.draw(Palette::Red);
		body.drawFrame(10, Palette::White);
		Graphics2D::Flush();
	}
	Image image;
	REQUIRE(texture.readAsImage(image));
	CHECK(image[64][32] == Palette::Red);
	CHECK(image[40][32] == Palette::White);
	CHECK(image[64][24] == Palette::White);
	CHECK(image[64][96] == Palette::Red);
	CHECK(image[36][80] == Palette::Black);
	CHECK(image[64][80] == Palette::White);
	CHECK(image[112][64] == Palette::White);
	CHECK(image[16][64] == Palette::White);
	CHECK(image[64][64] == Palette::Red);
	CHECK(image[96][64] == Palette::Black);
}
