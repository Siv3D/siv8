//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "ImageDrawingTestHelper.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/EngineShader/IEngineShader.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/IRenderer2D.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Renderer2DTransformState.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/ShadowTexture.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder.hpp"
# include <Siv3D/MSAASampleCount.hpp>
# include <algorithm>
# include <cmath>

namespace
{
	namespace Atlas = ShadowTexture;
	using Samples = MSAASampleCount;
	using Index = Vertex2D::IndexType;
	constexpr Float2 Center{ 17.25f, -13.5f };
	constexpr Float4 Tint{ 0.1f, 0.2f, 0.7f, 0.5f };

	struct Shadow
	{
		Float2 halfSize;
		float radius, blur;
		bool fill = true;
		Samples samples = Samples::X4MSAA;
		float minScaling = 1;

		Index build(const BufferCreatorFunc& allocate) const
		{
			return Vertex2DBuilder::BuildShadow(allocate, Center, halfSize, radius, blur, Tint, fill, 1, minScaling, samples);
		}
	};

	struct ShadowMesh
	{
		Array<Vertex2D> vertices;
		Array<Index> indices;
		Index base = 0;

		const Vertex2D& indexed(const size_t i) const
		{
			return vertices[indices[i] - base];
		}
	};

	ShadowMesh Capture(const Shadow& shadow)
	{
		ShadowMesh mesh;
		auto& [vertices, indices, base] = mesh;
		constexpr Vertex2D guard{ { -10, -11 }, { -12, -13 }, { -14, -15, -16, -17 } };
		const auto allocate = [&](const uint16 nv, const uint32 ni)
		{
			// Reserve once, including both layers of a subpixel shadow. Leave
			// 65535 unused to catch missing stores and 16-bit offset errors.
			REQUIRE(vertices.empty());
			vertices.assign((nv + size_t{ 2 }), guard);
			indices.assign((ni + size_t{ 2 }), Index{ 65535 });
			base = static_cast<Index>(65535 - nv);
			return Vertex2DBufferPointer{ vertices.data() + 1, indices.data() + 1, base };
		};
		const Index count = shadow.build(allocate);
		REQUIRE(count > 0);
		REQUIRE((count + size_t{ 2 }) == indices.size());
		REQUIRE((count % 3) == 0);
		REQUIRE(vertices.size() > 2);
		for (const auto* vertex : { &vertices.front(), &vertices.back() })
		{
			CHECK(vertex->pos == guard.pos);
			CHECK(vertex->tex == guard.tex);
			CHECK(vertex->color == guard.color);
		}
		CHECK(indices.front() == 65535);
		CHECK(indices.back() == 65535);
		vertices.erase(vertices.begin());
		vertices.pop_back();
		indices.erase(indices.begin());
		indices.pop_back();
		REQUIRE(indices.all([=](Index i) { return ((base <= i) && (i < 65535)); }));
		// A collapsed strip can have zero area. All other triangles are clockwise.
		for (size_t i = 0; i < indices.size(); i += 3)
		{
			const Float2 a = mesh.indexed(i).pos;
			const Float2 b = mesh.indexed(i + 1).pos;
			const Float2 c = mesh.indexed(i + 2).pos;
			CHECK((b - a).cross(c - a) >= 0);
		}
		// Clamp addressing allows the inner fan to extend past the opaque last row.
		CHECK(vertices.all([](const Vertex2D& v)
		{
			return (v.pos.isFinite() && v.tex.isFinite() && (v.tex.x >= 0) && (v.tex.y >= 0)
				&& v.color.isFinite() && (v.color.xyz() == Tint.xyz()));
		}));
		return mesh;
	}
}

TEST_CASE("Renderer2DShadow.generated_profiles")
{
	const Image image = Atlas::Generate();
	REQUIRE(image.size() == Size{ 320, 256 });
	CHECK(image.size_bytes() == (320u * 1024));
	CHECK(std::all_of(image.begin(), image.end(), [](Color c) { return (c == Color{ c.a, c.a }); }));

	// Each tile repeats its boundary into its own guards for MSAA extrapolation.
	for (int32 i = 0; i <= Atlas::Last; ++i)
	{
		CAPTURE(i);
		CHECK(Atlas::Tile(Atlas::Radius(i)) == i);
		const auto [x, y, guard, side] = Atlas::Layout(i);
		const int32 end = (guard + side - 1);
		REQUIRE((x + end + guard) < Atlas::Width);
		REQUIRE((y + end + guard) < Atlas::CircleY);
		CHECK(image[y][x + end] == image[y + guard][x + end]);
		CHECK(image[y + end][x + end + guard] == Palette::White);
		CHECK(image[y + end + guard][x + guard + 5] == image[y + guard + 5][x + end]);
	}

	const auto phi = [](double x) { return (0.5 * std::erfc(-x / std::sqrt(2.0))); };
	// A square corner is the product of two independent half-plane integrals.
	const double p = phi(6.0 * 14 / 31 - 3);
	CHECK(std::abs(image[Atlas::Guard + 14][Atlas::Guard + 14].a - 255 * p * p) < 0.51);

	// The widest tile compensates for the tent filter's variance on each axis.
	const auto [x, y, guard, side] = Atlas::Layout(Atlas::Last);
	const double h = (13.5 / (side - 1));
	const double edge = phi((10 * h - 3) / std::sqrt(1 - h * h / 6));
	CHECK(std::abs(image[y + guard + side - 1][x + guard + 10].a - 255 * edge) < 0.51);

	// The disk of radius 3 sigma has a known Gaussian integral at its center.
	const double peak = (1 - std::exp(-4.5));
	CHECK(std::abs(image[Atlas::CircleY + 16][Atlas::CircleWidth - 1].a - 255 * peak) < 1);
	const auto row = image[Atlas::CircleY + 21];
	CHECK(row[Atlas::EdgeX].a == 0);
	CHECK(row[Atlas::EdgeX + 1].a == 128);
	CHECK(row[Atlas::EdgeX + 2].a == 255);
	CHECK(image[Atlas::Height - 1][Atlas::Width - 1] == Palette::White);
}

