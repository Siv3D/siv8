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
	static double SampleBandU(const Mesh2D& mesh, const Vec2 point)
	{
		const auto& v = mesh.vertices;
		for (const auto [a, b, c] : mesh.indices)
		{
			const Vec2 A{ v[a].pos }, B{ v[b].pos }, C{ v[c].pos };
			const double area = (B - A).cross(C - A);
			if (area == 0)
			{
				continue;
			}

			const double x = ((B - point).cross(C - point) / area);
			const double y = ((C - point).cross(A - point) / area);
			const double z = (1 - x - y);
			if (0 <= Min(x, y, z))
			{
				return (x * v[a].tex.x + y * v[b].tex.x + z * v[c].tex.x);
			}
		}

		FAIL("Probe is outside the band");
		return -1;
	}
}

TEST_CASE("Mesh2D.band.inputs_and_layout")
{
	const LineString first{ { 0, 0 }, { 0, 4 }, { 0, 8 } };
	const LineString second{ { 6, 0 }, { 6, 4 }, { 6, 8 } };
	const Array<Line> sections{ Line{ 0, 0, 6, 0 }, Line{ 0, 4, 6, 4 }, Line{ 0, 8, 6, 8 } };
	const Mesh2D grid = Mesh2D::Grid(SizeF{ 6, 8 }, Size{ 1, 2 });

	for (const auto& band : { Mesh2D::Band(first, second), Mesh2D::Band(sections, { .split = BandSplit::Fixed }) })
	{
		REQUIRE(band.validate());
		REQUIRE(band.vertexCount() == grid.vertexCount());
		REQUIRE(band.triangleCount() == grid.triangleCount());
		for (size_t i = 0; i < band.vertexCount(); ++i)
		{
			CHECK(band.vertices[i].pos == grid.vertices[i].pos);
			CHECK(band.vertices[i].tex == grid.vertices[i].tex);
			CHECK(band.vertices[i].color == grid.vertices[i].color);
		}
		for (size_t i = 0; i < band.triangleCount(); ++i)
		{
			CHECK(band.indices[i].i0 == grid.indices[i].i0);
			CHECK(band.indices[i].i1 == grid.indices[i].i1);
			CHECK(band.indices[i].i2 == grid.indices[i].i2);
		}
	}
}

TEST_CASE("Mesh2D.band.concavity_and_interpolation")
{
	std::array<Line, 2> sections{ Line{ 0, 0, 320, 0 }, Line{ 210, 83.01, 420, 166 } };
	constexpr Vec2 probe{ 210, 60 };
	const BandOptions fan{ .split = BandSplit::WeightedFan };
	const Mesh2D before = Mesh2D::Band(sections);
	Mesh2D weighted = Mesh2D::Band(sections, fan);
	const double u = SampleBandU(weighted, probe);
	sections[1].start.y = 82.99;
	const Mesh2D after = Mesh2D::Band(sections);
	weighted.setBand(sections, fan);
	REQUIRE(before.indices.size() == 2);
	REQUIRE(after.indices.size() == 2);
	CHECK(before.indices[0].i2 == 3);
	CHECK(after.indices[0].i2 == 2);
	CHECK(Abs(SampleBandU(before, probe) - SampleBandU(after, probe)) > 0.35);
	CHECK(Abs(u - SampleBandU(weighted, probe)) < 0.001);
	CHECK(Abs(SampleBandU(weighted, probe) - SampleBandU(after, probe)) < 0.00001);

	// The corner mean lies outside the visible region in this deep concavity.
	sections[1].start.y = 11;
	const auto fixed = Mesh2D::Band(sections, { .split = BandSplit::Fixed });
	REQUIRE(fixed.indices.size() == 2);
	CHECK(fixed.indices[0].i2 == 3);
	for (const bool swapRows : { false, true })
	{
		if (swapRows)
		{
			std::swap(sections[0], sections[1]);
		}
		weighted.setBand(sections, fan);
		REQUIRE(weighted.validate());
		REQUIRE(weighted.vertexCount() == 5);
		REQUIRE(weighted.triangleCount() == 4);
		const auto& v = weighted.vertices;
		CHECK(v[4].pos == Float2{ 265, 5.5f });
		CHECK(v[4].tex == Float2{ 0.5f, 0.5f });
		for (const auto [a, b, c] : weighted.indices)
		{
			const float area = (v[b].pos - v[a].pos).cross(v[c].pos - v[a].pos);
			CHECK((swapRows ? -area : area) > 0);
		}
	}
}

