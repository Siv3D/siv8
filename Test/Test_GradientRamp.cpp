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
# include <cmath>
# include <limits>
# include <span>

namespace
{
	Image CaptureRamp(const Size size, const int64 expectedDraws, auto&& draw)
	{
		REQUIRE(System::Update());
		const RenderTexture output{ size, Palette::Black };
		REQUIRE(output);
		{
			const ScopedRenderTarget2D target{ output };
			const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
			const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
			const ScopedScissorRect2D scissor{ none };
			const ScopedColorMul2D mul{ Palette::White, ScopedColorMul2D::Target::Set };
			const ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
			const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };
			draw();
		}
		Image image;
		REQUIRE(output.readAsImage(image));
		REQUIRE(System::Update());
		CHECK(Profiler::GetFrameMetrics().drawCalls == expectedDraws);
		return image;
	}

	int32 ChannelError(const Color a, const Color b)
	{
		return Max(Max(Abs(int32(a.r) - b.r), Abs(int32(a.g) - b.g)),
			Max(Abs(int32(a.b) - b.b), Abs(int32(a.a) - b.a)));
	}

	// Compute the visible color with an alpha-weighted position, independently of the GPU stop format.
	ColorF SampleOKLab(const std::span<const ColorGradient::Stop> stops, const double position)
	{
		if (position <= stops.front().position)
		{
			return stops.front().color.premultiplied();
		}
		for (size_t i = 1; i < stops.size(); ++i)
		{
			const auto& right = stops[i];
			if (position <= right.position)
			{
				const auto& left = stops[i - 1];
				const double t = ((position - left.position) / (right.position - left.position));
				const double alpha = ((1 - t) * left.color.a + t * right.color.a);
				if (alpha == 0.0)
				{
					return ColorF{ 0.0, 0.0 };
				}
				return left.color.toOKLab().lerp(right.color.toOKLab(), (t * right.color.a / alpha))
					.withAlpha(alpha).toColorF().premultiplied();
			}
		}
		return stops.back().color.premultiplied();
	}
}

TEST_CASE("GradientRamp.invalid_stops")
{
	CHECK_THROWS_AS((GradientRamp{ std::span<const ColorGradient::Stop>{} }), Error);
	CHECK_THROWS_AS((GradientRamp{ std::span<const ColorGradient::Stop>{}, ColorInterpolation::OKLab }), Error);
	CHECK_THROWS_AS((GradientRamp{ { -0.1, Palette::Red } }), Error);
	CHECK_THROWS_AS((GradientRamp{ { std::nextafter(1.0, 2.0), Palette::Red } }), Error);
	CHECK_THROWS_AS((GradientRamp{ { std::numeric_limits<double>::quiet_NaN(), Palette::Red } }), Error);
	CHECK_THROWS_AS((GradientRamp{ { 0.7, Palette::Red }, { 0.5, Palette::Blue } }), Error);
	CHECK_THROWS_AS((GradientRamp{ { 0.5, Palette::Red }, { 0.5, Palette::Blue } }), Error);
	// Distinct doubles that coincide in the shader would cause a zero-width segment.
	CHECK_THROWS_AS((GradientRamp{ { 0.5, Palette::Red }, { std::nextafter(0.5, 1.0), Palette::Blue } }), Error);
	Array<ColorGradient::Stop> stops;
	for (size_t i = 0; i <= GradientRamp::MaxStops; ++i)
	{
		stops.push_back({ (static_cast<double>(i) / GradientRamp::MaxStops), Palette::White });
	}
	CHECK_THROWS_AS((GradientRamp{ std::span<const ColorGradient::Stop>{ stops } }), Error);
	CHECK_THROWS_AS((GradientRamp{ std::span<const ColorGradient::Stop>{ stops }, ColorInterpolation::OKLab }), Error);
	CHECK_THROWS_AS((GradientRamp{ { { 0.5, Palette::Red }, { std::nextafter(0.5, 1.0), Palette::Blue } },
		ColorInterpolation::OKLab }), Error);
}