TEST_CASE("Renderer2DShadow.mesh_paths")
{
	constexpr Float2 rect{ 76, 42 };
	struct Fixture { Shadow shadow; size_t vertices; };
	const Fixture fixtures[]{
		{ { rect, 36, 24 }, 16 }, // Last corner tile, r / sigma = 9
		{ { rect, 36.01f, 24 }, 44 },
		{ { rect, 36.01f, 24, false }, 40 },
		{ { { 1, 34 }, 0, 24 }, 20 },
		{ { { 3, 1 }, 0, 24 }, 25 },
		{ { { 3, 1 }, 1, 24 }, 9 * 9 },
		{ { { 12, 4 }, 4, 24 }, 4 * 9 },
		{ { { 4, 12 }, 4, 24 }, 9 * 4 },
		{ { { 12, 12 }, 12, 8 }, 17 },
		{ { { 12, 12 }, 12, 8, false }, 16 },
		{ { { 29, 29 }, 29, 4 }, 41 },
		{ { { 12, 12 }, 12, 2 }, 61 },
		{ { rect, 12, 2 }, 76 },
		{ { rect, 0.5f, 2 }, 64 },
		{ { { 2304, 2200 }, 2048, 2 }, 772 }, // Maximum contour quality
		{ { { 1200, 1000 }, 901, 3 }, 513 }, // Beyond the arc's tangential span
		{ { { 1250, 1250 }, 1250, 3 }, 505 },
		{ { rect, 0, 1, true, Samples::NoMSAA }, 16 },
		{ { rect, 0, 1, true, Samples::X2MSAA }, 40 },
		{ { rect, 0, 2, true, Samples::X2MSAA }, 16 },
		{ { rect, 0, 2 }, 40 },
		{ { rect, 0, 3 }, 16 },
		{ { rect, 0, 3, true, Samples::X4MSAA, 0.25f }, 40 },
		{ { { 12, 0.5f }, 0, 0.01f }, 48 },
		{ { { 12, 0.5f }, 0.5f, 0.01f }, 16 + 4 * 9 },
		{ { { 0.5f, 0.5f }, 0.5f, 0.01f }, 26 },
	};
	for (const auto& [s, expected] : fixtures)
	{
		CAPTURE(s.halfSize, s.radius, s.blur, s.fill, static_cast<int32>(s.samples), s.minScaling);
		const auto mesh = Capture(s);
		CHECK(mesh.vertices.size() == expected);
		CHECK(s.build([](uint16, uint32) { return Vertex2DBufferPointer{}; }) == 0);
	}
}

TEST_CASE("Renderer2DShadow.fill_preserves_outer_band")
{
	// A patch, two arc qualities and the radial fallback all emit the band
	// first. Compare the indexed vertices because the center can shift the base.
	for (Shadow s : { Shadow{ { 10, 7 }, 0, 4 }, Shadow{ { 12, 12 }, 12, 8 },
		Shadow{ { 29, 29 }, 29, 4 }, Shadow{ { 1250, 1250 }, 1250, 3 } })
	{
		CAPTURE(s.radius, s.blur);
		const auto filled = Capture(s);
		s.fill = false;
		const auto hollow = Capture(s);
		if (s.radius == 0)
		{
			REQUIRE(hollow.indices.size() == 48);
			REQUIRE(filled.indices.size() == 54);
		}
		else
		{
			const size_t sectors = (hollow.vertices.size() / 2);
			REQUIRE(hollow.indices.size() == (6 * sectors));
			REQUIRE(filled.indices.size() == (9 * sectors));
			// Close both the strip and the inner fan on their first vertices.
			CHECK(hollow.indices[6 * sectors - 2] == hollow.indices[0]);
			CHECK(hollow.indices.back() == hollow.indices[2]);
			CHECK(filled.indexed(9 * sectors - 3).pos == Center);
			CHECK(filled.indices.back() == filled.indices[2]);
		}
		for (size_t i = 0; i < hollow.indices.size(); ++i)
		{
			const auto& a = hollow.indexed(i);
			const auto& b = filled.indexed(i);
			CHECK(a.pos == b.pos);
			CHECK(a.tex == b.tex);
			CHECK(a.color == b.color);
		}
	}
}

TEST_CASE("Renderer2DShadow.small_disk")
{
	// r = sigma. Match the analytic peak of a disk even on the quad path.
	const auto disk = Capture({ { 4, 4 }, 4, 24 }).vertices;
	REQUIRE(disk.size() == 4);
	CHECK(disk.front().pos == Center - Float2{ 16, 16 });
	CHECK(disk.back().pos == Center + Float2{ 16, 16 });
	CHECK(disk.front().color.w == Test::Approx(Tint.w * (1 - std::exp(-0.5))));
}

