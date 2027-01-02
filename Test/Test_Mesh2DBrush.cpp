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
# include "ImageDrawingTestHelper.hpp"
# include <cmath>
# include <initializer_list>

namespace
{
	static_assert(requires(const Mesh2D& mesh, const Texture& texture, const Brush2D& brush, const GradientRamp& ramp)
	{
		mesh.draw();
		mesh.draw({ 4, 8 });
		mesh.draw(texture);
		mesh.draw({ 4, 8 }, texture);
		mesh.draw(brush);
		mesh.draw({ 4, 8 }, Pattern::Stripe{});
		mesh.draw(brush, { 0, 0, 32, 16 });
		mesh.draw({ 4, 8 }, ramp.radial({ 8, 4 }, 4), { 0, 0, 32, 16 });
	});

	Image RenderMesh(const Size size, auto&& draw)
	{
		const RenderTexture output{ size, Palette::Black };
		REQUIRE(output);
		{
			const ScopedRenderTarget2D target{ output };
			const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
			const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
			const ScopedScissorRect2D scissor{ none };
			const ScopedColorMul2D mul{ Palette::White, ScopedColorMul2D::Target::Set };
			const ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
			const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D, SamplerState::ClampNearest };
			draw();
		}
		Image image;
		REQUIRE(output.readAsImage(image));
		return image;
	}
}

