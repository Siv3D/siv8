//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder.hpp"
# include <cmath>

namespace
{
	using Index = Vertex2D::IndexType;
	const Float2 Center{ 17.25f, -13.5f }, UnwrittenUV{ -7, -8 };
	const Float4 Color0{ 0.1f, 0.2f, 0.7f, 0.35f }, Color1{ 0.8f, 0.5f, 0.3f, 0.9f };

	struct Mesh
	{
		Array<Vertex2D> vertices;
		Array<Index> indices;
	};

	template <class Build>
	Mesh Capture(Build&& build)
	{
		Mesh mesh;
		Vertex2D guard;
		guard.set(-123, -456, UnwrittenUV.x, UnwrittenUV.y, Float4{ -1, -2, -3, -4 });
		uint32 requests = 0;
		const auto allocate = [&](const uint16 vertices, const uint32 indices)
		{
			++requests;
			mesh.vertices.assign((vertices + size_t{ 2 }), guard);
			mesh.indices.assign((indices + size_t{ 2 }), Index{ 65535 });
			return Vertex2DBufferPointer{ (mesh.vertices.data() + 1), (mesh.indices.data() + 1), 37 };
		};
		const uint32 count = build(allocate);
		REQUIRE(requests == 1);
		REQUIRE(mesh.indices.size() == (count + size_t{ 2 }));
		for (const auto* vertex : { &mesh.vertices.front(), &mesh.vertices.back() })
		{
			CHECK(vertex->pos == guard.pos);
			CHECK(vertex->tex == guard.tex);
			CHECK(vertex->color == guard.color);
		}
		CHECK(mesh.indices.front() == 65535);
		CHECK(mesh.indices.back() == 65535);
		mesh.vertices.pop_back();
		mesh.vertices.erase(mesh.vertices.begin());
		mesh.indices.pop_back();
		mesh.indices.erase(mesh.indices.begin());
		for (const auto& vertex : mesh.vertices) CHECK(vertex.tex == UnwrittenUV);
		return mesh;
	}

	Vec2 Unit(const double angle)
	{
		return{ std::sin(angle), -std::cos(angle) };
	}

	void CheckPosition(const Float2 actual, const Vec2 expected)
	{
		CHECK(std::abs(actual.x - expected.x) < 0.0001);
		CHECK(std::abs(actual.y - expected.y) < 0.0001);
	}

	void CheckColor(const Float4 actual, const Float4 expected)
	{
		CHECK(std::abs(actual.x - expected.x) < 0.000002f);
		CHECK(std::abs(actual.y - expected.y) < 0.000002f);
		CHECK(std::abs(actual.z - expected.z) < 0.000002f);
		CHECK(std::abs(actual.w - expected.w) < 0.000002f);
	}

	void CheckFan(const Mesh& mesh, const size_t firstVertex, const size_t firstIndex, const size_t points,
		const Vec2 center, const Vec2 rimCenter, const Vec2 radii, const double start, const double sweep)
	{
		REQUIRE((firstVertex + points + 1) <= mesh.vertices.size());
		REQUIRE((firstIndex + (points - 1) * 3) <= mesh.indices.size());
		CheckPosition(mesh.vertices[firstVertex].pos, center);
		for (size_t i = 0; i < points; ++i)
		{
			const Vec2 unit = Unit(start + sweep * i / (points - 1));
			CheckPosition(mesh.vertices[firstVertex + 1 + i].pos, rimCenter + unit * radii);
		}
		for (size_t i = 0; i + 1 < points; ++i)
		{
			CHECK(mesh.indices[firstIndex + i * 3] == (37 + firstVertex));
			CHECK(mesh.indices[firstIndex + i * 3 + 1] == (38 + firstVertex + i));
			CHECK(mesh.indices[firstIndex + i * 3 + 2] == (39 + firstVertex + i));
		}
	}
}

