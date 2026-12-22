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
# include <iostream>

namespace
{
	struct CapturedPipelineDraw
	{
		Image image;
		FrameMetrics metrics;
	};

	template <class Draw>
	CapturedPipelineDraw CapturePipelineDraw(Draw&& draw)
	{
		draw();
		ScreenCapture::RequestCurrentFrame();
		REQUIRE(System::Update());
		REQUIRE(ScreenCapture::HasNewFrame());
		return { ScreenCapture::GetFrame(), Profiler::GetFrameMetrics() };
	}

	struct PipelineSceneScope
	{
		ColorF background = Scene::GetBackground();
		Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		ScopedColorMul2D colorMul{ Palette::White, ScopedColorMul2D::Target::Set };
		ScopedColorAdd2D colorAdd{ 0.0, ScopedColorAdd2D::Target::Set };
		ScopedRenderStates2D blend{ BlendState::Default2D };

		PipelineSceneScope()
		{
			Scene::SetBackground(Palette::Black);
		}

		~PipelineSceneScope()
		{
			Scene::SetBackground(background);
		}
	};
}

TEST_CASE("Renderer2D.pipeline_texture_constants")
{
	const PipelineSceneScope scope;
	const Texture red{ Image{ 2, 2, Palette::Red } };
	const Texture blue{ Image{ 2, 2, Palette::Blue } };
	REQUIRE(red);
	REQUIRE(blue);
	REQUIRE(System::Update());
	const auto draw = [&](const bool useStates)
	{
		for (int32 i = 0; i < 64; ++i)
		{
			const int32 x = (20 + (i % 8) * 24), y = (20 + (i / 8) * 24);
			const ColorF mul = ((i % 3) ? Palette::White : Palette::Yellow);
			const ColorF add = ((i % 4) ? Palette::Black : Palette::Green);
			if (useStates)
			{
				const Transformer2D transform{ Mat3x2::Translate(x, y) };
				const ScopedColorMul2D colorMul{ mul };
				const ScopedColorAdd2D colorAdd{ add };
				((i % 2) ? blue : red).resized(20, 20).draw();
			}
			else
			{
				ColorF color = (((i % 2) ? ColorF{ Palette::Blue } : ColorF{ Palette::Red }) * mul);
				color.r += add.r;
				color.g += add.g;
				color.b += add.b;
				RectF{ x, y, 20, 20 }.draw(color);
			}
		}
	};
	const auto reference = CapturePipelineDraw([&] { draw(false); });
	REQUIRE(reference.image.width() >= 208);
	REQUIRE(reference.image.height() >= 208);
	// 各フレームの最初の Draw と、triple-buffer 再利用後も同じ結果になることを確認する。
	for (int32 frame = 0; frame < 4; ++frame)
	{
		const auto actual = CapturePipelineDraw([&] { draw(true); });
		CHECK((actual.image == reference.image));
		CHECK(actual.metrics.drawCalls == 64);
		CHECK(actual.metrics.triangleCount == 128);
	}
}

TEST_CASE("Renderer2D.pipeline_rect_and_texture_corner_colors")
{
	const PipelineSceneScope scope;
	const auto config = Scene::GetConfig();
	const ScopeExit restore{ [&] { Scene::Configure(config); } };
	Scene::Configure(SceneConfig::Fixed({ 16, 16 }));
	const Texture white{ Image{ 16, 16, Palette::White } };
	REQUIRE(white);
	REQUIRE(System::Update());

	const std::array<ColorF, 4> colors{ Palette::Red, Palette::Lime, Palette::Blue, Palette::White };
	const Rect bounds{ 16, 16 };
	const Quad quad = bounds.asQuad();
	const auto rect = CapturePipelineDraw([&] { bounds.draw(colors); });
	const auto quadDraw = CapturePipelineDraw([&] { quad.draw(colors[0], colors[1], colors[2], colors[3]); });
	const auto triangles = CapturePipelineDraw([&]
	{
		// Match the top-right to bottom-left diagonal used for rectangle interpolation.
		Triangle{ quad.p0, quad.p1, quad.p3 }.draw(colors[0], colors[1], colors[3]);
		Triangle{ quad.p3, quad.p1, quad.p2 }.draw(colors[3], colors[1], colors[2]);
	});
	const auto textured = CapturePipelineDraw([&] { white.draw(colors[0], colors[1], colors[2], colors[3]); });
	REQUIRE(rect.image.size() == Size{ 16, 16 });
	for (const auto* draw : { &rect, &quadDraw, &triangles, &textured })
	{
		CHECK(draw->metrics.drawCalls == 1);
		CHECK(draw->metrics.triangleCount == 2);
	}
	CHECK(quadDraw.image == rect.image);
	CHECK(triangles.image == rect.image);
	CHECK(textured.image == rect.image);

	// The pixel center is half a pixel from each edge. At most 1/16 of the color comes from other corners.
	const Point corners[] = { { 0, 0 }, { 15, 0 }, { 15, 15 }, { 0, 15 } };
	for (size_t i = 0; i < colors.size(); ++i)
	{
		CAPTURE(i);
		const Color actual = rect.image[corners[i]];
		const Color expected = colors[i].toColor();
		CHECK(Abs(actual.r - expected.r) <= 16);
		CHECK(Abs(actual.g - expected.g) <= 16);
		CHECK(Abs(actual.b - expected.b) <= 16);
	}
}

