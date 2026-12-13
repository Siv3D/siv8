//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Trail/TrailMeshBuilder.hpp"

TEST_CASE("Trail.PointsAndLifetime")
{
	Trail trail{ 1s };
	CHECK(trail.isEmpty());
	trail.add({ 1, 2 }, Palette::Orange, 8).update(250ms).add({ 3, 4 });
	REQUIRE(trail.size() == 2);
	CHECK(trail.remainingLife(0) == 0.75);
	CHECK(trail.remainingLife(1) == 1.0);
	CHECK(trail.front().width == 8);
	CHECK(trail.back().color == ColorF(1));
	trail.setLifeTime(250ms);
	REQUIRE(trail.size() == 1);
	CHECK(trail.front().pos == Vec2(3, 4));
	trail.setLifeTime(2.0);
	REQUIRE(trail.size() == 1);
	CHECK(trail.remainingLife(0) == 2.0);
	trail.update(2s);
	CHECK(trail.isEmpty());
	trail.add({ 1, 2 }).setLifeTime(0.0).add({ 3, 4 });
	CHECK(trail.isEmpty());
	CHECK(trail.getLifeTime() == 0.0);
}

TEST_CASE("Trail.DuplicatePositionsAndBreaks")
{
	Trail trail;
	trail.update({ 1, 2 }, 0.0).update(250ms).add({ 1, 2 }, Palette::Red, 2);
	REQUIRE(trail.size() == 1);
	CHECK(trail[0].color == ColorF(Palette::Red));
	CHECK(trail[0].width == 2);
	CHECK(trail.remainingLife(0) == 0.5);
	trail.add({ 3, 4 }).startNewSegment().add({ 3, 4 });
	REQUIRE(trail.size() == 3);
	trail.update({ 5, 6 }, 500ms);
	REQUIRE(trail.size() == 1);
	CHECK(trail.back().pos == Vec2(5, 6));
}

TEST_CASE("Trail.ReuseWrappedStorageAndGrow")
{
	Trail trail{ 4.0 };
	trail.reserve(4);
	for (int i = 0; i < 11; ++i)
	{
		trail.update({ i, 0 }, 1.0);
	}
	REQUIRE(trail.size() == 4);
	for (int i = 11; i < 500; ++i)
	{
		trail.add({ i, 0 });
	}
	trail.reserve(1000);
	Trail copy = trail;
	Trail moved = std::move(trail);
	CHECK(trail.isEmpty());
	trail.add({ 1, 2 });
	CHECK(trail.size() == 1);
	copy.clear();
	CHECK(copy.isEmpty());
	REQUIRE(moved.size() == 493);
	for (size_t i = 0; i < moved.size(); ++i)
	{
		CHECK(moved[i].pos == Vec2(i + 7, 0));
	}
}

namespace
{
	Mesh2D MakeRibbon(const Trail& trail, const double width, const TrailStyle& style = {}, const ColorF& color = Palette::White)
	{
		Mesh2D mesh;
		int batches = 0;
		s3d::detail::TrailMeshBuilder::Build(trail, width, color, style, true, mesh, [&](const Mesh2D& batch)
		{
			++batches;
			REQUIRE(batch.validate());
		});
		REQUIRE(batches == (mesh.indices.empty() ? 0 : 1));
		return mesh;
	}

	void CheckWinding(const Mesh2D& mesh)
	{
		REQUIRE_FALSE(mesh.indices.empty());
		for (const auto& triangle : mesh.indices)
		{
			const auto a = mesh.vertices[triangle.i0].pos;
			const auto b = mesh.vertices[triangle.i1].pos;
			const auto c = mesh.vertices[triangle.i2].pos;
			CHECK((b - a).cross(c - a) >= 0.0f);
		}
	}
}

TEST_CASE("Trail.SeparateSegmentsAndZeroWidth")
{
	Trail trail;
	CHECK(MakeRibbon(trail, 8).isEmpty());
	trail.add({ 0, 0 }).startNewSegment().add({ 15, 0 });
	CHECK(MakeRibbon(trail, 8).isEmpty());
	trail.add({ 25, 0 }).startNewSegment().add({ 50, 0 }).add({ 90, 0 }, Palette::White, 0);
	CHECK(MakeRibbon(trail, 0).isEmpty());
	const auto mesh = MakeRibbon(trail, 8);
	REQUIRE(mesh.vertices.size() == 8);
	REQUIRE(mesh.indices.size() == 4);
	CHECK(mesh.vertices[0].pos == Float2(15, -4));
	CHECK(mesh.vertices[2].tex.x == 1);
	CHECK(mesh.vertices[4].tex.x == 0);
	CHECK(mesh.vertices[6].pos == mesh.vertices[7].pos);
	CHECK(mesh.indices[2].i0 == 4);
}