TEST_CASE("Vertex2DBuilder.arc_vertices_pies_and_segments")
{
	for (const float radius : { 0.0f, 1.0f, 37.0f })
	for (const float scale : { 0.0f, 1.0f, 8.0f, 512.0f })
	for (const float start : { -0.37f, 7.4f })
	for (const float sweep : { -Math::TwoPiF, -4.3f, -0.003f, 0.003f, Math::PiF, Math::TwoPiF })
	for (int32 shape = 0; shape < 3; ++shape)
	{
		CAPTURE(radius, scale, start, sweep, shape);
		const auto mesh = Capture([&](const BufferCreatorFunc& allocate)
		{
			using namespace Vertex2DBuilder;
			if (shape == 0) return BuildCirclePie(allocate, Center, radius, start, sweep, Color0, Color1, scale);
			if (shape == 1) return BuildEllipsePie(allocate, Center, radius, radius / 4, start, sweep, Color0, Color1, scale);
			return BuildCircleSegment(allocate, Center, radius, start, sweep, Color0, scale);
		});
		const size_t points = (mesh.vertices.size() - 1);
		REQUIRE(points >= ((shape == 2) ? 5 : 2));
		CHECK(mesh.indices.size() == ((points - 1) * 3));
		const Vec2 fanCenter = ((shape == 2) ? (Vec2{ Center } + (Unit(start) + Unit(double(start) + sweep)) * (radius * 0.5)) : Vec2{ Center });
		CheckFan(mesh, 0, 0, points, fanCenter, Center, { radius, ((shape == 1) ? radius / 4 : radius) },
			double(start) + Min(sweep, 0.0f), std::abs(double(sweep)));
		CHECK(mesh.vertices[0].color == Color0);
		for (size_t i = 1; i <= points; ++i) CHECK(mesh.vertices[i].color == ((shape == 2) ? Color0 : Color1));
	}
}

TEST_CASE("Vertex2DBuilder.arc_vertices_solid_caps")
{
	const Float2 end = (Center + Float2{ 4, 3 });
	for (const float scale : { 0.0f, 1.0f, 2.0f, 2.001f, 4.0f, 4.001f, 8.0f, 472.0f, 512.0f, 2048.0f })
	{
		CAPTURE(scale);
		const auto mesh = Capture([&](const BufferCreatorFunc& allocate)
		{
			return Vertex2DBuilder::BuildLine(allocate, LineCap::Round, LineCap::Round, Center, end, 2, { Color0, Color1 }, scale);
		});
		const auto circle = Capture([&](const BufferCreatorFunc& allocate)
		{
			return Vertex2DBuilder::BuildCircle(allocate, { 0, 0 }, 1, ColorFillDirection::InOut, Color0, Color0, scale);
		});
		const size_t quarter = Vertex2DBuilder::CalculateCircleQuality(scale);
		REQUIRE(circle.vertices.size() == (4 * quarter + 1));
		const size_t capVertices = (2 * quarter - 1);
		REQUIRE(mesh.vertices.size() == (4 + 2 * capVertices));
		REQUIRE(mesh.indices.size() == (6 + 6 * capVertices));
		const double start = std::atan2(-0.6, -0.8);
		for (size_t cap = 0; cap < 2; ++cap)
		{
			const Vec2 center = (cap ? end : Center);
			const double angle = (start + cap * Math::Pi);
			const size_t first = (4 + cap * capVertices);
			const size_t index = (6 + cap * capVertices * 3);
			// Both ends of the first triangle's base are body vertices.
			CHECK(mesh.indices[index] == (37 + (cap ? 3 : 0)));
			CHECK(mesh.indices[index + 2] == (37 + (cap ? 2 : 1)));
			for (size_t i = 0; i < capVertices; ++i)
			{
				const double delta = ((i / 2 + 1) * Math::HalfPi / quarter);
				const auto& v = mesh.vertices[first + i];
				// The cap follows the same radial correction as the circle, up to its axial tip.
				const float radius = circle.vertices[2 + i / 2].pos.length();
				CheckPosition(v.pos, center + Unit(angle + ((i % 2) ? (Math::Pi - delta) : delta)) * radius);
				CHECK(std::abs(center.distanceFrom(v.pos) - radius) < 0.000005);
				CHECK(v.color == (cap ? Color1 : Color0));
			}
		}
	}
}