TEST_CASE("Renderer2D.pipeline_polygon_and_mesh_offsets")
{
	const PipelineSceneScope scope;
	const auto config = Scene::GetConfig();
	const ScopeExit restore{ [&] { Scene::Configure(config); } };
	Scene::Configure(SceneConfig::Fixed({ 48, 32 }));
	const RectF source{ 0, 0, 16, 8 };
	const Polygon polygon = source.asPolygon();
	const Mesh2D mesh = Mesh2D::Grid(source, Size{ 1, 1 });
	const Texture blue{ Image{ 2, 2, Palette::Blue } };
	REQUIRE(blue);
	REQUIRE(System::Update());

	const auto reference = CapturePipelineDraw([]
	{
		Rect{ 8, 8, 8, 16 }.draw(Palette::Red);
		Rect{ 12, 10, 16, 8 }.draw();
		Rect{ 24, 14, 16, 8 }.draw(Palette::Blue);
	});
	const auto actual = CapturePipelineDraw([&]
	{
		// Rotate a quarter turn about the origin, then translate. The overlaps check draw order.
		polygon.drawTransformed(1.0, 0.0, Vec2{ 16, 8 }, Palette::Red);
		mesh.draw(Vec2{ 12, 10 });
		mesh.draw(Vec2{ 24, 14 }, blue);
	});
	CHECK(actual.image == reference.image);
	CHECK(actual.metrics.drawCalls == 2);
	CHECK(actual.metrics.triangleCount == 6);
}

TEST_CASE("Renderer2D.pipeline_styled_stroke_batches")
{
	const PipelineSceneScope scope;
	const auto config = Scene::GetConfig();
	const ScopeExit restore{ [&] { Scene::Configure(config); } };
	Scene::Configure(SceneConfig::Fixed({ 160, 96 }));
	REQUIRE(System::Update());

	const auto draw = [](const bool flush)
	{
		// A fitted line uses its own shader pair.
		Line{ 8, 8, 151, 8 }.draw(LineStyle::RoundDot, 6);
		if (flush) Graphics2D::Flush();

		// The clipped line and the dots generated along each contour share the round-dot shader.
		Line{ 8, 20, 151, 20 }.draw(LineStyle::RoundDotFlat, 6);
		if (flush) Graphics2D::Flush();
		LineString{ { 8, 32 }, { 80, 40 }, { 151, 32 } }.draw(LineStyle::RoundDot, 6);
		if (flush) Graphics2D::Flush();
		Circle{ 22, 68, 16 }.drawArc(LineStyle::RoundDot, 0, 270_deg, 3, 3);
		if (flush) Graphics2D::Flush();
		RoundRect{ 46, 52, 28, 32, 8 }.drawFrame(LineStyle::RoundDot, 6);
		if (flush) Graphics2D::Flush();

		// Dashed arcs and frames already contain the gaps in their geometry.
		Circle{ 98, 68, 16 }.drawArc(LineStyle::Dashed, 0, 270_deg, 3, 3);
		if (flush) Graphics2D::Flush();
		RoundRect{ 122, 52, 28, 32, 8 }.drawFrame(LineStyle::Dashed, 6);
	};

	const auto separate = CapturePipelineDraw([&] { draw(true); });
	const auto batched = CapturePipelineDraw([&] { draw(false); });
	CHECK(separate.metrics.drawCalls == 7);
	CHECK(batched.metrics.drawCalls == 3);
	CHECK(batched.metrics.triangleCount == separate.metrics.triangleCount);
	CHECK(batched.image == separate.image);
}

