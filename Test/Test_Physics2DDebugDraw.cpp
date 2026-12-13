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
	Image RenderDebug(const P2World& world, const BasicCamera2D& camera, const P2DebugDrawOptions& options)
	{
		const RenderTexture texture{ Size{ 128, 128 }, Palette::Black };
		{
			const ScopedRenderTarget2D target{ texture };
			const ScopedViewport2D viewport{ none };
			const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
			const Transformer2D transform{ camera.getMat3x2(texture.size()), Transformer2D::Target::SetCamera };
			world.drawDebug(options);
			Graphics2D::Flush();
		}
		Image image;
		REQUIRE(texture.readAsImage(image));
		return image;
	}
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