TEST_CASE("Renderer2DShadow.micro_blur")
{
	// At half the 4x transition width the outer band fades while the inner
	// edge keeps its hard silhouette. The two copies must meet exactly.
	const auto vertices = Capture({ { 76, 42 }, 0, 1.5f }).vertices;
	const Float2 corner = (Center + Float2{ 76, -42 });
	const double weight = (0.5 * (0.87 + 0.13 / 16));
	CHECK(vertices.any([=](const Vertex2D& v) { return ((v.pos == corner) && (v.color == Tint)); }));
	CHECK(vertices.any([=](const Vertex2D& v)
	{
		return ((v.pos == corner) && (v.color.w == Test::Approx(Tint.w * weight)));
	}));

	// A subpixel disk cannot fit an inner band. Its first fan must match
	// the unblurred contour, with the second fan fading in from zero.
	const auto tiny = Capture({ { 0.5f, 0.5f }, 0.5f, 0.001f }).vertices;
	REQUIRE(tiny.size() == 26);
	CHECK(tiny[0].tex == Float2{ 1, 1 });
	CHECK(tiny[0].color.w > (Tint.w * 0.999f));
	CHECK(tiny[9].color.w < (Tint.w * 0.001f));
	CHECK((tiny[0].color.w + tiny[9].color.w) == Test::Approx(Tint.w));
}

TEST_CASE("Renderer2DShadow.large_rounded_corners")
{
	// Cross from the ordinary quarter-arc table to the extra half angles.
	float boundary = 1;
	while (boundary < 2048 && Vertex2DBuilder::CalculateCircleQuality(boundary) < 32) ++boundary;
	REQUIRE(Vertex2DBuilder::CalculateCircleQuality(boundary) == 32);
	for (const float radius : { boundary - 1, boundary, 2048.0f })
	{
		const auto q = Vertex2DBuilder::CalculateCircleQuality(radius);
		CAPTURE(radius, q);
		const Float2 half{ radius + 16, radius + 8 };
		const auto mesh = Capture({ half, radius, 1 });
		const size_t n = 4 * (q + 1);
		REQUIRE(mesh.vertices.size() == (3 * n + 4));
		CHECK(mesh.indices.size() == (9 * n + 18));
		// The two sides of the UV seam share the exact hard contour.
		for (size_t k = 0; k < 3 * n; k += 3)
		{
			CHECK(mesh.vertices[k + 1].pos == mesh.vertices[k + 2].pos);
		}
		// Tangential UVs mirror across each sector at the 4x transition width (3 px).
		const double span = std::sqrt(2 * radius) * std::sin(Math::HalfPi / (2 * q));
		const double dv = (Atlas::Arc::Height - 1) / (Atlas::Arc::MaxV * Atlas::Height);
		CHECK((mesh.vertices[4].tex.y - mesh.vertices[1].tex.y) == Test::Approx(span * dv));
	}

	// Hollow shadows fade in the same band that the regular blur uses at the join.
	const Float2 half{ boundary + 16, boundary + 8 };
	const auto below = Capture({ half, boundary, std::nextafter(3.0f, 0.0f), false });
	const auto at = Capture({ half, boundary, 3, false });
	REQUIRE(below.indices == at.indices);
	REQUIRE(below.vertices.size() == at.vertices.size());
	for (size_t i = 0; i < at.vertices.size(); ++i)
	{
		CHECK(below.vertices[i].pos == at.vertices[i].pos);
		CHECK(below.vertices[i].tex == at.vertices[i].tex);
		CHECK(below.vertices[i].color.w == Test::Approx(at.vertices[i].color.w));
	}
}

TEST_CASE("Renderer2DShadow.empty")
{
	uint32 requests = 0;
	const auto allocate = [&](uint16, uint32)
	{
		++requests;
		return Vertex2DBufferPointer{};
	};
	for (const Shadow& s : { Shadow{ { 4, 4 }, 4, 0 }, Shadow{ { 8, 5 }, 0, -1 },
		Shadow{ { 0, 5 }, 0, 8 }, Shadow{ { 5, -1 }, 0, 8 },
		Shadow{ { 5, 3 }, 1, 3, true, Samples::X4MSAA, 0 } })
	{
		CHECK(s.build(allocate) == 0);
	}
	CHECK(requests == 0);

	// Even the two masks of a rotated subpixel capsule use one reservation.
	Array<Vertex2D> scratch;
	CHECK(Vertex2DBuilder::BuildRotatedShadow(allocate, scratch, Center, { 20.5f, 0.5f }, { 0.8f, 0.6f },
		0.5f, 1, Tint, true, 1, 1, Samples::X4MSAA) == 0);
	CHECK(requests == 1);
}

namespace
{
	struct ShadowDrawState
	{
		Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		ScopedViewport2D viewport{ none };
		ScopedScissorRect2D scissor{ none };
		ScopedColorMul2D mul{ Palette::White, ScopedColorMul2D::Target::Set };
		ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
		ScopedCustomShader2D shaders{ VertexShader{}, PixelShader{} };
		ScopedRenderStates2D states{ BlendState::Default2D, RasterizerState::Default2D, SamplerState::RepeatNearest };
	};

	Image ReadShadow(const auto& output)
	{
		if constexpr (requires { output.resolve(); })
		{
			output.resolve();
		}
		Image image;
		REQUIRE(output.readAsImage(image));
		return image;
	}

	Image RenderShadows(const MSRenderTexture& output, const auto& draw)
	{
		output.clear(Palette::Black);
		{
			const ScopedRenderTarget2D target{ output };
			draw();
		}
		return ReadShadow(output);
	}
}