TEST_CASE("Vertex2DBuilder.arc_vertices_shared_round_start")
{
	using namespace Vertex2DBuilder;
	// All five paths start at the origin facing right. At width 8 the rim
	// has six intervals, with the middle sample at (-4, 0).
	const auto check = [](const Mesh& mesh, const size_t firstVertex, const size_t firstIndex)
	{
		CheckFan(mesh, firstVertex, firstIndex, 7, { 0, 0 }, { 0, 0 }, { 4, 4 }, Math::Pi, Math::Pi);
	};
	const Array<Vec2> points{ { 0, 0 }, { 50, 0 }, { 100, 0 } };
	check(Capture([&](const BufferCreatorFunc& allocate)
	{
		return BuildLineString(allocate, LineCap::Round, LineCap::Flat, points, none, 8, false, CloseRing::No, Color0, 1);
	}), 6, 12);
	check(Capture([](const BufferCreatorFunc& allocate)
	{
		return BuildArrow(allocate, LineCap::Round, { 0, 0 }, { 130, 0 }, 8, { 22, 30 }, { Color0, Color1 }, 1);
	}), 7, 9);
	check(Capture([&](const BufferCreatorFunc& allocate)
	{
		return BuildLineStringArrow(allocate, LineCap::Round, points, { 130, 0 }, 8, 30, Color0, 1).value_or(0);
	}), 6, 12);
	check(Capture([](const BufferCreatorFunc& allocate)
	{
		return BuildCircleArc(allocate, LineCap::Round, LineCap::Flat, { 0, 20 }, 16, 0, 1, 8,
			ColorFillDirection::LeftRight, Color0, Color1, 1);
	}), 0, 0);
	check(Capture([](const BufferCreatorFunc& allocate)
	{
		return BuildEllipseArc(allocate, LineCap::Round, LineCap::Flat, { 0, 20 }, 60, 20, 0, 1, 4, 4,
			ColorFillDirection::LeftRight, Color0, Color1, 1);
	}), 0, 0);
}

TEST_CASE("Vertex2DBuilder.arc_vertices_gradient_caps")
{
	for (const float scale : { 0.0f, 1.0f, 8.0f, 512.0f, 2048.0f })
	for (const float start : { -0.37f, 7.4f })
	for (const auto direction : { ColorFillDirection::InOut, ColorFillDirection::LeftRight })
	{
		CAPTURE(scale, start, static_cast<int32>(direction));
		// A zero-sweep round arc contains only its two semicircular caps.
		const auto mesh = Capture([&](const BufferCreatorFunc& allocate)
		{
			return Vertex2DBuilder::BuildCircleArc(allocate, LineCap::Round, Center, 1, start, 0, 2, direction, Color0, Color1, scale);
		});
		const size_t points = (2 * Vertex2DBuilder::CalculateCircleQuality(scale) + 1);
		const size_t capVertices = (points + 1);
		REQUIRE(mesh.vertices.size() == (2 * capVertices));
		CHECK(mesh.indices.size() == ((points - 1) * 6));
		const Vec2 center = (Vec2{ Center } + Unit(start) * 2);
		const Float4 middle = Color0.lerp(Color1, 0.5f);
		for (size_t cap = 0; cap < 2; ++cap)
		{
			CheckFan(mesh, cap * capVertices, cap * (points - 1) * 3, points,
				center, center, { 1, 1 }, start + (cap ? 0 : Math::Pi), Math::Pi);
			CheckColor(mesh.vertices[cap * capVertices].color, middle);
			for (size_t i = 0; i < points; ++i)
			{
				const double angle = (Math::Pi * i / (points - 1));
				const Float4 expected = ((direction == ColorFillDirection::LeftRight)
					? middle.lerp((cap ? Color1 : Color0), float(std::sin(angle)))
					: (cap ? Color1 : Color0).lerp((cap ? Color0 : Color1), float((1 - std::cos(angle)) * 0.5)));
				CheckColor(mesh.vertices[cap * capVertices + 1 + i].color, expected);
			}
		}
	}
}

