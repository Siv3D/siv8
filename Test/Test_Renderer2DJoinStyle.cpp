//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Polygon/ClosedLineString.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder.hpp"
# include <array>
# include <random>

namespace
{
	template <class Draw>
	Image CaptureJoin(Draw&& draw)
	{
		const auto background = Scene::GetBackground();
		const ScopeExit restore{ [&] { Scene::SetBackground(background); } };
		Scene::SetBackground(Palette::Black);
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedColorMul2D mul{ Palette::White, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
		REQUIRE(System::Update());
		draw();
		ScreenCapture::RequestCurrentFrame();
		REQUIRE(System::Update());
		REQUIRE(ScreenCapture::HasNewFrame());
		return ScreenCapture::GetFrame();
	}

	template <class Fill>
	void DrawFrame(const Array<Vec2>& points, const double width, const Fill& fill, const JoinStyle style)
	{
		if (points.size() == 3) Triangle{ points[0], points[1], points[2] }.drawFrame(width, fill, style);
		else Quad{ points[0], points[1], points[2], points[3] }.drawFrame(width, fill, style);
	}

	void CheckBoundaryPixels(const Image& actual, const Image& expected)
	{
		// Different triangulations can round an edge across an MSAA sample.
		// Differences above 1/255 must be
		// confined to a one-pixel boundary neighborhood in both images.
		for (int32 y = 1; y + 1 < actual.height(); ++y)
			for (int32 x = 1; x + 1 < actual.width(); ++x)
			{
				if (Abs(static_cast<int32>(actual[y][x].r) - expected[y][x].r) <= 1) continue;
				int32 amin = 255, amax = 0, emin = 255, emax = 0;
				for (int32 dy = -1; dy <= 1; ++dy)
					for (int32 dx = -1; dx <= 1; ++dx)
					{
						amin = Min(amin, static_cast<int32>(actual[y + dy][x + dx].r));
						amax = Max(amax, static_cast<int32>(actual[y + dy][x + dx].r));
						emin = Min(emin, static_cast<int32>(expected[y + dy][x + dx].r));
						emax = Max(emax, static_cast<int32>(expected[y + dy][x + dx].r));
					}
				CAPTURE(x, y, static_cast<int32>(actual[y][x].r), static_cast<int32>(expected[y][x].r), amin, amax, emin, emax);
				CHECK(amin < amax);
				CHECK(emin < emax);
				CHECK((emin <= actual[y][x].r && actual[y][x].r <= emax));
				CHECK((amin <= expected[y][x].r && expected[y][x].r <= amax));
			}
	}
}

TEST_CASE("Renderer2D.join_style_reference_pixels")
{
	const Array<Array<Vec2>> shapes{
		{ {80,60}, {240,80}, {130,210} },
		{ {80,60}, {240,80}, {220,210}, {100,190} },
		{ {80,60}, {240,80}, {150,110}, {100,210} }, // concave
		{ {80,60}, {240,210}, {80,210}, {240,60} }, // crossing
		{ {80,100}, {240,100}, {240,100}, {80,200} }, // zero edge
		{ {80,100}, {240,101}, {240,99} }, // nearly reversing
	};
	for (const auto& shape : shapes)
		for (const auto style : { JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter })
			for (const double width : { 12.0, 160.0 })
			{
				CAPTURE(shape.size(), static_cast<int32>(style), width);
				const auto expected = CaptureJoin([&] { DrawClosedLineStringFallback(shape, style, width, ColorF{1, 0.5}); });
				const auto actual = CaptureJoin([&] { DrawFrame(shape, width, ColorF{1, 0.5}, style); });
				CheckBoundaryPixels(actual, expected);
			}
}

TEST_CASE("Renderer2D.join_style_transparency_and_winding")
{
	const Array<Vec2> shape{ {80,60}, {240,60}, {240,220}, {80,220} };
	for (const auto style : { JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter })
	{
		CAPTURE(static_cast<int32>(style));
		const auto image = CaptureJoin([&] { DrawFrame(shape, 20, ColorF{1, 0.5}, style); });
		const auto reversed = CaptureJoin([&] { DrawFrame(shape.reversed(), 20, ColorF{1, 0.5}, style); });
		CHECK(image == reversed);
		CHECK(image[140][160] == Palette::Black);
		const auto solid = image[60][160];
		CHECK(solid.r > 0);
		for (int32 y = 40; y < 240; ++y)
			for (int32 x = 60; x < 260; ++x)
				CHECK(image[y][x].r <= solid.r + 1); // overlap would raise opacity from .5 to .75
	}
}

TEST_CASE("Renderer2D.join_style_inner_outer_collapsed_regression")
{
	const Quad square{80, 60, 240, 60, 240, 220, 80, 220};
	const auto expected = CaptureJoin([&] { Rect{80, 60, 160, 160}.draw(ColorF{1, 0.5}); });
	const auto actual = CaptureJoin([&] { square.drawFrame(200, 0, ColorF{1, 0.5}); });
	CheckBoundaryPixels(actual, expected);
}

namespace
{
	struct JoinMesh
	{
		Array<Vertex2D> vertices;
		Array<Vertex2D::IndexType> indices;
		Optional<uint32> count;
		uint32 requests = 0;
	};

	JoinMesh BuildJoin(const Array<Vec2>& points, const Vec2 widths, const JoinStyle style, const float scale = 1, const bool fail = false)
	{
		JoinMesh result;
		const auto allocate = [&](uint16 vertices, uint32 indices)
		{
			++result.requests;
			if (fail) return Vertex2DBufferPointer{ nullptr, nullptr, 0 };
			result.vertices.resize(vertices);
			result.indices.resize(indices);
			return Vertex2DBufferPointer{ result.vertices.data(), result.indices.data(), 37 };
		};
		result.count = Vertex2DBuilder::TryBuildSmallPolygonFrame(allocate, points, style, widths.x, widths.y, Float4{1, 0.25f, 0.5f, 0.5f}, scale);
		return result;
	}