TEST_CASE("Renderer2DShadow.public_profiles_and_color")
{
	const auto& atlas = SIV3D_ENGINE(Renderer2D)->getShadowTexture();
	CHECK(atlas.size() == Size{ 320, 256 });
	CHECK(atlas.format() == TextureFormat::R8G8B8A8_Unorm);
	CHECK(atlas.mipLevels() == 1);

	const ShadowDrawState state;
	const RenderTexture output{ Size{ 160, 144 }, ColorF{ 0, 0 } };
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D opaque{ BlendState::Opaque };
		Rect{ 16, 16, 48, 48 }.drawShadow({ 0.5, 0.5 }, 24, 0, ColorF{ 1, 0.5, 0, 0.5 });
		RectF{ 99.5, 16, 2, 48 }.drawShadow({}, 24, 0, Palette::White);
		Circle{ 140.5, 40.5, 4 }.drawShadow({}, 24, 0, Palette::White, false);
		RoundRect{ 16, 88.5, 128, 40, 8 }.drawShadow({}, 12, 0, Palette::White, false);
	}
	const Image pixels = ReadShadow(output);
	// A half-plane covers half the pixel-center Gaussian on the boundary.
	// These premultiplied samples also distinguish linear from nearest filtering.
	const Color edge = pixels[40][16];
	CHECK(std::abs(edge.r - 64) <= 1);
	CHECK(std::abs(edge.g - 32) <= 1);
	CHECK(edge.b == 0);
	CHECK(std::abs(edge.a - 64) <= 1);
	CHECK(std::abs(pixels[40][40].a - 128) <= 1);

	// sigma = 4. The strip is 2 pixels wide and the disk radius is one sigma.
	CHECK(std::abs(pixels[40][100].a - 255 * std::erf(0.25 / std::sqrt(2.0))) <= 3);
	CHECK(std::abs(pixels[40][140].a - 255 * (1 - std::exp(-0.5))) <= 4);
	CHECK(std::abs(pixels[88][80].a - 127.5) <= 2);
	CHECK(pixels[108][80].a == 0);
}

TEST_CASE("Renderer2DShadow.round_rect_transitions")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 160, 96 }, Samples::X4MSAA };
	const auto render = [&](double delta)
	{
		output.clear(Palette::Black);
		{
			const ScopedRenderTarget2D target{ output };
			const auto shadow = [&](double x, double w, double h, double radius)
			{
				RoundRect{ x - w / 2, 24.5 - h / 2, w, h, radius }.drawShadow({}, 24, 0, Palette::White);
			};

			// Approach a disk by changing the width or radius, then cross
			// the width at which the two short ends stop overlapping.
			shadow(24.5, 8 + delta, 8, 4);
			shadow(72.5, 10, 10, 5 - delta);
			shadow(128.5, 24 - delta, 12, 6);

			// Positive spread must preserve both square corners and disks.
			RoundRect{ 20, 64, 48, 12, delta }.drawShadow({}, 2, 8, Palette::White);
			RoundRect{ 112, 66, 8, 8, 4 - delta }.drawShadow({}, 0, 8, Palette::White);
		}
		return ReadShadow(output);
	};
	const Image exact = render(0);
	const Image adjacent = render(0.001);
	CHECK(std::abs(adjacent[24][24].r - 255 * (1 - std::exp(-0.5))) <= 3);
	CHECK_THAT(adjacent, ImageDrawingTest::ImageEquals(exact, 5));
}

TEST_CASE("Renderer2DShadow.overlapping_capsules")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 256, 48 }, Samples::X4MSAA };
	struct Capsule { int32 x; double halfLength, radius; };
	// Two overlapping axes, a subpixel radius, then just one overlapping axis.
	constexpr Capsule shapes[]{ { 24, 8, 6 }, { 72, 0.625, 0.5 }, { 168, 60, 6 } };
	const Image shadows = RenderShadows(output, [&]
	{
		for (const auto [x, half, r] : shapes)
		{
			// There is no solid interior to skip even with fill disabled.
			RoundRect{ x + 0.5 - half, 24.5 - r, 2 * half, 2 * r, r }.drawShadow({}, 24, 0, Palette::White, false);
		}
	});
	for (const auto [x, half, r] : shapes)
	{
		// Check the profile across the short axis by integrating horizontal
		// chords of the capsule against a Gaussian of sigma = 4.
		for (const int32 offset : { 0, static_cast<int32>(std::ceil(r)) })
		{
			CAPTURE(x, offset);
			constexpr int32 steps = 128;
			const double dy = 2 * r / steps;
			double coverage = 0;
			for (int32 i = 0; i < steps; ++i)
			{
				const double y = (i + 0.5) * dy - r;
				const double w = half - r + std::sqrt(r * r - y * y);
				const double z = (y - offset) / 4;
				coverage += std::erf(w / (4 * Math::Sqrt2)) * std::exp(-0.5 * z * z) * dy / (4 * std::sqrt(Math::TwoPi));
			}
			CHECK(std::abs(shadows[24 + offset][x].r - 255 * coverage) <= (r < 1 ? 1 : 4));
		}
	}
	const Image glows = RenderShadows(output, [&]
	{
		for (const auto [x, half, r] : shapes)
		{
			const Line line{ x + 0.5 - (half - r), 24.5, x + 0.5 + (half - r), 24.5 };
			for (int32 i = 0; i < 4; ++i) line.drawGlow(LineCap::Round, 2 * r, 24, Palette::White, 0.25);
		}
	});
	CHECK_THAT(glows, ImageDrawingTest::ImageEquals(shadows, 4));
}