TEST_CASE("GradientRamp.mixed_placements_share_a_draw")
{
	Array<ColorGradient::Stop> stops{
		{ 0.125, ColorF{ 1, 0, 0, 0.75 } }, { 0.375, ColorF{ 0, 1, 0, 0 } },
		{ 0.5, ColorF{ 0, 0, 1, 0.5 } }, { 0.875, ColorF{ 1, 1, 0, 1 } },
	};
	const GradientRamp ramp{ std::span<const ColorGradient::Stop>{ stops } };
	const GradientRamp copy = ramp;
	// ColorGradient interpolates straight components. Give it PMA stops as the CPU oracle.
	for (auto& stop : stops)
	{
		stop.color = stop.color.premultiplied();
	}
	const ColorGradient reference{ std::move(stops) };
	const ColorF mul{ 0.75, 0.5, 0.625, 0.75 }, add{ 0.125, 0.25, 0.0625 };
	const Polygon half{ { Vec2{ 0, 0 }, Vec2{ 16, 0 }, Vec2{ 16, 32 }, Vec2{ 0, 32 } } };
	const Image image = CaptureRamp({ 200, 68 }, 1, [&]
	{
		const ScopedColorMul2D colorMul{ mul };
		const ScopedColorAdd2D colorAdd{ add };
		const Transformer2D camera{ Mat3x2::Translate(4, 2), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Scale(3, 1) };
		const auto diagonal = ramp.linear({ 8.5, 8.5 }, { 24.5, 24.5 });
		Rect{ 0, 0, 16, 32 }.draw(diagonal);
		half.draw(Vec2{ 16, 0 }, diagonal);
		Polygon{}.draw(GradientRamp{ { 0, Palette::Black } }.radial({ 0, 0 }, 16));
		RectF{ 32, 0, 32, 32 }.draw(copy.radial({ 48.5, 16.5 }, 16));
		Rect{ 0, 32, 32, 32 }.draw(copy.linear({ 12, 40 }, { 12, 40 }));
		Rect{ 32, 32, 32, 32 }.draw(ramp.radial({ 48.5, 48.5 }, 0));
	});
	int32 error = 0;
	for (int32 y = 0; y < 64; ++y)
	{
		for (int32 x = 0; x < 64; ++x)
		{
			const double t = ((x < 32) ? ((x + y - 16) / 32.0) : (std::hypot(x - 48, y - 16) / 16));
			const ColorF pma = (reference((y < 32) ? t : 1.0) * mul.premultiplied());
			const Color expected = (pma + add * pma.a).toColor();
			error = Max(error, ChannelError(image[y + 2][x * 3 + 5], expected));
		}
	}
	CHECK(error <= 1);
}

TEST_CASE("GradientRamp.OKLab_alpha_and_tint")
{
	const ColorGradient::Stop stops[]{
		{ 0.125, ColorF{ 0.8, 0.2, 0.1, 0.25 } }, { 0.375, ColorF{ 0.05, 0.6, 0.85, 0.75 } },
		{ 0.5, ColorF{ 1, 1, 0, 0 } }, { 0.625, ColorF{ 0, 0, 1, 0 } }, { 0.875, Palette::Red },
	};
	const GradientRamp ramp{ stops, ColorInterpolation::OKLab };
	const ColorF mul{ 0.625, 0.75, 0.5, 0.75 }, add{ 0.125, 0.0625, 0.25 };
	const Image image = CaptureRamp({ 128, 64 }, 1, [&]
	{
		const ScopedColorMul2D colorMul{ mul };
		const ScopedColorAdd2D colorAdd{ add };
		Rect{ 0, 0, 64, 32 }.draw(ramp.linear({ 0.5, 0 }, { 64.5, 0 }));
		Rect{ 64, 0, 64, 64 }.draw(ramp.radial({ 96.5, 32.5 }, 32));
		Rect{ 0, 32, 32, 32 }.draw(ramp.linear({ 8, 4 }, { 8, 4 }));
		Rect{ 32, 32, 32, 32 }.draw(ramp.radial({ 40, 40 }, 0));
	});
	int32 maxError = 0;
	for (int32 y = 0; y < image.height(); ++y)
	{
		for (int32 x = 0; x < image.width(); ++x)
		{
			const double t = ((x >= 64) ? (std::hypot(x - 96, y - 32) / 32) : ((y < 32) ? (x / 64.0) : 1.0));
			const ColorF pma = (SampleOKLab(stops, t) * mul.premultiplied());
			const Color expected = (pma + add * pma.a).toColor();
			maxError = Max(maxError, ChannelError(image[y][x], expected));
		}
	}
	CHECK(maxError <= 1);
	CHECK(image[8][36] == Color{ 0, 0 });
}

