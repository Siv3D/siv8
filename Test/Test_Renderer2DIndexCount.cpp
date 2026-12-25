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
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/EngineShader/IEngineShader.hpp"
# include <limits>

namespace
{
	template <class Draw>
	Image CaptureIndexedDraw(Draw&& draw, const Optional<int64> expectedTriangles = none)
	{
		const ColorF previousBackground = Scene::GetBackground();
		const ScopeExit restoreBackground{ [&] { Scene::SetBackground(previousBackground); } };
		Scene::SetBackground(Palette::Black);
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedColorMul2D colorMul{ Palette::White, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D colorAdd{ 0.0, ScopedColorAdd2D::Target::Set };

		REQUIRE(System::Update());
		draw();
		ScreenCapture::RequestCurrentFrame();
		REQUIRE(System::Update());
		REQUIRE(ScreenCapture::HasNewFrame());
		if (expectedTriangles)
		{
			CHECK(Profiler::GetFrameMetrics().triangleCount == *expectedTriangles);
		}
		Image image = ScreenCapture::GetFrame();
		REQUIRE(image.width() >= 300);
		REQUIRE(image.height() >= 240);
		return image;
	}

	void CheckGridPixels(const Image& image, const Color expected)
	{
		for (const int32 y : { 32, 100, 168 })
		{
			for (const int32 x : { 32, 120, 208 })
			{
				CHECK(image[y][x] == expected);
			}
		}
		CHECK(image[190][230] == Palette::Black);
	}
}

TEST_CASE("Mesh2D.grid_cross_sections")
{
	const Mesh2D grid = Mesh2D::Grid(SizeF{ 6, 8 }, Size{ 1, 2 });
	REQUIRE(grid.vertices.size() == 6);
	CHECK(grid.indices.size() == 4);
	for (size_t i = 0; i < 3; ++i)
	{
		const float t = static_cast<float>(i) * 0.5f;
		CHECK(grid.vertices[2 * i].pos == Float2{ 0, 8 * t });
		CHECK(grid.vertices[2 * i + 1].pos == Float2{ 6, 8 * t });
		CHECK(grid.vertices[2 * i].tex == Float2{ 0, t });
		CHECK(grid.vertices[2 * i + 1].tex == Float2{ 1, t });
	}
}

TEST_CASE("Renderer2D.indexed_grid_draw")
{
	const Texture red{ Image{ 2, 2, Palette::Red } };
	REQUIRE(red);
	for (const int32 divisions : { 128 })
	{
		INFO(divisions);
		const Mesh2D mesh = Mesh2D::Grid(RectF{ 20, 20, 200, 160 }, Size{ divisions, divisions });
		REQUIRE(mesh.validate());
		const int64 triangleCount = static_cast<int64>(mesh.indices.size());
		CheckGridPixels(CaptureIndexedDraw([&] { mesh.draw(); }, triangleCount), Palette::White);
		CheckGridPixels(CaptureIndexedDraw([&] { mesh.draw(Vec2{ 0, 0 }, red); }, triangleCount), Palette::Red);
	}
}

TEST_CASE("Renderer2D.indexed_mesh_subset")
{
	// Each full grid fills one 16-bit vertex range. Two small cells fit
	// together only when both calls restrict their vertex uploads.
	Mesh2D grid = Mesh2D::Grid(RectF{ 20, 20, 254 * 40, 256 * 40 }, Size{ 254, 256 });
	REQUIRE(grid.vertexCount() == Mesh2D::MaxVertexCount);
	grid.setColor(Palette::Yellow);
	const size_t last = (grid.triangleCount() - 2);
	constexpr size_t all = std::numeric_limits<size_t>::max();
	constexpr Vec2 offset{ 80 - 253 * 40, -255 * 40 };
	const auto drawCells = [&]
	{
		grid.drawSubset(0, 2);
		grid.drawSubset(last, all, offset);
		grid.drawSubset(0, 0);
		grid.drawSubset(grid.triangleCount(), 1);
		grid.drawSubset(all, all);
	};
	const auto solid = CaptureIndexedDraw(drawCells, 4);
	CHECK(Profiler::GetFrameMetrics().drawCalls == 1);
	CHECK(solid[40][40] == Palette::Yellow);
	CHECK(solid[40][120] == Palette::Yellow);
	CHECK(solid[40][80] == Palette::Black);

	Image pixels{ 2, 2, Palette::Blue };
	pixels[0][0] = Palette::Red;
	pixels[1][1] = Palette::Lime;
	const Texture texture{ pixels };
	REQUIRE(texture);
	const auto textured = CaptureIndexedDraw([&]
	{
		const ScopedRenderStates2D nearest{ SamplerState::ClampNearest };
		grid.drawSubset(0, 2, texture);
		grid.drawSubset(last, 2, offset, texture);
	}, 4);
	CHECK(Profiler::GetFrameMetrics().drawCalls == 1);
	CHECK(textured[40][40] == Palette::Red);
	CHECK(textured[40][120] == Palette::Lime);
	CHECK(textured[40][80] == Palette::Black);

	// An explicitly bound VS can observe vertex IDs. Keep the original
	// ranges even when the selected shader happens to be the built-in one.
	const auto custom = CaptureIndexedDraw([&]
	{
		const ScopedCustomShader2D shader{ SIV3D_ENGINE(EngineShader)->getVS(EngineVS::Shape2D) };
		drawCells();
	}, 4);
	CHECK(Profiler::GetFrameMetrics().drawCalls == 2);
	CHECK(custom == solid);
	CHECK(grid.validate());
}

TEST_CASE("Renderer2D.indexed_mesh_subset_ranges")
{
	Mesh2D mesh{ 4096, 130 };
	mesh.indices.fill(TriangleIndex{ 100, 100, 100 });
	mesh.indices[0] = { 0, 4095, 1 }; // Sparse references span the whole array.
	mesh.indices[128] = { 102, 100, 101 };
	mesh.indices[129] = { 200, 201, 202 };
	const Float4 white{ 1, 1, 1, 1 };
	const auto place = [&](const TriangleIndex triangle, const float x)
	{
		mesh.vertices[triangle.i0].set({ x, 20 }, { 0, 0 }, white);
		mesh.vertices[triangle.i1].set({ x + 40, 20 }, { 0, 0 }, white);
		mesh.vertices[triangle.i2].set({ x, 60 }, { 0, 0 }, white);
	};
	place(mesh.indices[0], 20);
	place(mesh.indices[128], 100);
	place(mesh.indices[129], 180);
	REQUIRE(mesh.validate());
	for (const size_t count : { 127u, 128u, 129u })
	{
		CAPTURE(count);
		const auto image = CaptureIndexedDraw([&] { mesh.drawSubset(1, count); }, count);
		CHECK(image[28][28] == Palette::Black);
		CHECK(image[28][108] == (count >= 128 ? Palette::White : Palette::Black));
		CHECK(image[28][188] == (count >= 129 ? Palette::White : Palette::Black));
	}
	const auto sparse = CaptureIndexedDraw([&] { mesh.drawSubset(0, 1); }, 1);
	CHECK(sparse[28][28] == Palette::White);
	CHECK(sparse[28][108] == Palette::Black);
	const auto full = CaptureIndexedDraw([&] { mesh.draw(); }, 130);
	const auto all = CaptureIndexedDraw([&] { mesh.drawSubset(0, 130); }, 130);
	CHECK(all == full);
}

TEST_CASE("Renderer2D.index_count_boundaries")
{
	for (const size_t triangleCount : { 21845u, 21846u, 87381u, 87382u })
	{
		INFO(triangleCount);
		Mesh2D mesh{ 6, triangleCount };
		const Float2 positions[] = { { 20, 20 }, { 80, 20 }, { 20, 80 }, { 120, 20 }, { 180, 20 }, { 120, 80 } };
		for (size_t i = 0; i < mesh.vertices.size(); ++i)
		{
			mesh.vertices[i].set(positions[i], Float2{ 0, 0 }, Float4{ 1, 1, 1, 1 });
		}
		// Degenerate middle triangles keep the GPU workload small while preserving the count.
		mesh.indices.fill(TriangleIndex{ 0, 0, 0 });
		mesh.indices.front() = TriangleIndex{ 0, 1, 2 };
		mesh.indices.back() = TriangleIndex{ 3, 4, 5 };
		REQUIRE(mesh.validate());
		// D3D11 rejects a request larger than its single index buffer in this stage.
		// Metal can accept it within its growable buffer's existing capacity limit.
		bool accepted = true;
		# if SIV3D_PLATFORM(WINDOWS)
			accepted = (triangleCount <= 87381);
		# endif
		const Image image = CaptureIndexedDraw([&]
		{
			RectF{ 240, 20, 20, 20 }.draw(Palette::Green);
			mesh.draw();
			RectF{ 240, 60, 20, 20 }.draw(Palette::Blue);
		}, static_cast<int64>((accepted ? triangleCount : 0) + 4));
		CHECK(image[28][28] == (accepted ? Palette::White : Palette::Black));
		CHECK(image[28][128] == (accepted ? Palette::White : Palette::Black));
		CHECK(image[28][248] == Palette::Green);
		CHECK(image[68][248] == Palette::Blue);
	}
}

TEST_CASE("Renderer2D.polygon_index_count")
{
	const Mesh2D mesh = Mesh2D::Grid(RectF{ 20, 20, 200, 160 }, Size{ 128, 128 });
	Array<Float2> vertices;
	vertices.reserve(mesh.vertices.size());
	for (const auto& vertex : mesh.vertices)
	{
		vertices.push_back(vertex.pos);
	}
	const Polygon polygon{ { Vec2{ 20, 20 }, Vec2{ 220, 20 }, Vec2{ 220, 180 }, Vec2{ 20, 180 } },
		Array<Array<Vec2>>{}, std::move(vertices), mesh.indices, RectF{ 20, 20, 200, 160 }, SkipValidation::Yes };
	const Pattern::PolkaDot whitePattern{ .primary = Palette::White, .background = Palette::White };
	const int64 triangleCount = static_cast<int64>(mesh.indices.size());
	CheckGridPixels(CaptureIndexedDraw([&] { polygon.draw(); }, triangleCount), Palette::White);
	CheckGridPixels(CaptureIndexedDraw([&] { polygon.draw(Vec2{ 0, 0 }, whitePattern); }, triangleCount), Palette::White);
	CheckGridPixels(CaptureIndexedDraw([&] { polygon.drawTransformed(0.0, Vec2{ 0, 0 }); }, triangleCount), Palette::White);
	CheckGridPixels(CaptureIndexedDraw([&] { polygon.drawTransformed(0.0, Vec2{ 0, 0 }, whitePattern); }, triangleCount), Palette::White);
}