TEST_CASE("Renderer2DShadow.spread_and_zero_blur")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 160, 96 }, Samples::X4MSAA };
	const Image solid = RenderShadows(output, []
	{
		RoundRect{ 10, 8, 58, 38, 12 }.draw();
		RectF{ 91, 17, 32, 20 }.draw();
		Circle{ 35, 71, 15 }.draw();
		Circle{ 62, 72, 10 }.draw();
		Rect{ 134, 57, 16, 20 }.draw();
	});
	for (const double blur : { -1.0, 0.0, 0.001 })
	{
		CAPTURE(blur);
		const Image shadow = RenderShadows(output, [&]
		{
			RoundRect{ 11, 11, 50, 30, 8 }.drawShadow({ 3, 1 }, blur, 4, Palette::White);
			RoundRect{ 86, 12, 42, 30, 3 }.drawShadow({}, blur, -5, Palette::White);
			Circle{ 32, 70, -12 }.drawShadow({ 3, 1 }, blur, 3, Palette::White);
			RoundRect{ 72, 82, -20, -20, 14 }.drawShadow({}, blur, 0, Palette::White);
			Rect{ 148, 75, -12, -16 }.drawShadow({}, blur, 2, Palette::White);
			Circle{ 85, 72, 5 }.drawShadow({}, blur, -7, Palette::White);
			Rect{ 98, 64, 20, 8 }.drawShadow({}, blur, -4, Palette::White);
			RectF{ 126, 64, 8, 16 }.drawShadow({}, blur, -6, Palette::White);
			Rect{ 64, 52, 12, 20 }.drawShadow({}, blur, 0, Palette::White, false);
		});
		CHECK_THAT(shadow, ImageDrawingTest::ImageEquals(solid, 1));
	}
}

TEST_CASE("Renderer2DShadow.large_contours_match_fills_and_frames")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 544, 272 }, Samples::X4MSAA };
	// Clip to one quadrant per shape. Both radii cross a subdivision threshold
	// on expansion. Translucent paint exposes overlaps as well as gaps.
	const ColorF paint{ 1.0, 0.5 };
	for (const double r : { 160.0, 252.0 })
	{
		CAPTURE(r);
		const Circle circle{ 8.25, 264.375, r };
		const RoundRect rounded{ 535.75 - r, 264.375 - r, 2 * r + 32, 2 * r + 16, r };
		const Image expanded = RenderShadows(output, [&]
		{
			circle.stretched(4).draw(paint);
			RoundRect{ rounded.rect.stretched(4), r + 4 }.draw(paint);
		});
		const Image framed = RenderShadows(output, [&]
		{
			circle.draw(paint).drawFrame(0, 4, paint);
			rounded.draw(paint).drawFrame(0, 4, paint);
		});
		CHECK_THAT(framed, ImageDrawingTest::ImageEquals(expanded));
		for (const double blur : { 0.0, 0.0001 })
		{
			CAPTURE(blur);
			const Image shadow = RenderShadows(output, [&]
			{
				circle.drawShadow({}, blur, 4, paint);
				rounded.drawShadow({}, blur, 4, paint);
			});
			CHECK_THAT(shadow, ImageDrawingTest::ImageEquals(expanded, 1));
		}
	}
}

TEST_CASE("Renderer2DShadow.round_line_blur_origin")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 80, 32 }, Samples::X4MSAA };
	const Line line{ 16, 16, 40, 16 }, point{ 64, 16, 64, 16 };
	const Image solid = RenderShadows(output, [&]
	{
		line.drawRounded(8);
		Circle{ point.start, 4 }.draw();
	});
	for (const double blur : { 0.0, 0.0001 })
	{
		CAPTURE(blur);
		const Image shadow = RenderShadows(output, [&]
		{
			line.drawShadow(LineCap::Round, 8, {}, blur, 0, Palette::White);
			point.drawShadow(LineCap::Round, 8, {}, blur, 0, Palette::White);
		});
		CHECK_THAT(shadow, ImageDrawingTest::ImageEquals(solid, 1));
	}
}

TEST_CASE("Renderer2DShadow.short_round_line_seam")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 32, 16 }, Samples::X4MSAA };
	// A 0.125-unit diagonal at 2x places samples on the two cap diameters.
	// Splitting either diameter on just one side can leave a one-sample hole.
	const Line line{ -0.05, -0.0375, 0.05, 0.0375 };
	const auto render = [&](const double blur)
	{
		return RenderShadows(output, [&]
		{
			for (const Vec2 center : { Vec2{ 8, 8 }, Vec2{ 24.5, 8.5 } })
			{
				const Transformer2D place{ Mat3x2::Scale(2).translated(center) };
				line.drawGlow(LineCap::Round, 4, blur, Palette::White);
			}
		});
	};
	const Image solid = render(0);
	CHECK(solid[8][7] == Palette::White);
	CHECK(solid[7][8] == Palette::White);
	CHECK_THAT(render(0.0001), ImageDrawingTest::ImageEquals(solid, 1));
}