TEST_CASE("GradientRamp.OKLab_switching_and_single_stop")
{
	const ColorGradient::Stop stops[]{ { 0, Palette::Lime }, { 1, Palette::Blue } };
	const GradientRamp rgb{ stops, ColorInterpolation::RGB };
	const GradientRamp lab{ stops, ColorInterpolation::OKLab };
	const ColorF solid{ 0.04, 0.03, 0.7, 0.5 };
	const GradientRamp single{ { { 0.375, solid } }, ColorInterpolation::OKLab };
	const Vec2 start{ 0.5, 0 }, end{ 128.5, 0 };
	const Image image = CaptureRamp({ 129, 16 }, 4, [&]
	{
		Rect{ 0, 0, 129, 4 }.draw(rgb.linear(start, end));
		Rect{ 0, 4, 129, 4 }.draw(lab.linear(start, end));
		Rect{ 0, 8, 129, 4 }.draw(rgb.linear(start, end));
		Rect{ 0, 12, 129, 4 }.draw(single.linear(start, end));
	});
	// The OKLab midpoint has negative linear red. Clip before sRGB encoding.
	CHECK(ChannelError(image[6][64], Color{ 0, 170, 191 }) <= 1);
	for (int32 x = 0; x < image.width(); ++x)
	{
		CAPTURE(x);
		const double t = (x / 128.0);
		const Color expected = stops[0].color.lerp(stops[1].color, t).toColor();
		CHECK(ChannelError(image[2][x], expected) <= 1);
		CHECK(ChannelError(image[6][x], SampleOKLab(stops, t).toColor()) <= 1);
		CHECK(ChannelError(image[10][x], expected) <= 1);
		CHECK(ChannelError(image[14][x], solid.premultiplied().toColor()) <= 1);
	}
}

TEST_CASE("GradientRamp.exact_stop_positions_and_full_capacity")
{
	constexpr int32 count = static_cast<int32>(GradientRamp::MaxStops);
	Array<ColorGradient::Stop> stops;
	for (int32 i = 0; i < count; ++i)
	{
		stops.push_back({ (static_cast<double>(i) / count), ((i % 2) ? Palette::Magenta : Palette::Lime) });
	}
	for (const auto mode : { ColorInterpolation::RGB, ColorInterpolation::OKLab })
	{
		const GradientRamp full{ std::span<const ColorGradient::Stop>{ stops }, mode };
		const GradientRamp narrow{ { { 0.499, Palette::Black }, { 0.5, Palette::White }, { 0.501, Palette::Black } }, mode };
		const Image image = CaptureRamp({ count + 4, 8 }, 2, [&]
		{
			Rect{ 0, 0, count + 4, 4 }.draw(full.linear({ 0.5, 0 }, { count + 0.5, 0 }));
			Rect{ 0, 4, count + 4, 4 }.draw(narrow.linear({ 0.5, 0 }, { 128.5, 0 }));
		});
		for (int32 x = 0; x < image.width(); ++x)
		{
			CAPTURE(mode, x);
			CHECK(ChannelError(image[2][x], stops[Min(x, count - 1)].color.toColor()) <= 1);
			CHECK(ChannelError(image[6][x], ((x == 64) ? Palette::White : Palette::Black)) <= 1);
		}
	}
}