	JoinMesh BuildJoin(const Array<Vec2>& points, const double width, const JoinStyle style, const float scale = 1, const bool fail = false)
	{
		return BuildJoin(points, Vec2{width * 0.5, width * 0.5}, style, scale, fail);
	}

	// Independent convex clipping oracle: positive intersection area means the
	// mesh would blend a translucent stroke more than once.
	double IntersectionArea(const std::array<Vec2, 3>& a, const std::array<Vec2, 3>& b)
	{
		Array<Vec2> polygon{ a.begin(), a.end() };
		for (size_t edge = 0; edge < 3 && not polygon.empty(); ++edge)
		{
			Array<Vec2> clipped;
			const Vec2 start = b[edge], direction = (b[(edge + 1) % 3] - start);
			for (size_t i = 0; i < polygon.size(); ++i)
			{
				const Vec2 p = polygon[i], q = polygon[(i + 1) % polygon.size()];
				const double dp = direction.cross(p - start), dq = direction.cross(q - start);
				if (dp >= 0) clipped << p;
				if ((dp > 0 && dq < 0) || (dp < 0 && dq > 0)) clipped << (p + (q - p) * (dp / (dp - dq)));
			}
			polygon = std::move(clipped);
		}
		double area = 0;
		for (size_t i = 1; i + 1 < polygon.size(); ++i) area += (polygon[i] - polygon[0]).cross(polygon[i + 1] - polygon[0]);
		return Abs(area) * 0.5;
	}

	double CheckMesh(const JoinMesh& mesh)
	{
		REQUIRE(mesh.count.has_value());
		REQUIRE(*mesh.count == mesh.indices.size());
		REQUIRE(mesh.requests == 1);
		REQUIRE(mesh.indices.size() % 3 == 0);
		for (const auto index : mesh.indices) REQUIRE((37 <= index && index < 37 + mesh.vertices.size()));
		for (const auto& vertex : mesh.vertices)
		{
			CHECK(std::isfinite(vertex.pos.x));
			CHECK(std::isfinite(vertex.pos.y));
			CHECK(vertex.color == Float4{1, 0.25f, 0.5f, 0.5f});
		}
		Array<std::array<Vec2, 3>> triangles;
		double area = 0;
		for (size_t i = 0; i < mesh.indices.size(); i += 3)
		{
			const std::array<Vec2, 3> t{ mesh.vertices[mesh.indices[i] - 37].pos,
				mesh.vertices[mesh.indices[i + 1] - 37].pos, mesh.vertices[mesh.indices[i + 2] - 37].pos };
			const double signedArea = ((t[1] - t[0]).cross(t[2] - t[0]) * 0.5);
			CHECK(signedArea > 0);
			area += signedArea;
			for (const auto& previous : triangles) CHECK(IntersectionArea(t, previous) < 0.00001);
			triangles << t;
		}
		return area;
	}