TEST_CASE("Renderer2DShadow.line_hard_and_collapsed")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 240, 96 }, Samples::X4MSAA };
	const Line square{ 12, 10, 44, 34 };
	const Line flat = square.movedBy(64, 0);
	const Line round = square.movedBy(128, 0);
	// Float2 endpoints are distinct before the offset, but coincide after translation.
	const Line tiny{ 31, 31, 31.0000012, 31.0000012 };
	const Vec2 offset{ 4, 2 };
	const Image solid = RenderShadows(output, [&]
	{
		square.movedBy(offset).draw(12);
		flat.movedBy(offset).drawUncapped(12);
		round.movedBy(offset).drawRounded(5);
		Line{ 76, 57, 116, 87 }.drawUncapped(16);
		Rect{ 207, 63, 6, 18 }.draw();
		const Transformer2D shift{ Mat3x2::Translate(4, 40) };
		tiny.draw(22);
	});
	for (const double blur : { -1.0, 0.0 })
	{
		CAPTURE(blur);
		const Image actual = RenderShadows(output, [&]
		{
			CHECK(&square.drawShadow(12, offset, blur, 0, Palette::White) == &square);
			flat.drawShadow(LineCap::Flat, 12, offset, blur, 0, Palette::White);
			CHECK(&round.drawShadow(LineCap::Round, 5, offset, blur, 0, Palette::White) == &round);
			square.movedBy(125, 48).drawShadow(12, offset, blur, 0, Palette::White, false);
			tiny.drawShadow(22, { 4, 40 }, blur, 0, Palette::White);
			// Spread extends both flat ends along the line, or along X at length zero.
			flat.movedBy(0, 48).drawShadow(LineCap::Flat, 6, offset, blur, 5, Palette::White);
			Line{ 210, 72, 210, 72 }.drawShadow(LineCap::Flat, 12, {}, blur, 3, Palette::White);
		});
		CHECK_THAT(actual, ImageDrawingTest::ImageEquals(solid));
	}

	const Image points = RenderShadows(output, []
	{
		Rect{ 18, 18, 12, 12 }.drawShadow({}, 12, 0, Palette::White);
		Circle{ 72, 24, 6 }.drawShadow({}, 12, 0, Palette::White);
		Rect{ 117, 15, 6, 18 }.drawShadow({}, 12, 0, Palette::White);
		Rect{ 210, 18, 12, 12 }.drawShadow({}, 12, 0, Palette::White);
	});
	const Image actual = RenderShadows(output, []
	{
		Line{ 24, 24, 24, 24 }.drawShadow(12, {}, 12, 0, Palette::White);
		Line{ 72, 24, 72, 24 }.drawShadow(LineCap::Round, 12, {}, 12, 0, Palette::White);
		Line{ 120, 24, 120, 24 }.drawShadow(LineCap::Flat, 12, {}, 12, 3, Palette::White);
		Line{ 168, 24, 168, 24 }.drawShadow(LineCap::Flat, 12, {}, 12, 0, Palette::White);
		// The visible line loses its direction when its Float2 endpoints coincide.
		Line{ 216, 24, 216.0000004, 24.0000003 }.drawShadow(12, {}, 12, 0, Palette::White);
		Line{ 16, 66, 32, 78 }.drawShadow(0, {}, 12, 4, Palette::White);
		Line{ 64, 66, 80, 78 }.drawShadow(LineCap::Round, -1, {}, 12, 4, Palette::White);
		Line{ 112, 66, 128, 78 }.drawShadow(12, {}, 12, -6, Palette::White);
		Line{ 166, 70, 170, 73 }.drawShadow(LineCap::Flat, 12, {}, 12, -2.5, Palette::White);
	});
	CHECK_THAT(actual, ImageDrawingTest::ImageEquals(points, 1));
}

TEST_CASE("Renderer2DShadow.line_rotation_and_batching")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 192, 128 }, Samples::X4MSAA };
	const Transformer2D outer{ Mat3x2::Translate(1, 2) };
	const Mat3x2 local = Graphics2D::GetLocalTransform();
	const Image expected = RenderShadows(output, []
	{
		// Rotate the casting shape around its already offset center.
		{
			const Transformer2D tr{ Mat3x2{ 0.8f, 0.6f, -0.6f, 0.8f, 32, 32 } };
			RectF{ -26, -6, 52, 12 }.drawShadow({}, 16, 0, Palette::Orange);
		}
		{
			const Transformer2D tr{ Mat3x2{ 0.8f, -0.6f, 0.6f, 0.8f, 96, 32 } };
			RectF{ -20, -7, 40, 14 }.drawShadow({}, 8, -1, Palette::White);
		}
		{
			const Transformer2D tr{ Mat3x2{ 0.8f, 0.6f, -0.6f, 0.8f, 160, 32 } };
			RoundRect{ -26, -6, 52, 12, 6 }.drawShadow({}, 4, 2, Palette::White, false);
		}
		{
			// Thin capsules use overlapping hard and soft masks at 4x MSAA.
			const Transformer2D tr{ Mat3x2{ 0.8f, 0.6f, -0.6f, 0.8f, 32, 96 } };
			RoundRect{ -20.5, -0.5, 41, 1, 0.5 }.drawShadow({}, 1, 0, Palette::White);
		}
		RectF{ 90, 76, 12, 40 }.drawShadow({}, 8, 0, Palette::White);
		RoundRect{ 134, 90, 52, 12, 6 }.drawShadow({}, 8, 0, Palette::White);
	});
	REQUIRE(System::Update());
	const Image actual = RenderShadows(output, []
	{
		const Vec2 offset{ 4, -4 };
		Line{ 12, 24, 44, 48 }.drawShadow(12, offset, 16, 0, Palette::Orange);
		Line{ 108, 24, 76, 48 }.drawShadow(LineCap::Flat, 14, offset, 8, -1, Palette::White);
		Line{ 140, 24, 172, 48 }.drawShadow(LineCap::Round, 12, offset, 4, 2, Palette::White, false);
		Line{ 12, 88, 44, 112 }.drawShadow(LineCap::Round, 1, offset, 1, 0, Palette::White);
		Line{ 92, 120, 92, 80 }.drawShadow(LineCap::Flat, 12, offset, 8, 0, Palette::White);
		Line{ 136, 100, 176, 100 }.drawShadow(LineCap::Round, 12, offset, 8, 0, Palette::White);
	});
	CHECK(Graphics2D::GetLocalTransform() == local);
	CHECK(Graphics2D::GetPSSamplerState() == SamplerState::RepeatNearest);
	CHECK_THAT(actual, ImageDrawingTest::ImageEquals(expected, 3));
	REQUIRE(System::Update());
	CHECK(Profiler::GetFrameMetrics().drawCalls == 1);
}