TEST_CASE("GradientRamp.perspective_matches_two_color_patterns")
{
	const auto transform = Mat3x3::TryHomography(RectF{ 0, 0, 192, 96 }.asQuad(), Quad{ 12, 4, 180, 19, 206, 128, 2, 109 });
	REQUIRE(transform);
	const ColorF first{ 1, 0.125, 0, 0.75 }, last{ 0, 0.375, 0.75, 0.5 };
	const GradientRamp ramp{ { 0, first }, { 1, last } };
	const Vec2 start{ 84, 80 }, end{ 8, 12 }, center{ 144, 48 };
	const auto render = [&](const auto& linear, const auto& radial, const int64 draws)
	{
		return CaptureRamp({ 216, 136 }, draws, [&]
		{
			const ScopedQuadWarp2D warp{ *transform };
			const ScopedColorMul2D tint{ ColorF{ 0.75, 0.5, 0.625, 0.75 } };
			Triangle{ 4, 4, 44, 4, 24, 44 }.draw(linear);
			RectF{ 52, 4, 40, 40 }.rounded(8).drawFrame(5, linear);
			LineString{ Vec2{ 6, 57 }, Vec2{ 22, 88 }, Vec2{ 42, 63 } }.draw(LineCap::Round, 7, linear);
			Ellipse{ 72, 72, 18, 12 }.drawRotated(30_deg, linear);
			Quad{ 100, 4, 140, 4, 140, 44, 100, 44 }.drawFrame(4, radial, JoinStyle::Round);
			Circle{ 168, 24, 16 }.drawArc(LineCap::Round, 15_deg, 270_deg, 6, 3, radial);
			SuperEllipse{ 120, 72, 18, 17, 4 }.draw(radial);
			Shape2D::Star(18, Vec2{ 168, 72 }).drawWireframe(3, radial);
		});
	};
	const Image expected = render(Pattern::LinearGradient{ start, end, first, last },
		Pattern::RadialGradient{ center, 52, first, last }, 2);
	const Image actual = render(ramp.linear(start, end), ramp.radial(center, 52), 1);
	int32 error = 0;
	for (int32 y = 0; y < actual.height(); ++y)
	{
		for (int32 x = 0; x < actual.width(); ++x)
		{
			error = Max(error, ChannelError(actual[y][x], expected[y][x]));
		}
	}
	CHECK(error <= 1);
}

TEST_CASE("GradientRamp.brush_copy_and_reassignment")
{
	const Vec2 start{ 0, 1.5 }, end{ 0, 5.5 };
	PatternParameters parameters = Pattern::LinearGradient{ start, end, Palette::Red, Palette::Blue };
	Brush2D brush = parameters;
	parameters.primaryColor = ColorF{ Palette::Lime }.toFloat4();

	const Image image = CaptureRamp({ 32, 8 }, 4, [&]
	{
		const auto draw = [](const int32 x, const Brush2D& fill) { Rect{ x, 0, 8, 8 }.draw(fill); };
		draw(0, brush);
		brush = GradientRamp{ { 0, Palette::Blue }, { 0.5, Palette::White }, { 1, Palette::Red } }.linear(start, end);
		const Brush2D copy = brush;
		draw(8, brush);
		brush = parameters;
		draw(16, brush);
		draw(24, copy);
	});

	// Reassignments leave both the recorded draws and the independent copy intact.
	CHECK(image[0][4] == Palette::Red);
	CHECK(image[0][20] == Palette::Lime);
	for (const int32 x : { 12, 28 })
	{
		CHECK(image[0][x] == Palette::Blue);
		CHECK(image[3][x] == Palette::White);
		CHECK(image[7][x] == Palette::Red);
	}
}