TEST_CASE("Vertex2DBuilder.arc_vertices_wide_inward_gradient")
{
	// An inward width of 40 on a circle of radius 10 puts the centerline at -10. Choose the sweep
	// so the body and the cap extensions each occupy half of the gradient.
	for (const auto start : { LineCap::Round, LineCap::Square })
	for (const auto end : { start, LineCap::Flat })
	for (const float direction : { -1.0f, 1.0f })
	{
		const bool twoCaps = (start == end);
		const float sweep = (direction * (twoCaps ? 4.0f : 2.0f));
		CAPTURE(static_cast<int32>(start), static_cast<int32>(end), sweep);
		const auto mesh = Capture([&](const BufferCreatorFunc& allocate)
		{
			return Vertex2DBuilder::BuildCircleArc(allocate, start, end, Center, -30, 0, sweep, 40,
				ColorFillDirection::LeftRight, Color0, Color1, 1);
		});
		for (const auto& vertex : mesh.vertices) CHECK(vertex.color.isFinite());
		const size_t bodyVertices = (2 * Vertex2DBuilder::CalculateCircleArcQuality(10, std::abs(sweep)));
		REQUIRE(mesh.vertices.size() > bodyVertices);
		const size_t capVertices = (mesh.vertices.size() - bodyVertices);
		const size_t first = (twoCaps ? (capVertices / 2) : ((sweep < 0) ? 0 : capVertices));
		const size_t last = (first + bodyVertices - 2);
		const size_t bodyStart = ((sweep < 0) ? last : first);
		const size_t bodyEnd = ((sweep < 0) ? first : last);
		CheckPosition(mesh.vertices[bodyStart].pos, Vec2{ Center } - Unit(0) * 30);
		CheckPosition(mesh.vertices[bodyEnd].pos, Vec2{ Center } - Unit(sweep) * 30);
		CheckColor(mesh.vertices[bodyStart].color, Color0.lerp(Color1, (twoCaps ? 0.25f : 0.5f)));
		CheckColor(mesh.vertices[bodyEnd].color, Color0.lerp(Color1, (twoCaps ? 0.75f : 1.0f)));
	}
}

