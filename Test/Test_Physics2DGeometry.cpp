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
	const auto prepared = P2PreparedShape::Prepare(RectF{ 1, -0.5, 1, 1 }.asPolygon());
	REQUIRE(prepared);
	const P2BodyDef def{ .type = P2Dynamic, .pos = { 2, 3 }, .angle = 90_deg, .velocity = { 4, -1 }, .angularVelocity = 2 };
	const Array<P2BodyPart> parts{
		{ Line{ -2, 0, 2, 0 }, { .isSensor = true } },
		{ RectF{ -1, -0.5, 1, 1 }, { .density = 3 } },
		{ *prepared, { .tag = 123 } },
		{ P2Capsule{ Line{ 0, -3, 0, -2 }, 0.1 }, { .isSensor = true } },
		{ P2Chain::TwoSided({ { -2, 0 }, { -2, 1 }, { 2, 1 } }) }
	};
	auto body = world.createBody(def, parts);
	REQUIRE(body.numShapes() == parts.size());
	CHECK(body.shape().id() == body.shape(0).id());
	CHECK(body.shape(0).isSensor());
	CHECK(body.shape(1).getDensity() == 3);
	CHECK(body.shape(3).getDensity() == 0);
	CHECK(body.shape(4).numChildren() == 2);
	CHECK_THROWS_AS((void)body.shape(5), Error);
	CHECK(body.getMass() == Test::Approx(4));
	CHECK(body.getInertia() == Test::Approx(11.0 / 3));
	CHECK(body.getLocalCenter().length() < 1e-6);
	CHECK(body.getVelocity() == def.velocity);
	CHECK(body.getAngularVelocity() == 2);
	const auto selected = world.overlapPoint({ 2, 4.5 });
	REQUIRE(selected.size() == 1);
	CHECK(selected.front().shape == body.shape(2).id());
	CHECK(selected.front().tag == 123);
	body.shape(2).setDensity(3);
	CHECK(body.getLocalCenter().distanceFrom(Vec2{ 0.5, 0 }) < 1e-6);
	CHECK(body.getVelocityAt(def.pos).distanceFrom(def.velocity) < 1e-5);

	const auto second = world.createBody(def, {
		{ Line{ 1, 1, 2, 1 } },
		{ Circle{ 2, 1, 0.25 } }
	});
	CHECK(second.getLocalCenter() == Vec2(2, 1));
	CHECK(second.getVelocity() == def.velocity);
	CHECK_THROWS_AS(second.shape(1).setDensity(0), Error);
}

TEST_CASE("Physics2DGeometry.anchors_and_failed_batches")
{
	P2World world;
	auto anchor = world.createBody({ .pos = { 2, 3 } });
	CHECK(anchor.numShapes() == 0);
	CHECK_THROWS_AS((void)anchor.shape(), Error);
	const auto first = anchor.addShape(Line{ 0, 0, 1, 0 });
	CHECK(anchor.shape().id() == first);
	CHECK(anchor.shape().getDensity() == 0);
	CHECK_THROWS_AS(anchor.shape().setDensity(1), Error);
	CHECK_THROWS_AS(anchor.addSensor(Line{ 0, 0, 0.005, 0 }), Error);
	CHECK(anchor.numShapes() == 1);
	auto mover = world.createBody({ .type = P2Kinematic, .velocity = { 1, 0 } });
	world.step();
	CHECK(mover.getPos().x > 0);
	const P2BodyDef dynamic{ .type = P2Dynamic };
	CHECK_THROWS_AS((void)world.createBody(dynamic), Error);
	CHECK_THROWS_AS((void)world.createBody(dynamic, Line{ 0, 1, 2, 3 }), Error);
	CHECK_THROWS_AS((void)world.createBody(dynamic, {
		{ Circle{ 0, 0, 1 } }, { RoundRect{ -1, -1, 2, 2, -1 } }
	}), Error);
	CHECK_THROWS_AS((void)world.createBody(dynamic, {
		{ Circle{ 0, 0, 1 }, { .isSensor = true } }, { Line{ 0, 0, 1, 0 } }
	}), Error);
	CHECK(world.numBodies() == 2);
	CHECK(world.overlapPoint({ 0, 0 }).isEmpty());
}

TEST_CASE("Physics2DGeometry.capsule_endpoints_and_zero_axis")
{
	P2World world;
	auto capsule = world.createDynamic(P2Capsule{ Line{ 1, 2, 3, 2 }, 0.5 }, { .density = 2 });
	CHECK(capsule.getPos() == Vec2(2, 2));
	CHECK(capsule.getMass() == Test::Approx((2.0 + Math::Pi * 0.25) * 2));
	CHECK(world.overlapPoint({ 0.55, 2 }).size() == 1);
	CHECK(world.overlapPoint({ 0.55, 2.45 }).isEmpty());
	capsule.setTransform({ 0, 0 }, 90_deg);
	CHECK(world.overlapPoint({ 0, 1.4 }).size() == 1);
	CHECK(world.overlapPoint({ 1, 0 }).isEmpty());
	const auto circle = world.createDynamic(P2Capsule{ Line{ 3, 4, 3, 4 }, 1 });
	CHECK(circle.getMass() == Test::Approx(Math::Pi));
	CHECK(circle.getInertia() == Test::Approx(Math::Pi * 0.5));
	CHECK_THROWS_AS(capsule.addShape(P2Capsule{ Line{ 0, 0, 1, 1 }, 0 }), Error);
	CHECK_THROWS_AS(capsule.addShape(P2Capsule{ Line{ 0, 0, 0.001, 0 }, 1 }), Error);
}