TEST_CASE("Trail.ColorWidthAndAgeAreIndependentOfArcLength")
{
	Trail trail{ 1s };
	trail.add({ 0, 0 }, ColorF{ 1.0, 0.5 }, 2).update(500ms).add({ 3, 0 }).add({ 12, 0 });
	const ColorF blue{ 0, 0, 1 };
	const auto mesh = MakeRibbon(trail, 8, { .endColor = blue, .edgeAlpha = { 1, 0.5 } }, ColorF{ 1, 0, 0 });
	REQUIRE(mesh.vertices.size() == 6);
	CHECK(mesh.vertices[0].pos == Float2(0, -2));
	CHECK(mesh.vertices[0].color == Float4(1, 0, 0, 0.125f));
	CHECK(mesh.vertices[1].color.w == 0.0625f);
	CHECK(mesh.vertices[2].pos == Float2(3, -4));
	CHECK(mesh.vertices[2].color == Float4(0.75f, 0, 0.25f, 1));
	CHECK(mesh.vertices[2].tex == Float2(0.25f, 0));
	CHECK(mesh.vertices[5].tex == Float2(1, 1));
	CHECK(mesh.vertices[5].color == Float4(0, 0, 1, 0.5f));

	const auto custom = MakeRibbon(trail, 8, { .scale = [](double t) { return (5 * t - 3); }, .alpha = nullptr });
	CHECK(custom.vertices[0].pos == custom.vertices[1].pos);
	CHECK(custom.vertices[0].color.w == 0.5f);
	CHECK(custom.vertices[2].pos == Float2(3, -8));
	CHECK(trail.remainingLife(0) == 0.5);
}

TEST_CASE("Trail.TiledUVsKeepTheirPhaseWhenTheTailExpires")
{
	const TrailStyle style{ .tileLength = 10, .uOffset = -0.25 };
	Trail trail{ 1s };
	trail.add({ 0, 0 }).update(500ms).add({ 13, 0 }).add({ 38, 0 });
	const auto before = MakeRibbon(trail, 4, style);
	trail.update(500ms);
	const auto after = MakeRibbon(trail, 4, style);
	REQUIRE(before.vertices.size() == 6);
	REQUIRE(after.vertices.size() == 4);
	CHECK(after.vertices[0].tex.x == Test::Approx(0.05));
	CHECK(after.vertices[2].tex.x == Test::Approx(2.55));
	CHECK((before.vertices[2].tex.x - after.vertices[0].tex.x) == Test::Approx(2.0));
}

TEST_CASE("Trail.CornersAndReversals")
{
	Trail trail;
	trail.add({ 0, 0 }).add({ 10, 0 }).add({ 10, 10 });
	const auto right = MakeRibbon(trail, 4);
	REQUIRE(right.vertices.size() == 6);
	CHECK(right.vertices[2].pos == Float2(12, -2));
	CHECK(right.vertices[3].pos == Float2(8, 2));
	CheckWinding(right);

	trail.clear().add({ 0, 0 }).add({ 10, 0 }).add({ 0, 0 });
	const auto reverse = MakeRibbon(trail, 4);
	REQUIRE(reverse.vertices.size() == 8);
	CHECK(reverse.indices.size() == 4);
	CHECK(reverse.vertices[2].pos == reverse.vertices[5].pos);
	CheckWinding(reverse);

	for (const int side : { -1, 1 })
	{
		trail.clear().add({ 0, 0 }).add({ 10, 0 }).add({ 0, side });
		const auto sharp = MakeRibbon(trail, 4);
		for (const auto& v : sharp.vertices)
		{
			CHECK(v.pos.x <= 12);
			CHECK(Abs(v.pos.y) <= 3);
		}
		CheckWinding(sharp);
		trail.clear().add({ 0, 0 }).add({ 10, 0 }, Palette::White, 4).add({ 10, (10 * side) }, Palette::White, 40);
		CheckWinding(MakeRibbon(trail, 1));
		trail.clear().add({ -10, (10 * side) }).add({ 0, 0 }).add({ 10, 0 }).add({ 10, (10 * side) });
		CheckWinding(MakeRibbon(trail, 40));
	}
}

TEST_CASE("Trail.LargeBatchesShareOneCrossSection")
{
	constexpr size_t Count = ((Mesh2D::MaxVertexCount / 2) + 8);
	Trail trail;
	trail.reserve(Count);
	for (size_t i = 0; i < Count; ++i)
	{
		trail.add({ i, 0 });
	}
	size_t triangles = 0;
	int batches = 0;
	Vertex2D previous{};
	Mesh2D mesh;
	s3d::detail::TrailMeshBuilder::Build(trail, 1, Palette::Red, { .endColor = Palette::Blue, .tileLength = 15 }, true, mesh,
		[&](const Mesh2D& batch)
		{
			REQUIRE(batch.validate());
			const auto& v = batch.vertices;
			REQUIRE(v.size() >= 4);
			if (batches++)
			{
				CHECK(v.front().pos == previous.pos);
				CHECK(v.front().tex == previous.tex);
				CHECK(v.front().color == previous.color);
			}
			previous = v[v.size() - 2];
			triangles += batch.indices.size();
		});
	CHECK(batches == 2);
	CHECK(triangles == (2 * (Count - 1)));
}

TEST_CASE("Trail.RenderTextureTilingAndSamplerRestoration")
{
	Image tile{ 2, 1, Palette::Red };
	tile[0][1] = Palette::Blue;
	const Texture texture{ tile, TextureDesc::NoMipmap };
	const RenderTexture output{ Size{ 32, 12 }, Palette::Black };
	Trail trail;
	trail.add({ 0, 4 }).add({ 32, 4 });
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampNearest };
		trail.draw(8, texture, Palette::White, { .tileLength = 8 });
		CHECK(Graphics2D::GetPSSamplerState() == SamplerState::ClampNearest);
		trail.clear().add({ 0, 10 }).add({ 32, 10 }).draw(4, texture);
	}
	Image pixels;
	REQUIRE(output.readAsImage(pixels));
	for (int32 x = 0; x < 32; ++x)
	{
		CHECK(pixels[3][x] == (((x % 8) < 4) ? Palette::Red : Palette::Blue));
		CHECK(pixels[10][x] == ((x < 16) ? Palette::Red : Palette::Blue));
	}
}