TEST_CASE("Renderer2D.pipeline_state_cancellation")
{
	const PipelineSceneScope scope;
	const auto config = Scene::GetConfig();
	const ScopeExit restore{ [&] { Scene::Configure(config); } };
	Scene::Configure(SceneConfig::Fixed({ 32, 8 }));
	const ScopedRenderStates2D nearest{ SamplerState::ClampNearest };
	Image pixels{ 2, 1, Palette::Red };
	pixels[0][1] = Palette::Lime;
	const Texture texture{ pixels };
	REQUIRE(texture);
	const auto tile = texture.resized(8, 8);
	REQUIRE(System::Update());

	const auto overlay = [&](const bool draw)
	{
		const Transformer2D shift{ Mat3x2::Translate(4, 0) };
		const ScopedColorMul2D mul{ Palette::Cyan };
		const ScopedColorAdd2D add{ Palette::Blue };
		const ScopedRenderStates2D states{ BlendState::Additive, SamplerState::ClampLinear };
		if (draw) { tile.draw(); }
	};
	const auto capture = [&](const bool cancel, const bool flush)
	{
		return CapturePipelineDraw([&]
		{
			tile.draw();
			if (cancel) { overlay(false); }
			if (flush) { Graphics2D::Flush(); }
			tile.draw(8, 0);
			overlay(true);
			tile.draw(11, 0); // Overwrite the last column of the additive overlay.
		});
	};

	const auto reference = capture(false, false);
	CHECK(reference.metrics.drawCalls == 3);
	CHECK(reference.metrics.triangleCount == 8);
	REQUIRE(reference.image.size() == Size{ 32, 8 });
	const auto* row = reference.image[4];
	CHECK(row[3] == Palette::Red);
	CHECK(row[4] == Palette::Cyan);
	CHECK(row[8].r == 255);
	CHECK(InRange(row[8].g, uint8{ 155 }, uint8{ 164 })); // Linear sample at 5/8 between texels.
	CHECK(row[8].b == 255);
	CHECK(row[10] == Palette::White);
	CHECK(row[11] == Palette::Red);
	CHECK(row[14] == Palette::Red);
	CHECK(row[15] == Palette::Lime);

	for (const bool flush : { false, true })
	{
		CAPTURE(flush);
		const auto actual = capture(true, flush);
		CHECK(actual.image == reference.image);
		CHECK(actual.metrics.drawCalls == (flush ? 4 : 3));
		CHECK(actual.metrics.triangleCount == 8);
	}
}

# if SIV3D_PLATFORM(MACOS)

