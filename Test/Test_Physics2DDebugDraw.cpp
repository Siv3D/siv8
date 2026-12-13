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
	[[nodiscard]]
	Image Render(const BasicCamera2D& camera, const auto& draw)
	{
		const RenderTexture texture{ Size{ 128, 128 }, Palette::Black };
		{
			const ScopedRenderTarget2D target{ texture };
			const ScopedViewport2D viewport{ none };
			const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
			const Transformer2D transform{ camera.getMat3x2(texture.size()), Transformer2D::Target::SetCamera };
			draw();
			Graphics2D::Flush();
		}
		Image image;
		REQUIRE(texture.readAsImage(image));
		return image;
	}

	[[nodiscard]]
	Image RenderDebug(const P2World& world, const BasicCamera2D& camera, const P2DebugDrawOptions& options)
	{
		return Render(camera, [&] { world.drawDebug(options); });
	}
}

TEST_CASE("Physics2DDraw.individual_parts_and_sensor")
{
	P2World world;
	const Polygon frame{
		{ { -28, -20 }, { 28, -20 }, { 28, 20 }, { -28, 20 } },
		Array<Array<Vec2>>{ { { -14, -10 }, { -14, 10 }, { 14, 10 }, { 14, -10 } } }
	};
	auto body = world.createBody({ .angle = 90_deg }, frame)
		.addCircle({ 0, 44 }, 10).addCircleSensor({ 0, -44 }, 10);
	const auto sensor = body.shape(2);
	const BasicCamera2D camera{ { 0, 0 }, 1.0 };
	const auto solids = Render(camera, [&] { body.draw(Palette::Red).drawFrame(4, Palette::White); });
	const auto selected = Render(camera, [&]
	{
		body.shape(0).draw(Palette::Red).drawFrame(4, Palette::White);
		sensor.draw(Palette::Lime).drawFrame(4, Palette::White);
	});
	for (const Image* image : { &solids, &selected })
	{
		CHECK((*image)[64][64] == Palette::Black);
		CHECK((*image)[64][74] == Palette::White);
		CHECK((*image)[36][64] == Palette::White);
		CHECK((*image)[85][79] == Palette::Red); // No seam along the diagonal between convex pieces.
	}
	CHECK(solids[64][20] == Palette::Red);
	CHECK(selected[64][20] == Palette::Black);
	CHECK(solids[64][108] == Palette::Black);
	CHECK(selected[64][108] == Palette::Lime);
	CHECK(selected[64][118] == Palette::White);
	body.reset();
	CHECK_THROWS_AS(sensor.draw(), Error);
}

TEST_CASE("Physics2DDraw.wireframe_follows_offset_circle")
{
	P2World world;
	const auto body = world.createBody({ .angle = 90_deg }, Circle{ 0, 24, 20 })
		.addCircleSensor({ 0, -24 }, 20);
	const BasicCamera2D camera{ { 0, 0 }, 1.0 };
	const ColorF rim{ 1.0, 0.5 };
	const auto frame = Render(camera, [&] { body.drawFrame(4, rim); });
	const auto wire = Render(camera, [&] { body.drawWireframe(4, rim, Palette::Red); });
	const auto part = Render(camera, [&]
	{
		body.shape(0).drawWireframe(4, rim, Palette::Red);
		body.drawWireframe(0);
		body.shape(0).drawWireframe(-1);
	});
	CHECK(wire == part);
	CHECK(frame[74][40] == Palette::Black);
	CHECK(wire[74][40] == Palette::Red); // The local x-axis now points down from (40, 64).
	CHECK(wire[54][40] == Palette::Black);
	CHECK(wire[64][50] == Palette::Black);
	CHECK(wire[83][40].g > 0);
	CHECK(wire[83][40] == frame[83][40]); // The marker stops before the translucent rim.
	CHECK(wire[89][40] == Palette::Black);
	CHECK(wire[74][88] == Palette::Black);
}

TEST_CASE("Physics2DDraw.individual_joints")
{
	P2World world;
	const auto anchor = world.createBody({});
	const auto body = world.createDynamicCircle({ 42, 64 }, 10);
	const auto rod = world.createDistanceJoint(anchor, body, { 16, 22 }, { 96, 22 });
	const auto hidden = world.createPivotJoint(anchor, body, { 64, 42 });
	const auto pivot = world.createPivotJoint(anchor, body, { 108, 64 });
	const auto wheel = world.createWheelJoint(anchor, body, body.getPos(), { 1, 0 }).setLimits(-24, 24);
	const auto drag = world.createDragJoint(body, { 44, 104 }).setTarget({ 100, 104 });
	const auto image = Render(BasicCamera2D{ { 64, 64 }, 1.0 }, [&]
	{
		rod.draw(4, Palette::Red);
		hidden.draw(0);
		hidden.draw(-1);
		pivot.draw(Palette::White);
		wheel.draw(4, Palette::Lime);
		drag.draw(4, Palette::Blue);
	});
	CHECK(image[22][56] == Palette::Red);
	CHECK(image[42][64] == Palette::Black);
	CHECK(image[64][108] == Palette::White); // Coincident anchors still show a pin.
	CHECK(image[64][30] == Palette::Lime);
	CHECK(image[72][18] == Palette::Lime); // Both travel limits have end bars.
	CHECK(image[72][66] == Palette::Lime);
	CHECK(image[104][72] == Palette::Blue); // The drag target is visible before the next step.
}