TEST_CASE("Physics2DGeometry.rounded_extents_and_limits")
{
	P2World world;
	for (const double radius : { 0.0, 0.25, 0.5, 1.0, 1.5 })
	{
		CAPTURE(radius);
		auto rect = world.createDynamic(RoundRect{ 1, 2, 4, 2, radius });
		CHECK(rect.getPos() == Vec2(3, 3));
		CHECK(rect.shape().numChildren() == 1);
		CHECK(world.overlapPoint({ 1.01, 2.01 }).isEmpty() == (0 < radius));
		CHECK(world.overlapPoint({ 4.99, 3 }).size() == 1);
		CHECK(world.overlapPoint({ 5.01, 3 }).isEmpty());
		CHECK(world.overlapPoint({ 3, 3.99 }).size() == 1);
		CHECK(world.overlapPoint({ 3, 4.01 }).isEmpty());
		if (radius >= 1)
		{
			CHECK(rect.getMass() == Test::Approx(4 + Math::Pi));
		}
		if (radius == 0)
		{
			CHECK(rect.getMass() == Test::Approx(8));
		}
	}
	const auto disk = world.createDynamic(RoundRect{ 1, 2, 2, 2, 1 });
	CHECK(disk.getMass() == Test::Approx(Math::Pi));
	CHECK(disk.getPos() == Vec2(2, 3));
	CHECK_THROWS_AS((void)world.createDynamic(RoundRect{ 0, 0, 2.004, 2, 1 }), Error);
	CHECK_THROWS_AS((void)world.createStatic(RoundRect{ 0, 0, 1, 0, 1 }), Error);
}

TEST_CASE("Physics2DGeometry.triangle_and_reflex_quad")
{
	P2World world;
	const auto triangle = world.createDynamic(Triangle{ { 0, 0 }, { 0, 3 }, { 3, 0 } });
	CHECK(triangle.getMass() == Test::Approx(4.5));
	CHECK(triangle.getPos() == Vec2(1, 1));
	const auto box = world.createKinematic(Quad{ { 4, 0 }, { 4, 2 }, { 6, 2 }, { 6, 0 } });
	CHECK(box.shape().numChildren() == 1);
	CHECK(box.getPos() == Vec2(5, 1));
	const Vec2 a{ 10, 0 }, b{ 13, 0 }, c{ 11, 1 }, d{ 10, 3 };
	for (const Quad& q : { Quad{ a, b, c, d }, Quad{ b, a, d, c } })
	{
		const auto dart = world.createDynamic(q);
		CHECK(dart.shape().numChildren() == 2);
		CHECK(dart.getMass() == Test::Approx(3));
		CHECK(dart.getLocalCenter().length() < 1e-5);
		CHECK(dart.getPos().distanceFrom(Vec2{ 10 + 5.0 / 6, 5.0 / 6 }) < 1e-5);
		CHECK(world.overlapPoint({ 11.25, 1.25 }).isEmpty());
		CHECK_FALSE(world.overlapPoint({ 10.2, 2 }).isEmpty());
	}
	CHECK_THROWS_AS((void)world.createStatic(Quad{ { 0, 0 }, { 3, 2 }, { 0, 2 }, { 2, 0 } }), Error);
	CHECK_THROWS_AS((void)world.createStatic(Triangle{ { 0, 0 }, { 1, 0 }, { 2, 0 } }), Error);
}

TEST_CASE("Physics2DGeometry.rotated_compound_fill_and_frame")
{
	P2World world;
	const auto body = world.createBody({ .angle = 90_deg }, {
		{ P2Capsule{ Line{ -0.5, 1, 0.5, 1 }, 0.25 } },
		{ RoundRect{ -0.875, -1.5, 1.75, 1, 0.375 } },
		{ Line{ 1.5, -0.5, 1.5, 0.5 } },
		{ P2Chain::OneSided({ { -1.5, -0.5 }, { -1.5, 0.5 } }) },
		{ Triangle{ { -0.4, -0.3 }, { 0.4, -0.3 }, { 0, 0.4 } } },
		{ Circle{ 0, 0, 2 }, { .isSensor = true } }
	});
	const RenderTexture texture{ Size{ 128, 128 }, Palette::Black };
	{
		const BasicCamera2D camera{ { 0, 0 }, 32 };
		const ScopedRenderTarget2D target{ texture };
		const ScopedViewport2D viewport{ none };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D transform{ camera.getMat3x2(texture.size()), Transformer2D::Target::SetCamera };
		body.draw(Palette::Red);
		body.drawFrame(0.1, Palette::White);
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