TEST_CASE("Renderer2D.pipeline_shader_blend_restore")
{
	const PipelineSceneScope scope;
	const std::string source = R"(
#include <metal_stdlib>
using namespace metal;
struct Vertex { float2 pos; float2 uv; float4 color; };
struct VSConstants { float3x4 transform; float4 colorMul; };
struct Varying { float4 position [[position]]; float4 colorPMA; float2 uv; };
vertex Varying Shift(uint id [[vertex_id]], constant Vertex* vertices [[buffer(0)]],
                    constant VSConstants& c [[buffer(1)]])
{
    const float2 pos = vertices[id].pos + float2(20, 0);
    Varying result;
    result.position = (c.transform * float3(pos, 1));
    result.colorPMA = vertices[id].color * c.colorMul;
    result.colorPMA.rgb *= result.colorPMA.a;
    result.uv = vertices[id].uv;
    return result;
}
fragment float4 Green(Varying input [[stage_in]]) { return float4(0, 1, 0, 1); }
)";
	const VertexShader vs = VertexShader::MSL(source, U"Shift");
	const PixelShader ps = PixelShader::MSL(source, U"Green");
	REQUIRE(vs);
	REQUIRE(ps);
	REQUIRE(System::Update());
	const auto reference = CapturePipelineDraw([]
	{
		RectF{ 20, 20, 20, 20 }.draw(Palette::Red);
		RectF{ 80, 20, 20, 20 }.draw(Palette::Red);
		RectF{ 120, 20, 20, 20 }.draw(Palette::Red);
		RectF{ 20, 60, 20, 20 }.draw(Palette::Lime);
		RectF{ 60, 60, 20, 20 }.draw(Palette::Red);
		RectF{ 20, 100, 20, 20 }.draw(Palette::Lime);
		RectF{ 60, 100, 20, 20 }.draw(Palette::Red);
		RectF{ 100, 100, 20, 20 }.draw(Color{ 255, 128, 0 });
		RectF{ 120, 100, 20, 20 }.draw(Palette::Blue);
	});
	REQUIRE(reference.image.width() >= 140);
	REQUIRE(reference.image.height() >= 120);
	for (int32 frame = 0; frame < 4; ++frame)
	{
		const auto actual = CapturePipelineDraw([&]
		{
			RectF{ 20, 20, 20, 20 }.draw(Palette::Red);
			{
				const ScopedCustomShader2D shader{ vs };
				RectF{ 60, 20, 20, 20 }.draw(Palette::Red);
			}
			RectF{ 120, 20, 20, 20 }.draw(Palette::Red);
			{
				const ScopedCustomShader2D shader{ ps };
				RectF{ 20, 60, 20, 20 }.draw(Palette::Red);
			}
			RectF{ 60, 60, 20, 20 }.draw(Palette::Red);
			{
				const ScopedCustomShader2D shader{ vs, ps };
				RectF{ 0, 100, 20, 20 }.draw(Palette::Red);
			}
			RectF{ 60, 100, 20, 20 }.draw(Palette::Red);
			RectF{ 100, 100, 40, 20 }.draw(Palette::Red);
			{
				const ScopedRenderStates2D blend{ BlendState::Additive };
				RectF{ 100, 100, 40, 20 }.draw(Palette::Green);
			}
			// 加算結果を左半分に残し、右半分では通常のブレンドへの復帰を確認する。
			RectF{ 120, 100, 20, 20 }.draw(Palette::Blue);
		});
		CHECK((actual.image == reference.image));
		CHECK(actual.metrics.drawCalls == 9);
		CHECK(actual.metrics.triangleCount == 20);
	}
}

# endif

TEST_CASE("Renderer2D.pipeline_cpu_benchmark", "[.benchmark]")
{
	const PipelineSceneScope scope;
	const Texture texture{ Image{ 2, 2, Palette::White } };
	REQUIRE(texture);
	constexpr int32 DrawCount = 4096;
	constexpr int32 WarmupFrames = 60;
	constexpr int32 SampleFrames = 240;
	for (const bool changePipeline : { false, true })
	{
		Array<int64> times;
		times.reserve(SampleFrames);
		REQUIRE(System::Update());
		for (int32 frame = 0; frame < (WarmupFrames + SampleFrames); ++frame)
		{
			for (int32 i = 0; i < DrawCount; ++i)
			{
				const ScopedColorMul2D color{ (i % 2) ? Palette::Red : Palette::Blue };
				const ScopedRenderStates2D blend{ (changePipeline && (i % 2)) ? BlendState::Additive : BlendState::Default2D };
				texture.draw(-10, -10);
			}
			REQUIRE(System::Update());
			const auto metrics = Profiler::GetFrameMetrics();
			REQUIRE(metrics.drawCalls == DrawCount);
			REQUIRE(metrics.triangleCount == (DrawCount * 2));
			if (frame >= WarmupFrames)
			{
				times.push_back(metrics.engineEndTimeUs);
			}
		}
		times.sort();
		std::cout << "Pipeline benchmark: changePipeline=" << changePipeline
			<< ", draws=" << DrawCount << ", samples=" << SampleFrames
			<< ", engineEnd median us=" << times[SampleFrames / 2]
			<< ", p10=" << times[SampleFrames / 10] << ", p90=" << times[SampleFrames * 9 / 10] << '\n';
	}
}