TEST_CASE("Vertex2DBuilder.arc_vertices_strip")
{
	constexpr float Thickness = 8.0f;
	for (const float innerRadius : { 0.0f, 37.0f })
	for (const float scale : { 0.0f, 1.0f, 512.0f })
	for (const float start : { -0.37f, 7.4f })
	for (const float sweep : { -Math::TwoPiF, -4.3f, -0.003f, 0.0f, 0.003f, Math::PiF, Math::TwoPiF })
	for (const auto cap : { LineCap::Flat, LineCap::Square, LineCap::Round })
	for (const auto direction : { ColorFillDirection::InOut, ColorFillDirection::LeftRight })
	for (const Float4 color1 : { Color0, Color1 })
	{
		CAPTURE(innerRadius, scale, start, sweep, static_cast<int32>(cap), static_cast<int32>(direction), color1);
		// Zero-sweep Flat and Round arcs have no body; their behavior is covered separately.
		if ((sweep == 0.0f) && (cap != LineCap::Square)) continue;
		const bool square = ((cap == LineCap::Square) && (std::abs(sweep) < Math::TwoPiF));
		const bool round = ((cap == LineCap::Round) && (std::abs(sweep) < Math::TwoPiF));
		const auto mesh = Capture([&](const BufferCreatorFunc& allocate)
		{
			return Vertex2DBuilder::BuildCircleArc(allocate, cap, Center, innerRadius, start, sweep, Thickness,
				direction, Color0, color1, scale);
		});
		const size_t points = ((sweep == 0.0f) ? 1
			: Vertex2DBuilder::CalculateCircleArcQuality((innerRadius + Thickness) * scale, std::abs(sweep)));
		REQUIRE(mesh.vertices.size() >= (points * 2));
		const size_t firstVertex = (round ? ((mesh.vertices.size() - points * 2) / 2) : (square ? 2 : 0));
		if (round) REQUIRE(firstVertex >= 6);
		const size_t firstIndex = (round ? ((firstVertex - 2) * 3) : (square ? 6 : 0));
		REQUIRE(mesh.vertices.size() == (points * 2 + firstVertex * 2));
		REQUIRE(mesh.indices.size() == ((points - 1) * 6 + firstIndex * 2));
		const double angle = std::abs(double(sweep));
		const double arcStart = (double(start) + Min(sweep, 0.0f));
		const double length = ((innerRadius + Thickness * 0.5) * angle);
		const Float4 startColor = ((sweep < 0.0f) ? color1 : Color0);
		const Float4 endColor = ((sweep < 0.0f) ? Color0 : color1);
		for (size_t i = 0; i < points; ++i)
		{
			const double u = ((points == 1) ? 0.5 : (double(i) / (points - 1)));
			const Vec2 radial = Unit(arcStart + angle * u);
			const auto& inner = mesh.vertices[firstVertex + i * 2];
			const auto& outer = mesh.vertices[firstVertex + i * 2 + 1];
			CheckPosition(inner.pos, Vec2{ Center } + radial * innerRadius);
			CheckPosition(outer.pos, Vec2{ Center } + radial * (innerRadius + Thickness));
			// Cap extensions participate in the length used for an along-arc gradient.
			const double t = ((square || round) ? ((Thickness * 0.5 + length * u) / (length + Thickness)) : u);
			const Float4 along = startColor.lerp(endColor, static_cast<float>(t));
			CheckColor(inner.color, ((direction == ColorFillDirection::LeftRight) ? along : Color0));
			CheckColor(outer.color, ((direction == ColorFillDirection::LeftRight) ? along : color1));
		}
		// Square cap pairs are part of the same strip; Round caps have separate fans.
		const size_t stripVertex = (square ? 0 : firstVertex);
		const size_t stripIndex = (square ? 0 : firstIndex);
		const size_t pairs = (points + (square ? 2 : 0));
		for (size_t i = 0; i + 1 < pairs; ++i)
		{
			constexpr size_t Offsets[]{ 0, 1, 2, 2, 1, 3 };
			for (size_t j = 0; j < 6; ++j)
			{
				CHECK(mesh.indices[stripIndex + i * 6 + j] == (37 + stripVertex + i * 2 + Offsets[j]));
			}
		}
		if (square)
		{
			for (size_t end = 0; end < 2; ++end)
			{
				const Vec2 radial = Unit(arcStart + end * angle);
				const Vec2 extension = (Vec2{ -radial.y, radial.x } * (Thickness * (end ? 0.5 : -0.5)));
				const size_t vertex = (end ? (mesh.vertices.size() - 2) : 0);
				CheckPosition(mesh.vertices[vertex].pos, Vec2{ Center } + radial * innerRadius + extension);
				CheckPosition(mesh.vertices[vertex + 1].pos, Vec2{ Center } + radial * (innerRadius + Thickness) + extension);
				const Float4 along = (end ? endColor : startColor);
				CheckColor(mesh.vertices[vertex].color, ((direction == ColorFillDirection::LeftRight) ? along : Color0));
				CheckColor(mesh.vertices[vertex + 1].color, ((direction == ColorFillDirection::LeftRight) ? along : color1));
			}
		}
	}
}