TEST_CASE("GradientRamp.placement_lifetime_order_and_flush")
{
	// The placement outlives its ramp. The middle ramp is gone by the time commands execute.
	const auto red = GradientRamp{ { 0.5, ColorF{ 1, 0, 0, 0.5 } } }.linear({ 0, 0 }, { 16, 0 });
	const Image image = CaptureRamp({ 24, 8 }, 4, [&]
	{
		const ScopedRenderStates2D blend{ BlendState::Default2D };
		Rect{ 0, 0, 16, 8 }.draw(red);
		Rect{ 4, 0, 12, 8 }.draw(GradientRamp{ { 0, ColorF{ 0, 0, 1, 0.5 } } }.radial({ 10, 4 }, 4));
		Rect{ 8, 0, 8, 8 }.draw(red);
		Graphics2D::Flush();
		Circle{ 20, 4, 4 }.draw(red);
	});
	CHECK(ChannelError(image[4][2], ColorF{ 0.5, 0, 0 }.toColor()) <= 1);
	CHECK(ChannelError(image[4][6], ColorF{ 0.25, 0, 0.5 }.toColor()) <= 1);
	CHECK(ChannelError(image[4][10], ColorF{ 0.625, 0, 0.25 }.toColor()) <= 1);
	CHECK(image[4][20] == image[4][2]);
}

TEST_CASE("GradientRamp.restores_custom_shaders_and_slot_two")
{
	const VertexShader vs = HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", U"VS_Offset" }
		| MSL{ U"example/shader/msl/constant_buffer.metal", U"VS_Offset" };
	const PixelShader ps = HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", U"PS_TintShape" }
		| MSL{ U"example/shader/msl/constant_buffer.metal", U"PS_TintShape" };
	REQUIRE(vs);
	REQUIRE(ps);
	const GradientRamp ramp{ { 0, Palette::Lime }, { 1, Palette::Blue } };
	const GradientRamp lab{ { { 0, Palette::Red }, { 1, Palette::Lime } }, ColorInterpolation::OKLab };
	const Mesh2D mesh = Mesh2D::Grid(SizeF{ 8, 8 }, { 1, 1 });
	const RectF map{ 0, 0, 8, 8 };
	const Image image = CaptureRamp({ 56, 8 }, 6, [&]
	{
		const ScopedVSConstantBuffer2D offset{ 2, ConstantBuffer<Float4>{ Float4{ 4, 0, 0, 0 } } };
		const ScopedPSConstantBuffer2D tint{ 2, ConstantBuffer<Float4>{ Float4{ 1, 0, 0, 1 } } };
		const ScopedCustomShader2D shader{ vs, ps };
		Rect{ 0, 0, 4, 8 }.draw();
		Rect{ 8, 0, 8, 8 }.draw(ramp.linear({ 8.5, 0 }, { 12.5, 0 }));
		Rect{ 16, 0, 8, 8 }.draw(ramp.radial({ 16.5, 4.5 }, 4));
		mesh.draw({ 24, 0 }, ramp.linear({ 0.5, 0 }, { 4.5, 0 }), map);
		mesh.draw({ 32, 0 }, ramp.radial({ 0.5, 4.5 }, 4), map);
		Rect{ 40, 0, 8, 8 }.draw(lab.linear({ 40.5, 0 }, { 44.5, 0 }));
		Rect{ 48, 0, 4, 8 }.draw();
	});
	CHECK(image[4][2] == Palette::Black);
	CHECK(image[4][6] == Palette::Red);
	CHECK(image[4][8] == Palette::Lime);
	CHECK(image[4][14] == Palette::Blue);
	CHECK(image[4][16] == Palette::Lime);
	CHECK(image[4][22] == Palette::Blue);
	CHECK(image[4][24] == Palette::Lime);
	CHECK(image[4][30] == Palette::Blue);
	CHECK(image[4][32] == Palette::Lime);
	CHECK(image[4][38] == Palette::Blue);
	CHECK(ChannelError(image[4][42], Color{ 208, 168, 0 }) <= 1);
	CHECK(image[4][50] == Palette::Black);
	CHECK(image[4][54] == Palette::Red);
}