TEST_CASE("Mesh2D.band.closed_seam_and_reuse")
{
	const Array<Line> ring{ Line{ 1, 0, 2, 0 }, Line{ 0, 1, 0, 2 }, Line{ -1, 0, -2, 0 }, Line{ 0, -1, 0, -2 } };
	const BandOptions options{ .closeRing = CloseRing::Yes, .split = BandSplit::WeightedFan };
	Mesh2D mesh = Mesh2D::Band(ring, options);
	REQUIRE(mesh.vertexCount() == 14);
	REQUIRE(mesh.triangleCount() == 16);
	REQUIRE(mesh.validate());
	const auto* vertices = mesh.vertices.data();
	const auto* indices = mesh.indices.data();
	mesh.setColor(Palette::Red);
	mesh.vertices[13].tex = { 0, 0 };
	mesh.indices[0] = { 0, 0, 0 };
	REQUIRE(&mesh.setBand(ring, options) == &mesh);
	CHECK(mesh.vertices.data() == vertices);
	CHECK(mesh.indices.data() == indices);
	CHECK(mesh.indices[0].i1 == 1);
	CHECK(mesh.indices[15].i2 == 13);
	for (size_t j = 0; j < 2; ++j)
	{
		CHECK(mesh.vertices[8 + j].pos == mesh.vertices[j].pos);
		CHECK(mesh.vertices[j].tex == Float2{ static_cast<float>(j), 0 });
		CHECK(mesh.vertices[8 + j].tex == Float2{ static_cast<float>(j), 1 });
	}
	CHECK(mesh.vertices[13].pos == Float2{ 0.75f, -0.75f });
	CHECK(mesh.vertices[13].tex == Float2{ 0.5f, 0.875f });
	for (const auto& vertex : mesh.vertices)
	{
		CHECK(vertex.color == Float4{ 1, 1, 1, 1 });
	}

	mesh.setBand(ring.head_span(2));
	CHECK(mesh.vertexCount() == 4);
	CHECK(mesh.triangleCount() == 2);
	CHECK(mesh.vertices.back().tex == Float2{ 1, 1 });
}

TEST_CASE("Mesh2D.band.crossing_and_zero_width")
{
	const Array<Line> sections{ Line{ 0, 0, 0, 2 }, Line{ 1, 0, 1, 2 }, Line{ 2, 2, 2, 0 }, Line{ 3, 2, 3, 0 } };
	const Array<Line> tip{ Line{ 0, 0, 0, 0 }, Line{ 0, 10, 20, 10 } };
	for (const auto split : { BandSplit::Adaptive, BandSplit::WeightedFan })
	{
		const BandOptions options{ .split = split };
		const size_t stride = ((split == BandSplit::WeightedFan) ? 4 : 2);
		Mesh2D mesh = Mesh2D::Band(sections, options);
		REQUIRE(mesh.validate());
		REQUIRE(mesh.triangleCount() == (stride * 3));
		for (size_t i = 0; i < mesh.triangleCount(); ++i)
		{
			const auto [a, b, c] = mesh.indices[i];
			const bool collapsed = ((a == b) && (b == c));
			CHECK(collapsed == ((i / stride) == 1));
		}
		mesh.setBand(sections.subspan(1, 2), options);
		CHECK_FALSE(mesh.isEmpty());
		mesh.setBand(tip, options);
		REQUIRE(mesh.validate());
		REQUIRE(mesh.vertexCount() == ((stride == 4) ? 5 : 4));
		CHECK(mesh.vertices[0].pos == mesh.vertices[1].pos);
		CHECK(mesh.vertices[0].tex != mesh.vertices[1].tex);
		if (stride == 4)
		{
			CHECK(mesh.vertices[4].pos == Float2{ 5, 5 });
		}
	}
}

TEST_CASE("Mesh2D.band.count_limits_and_invalid_input")
{
	const Array<Vec2> points{ { 0, 0 }, { 10, 0 } };
	Mesh2D mesh = Mesh2D::Grid(SizeF{ 1, 1 }, Size{ 1, 1 });
	mesh.setBand(points, points.head_span(1));
	CHECK(mesh.vertices.empty());
	CHECK(mesh.indices.empty());
	CHECK(Mesh2D::Band(points, points.head_span(1)).isEmpty());
	CHECK(Mesh2D::Band(std::span<const Line>{}).isEmpty());
	for (const bool closed : { false, true })
	{
		for (const auto split : { BandSplit::Fixed, BandSplit::Adaptive, BandSplit::WeightedFan })
		{
			const BandOptions options{ .closeRing = CloseRing{ closed }, .split = split };
			const bool fan = (split == BandSplit::WeightedFan);
			const size_t limit = ((fan ? 21845u : 32767u) - size_t(closed));
			const Array<Line> lines((limit + 1), Line{ 0, 0, 1, 0 });
			CHECK(Mesh2D::Band(lines.head_span(1 + size_t(closed)), options).isEmpty());
			mesh.setBand(lines.head_span(limit), options);
			REQUIRE(mesh.validate());
			CHECK(mesh.vertexCount() == 65534);
			CHECK(mesh.triangleCount() == ((limit + size_t(closed) - 1) * (fan ? 4 : 2)));
			mesh.setBand(lines, options);
			CHECK(mesh.vertices.empty());
			CHECK(mesh.indices.empty());
		}
	}
}