TEST_CASE("Physics2DDebugDraw.visible_bounds_and_screen_width")
{
	P2World world;
	const auto box = world.createStaticRect(RectF{ 800, -100, 100, 200 });
	for (const double scale : { 0.16, 0.32 })
	{
		CAPTURE(scale);
		const auto image = RenderDebug(world, BasicCamera2D{ { 800, 0 }, scale }, { .lineWidth = 4 });
		CHECK(image[64][61] == Palette::Black);
		CHECK(image[64][62] != Palette::Black);
		CHECK(image[64][65] != Palette::Black);
		CHECK(image[64][66] == Palette::Black);
	}

	const BasicCamera2D camera{ { 800, 0 }, 0.32 };
	const auto included = RenderDebug(world, camera, { .bounds = RectF{ 825, 0, 50, 50 }, .lineWidth = 4 });
	CHECK(included[64][64] != Palette::Black); // The bounds select the whole shape.
	const auto excluded = RenderDebug(world, camera, { .bounds = RectF{ -100, -100, 200, 200 }, .lineWidth = 4 });
	CHECK(excluded[64][64] == Palette::Black);
}

TEST_CASE("Physics2DDebugDraw.polygon_child_edges")
{
	P2World world;
	const Polygon frame{
		{ { -100, -100 }, { 100, -100 }, { 100, 100 }, { -100, 100 } },
		Array<Array<Vec2>>{ { { -50, -50 }, { -50, 50 }, { 50, 50 }, { 50, -50 } } }
	};
	const auto body = world.createStaticPolygon(frame);
	const auto image = RenderDebug(world, BasicCamera2D{ { 0, 0 }, 0.32 }, { .lineWidth = 4 });
	CHECK(image[64][64] == Palette::Black);
	CHECK(image[32][64] != Palette::Black);
	CHECK(image[48][64] != Palette::Black);
	CHECK(image[40][64] == Palette::Black);
	CHECK(image[40][40] != Palette::Black); // Shared diagonal between two convex children.
}

TEST_CASE("Physics2DDebugDraw.slider_length_with_contact_normals")
{
	P2World world;
	const auto anchor = world.createBody({});
	auto box = world.createDynamicRect(RectF{ -175, -25, 50, 50 });
	const auto slider = world.createSliderJoint(anchor, box, box.getPos(), { 1, 0 });
	box.setPos({ 150, 0 });
	const BasicCamera2D camera{ { 0, 0 }, 0.32 };
	for (const bool normals : { false, true })
	{
		const auto image = RenderDebug(world, camera, { .drawShapes = false, .drawJoints = true,
			.drawContactNormals = normals, .lineWidth = 2, .normalLength = 10 });
		CHECK(image[64][64] != Palette::Black);
		CHECK(image[64][96] != Palette::Black);
		CHECK(image[68][64] == Palette::Black);
	}
}

TEST_CASE("Physics2DDebugDraw.rounded_boundaries")
{
	P2World world;
	const auto capsule = world.createStaticCapsule(P2Capsule{ Line{ -75, -75, 75, -75 }, 25 });
	const auto rect = world.createStaticRoundRect(RoundRect{ -100, 50, 200, 75, 25 });
	const auto image = RenderDebug(world, BasicCamera2D{ { 0, 0 }, 0.32 }, { .lineWidth = 3 });
	CHECK(image[32][64] != Palette::Black);
	CHECK(image[40][32] != Palette::Black);
	CHECK(image[40][64] == Palette::Black);
	CHECK(image[80][64] != Palette::Black);
	CHECK(image[80][32] == Palette::Black);
	CHECK(image[82][34] != Palette::Black);
}

TEST_CASE("Physics2DDebugDraw.contact_points_and_normals_without_events")
{
	P2World world;
	const auto floor = world.createStaticRect(RectF{ -200, 0, 400, 50 });
	const auto ball = world.createDynamicCircle(Circle{ 0, -50, 50 });
	world.step();
	world.step();
	for (const double scale : { 0.16, 0.64 })
	{
		CAPTURE(scale);
		const auto image = RenderDebug(world, BasicCamera2D{ { 0, 0 }, scale },
			{ .drawShapes = false, .drawContactNormals = true, .lineWidth = 2, .pointSize = 8, .normalLength = 20 });
		CHECK(image[64][66] != Palette::Black);
		CHECK(image[64][69] == Palette::Black);
		CHECK(((image[48][64] != Palette::Black) || (image[80][64] != Palette::Black)));
		CHECK(image[40][64] == Palette::Black);
		CHECK(image[88][64] == Palette::Black);
	}
}