TEST_CASE("Renderer2DShadow.shape_glow_matches_additive_shadow")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 240, 96 }, Samples::X4MSAA };
	const ScopedRenderStates2D opaque{ BlendState::Opaque };
	const ScopedColorMul2D mul{ ColorF{ 0.8, 0.75, 1, 0.5 } };
	const ScopedColorAdd2D add{ ColorF{ 0.25, 0.125, 0 } };
	const Transformer2D local{ Mat3x2::Translate(0.25, 0.5) };
	const ColorF tint{ 0.25, 0.5, 0.25, 0.75 };
	for (const double blur : { -1.0, 0.0, 0.0001, 24.0 })
	for (const double intensity : { 0.001, 2.0 })
	{
		CAPTURE(blur, intensity);
		const auto render = [&](const bool glow)
		{
			output.clear(ColorF{ 0, 0.25 });
			{
				const ScopedRenderTarget2D target{ output };
				const ColorF weighted = tint.withAlpha(tint.a * intensity);
				const auto shape = [&](const auto& s, double spread)
				{
					if (glow)
					{
						CHECK(&s.drawGlow(blur, tint, intensity, spread) == &s);
					}
					else
					{
						const ScopedRenderStates2D blend{ BlendState::Additive };
						s.drawShadow({}, blur, spread, weighted);
					}
				};
				shape(Circle{ 24, 24, 12 }, 1);
				shape(Rect{ 60, 12, 24, 24 }, -2);
				shape(RectF{ 114.25, 12, 12.5, 24 }, 0.5);
				shape(RoundRect{ 156, 12, 24, 24, 6 }, 0);
				shape(Circle{ 216, 24, 4 }, -4);
				for (const auto cap : { LineCap::Square, LineCap::Flat, LineCap::Round })
				{
					const int32 x = (cap == LineCap::Square ? 24 : (cap == LineCap::Flat ? 96 : 168));
					const Line line{ x - 8, 66, x + 8, 78 }, point{ x + 36, 72, x + 36, 72 };
					if (glow)
					{
						CHECK(&line.drawGlow(cap, 8, blur, tint, intensity, -1) == &line);
						point.drawGlow(cap, 8, blur, tint, intensity, 2);
					}
					else
					{
						const ScopedRenderStates2D blend{ BlendState::Additive };
						line.drawShadow(cap, 8, {}, blur, -1, weighted);
						point.drawShadow(cap, 8, {}, blur, 2, weighted);
					}
				}
				CHECK(Graphics2D::GetBlendState() == BlendState::Opaque);
				CHECK(Graphics2D::GetPSSamplerState() == SamplerState::RepeatNearest);
			}
			return ReadShadow(output);
		};
		const Image expected = render(false);
		const Image actual = render(true);
		CHECK_THAT(actual, ImageDrawingTest::ImageEquals(expected, 1));
		CHECK(std::all_of(actual.begin(), actual.end(), [](Color c) { return c.a == 64; }));
		CHECK(actual[24][216].r == 0);
		if (intensity > 1) CHECK(actual[24][24].r > 40);
		else CHECK(actual[24][24].r == 0);
	}
}

TEST_CASE("Renderer2DShadow.shape_glow_batching")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 160, 64 }, Samples::X4MSAA };
	const Line line{ 18, 32, 40, 32 };
	REQUIRE(System::Update());
	const Image lights = RenderShadows(output, [&]
	{
		CHECK(&line.drawGlow(8, 4, Palette::Red) == &line);
		Line{ 30, 16, 30, 48 }.drawGlow(LineCap::Round, 8, 8, Palette::Blue);
		Circle{ 72, 32, 10 }.drawGlow(16, Palette::White);
		RoundRect{ 104, 16, 40, 32, 6 }.drawGlow(20, Palette::White, 0.5);
	});
	REQUIRE(System::Update());
	CHECK(Profiler::GetFrameMetrics().drawCalls == 1);
	CHECK(lights[32][16].r > 200); // Square by default.
	CHECK(lights[32][30].r > 240);
	CHECK(lights[32][30].b > 240);
	Rect{ 0, 0, 16, 16 }.drawGlow(8, Palette::White, 0);
	Circle{ 16, 16, 8 }.drawGlow(0, ColorF{ 1, 0 });
	line.drawGlow(8, 16, Palette::White, -1);
	REQUIRE(System::Update());
	CHECK(Profiler::GetFrameMetrics().drawCalls == 0);
}

TEST_CASE("Renderer2DShadow.target_sampling_and_batching")
{
	const ShadowDrawState state;
	constexpr Size size{ 128, 32 };
	Image stripes{ 2, 1, Palette::Red };
	stripes[0][1] = Palette::Blue;
	const Texture marker{ stripes };
	REQUIRE(marker);
	REQUIRE(System::Update());
	const auto check = [&](const auto& output, int64 triangles)
	{
		CAPTURE(triangles);
		output.clear(Palette::Black);
		{
			const ScopedRenderTarget2D target{ output };
			marker.resized(16, 8).draw(0, 0);
			Rect{ 24, 4, 32, 24 }.drawShadow({}, 1, 0, Palette::White);
			RectF{ 70, 4, 32, 24 }.drawShadow({}, 2, 0, Palette::White);
			CHECK(Graphics2D::GetPSSamplerState() == SamplerState::RepeatNearest);
			marker.resized(16, 8).draw(112, 0);
		}
		const Image pixels = ReadShadow(output);
		for (const int32 x : { 0, 112 })
		{
			CHECK(pixels[4][x + 7] == Palette::Red);
			CHECK(pixels[4][x + 8] == Palette::Blue);
		}
		REQUIRE(System::Update());
		const auto& metrics = Profiler::GetFrameMetrics();
		CHECK(metrics.triangleCount == (triangles + 4));
		CHECK(metrics.drawCalls == 3); // Texture, one batch of both shadows, texture.
	};
	// The two widths straddle the 2x threshold. Both are normal at 1x and
	// both use the transition at 4x, independent of the scene's sample count.
	check(RenderTexture{ size }, 18 + 18);
	check(MSRenderTexture{ size, Samples::X2MSAA }, 42 + 18);
	check(MSRenderTexture{ size, Samples::X4MSAA }, 42 + 42);
}