	constexpr Quad ConcaveGalleryQuad{{-70,-45}, {70,-30}, {0,0}, {-60,45}};
}

TEST_CASE("Renderer2D.join_style_mesh_topology")
{
	const Array<Array<Vec2>> shapes{
		{{40,30}, {280,50}, {120,240}},
		{{40,30}, {280,50}, {260,240}, {60,220}},
		{{80,100}, {240,80}, {240,120}}, // bevel clip
	};
	for (const auto& shape : shapes)
		for (const bool reverse : {false, true})
			for (const double width : {0.25, 4.0, 12.0})
				for (const auto style : {JoinStyle::Miter, JoinStyle::Bevel, JoinStyle::Round})
				{
					CAPTURE(shape.size(), reverse, width, static_cast<int32>(style));
					const auto mesh = BuildJoin(reverse ? shape.reversed() : shape, width, style);
					const double area = CheckMesh(mesh);
					double perimeter = 0;
					for (size_t i = 0; i < shape.size(); ++i) perimeter += shape[i].distanceFrom(shape[(i + 1) % shape.size()]);
					if (style == JoinStyle::Miter) CHECK(area == Catch::Approx(perimeter * width).epsilon(0.0001));
					else CHECK(area <= perimeter * width + 0.01);
				}
}

TEST_CASE("Renderer2D.join_style_concave_quad_mesh")
{
	const Array<Vec2> concave{{0,0}, {100,0}, {50,20}, {0,100}};
	for (const auto style : {JoinStyle::Miter, JoinStyle::Bevel, JoinStyle::Round})
	{
		CAPTURE(style);
		CheckMesh(BuildJoin(concave, 10, style));
	}

	// For the gallery quad, intersecting adjacent parallel offset lines
	// and applying the shoelace formula gives the following outer and
	// inner areas. Allow for Float2 storage in the resulting triangles.
	const auto shape = ConcaveGalleryQuad.vertices();
	for (size_t start = 0; start < 4; ++start)
		for (const bool reverse : {false, true})
		{
			CAPTURE(start, reverse);
			Array<Vec2> points;
			for (size_t i = 0; i < 4; ++i) points << shape[(start + (reverse ? 4 - i : i)) % 4];
			const double centered = CheckMesh(BuildJoin(points, Vec2{0.5, 0.5}, JoinStyle::Miter));
			const double asymmetric = CheckMesh(BuildJoin(points, Vec2{3, 9}, JoinStyle::Miter));
			CHECK(Abs(centered - (5742.93124 - 5360.41838)) < 0.002);
			CHECK(Abs(asymmetric - (9535.25524 - 4462.75469)) < 0.002);
		}

	// The notch at the origin opens to the right. Its inner join faces
	// left, with a radius of 3. The two 5:12:13 offset lines intersect
	// the bevel's x = -3 clipping line at y = +/-2.
	const Array<Vec2> notch{{-120,0}, {120,-50}, {0,0}, {120,50}};
	for (const bool reverse : {false, true})
		for (const auto style : {JoinStyle::Bevel, JoinStyle::Round})
		{
			CAPTURE(reverse, style);
			const auto mesh = BuildJoin(reverse ? notch.reversed() : notch, Vec2{3, 1}, style);
			CheckMesh(mesh);
			size_t count = 0;
			for (const auto& vertex : mesh.vertices)
			{
				const Vec2 p = vertex.pos;
				if (p.x >= 0 || p.lengthSq() > 100) continue;
				++count;
				if (style == JoinStyle::Bevel)
				{
					CHECK(p.x == Catch::Approx(-3));
					CHECK(Abs(p.y) == Catch::Approx(2));
				}
				else CHECK(p.length() == Catch::Approx(3).margin(0.00001));
			}
			if (style == JoinStyle::Bevel) CHECK(count == 2);
			else CHECK(count >= 3);
		}
}

TEST_CASE("Renderer2D.join_style_mesh_rejection_and_failure")
{
	const Array<Array<Vec2>> rejected{
		{}, {{0,0}, {1,1}},
		{{0,0}, {100,0}, {100,0}},
		{{0,0}, {100,0}, {200,0}},
		{{0,0}, {100,0}, {50,2}, {0,100}}, // reflex corner too close to the opposite edge
		{{0,0}, {100,100}, {0,100}, {100,0}},
		{{0,0}, {100,0}, {50,1e-10}},
		{{0,0}, {100,0}, {100,1}, {0,100}}, // short inset edge collapses first
	};
	for (const auto& shape : rejected)
		for (const auto style : {JoinStyle::Miter, JoinStyle::Bevel, JoinStyle::Round})
		{
			const auto mesh = BuildJoin(shape, 10, style);
			CHECK_FALSE(mesh.count.has_value());
			CHECK(mesh.requests == 0);
		}
	const Array<Vec2> square{{0,0}, {100,0}, {100,100}, {0,100}};
	for (const double width : {0.0, -10.0, 100.0, 100.001, 120.0})
	{
		const auto mesh = BuildJoin(square, width, JoinStyle::Miter);
		CHECK_FALSE(mesh.count.has_value());
		CHECK(mesh.requests == 0);
	}
	CHECK(BuildJoin(square, 99.9, JoinStyle::Miter).count.has_value());
	const auto failed = BuildJoin(square, 10, JoinStyle::Miter, 1, true);
	REQUIRE(failed.count.has_value());
	CHECK(*failed.count == 0);
	CHECK(failed.requests == 1);
	CHECK(failed.vertices.empty());
}

TEST_CASE("Renderer2D.join_style_round_scale_and_bevel_threshold")
{
	const Array<Vec2> square{{80,60}, {240,60}, {240,220}, {80,220}};
	for (const double width : {2.0, 20.0, 80.0})
	{
		size_t previous = 0;
		for (const float scale : {0.25f, 1.0f, 4.0f, 8.0f})
		{
			const auto mesh = BuildJoin(square, width, JoinStyle::Round, scale);
			CheckMesh(mesh);
			CHECK(mesh.vertices.size() >= previous);
			previous = mesh.vertices.size();
			const size_t count = (mesh.vertices.size() - 4) / 4;
			for (size_t i = 0; i < 4; ++i)
				for (size_t k = 0; k < count; ++k)
				{
					const Vec2 v = mesh.vertices[4 + i * count + k].pos;
					CHECK(v.distanceFrom(square[i]) == Catch::Approx(width * 0.5).margin(0.00002));
					if (k)
					{
						const Vec2 prev = mesh.vertices[4 + i * count + k - 1].pos;
						const double sagitta = (width * 0.5 - ((v + prev) * 0.5).distanceFrom(square[i])) * scale;
						CHECK(sagitta < 0.5);
					}
				}
		}
	}
	for (const double angle : {20.0_deg, 59.99_deg, 60.01_deg, 90.0_deg})
	{
		const double y = (100 * std::tan(angle * 0.5));
		const Array<Vec2> triangle{{0,0}, {100,-y}, {100,y}};
		const auto bevel = BuildJoin(triangle, 2, JoinStyle::Bevel);
		CheckMesh(bevel);
		double minX = 0;
		for (const auto& v : bevel.vertices) minX = Min(minX, static_cast<double>(v.pos.x));
		const double expected = ((angle < 60.0_deg) ? -1.0 : (-1.0 / std::sin(angle * 0.5)));
		CHECK(minX == Catch::Approx(expected).margin(0.00001));
	}
}

TEST_CASE("Renderer2D.join_style_pattern_batch")
{
	const Array<Vec2> square{{80,60}, {240,60}, {240,220}, {80,220}};
	const Pattern::PolkaDot pattern{ .primary = ColorF{1, 0, 0, 0.5}, .background = ColorF{0, 0, 1, 0.5} };
	for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
	{
		CAPTURE(static_cast<int32>(style));
		const auto normal = CaptureJoin([&] { DrawFrame(square, 20, pattern, style); });
		const auto batch = CaptureJoin([&]
		{
			for (int32 i = 0; i < 16382; ++i) RectF{-10,-10,1,1}.draw();
			DrawFrame(square, 20, pattern, style);
		});
		CHECK(normal == batch);
		if (style == JoinStyle::Miter || style == JoinStyle::Bevel)
		{
			const auto old = CaptureJoin([&] { DrawClosedLineStringFallback(square, style, 20, pattern); });
			CHECK(normal == old);
		}
	}
	for (const bool reversed : {false, true})
	{
		const auto shape = reversed ? square.reversed() : square;
		const auto zoom = CaptureJoin([&]
		{
			const Transformer2D transform{Mat3x2::Scale(4, Vec2{160,140})};
			const Array<Vec2> small{{140,120}, {180,120}, {180,160}, {140,160}};
			DrawFrame(reversed ? small.reversed() : small, 5, ColorF{1,0.5}, JoinStyle::Round);
		});
		const auto direct = CaptureJoin([&] { DrawFrame(shape, 20, ColorF{1,0.5}, JoinStyle::Round); });
		CHECK(zoom == direct);
	}
}

TEST_CASE("Renderer2D.join_style_default_bevel_and_single_composite")
{
	const Array<Array<Vec2>> shapes{
		{{80,140}, {240,120}, {240,160}}, // acute tip
		{{80,60}, {240,80}, {130,210}},
		{{80,60}, {240,60}, {240,220}, {80,220}},
		{{80,60}, {240,80}, {150,110}, {100,210}}, // concave
		{{80,60}, {240,210}, {80,210}, {240,60}}, // crossing
	};
	const ColorF ink{1, 0.5};
	const auto reference = CaptureJoin([&] { Rect{0,0,32,32}.draw(ink); });
	const int32 single = reference[16][16].r;
	const Pattern::PolkaDot pattern{ .primary = ColorF{1,0,0,0.5}, .background = ColorF{0,0,1,0.5} };
	for (const auto& points : shapes)
		for (const double width : {1.0, 20.0, 220.0})
		{
			CAPTURE(points, width);
			const auto check = [&](const auto& shape, const auto& fill)
			{
				const auto expected = CaptureJoin([&] { shape.drawFrame(width, fill, JoinStyle::Bevel); });
				const auto omitted = CaptureJoin([&] { shape.drawFrame(width, fill); });
				CHECK(omitted == expected);
				int32 maximum = 0;
				for (const Color pixel : omitted) maximum = std::max({maximum, int32(pixel.r), int32(pixel.g), int32(pixel.b)});
				CHECK(maximum <= single + 1);
			};
			if (points.size() == 3)
			{
				const Triangle shape{points[0], points[1], points[2]};
				check(shape, ink);
				check(shape, pattern);
			}
			else
			{
				const Quad shape{points[0], points[1], points[2], points[3]};
				check(shape, ink);
				check(shape, pattern);
			}

		}
}

TEST_CASE("Renderer2D.join_style_common_convex_frames")
{
	const double h = (100 * std::sqrt(3.0));
	const Array<Array<Vec2>> shapes{
		{{-100,-h/3}, {100,-h/3}, {0,2*h/3}}, // equilateral, side 200
		{{-120,-60}, {120,-60}, {120,60}, {-120,60}}, // rectangle
		{{-80,-60}, {80,-60}, {120,60}, {-120,60}}, // trapezoid
		{{-120,-60}, {80,-60}, {120,60}, {-80,60}}, // parallelogram
		{{0,-60}, {100,0}, {0,60}, {-100,0}}, // rhombus
	};
	// Independent analytic inset-collapse widths. Stay clear of equality, where
	// double rounding can change which side of the strict topology check is used.
	const double limits[]{2*h/3, 120, 120, 120, 12000/std::sqrt(13600.0)};
	for (size_t i = 0; i < shapes.size(); ++i)
		for (int32 degrees = 0; degrees < 360; degrees += 15)
			for (const bool reverse : {false, true})
			{
				auto points = shapes[i].map([&](const Vec2 p) { return p.rotated(Math::ToRadians(degrees)) + Vec2{320,240}; });
				if (reverse) points.reverse();
				for (const double width : {0.5, 1.0, 2.0, 4.0, 8.0, 12.0, 20.0, 40.0, 80.0})
				{
					CAPTURE(i, degrees, reverse, width);
					const auto mesh = BuildJoin(points, width, JoinStyle::Bevel);
					REQUIRE(mesh.count.has_value());
					CHECK(mesh.requests == 1);
					CHECK(*mesh.count > 0);
					if (width == 20.0) CheckMesh(mesh);
					if (i == 0) CHECK(mesh.vertices.size() == 6); // No clipped tips at 60 degrees.
				}
				CHECK(BuildJoin(points, limits[i] * 0.999, JoinStyle::Bevel).count.has_value());
				const auto collapsed = BuildJoin(points, limits[i] * 1.001, JoinStyle::Bevel);
				if (points.size() == 3)
				{
					CheckMesh(collapsed);
					CHECK(collapsed.vertices.size() == 3);
				}
				else
				{
					CHECK_FALSE(collapsed.count.has_value());
					CHECK(collapsed.requests == 0);
				}
			}
}

TEST_CASE("Renderer2D.join_style_triangle_inradius")
{
	// The 30-40-50 triangle has area 600 and inradius 10. At inner width 9
	// its hole still has area 6, regardless of the outer join.
	constexpr Vec2 shape[]{{0,0}, {40,0}, {0,30}};
	for (size_t start = 0; start < 3; ++start)
		for (const bool reverse : {false, true})
			for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
			{
				CAPTURE(start, reverse, style);
				Array<Vec2> points{shape[start], shape[(start + 1) % 3], shape[(start + 2) % 3]};
				if (reverse) points.reverse();
				const auto ring = BuildJoin(points, Vec2{9, 5}, style);
				const auto filled = BuildJoin(points, Vec2{10, 5}, style);
				const auto wide = BuildJoin(points, Vec2{100, 5}, style);
				const double ringArea = CheckMesh(ring);
				const double area = CheckMesh(filled);
				const double wideArea = CheckMesh(wide);
				CHECK(ringArea == Catch::Approx(area - 6).margin(0.0001));
				CHECK(wideArea == Catch::Approx(area).margin(0.0001));
				CHECK(ring.vertices.size() == filled.vertices.size() + 3);
				CHECK(filled.indices.size() == (filled.vertices.size() - 2) * 3);
				if (style == JoinStyle::Miter) CHECK(area == Catch::Approx(1350));

				const auto innerOnly = BuildJoin(points, Vec2{10, 0}, style);
				const double innerOnlyArea = CheckMesh(innerOnly);
				CHECK(innerOnlyArea == Catch::Approx(600));
				CHECK(innerOnly.vertices.size() == 3);
			}

	const Array<Vec2> points{shape[0], shape[1], shape[2]};
	for (const double width : {0.0, -12.0})
		for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
			CHECK_FALSE(BuildJoin(points, width, style).count.has_value());
	const auto failed = BuildJoin(points, 20, JoinStyle::Round, 1, true);
	REQUIRE(failed.count.has_value());
	CHECK(*failed.count == 0);
	CHECK(failed.requests == 1);
}

TEST_CASE("Renderer2D.join_style_equilateral_threshold")
{
	const double h = (100 * std::sqrt(3.0));
	const Array<Vec2> triangle{{-100,-h/3}, {100,-h/3}, {0,2*h/3}};
	for (const int32 degrees : {0, 30, 90, 165})
		for (const double width : {20.0, 180.0})
		{
			const auto points = triangle.map([&](const Vec2 p) { return p.rotated(Math::ToRadians(degrees)) + Vec2{320,240}; });
			CAPTURE(degrees, width);
			const auto expected = CaptureJoin([&] { DrawFrame(points, width, ColorF{1,0.5}, JoinStyle::Miter); });
			const auto actual = CaptureJoin([&] { DrawFrame(points, width, ColorF{1,0.5}, JoinStyle::Bevel); });
			const auto fallback = CaptureJoin([&] { DrawClosedLineStringFallback(points, JoinStyle::Bevel, width, ColorF{1,0.5}); });
			CheckBoundaryPixels(actual, expected);
			CheckBoundaryPixels(fallback, expected);
		}
}

TEST_CASE("Renderer2D.join_style_deterministic_topologies")
{
	std::minstd_rand rng{20261014};
	size_t accepted = 0, rejected = 0;
	for (size_t i = 0; i < 120; ++i)
	{
		Array<Vec2> points;
		for (size_t k = 0; k < 3 + (i % 2); ++k)
			points << Vec2{static_cast<double>(rng() % 241), static_cast<double>(rng() % 241)};
		for (const double width : {0.5, 12.0, 160.0})
			for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
			{
				CAPTURE(i, width, static_cast<int32>(style));
				const auto mesh = BuildJoin(points, width, style);
				if (mesh.count)
				{
					++accepted;
					const double area = CheckMesh(mesh);
					if (style == JoinStyle::Miter)
					{
						if (points.size() == 3)
						{
							const Triangle tri{points[0], points[1], points[2]};
							const double ratio = (width * 0.5 / tri.inradius());
							const double outer = (1.0 + ratio), inner = Max(1.0 - ratio, 0.0);
							CHECK(area == Catch::Approx(tri.area() * (outer * outer - inner * inner)).epsilon(0.0002));
						}
						else
						{
							const Quad quad{points[0], points[1], points[2], points[3]};
							CHECK(area == Catch::Approx(quad.perimeter() * width).epsilon(0.0002));
						}
					}
				}
				else
				{
					++rejected;
					CHECK(mesh.requests == 0);
				}
			}
	}
	CHECK(accepted > 100);
	CHECK(rejected > 100);
}

TEST_CASE("Renderer2D.join_style_fallback_matches_reference")
{
	const Array<Array<Vec2>> shapes{
		{{80,60}, {240,80}, {150,110}, {100,210}},
		{{80,60}, {240,210}, {80,210}, {240,60}},
		{{80,100}, {240,100}, {240,100}, {80,200}},
		{{80,100}, {240,100}, {160,100}},
		{{80,100}, {80,100}, {80,100}},
	};
	for (const auto& shape : shapes)
		for (const double width : {-12.0, 0.0, 180.0})
			for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
			{
				REQUIRE_FALSE(BuildJoin(shape, width, style).count.has_value());
				const auto expected = CaptureJoin([&] { DrawClosedLineStringFallback(shape, style, width, ColorF{1,0.5}); });
				const auto actual = CaptureJoin([&] { DrawFrame(shape, width, ColorF{1,0.5}, style); });
				CHECK(actual == expected);
			}
}

TEST_CASE("Renderer2D.join_style_crossed_quad_two_holes")
{
	// The buffered stroke has two holes. Its crossing must be covered only once.
	constexpr Quad crossed{ {80,60}, {240,220}, {80,220}, {240,60} };
	const ColorF ink{1, 0.5};
	const PatternParameters dots = Pattern::PolkaDot{.primary = ink, .background = ColorF{1, 0, 0, 0.5}};
	const auto image = CaptureJoin([&]
	{
		Rect{0, 0, 32, 32}.draw(ink);
		crossed.drawFrame(16, ink, JoinStyle::Miter);
		crossed.movedBy(280, 0).drawFrame(16, dots, JoinStyle::Miter);
	});
	REQUIRE(image.width() >= 540);
	REQUIRE(image.height() >= 240);
	const int32 single = image[16][16].r;
	REQUIRE(single > 0);
	for (const int32 x : {160, 440})
	{
		CAPTURE(x);
		CHECK(image[90][x] == Palette::Black);
		CHECK(image[190][x] == Palette::Black);
		for (const int32 y : {60, 140, 220})
		{
			CAPTURE(y);
			CHECK(Abs(image[y][x].r - single) <= 1);
		}
	}
}

TEST_CASE("Renderer2D.join_style_round_transition")
{
	// The square loses its entire inset, the trapezoid loses its short edge,
	// and the triangle switches from a ring to a filled fan at its inradius.
	// These widths avoid unrelated arc-quality step thresholds.
	const Array<Array<Vec2>> shapes{
		{{-10.5,-10.5}, {10.5,-10.5}, {10.5,10.5}, {-10.5,10.5}},
		{{-30,-20}, {30,-20}, {30,-10}, {-30,20}},
		{{-16,-12}, {16,-12}, {0,20}},
	};
	const double limits[]{21.0, 10.0 * (std::sqrt(5.0) - 1.0), 64.0 / (1.0 + std::sqrt(5.0))};
	for (size_t i = 0; i < shapes.size(); ++i)
	{
		const auto& shape = shapes[i];
		for (const float scale : {1.0f, 4.0f, 8.0f})
			for (const bool reverse : {false, true})
			{
				CAPTURE(i, scale, reverse, limits[i]);
				const auto points = reverse ? shape.reversed() : shape;
				const double beforeWidth = limits[i] - 0.001, afterWidth = limits[i] + 0.001;
				const auto ring = BuildJoin(points, beforeWidth, JoinStyle::Round, scale);
				REQUIRE(ring.count.has_value());
				CHECK(ring.indices.size() == ring.vertices.size() * 3);
				const auto collapsed = BuildJoin(points, afterWidth, JoinStyle::Round, scale);
				REQUIRE(collapsed.count.has_value() == (shape.size() == 3));
				if (collapsed.count) CHECK(collapsed.indices.size() == (collapsed.vertices.size() - 2) * 3);
				const auto capture = [&](const double width)
				{
					return CaptureJoin([&]
					{
						const Transformer2D transform{Mat3x2::Scale(scale).translated(400,300)};
						DrawFrame(points, width, ColorF{1,0.5}, JoinStyle::Round);
					});
				};
				const auto before = capture(beforeWidth), after = capture(afterWidth);
				size_t receding = 0;
				for (int32 y = 0; y < before.height(); ++y)
					for (int32 x = 0; x < before.width(); ++x)
						if (before[y][x].r > after[y][x].r + 1) ++receding;
				CHECK(receding == 0);
			}
	}
}

TEST_CASE("Renderer2D.join_style_wide_bevel_regression")
{
	// This closed stroke formerly failed libc++'s strict-weak-ordering check
	// in Boost's cluster sorting. Its inset has disappeared at width 160.
	const Array<Vec2> shape{{61,93}, {22,119}, {7,208}, {221,152}};
	constexpr double radius = 80;

	// Independent oracle: intersect the outward support half-planes, then the
	// bisector clipping planes for angles below 60 degrees. No Boost stroke
	// construction, join mesh, or tolerance-based angular sorting is used here.
	Array<Vec2> outline{{-1000,-1000}, {1000,-1000}, {1000,1000}, {-1000,1000}};
	const auto clip = [&](const Vec2 normal, const double offset)
	{
		Array<Vec2> result;
		for (size_t i = 0; i < outline.size(); ++i)
		{
			const Vec2 p = outline[i], q = outline[(i + 1) % outline.size()];
			const double dp = p.dot(normal) - offset, dq = q.dot(normal) - offset;
			if (dp <= 0) result << p;
			if ((dp < 0 && dq > 0) || (dp > 0 && dq < 0)) result << (p + (q - p) * (dp / (dp - dq)));
		}
		outline = std::move(result);
	};
	std::array<Vec2, 4> normals;
	for (size_t i = 0; i < 4; ++i)
	{
		const Vec2 d = (shape[(i + 1) % 4] - shape[i]).normalized();
		normals[i] = Vec2{-d.y, d.x}; // this input is counterclockwise in screen coordinates
		clip(normals[i], shape[i].dot(normals[i]) + radius);
	}
	for (size_t i = 0; i < 4; ++i)
	{
		const Vec2 a = normals[(i + 3) % 4], b = normals[i];
		if (a.dot(b) < -0.5)
		{
			const Vec2 bisector = (a + b).normalized();
			clip(bisector, shape[i].dot(bisector) + radius);
		}
	}
	REQUIRE(outline.size() == 5);
	const Polygon expectedPolygon{outline};
	REQUIRE(expectedPolygon.area() == Catch::Approx(79956.8081345733).margin(0.000001));
	const auto expected = CaptureJoin([&]
	{
		const Transformer2D transform{Mat3x2::Translate(160,80)};
		expectedPolygon.draw(ColorF{1,0.5});
	});
	for (const bool reverse : {false, true})
		for (size_t start = 0; start < 4; ++start)
		{
			CAPTURE(reverse, start);
			Array<Vec2> points;
			for (size_t i = 0; i < 4; ++i) points << shape[(start + i) % 4];
			if (reverse) points.reverse();
			REQUIRE_FALSE(BuildJoin(points, radius * 2, JoinStyle::Bevel).count.has_value());
			const auto actual = CaptureJoin([&]
			{
				const Transformer2D transform{Mat3x2::Translate(160,80)};
				DrawFrame(points, radius * 2, ColorF{1,0.5}, JoinStyle::Bevel);
			});
			CheckBoundaryPixels(actual, expected);
		}
}

TEST_CASE("Renderer2D.join_style_round_wide_scaling")
{
	const Array<Array<Vec2>> shapes{
		{{80,60}, {240,80}, {150,110}, {100,210}}, // concave
		{{80,60}, {240,210}, {80,210}, {240,60}}, // crossing
		{{80,60}, {240,80}, {130,210}}, // collapsed inset
	};
	for (const auto& shape : shapes)
		for (const bool reverse : {false, true})
		{
			const auto points = reverse ? shape.reversed() : shape;
			REQUIRE(BuildJoin(points, 180, JoinStyle::Round).count.has_value() == (points.size() == 3));
			const auto direct = CaptureJoin([&] { DrawFrame(points, 180, ColorF{1,0.5}, JoinStyle::Round); });
			const auto scaled = CaptureJoin([&]
			{
				Array<Vec2> small;
				for (const auto p : points) small << p * 0.25;
				const Transformer2D transform{Mat3x2::Scale(4)};
				DrawFrame(small, 45, ColorF{1,0.5}, JoinStyle::Round);
			});
			CHECK(direct == scaled);
		}
}

namespace
{
	// CPU distance AA and GPU chord/MSAA coverage differ at corners. Compare
	// uniform full/empty regions away from the AA boundary, and check that even
	// boundary pixels never exceed one application of the translucent color.
	void CheckFrameRegions(const Image& actual, const Image& expected, const uint32 single, const Point origin = {0, 0})
	{
		size_t interiorErrors = 0;
		uint32 maximum = 0;
		for (int32 y = 0; y < expected.height(); ++y)
			for (int32 x = 0; x < expected.width(); ++x)
			{
				const uint32 red = actual[origin.y + y][origin.x + x].r;
				maximum = Max(maximum, red);
				if (!x || !y || x + 1 == expected.width() || y + 1 == expected.height()) continue;
				const int32 value = expected[y][x].r;
				if (Abs(int32(red) - value) <= 1 || (value != 0 && value != int32(single))) continue;
				bool uniform = true;
				for (int32 dy = -1; dy <= 1; ++dy)
					for (int32 dx = -1; dx <= 1; ++dx) uniform &= (expected[y + dy][x + dx].r == value);
				interiorErrors += uniform;
			}
		CHECK(interiorErrors == 0);
		CHECK(maximum <= single + 1);
	}
}

TEST_CASE("Renderer2D.join_style_concave_quad_hole")
{
	// Keep the gallery's local coordinates. Adding the screen translation to
	// the vertices used to hide a filled hole for orders CDAB and DCBA.
	constexpr Quad shape = ConcaveGalleryQuad;
	constexpr Size tile{200, 140}; // Includes the full 10-pixel outward miter.
	constexpr Point center{88, 66};
	const auto origin = [&](int32 cell) { return Point{(cell % 4) * tile.x, (cell / 4) * tile.y}; };
	const ColorF ink{1, 0.5};
	// Both pattern colors have identical red coverage even where the dots blend.
	const PatternParameters dots = Pattern::PolkaDot{.primary = ink, .background = ColorF{1, 0, 0, 0.5}};
	const auto reference = CaptureJoin([&] { Rect{0, 0, 32, 32}.draw(ink); });
	REQUIRE(reference.width() >= 4 * tile.x);
	REQUIRE(reference.height() >= 4 * tile.y);
	const uint32 single = reference[16][16].r;
	REQUIRE(single > 0);

	struct Frame { double inner, outer; bool centered = false; };
	enum class DrawMode { Solid, Dots, Fallback };
	// At outer width 10 the acute corner no longer clears the opposite edge.
	constexpr Frame frames[] = {{0.5, 0.5, true}, {0.5, 0.5}, {3, 9}, {3, 10}, {3, 0}, {0, 9}};
	for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
		for (const auto frame : frames)
		{
			CAPTURE(style, frame.inner, frame.outer, frame.centered);
			Image expected{tile, Palette::Black};
			shape.movedBy(center).overwriteFrame(expected, style, frame.inner, frame.outer, Color{single});
			for (const auto mode : {DrawMode::Solid, DrawMode::Dots, DrawMode::Fallback})
			{
				CAPTURE(mode);
				const auto actual = CaptureJoin([&]
				{
					// Columns vary the starting corner. Rows cover both windings
					// with and without a compensated input translation.
					for (int32 cell = 0; cell < 16; ++cell)
					{
						const Point shift = (cell < 8 ? Point{0, 0} : Point{100, 100});
						const int32 step = ((cell / 4) % 2 == 0 ? 1 : -1);
						const auto p = [&](int32 i) { return shape.vertexAtIndex((cell + i * step) % 4) + shift; };
						const Quad q{p(0), p(1), p(2), p(3)};
						const Transformer2D transform{Mat3x2::Translate(origin(cell) + center - shift)};
						const auto draw = [&](const auto& fill)
						{
							if (frame.centered) q.drawFrame(1, fill, style);
							else q.drawFrame(frame.inner, frame.outer, fill, style);
						};
						if (mode == DrawMode::Fallback)
						{
							if (frame.centered) DrawClosedLineStringFallback(q.vertices(), style, 1, ink);
							else DrawSmallPolygonFrameFallback(q.vertices(), style, frame.inner, frame.outer, ink);
						}
						else if (mode == DrawMode::Dots) draw(dots);
						else draw(ink);
					}
				});
				for (int32 cell = 0; cell < 16; ++cell)
				{
					CAPTURE(cell);
					const Point at = origin(cell) + center;
					CHECK(actual[at.movedBy(-35, -10)] == Palette::Black);
					// A one-pixel stroke has no uniform 3x3 filled neighborhood.
					// Require coverage near every edge midpoint independently.
					for (size_t edge = 0; edge < 4; ++edge)
					{
						CAPTURE(edge);
						const Point mid = (at + shape.sideAtIndex(edge).center()).asPoint();
						bool covered = false;
						for (int32 y = mid.y - 1; y <= mid.y + 1; ++y)
							for (int32 x = mid.x - 1; x <= mid.x + 1; ++x) covered |= (actual[y][x].r != 0);
						CHECK(covered);
					}
					CheckFrameRegions(actual, expected, single, origin(cell));
				}
			}
		}
}

TEST_CASE("Renderer2D.join_style_thin_concave_quad")
{
	// Simplifying a closed ring relative to its buffer radius can leave a
	// single point. The hole is gone here, but the long strip must remain.
	constexpr Vec2 points[]{{-100,0}, {100,-0.001}, {0,0}, {100,0.001}};
	for (const auto style : {JoinStyle::Round, JoinStyle::Bevel})
	{
		CAPTURE(style);
		const auto image = CaptureJoin([&]
		{
			for (int32 i = 0; i < 8; ++i)
			{
				const Transformer2D transform{Mat3x2::Translate(140, 20 + 20 * i)};
				const auto p = [&](int32 k) { return points[(i + ((i < 4) ? k : -k)) % 4]; };
				Quad{p(0), p(1), p(2), p(3)}.drawFrame(8, ColorF{1, 0.5}, style);
			}
		});
		for (int32 i = 0; i < 8; ++i)
		{
			CAPTURE(i);
			const int32 y = 20 + 20 * i;
			CHECK(image[y][60].r == Catch::Approx(128).margin(1));
			CHECK(image[y][220].r == Catch::Approx(128).margin(1));
			CHECK(image[y + 6][140] == Palette::Black);
		}
	}
}

TEST_CASE("Renderer2D.join_style_inner_outer_regions")
{
	const Array<Array<Vec2>> shapes{
		{{80, 60}, {240, 80}, {130, 210}},
		{{80, 140}, {240, 120}, {240, 160}},
		{{80, 60}, {240, 60}, {240, 220}, {80, 220}},
		{{80, 60}, {240, 80}, {150, 110}, {100, 210}},
		{{80, 60}, {240, 210}, {80, 210}, {240, 60}},
	};
	const ColorF ink{1, 0.5};
	const auto reference = CaptureJoin([&] { Rect{0, 0, 32, 32}.draw(ink); });
	const uint32 single = reference[16][16].r;
	for (size_t i = 0; i < shapes.size(); ++i)
		for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
			for (const Vec2 widths : {Vec2{0, 12}, Vec2{12, 0}, Vec2{4, 16}, Vec2{160, 8}})
			{
				CAPTURE(i, style, widths);
				const auto& p = shapes[i];
				const auto check = [&](const auto& shape, const auto& reverse)
				{
					const auto actual = CaptureJoin([&] { shape.drawFrame(widths.x, widths.y, ink, style); });
					const auto reversed = CaptureJoin([&] { reverse.drawFrame(widths.x, widths.y, ink, style); });
					const auto fallback = CaptureJoin([&] { DrawSmallPolygonFrameFallback(p, style, widths.x, widths.y, ink); });
					CheckBoundaryPixels(actual, reversed);
					CheckBoundaryPixels(actual, fallback);
					Image expected{actual.size(), Palette::Black};
					shape.overwriteFrame(expected, style, widths.x, widths.y, Color{single});
					CheckFrameRegions(actual, expected, single);
				};
				if (p.size() == 3) check(Triangle{p[0], p[1], p[2]}, Triangle{p[2], p[1], p[0]});
				else check(Quad{p[0], p[1], p[2], p[3]}, Quad{p[3], p[2], p[1], p[0]});
			}
}

TEST_CASE("Renderer2D.join_style_crossed_frame_seam")
{
	const Array<Vec2> points{ { 80, 60 }, { 240, 210 }, { 80, 210 }, { 240, 60 } };
	const ColorF ink{ 1, 0.5 };
	for (const Vec2 widths : { Vec2{ 160, 8 }, Vec2{ 8, 160 }, Vec2{ 160, 160 } })
	{
		const auto capture = [&](const Array<Vec2>& p)
		{
			return CaptureJoin([&] { DrawSmallPolygonFrameFallback(p, JoinStyle::Bevel, widths.x, widths.y, ink); });
		};
		const auto reference = capture(points);
		CHECK(reference[135][160].r > 0);
		auto path = points.reversed();
		for (int32 i = 0; i < 4; ++i)
		{
			CAPTURE(widths, i);
			CheckBoundaryPixels(capture(path), reference);
			std::rotate(path.begin(), (path.begin() + 1), path.end());
		}
	}

	// A rotated crossing whose broad stroke used to lose its exterior ring.
	const Array<Vec2> rotated{
		{ 80, 60 }, { 130.95492183516336, 147.22126432523226 },
		{ 58.551561602811482, 122.29078810227469 }, { 152.40336023235187, 84.93047622295758 }
	};
	const auto wide = CaptureJoin([&] { DrawClosedLineStringFallback(rotated, JoinStyle::Bevel, 320, ink); });
	CHECK(wide[104][105].r > 0);
}

TEST_CASE("Renderer2D.join_style_inner_outer_common_meshes")
{
	const double h = (100 * std::sqrt(3.0));
	const Array<Array<Vec2>> shapes{
		{{-100, -h/3}, {100, -h/3}, {0, 2*h/3}},
		{{-120, -60}, {120, -60}, {120, 60}, {-120, 60}},
		{{-80, -60}, {80, -60}, {120, 60}, {-120, 60}},
		{{-120, -60}, {80, -60}, {120, 60}, {-80, 60}},
		{{0, -60}, {100, 0}, {0, 60}, {-100, 0}},
	};
	for (size_t i = 0; i < shapes.size(); ++i)
		for (int32 degrees = 0; degrees < 360; degrees += 15)
			for (const bool reverse : {false, true})
				for (const Vec2 widths : {Vec2{0, 20}, Vec2{20, 0}, Vec2{4, 16}, Vec2{16, 4}, Vec2{40, 200}})
					for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
					{
						CAPTURE(i, degrees, reverse, widths, style);
						auto points = shapes[i].map([&](Vec2 p) { return p.rotated(Math::ToRadians(degrees)) + Vec2{320, 240}; });
						if (reverse) points.reverse();
						const auto mesh = BuildJoin(points, widths, style);
						REQUIRE(mesh.count.has_value());
						CHECK(mesh.requests == 1);
						CHECK(*mesh.count > 0);
						if (degrees == 0) CheckMesh(mesh);
					}
}

TEST_CASE("Renderer2D.join_style_inner_outer_defaults_patterns_and_no_ops")
{
	const ColorF ink{1, 0.5};
	const PatternParameters pattern = Pattern::PolkaDot{.primary = ink, .background = ColorF{0.3, 0.8, 1, 0.5}};
	const auto blank = CaptureJoin([] {});
	const auto check = [&](const auto& shape)
	{
		for (const Vec2 widths : {Vec2{4, 16}, Vec2{160, 0}})
		{
			const auto solid = CaptureJoin([&] { shape.drawFrame(widths.x, widths.y, ink); });
			const auto explicitSolid = CaptureJoin([&] { shape.drawFrame(widths.x, widths.y, ink, JoinStyle::Bevel); });
			CHECK(solid == explicitSolid);
			const auto omitted = CaptureJoin([&] { shape.drawFrame(widths.x, widths.y, pattern); });
			const auto explicitPattern = CaptureJoin([&] { shape.drawFrame(widths.x, widths.y, pattern, JoinStyle::Bevel); });
			CHECK(omitted == explicitPattern);
			const auto rollover = CaptureJoin([&]
			{
				for (int32 i = 0; i < 16382; ++i) RectF{-10, -10, 1, 1}.draw();
				shape.drawFrame(widths.x, widths.y, pattern);
			});
			CHECK(rollover == omitted);
		}
		for (const auto style : {JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter})
		{
			const auto noOp = CaptureJoin([&]
			{
				shape.drawFrame(0, 0, ink, style);
				shape.drawFrame(-1, 4, ink, style);
				shape.drawFrame(4, -1, pattern, style);
				Triangle{80, 80, 120, 120, 160, 160}.drawFrame(4, 8, ink, style);
				Quad{80, 80, 120, 80, 80, 80, 80, 120}.drawFrame(4, 8, pattern, style);
			});
			CHECK(noOp == blank);
		}
	};
	check(Triangle{80, 60, 240, 80, 130, 210});
	check(Quad{80, 60, 240, 210, 80, 210, 240, 60});
}