TEST_CASE("Mesh2DBrush.flat_mesh_matches_shape_in_both_spaces")
{
	const RectF area{ 6, 3, 32, 16 };
	Mesh2D mesh = Mesh2D::Grid(area.size, { 4, 2 });
	mesh.setColor(ColorF{ 0, 0 });
	// The map below brings U in [-0.5, 1.5] back to the same interval as the reference rectangle.
	mesh.transformUV(Mat3x2::Scale(2, 1).translated(-0.5, 0));
	const ColorGradient::Stop stops[]{ { 0, Palette::Red }, { 0.375, Palette::Lime }, { 1, Palette::Blue } };
	const GradientRamp ramp{ stops };
	const GradientRamp lab{ stops, ColorInterpolation::OKLab };
	const Brush2D brushes[]{
		Pattern::Grid{ Palette::Blue, Palette::White, 8, 0.5, 30_deg },
		Pattern::Halftone{ Palette::Red, Palette::Blue, 8, 0.5, 3, 0, { 1, 0 }, { 6, 3 }, { 38, 19 } },
		Pattern::LinearGradient{ { 8, 7 }, { 28, 15 }, Palette::Blue, Palette::Yellow },
		Pattern::RadialGradient{ { 16, 12 }, 12, Palette::Red, Palette::Lime },
		ramp.linear({ 8, 7 }, { 28, 15 }),
		ramp.radial({ 16, 12 }, 12),
		lab.linear({ 8, 7 }, { 28, 15 }),
		lab.radial({ 16, 12 }, 12),
	};

	const auto render = [&](auto draw)
	{
		return RenderMesh({ 40, (20 * static_cast<int32>(std::size(brushes))) }, [&]
		{
			const ScopedColorMul2D tint{ ColorF{ 0.75, 0.5, 1, 0.75 } };
			const ScopedColorAdd2D add{ ColorF{ 0, 0.125, 0 } };
			int32 y = 0;
			for (const auto& brush : brushes)
			{
				const Transformer2D transform{ Mat3x2::Translate(0, y) };
				draw(brush);
				y += 20;
			}
		});
	};
	const Image expected = render([&](const Brush2D& brush) { area.draw(brush); });
	const Image drawing = render([&](const Brush2D& brush) { mesh.draw(area.pos, brush); });
	const Image mapped = render([&](const Brush2D& brush)
	{
		const Transformer2D move{ Mat3x2::Translate(area.pos) };
		mesh.draw(brush, { 14, 3, 16, 16 });
	});
	CHECK_THAT(drawing, s3d::ImageDrawingTest::ImageEquals(expected, 1));
	CHECK_THAT(mapped, s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("Mesh2DBrush.deformation_preserves_shared_texture_coordinates")
{
	// A two-pixel shear per row keeps every texel center on a pixel center.
	const RectF map{ 0, 0, 32, 16 };
	Mesh2D mesh = Mesh2D::Grid(map, { 1, 2 });
	for (auto& vertex : mesh.vertices)
	{
		if (vertex.tex.y == 0.5f)
		{
			vertex.pos.x += 16;
		}
	}
	const Brush2D brush = Pattern::LinearGradient{ { 0, 0 }, { 32, 0 }, Palette::Red, Palette::Blue };
	Layer2D layer{ Size{ 32, 16 }, MSAASampleCount::NoMSAA };
	layer.render([&] { map.draw(brush); });
	const Image image = RenderMesh({ 144, 16 }, [&]
	{
		mesh.draw(brush);
		// The mapped draw must replace the drawing-space fill in the middle copy.
		mesh.draw({ 48, 0 }, brush);
		mesh.draw({ 48, 0 }, brush, map);
		mesh.draw({ 96, 0 }, layer.getTexture());
	});
	Image expected{ image.size(), Palette::Black };
	const auto sample = [](const int32 x)
	{
		const double t = Min((x + 0.5) / 32, 1.0);
		return ColorF{ 1 - t, 0, t }.toColor();
	};
	for (int32 y = 0; y < 16; ++y)
	{
		const int32 shift = (2 * Min(y, 15 - y) + 1);
		for (int32 x = 0; x < 32; ++x)
		{
			expected[y][x + shift] = sample(x + shift);
			expected[y][x + shift + 48] = sample(x);
			expected[y][x + shift + 96] = sample(x);
		}
	}
	CHECK_THAT(image, s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("Mesh2DBrush.fixed_checker_column_keeps_the_row_pattern")
{
	const auto mesh = Mesh2D::Grid(SizeF{ 8, 24 }, { 1, 2 });
	const Brush2D checker = Pattern::Checker{ Palette::Red, Palette::Blue, 8 };
	const Image image = RenderMesh({ 24, 24 }, [&]
	{
		mesh.draw(checker, RectF{ 4, 0, 0, 24 });
		mesh.draw({ 8, 0 }, checker, RectF{ 12, 0, 0, 24 });
		mesh.draw({ 16, 0 }, checker, RectF{ -4, 4, 0, 0 });
	});
	for (int32 y = 0; y < 24; ++y)
	{
		const bool odd = ((y / 8) % 2 != 0);
		CHECK(image[y][4] == (odd ? Palette::Blue : Palette::Red));
		CHECK(image[y][12] == (odd ? Palette::Red : Palette::Blue));
		CHECK(image[y][20] == Palette::Blue);
	}
}

TEST_CASE("Mesh2DBrush.mapped_placements_share_a_draw")
{
	const std::initializer_list<ColorGradient::Stop> stops{
		{ 0, Palette::Red }, { 0.375, Palette::Lime }, { 1, Palette::Blue }
	};
	const GradientRamp ramp{ stops };
	const ColorGradient reference{ stops };
	Mesh2D mesh = Mesh2D::Grid(SizeF{ 16, 16 }, { 2, 2 });
	for (auto& vertex : mesh.vertices)
	{
		// Extend U beyond each end of the mapped interval.
		vertex.tex.x = (2 * vertex.tex.x - 0.5f);
	}
	const RectF maps[]{ { 4, 3, 16, 8 }, { 28, 5, -16, 12 }, { 10, 20, 0, -16 } };
	for (const bool radial : { false, true })
	{
		CAPTURE(radial);
		REQUIRE(System::Update());
		const Image image = RenderMesh({ 48, 16 }, [&]
		{
			for (int32 i = 0; i < 3; ++i)
			{
				const Vec2 origin{ 6 + i * 2, 8 };
				const auto brush = radial ? ramp.radial(origin, 16) : ramp.linear(origin, origin + Vec2{ 16, 0 });
				mesh.draw(Vec2{ i * 16, 0 }, brush, maps[i]);
				Mesh2D{}.draw(Pattern::Stripe{});
				Mesh2D{}.draw(Pattern::Grid{}, maps[i]);
			}
		});
		REQUIRE(System::Update());
		CHECK(Profiler::GetFrameMetrics().drawCalls == 1);
		Image expected{ image.size() };
		for (int32 y = 0; y < 16; ++y)
		{
			for (int32 x = 0; x < 48; ++x)
			{
				const int32 i = (x / 16);
				const double u = (2 * ((x % 16) + 0.5) / 16 - 0.5);
				const double v = ((y + 0.5) / 16);
				const double dx = (maps[i].x + maps[i].w * u - (6 + i * 2));
				const double dy = (maps[i].y + maps[i].h * v - 8);
				const double t = ((radial ? std::hypot(dx, dy) : dx) / 16);
				expected[y][x] = reference(t).toColor();
			}
		}
		CHECK_THAT(image, s3d::ImageDrawingTest::ImageEquals(expected, 1));
	}
}