TEST_CASE("Renderer2DShadow.minimum_scaling")
{
	Renderer2DTransformState transform;
	CHECK(transform.shadowMinScaling({}, {}) == 1.0f);
	transform.localTransform = Mat3x2::Scale(2.0f, 0.5f);
	transform.updateAffineTransform();
	transform.updateRasterScaling();
	transform.updateCombinedTransform();
	CHECK(transform.shadowMinScaling({}, {}) == 0.5f);
	transform.sceneScale = { 0.125f, 2.0f };
	transform.updateRasterScaling();
	CHECK(transform.shadowMinScaling({}, {}) == 0.25f);

	// On y = 0, x maps to (x + 2) / (1 + x / 8). Its derivative is
	// 0.75 / (1 + x / 8)^2. The far end of the interval sets the bound.
	transform.sceneScale = { 1, 1 };
	transform.updateRasterScaling();
	transform.setCombinedTransform(Mat3x3{ 1, 0, 0.125f, 0, 1, 0, 2, 0, 1 });
	CHECK(transform.shadowMinScaling({}, {}) == 0.75f);
	CHECK(transform.shadowMinScaling({ 4, 0 }, { 4, 0 }) == 0.1875f);
}

TEST_CASE("Renderer2DShadow.scene_sampling")
{
	const ShadowDrawState state;
	const SceneConfig config = Scene::GetConfig();
	const auto samples = Scene::GetMSAASampleCount();
	const ScopeExit restore{ [&]
	{
		Scene::SetMSAASampleCount(samples);
		Scene::Configure(config);
	} };
	Scene::Configure(SceneConfig::Fixed({ 128, 64 }, SceneResolutionMode::SceneSize));
	const RenderTexture single{ Size{ 128, 64 } };
	const auto draw = []
	{
		Rect{ 8, 8, 64, 48 }.drawShadow({}, 2);
		Line{ 80, 20, 112, 44 }.drawShadow(LineCap::Flat, 12, {}, 2);
	};
	for (const auto count : { Samples::X4MSAA, Samples::NoMSAA })
	{
		Scene::SetMSAASampleCount(count);
		REQUIRE(System::Update());
		{
			const ScopedRenderTarget2D target{ single };
			draw();
		}
		draw();
		REQUIRE(System::Update());
		// Both boxes use the same profile, including the rotated one after returning to the scene.
		const int64 sceneTriangles = ((count == Samples::X4MSAA) ? 42 : 18);
		CHECK(Profiler::GetFrameMetrics().triangleCount == (2 * 18 + 2 * sceneTriangles));
		CHECK(Profiler::GetFrameMetrics().drawCalls == 2);
	}
}

TEST_CASE("Renderer2DShadow.projected_blur")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 80, 64 }, Samples::X4MSAA };
	const Rect panel{ 8, 8, 64, 48 };
	REQUIRE(System::Update());
	{
		const ScopedRenderTarget2D target{ output };
		panel.drawShadow({}, 4);
		{
			const Transformer2D compress{ Mat3x2::Scale(1, 0.25f) };
			panel.drawShadow({}, 4);
		}
		{
			const ScopedQuadWarp2D warp{ Mat3x3{ 1, 0, 0.025f, 0, 1, 0, 0, 0, 1 } };
			panel.drawShadow({}, 4);
			// This steep line spans only 23.6 in X after rotation. Using the
			// unrotated width of 50 would switch it to the narrow-blur mesh.
			Line{ 14.4, 12.8, 25.6, 51.2 }.drawShadow(10, {}, 8);
		}
		panel.drawShadow({}, 4);
	}
	REQUIRE(System::Update());
	// Both transforms compress one direction of the panel below the transition threshold.
	CHECK(Profiler::GetFrameMetrics().triangleCount == (18 + 42 + 42 + 18 + 18));
}

TEST_CASE("Renderer2DShadow.custom_shader_and_clamp")
{
	const ShadowDrawState state;
	const MSRenderTexture output{ Size{ 120, 104 }, Palette::Black, Samples::X4MSAA };
	{
		const ScopedRenderTarget2D target{ output };
		const auto& shape = SIV3D_ENGINE(EngineShader)->getPS(EnginePS::Shape2D);
		{
			const ScopedCustomShader2D shader{ shape };
			Rect{ 8, 8, 24, 24 }.drawShadow({}, 12, 0, Palette::White);
			CHECK(Graphics2D::GetCustomPixelShader() == shape);
		}
		Rect{ 48, 8, 24, 24 }.drawShadow({}, 12, 0, Palette::White);
		Circle{ 100.5, 20.5, 14 }.drawShadow({}, 1, 0, Palette::White);
		{
			// Bind the same texture PS explicitly. It must keep RepeatNearest.
			const ScopedCustomShader2D shader{ SIV3D_ENGINE(EngineShader)->getPS(EnginePS::Texture2D) };
			Rect{ 12, 56, 32, 32 }.drawShadow({ 0.5, 0.5 }, 24, 0, Palette::White);
		}
		Rect{ 76, 56, 32, 32 }.drawShadow({ 0.5, 0.5 }, 24, 0, Palette::White);
	}
	const Image pixels = ReadShadow(output);
	// The custom shader ignores UVs. Its neighbor must use the standard mask.
	CHECK(pixels[20][5] == Palette::White);
	CHECK((0 < pixels[20][45].r && pixels[20][45].r < 64));
	// The disk fan extends beyond V = 1 and must sample the opaque last row.
	CHECK(pixels[20][100] == Palette::White);
	CHECK(std::abs(pixels[72][12].r - 127.5) > 4);
	CHECK(std::abs(pixels[72][76].r - 127.5) <= 1);
}
