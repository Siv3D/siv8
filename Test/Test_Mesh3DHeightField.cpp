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

# include "Mesh3DTestHelper.hpp"

namespace
{
	constexpr float FrameEpsilon = 1e-5f;
	using Mesh3DTest::TangentHandedness;

	static_assert(requires
	{
		static_cast<Mesh3D (*)(const Grid<float>&, SizeF, const HeightFieldOptions&)>(&Mesh3D::HeightField);
		static_cast<Mesh3D (*)(Size, SizeF, FunctionRef<double(Point)>, const HeightFieldOptions&)>(&Mesh3D::HeightField);
		static_cast<Mesh3D (*)(const Grid<HeightFieldSample>&, SizeF, const HeightFieldOptions&)>(&Mesh3D::HeightField);
		static_cast<Mesh3D (*)(Size, SizeF, FunctionRef<HeightFieldSample(Point)>, const HeightFieldOptions&)>(&Mesh3D::HeightField);
		// Untyped grid initializers still select Grid<float>.
		Mesh3D::HeightField({ 2, 2 }, SizeF{ 1, 1 });
		Mesh3D::HeightField({}, SizeF{ 1, 1 });
	});

}

TEST_CASE("Mesh3D::HeightField flat grid")
{
	const Grid<float> heights(3, 2, 0.0f);
	const SizeF sizeXZ{ 4.0, 2.0 };
	const Vec2 uvScale{ 2.0, 3.0 };
	const Vec2 uvOffset{ 0.25, -0.5 };
	const Mesh3D mesh = Mesh3D::HeightField(
		heights, sizeXZ, HeightFieldOptions{ .uvScale = uvScale, .uvOffset = uvOffset });
	const Mesh3D grid = Mesh3D::Grid(sizeXZ, 2, 1, uvScale, uvOffset);

	CHECK((mesh.vertexCount()) == (size_t{ 6 }));
	CHECK((mesh.triangleCount()) == (size_t{ 4 }));
	Mesh3DTest::CheckMeshGeometry(mesh, TangentHandedness::Positive);
	REQUIRE((mesh.vertexCount()) == (grid.vertexCount()));
	REQUIRE((mesh.triangleCount()) == (grid.triangleCount()));
	for (size_t i = 0; i < mesh.vertexCount(); ++i)
	{
		CHECK((mesh.vertices[i].pos) == (grid.vertices[i].pos));
		CHECK((mesh.vertices[i].normal) == (grid.vertices[i].normal));
		CHECK((mesh.vertices[i].tex) == (grid.vertices[i].tex));
		CHECK((mesh.vertices[i].tangent) == (grid.vertices[i].tangent));
	}
	for (size_t i = 0; i < mesh.triangleCount(); ++i)
	{
		CHECK((mesh.indices[i].i0) == (grid.indices[i].i0));
		CHECK((mesh.indices[i].i1) == (grid.indices[i].i1));
		CHECK((mesh.indices[i].i2) == (grid.indices[i].i2));
	}
}

TEST_CASE("Mesh3D::HeightField sloped plane")
{
	const Grid<float> heights{
		{ 0.0f, 1.0f, 2.0f },
		{ 0.0f, 1.0f, 2.0f },
		{ 0.0f, 1.0f, 2.0f }
	};
	const Mesh3D mesh = Mesh3D::HeightField(heights, SizeF{ 2.0, 2.0 });

	CHECK((mesh.vertexCount()) == (size_t{ 9 }));
	CHECK((mesh.triangleCount()) == (size_t{ 8 }));
	Mesh3DTest::CheckMeshGeometry(mesh, TangentHandedness::Positive);
	for (const Vertex3D& vertex : mesh.vertices)
	{
		CHECK(vertex.normal.x == Test::Approx(-Math::InvSqrt2).epsilon(FrameEpsilon));
		CHECK(vertex.normal.y == Test::Approx(Math::InvSqrt2).epsilon(FrameEpsilon));
		CHECK(vertex.normal.z == Test::Approx(0.0f).scale(1.0));
		CHECK(vertex.tangent.x == Test::Approx(Math::InvSqrt2).epsilon(FrameEpsilon));
		CHECK(vertex.tangent.y == Test::Approx(Math::InvSqrt2).epsilon(FrameEpsilon));
		CHECK(vertex.bitangent().x == Test::Approx(0.0f).scale(1.0));
		CHECK(vertex.bitangent().y == Test::Approx(0.0f).scale(1.0));
		CHECK(vertex.bitangent().z == Test::Approx(-1.0f).epsilon(FrameEpsilon));
	}
	CHECK((mesh.vertices[0].pos) == (Float3{ -1.0f, 0.0f, 1.0f }));
	CHECK((mesh.vertices[8].pos) == (Float3{ 1.0f, 2.0f, -1.0f }));
}

TEST_CASE("Mesh3D::HeightField irregular heights")
{
	const Grid<float> heights{
		{ 0.0f, 0.2f, 0.0f, -0.1f },
		{ 0.1f, 0.8f, 0.4f, 0.0f },
		{ 0.0f, 0.3f, 0.1f, -0.2f }
	};
	const Mesh3D mesh = Mesh3D::HeightField(
		heights, SizeF{ 6.0, 4.0 },
		HeightFieldOptions{ .uvScale = Vec2{ 3.0, 2.0 },
			.uvOffset = Vec2{ -0.5, 0.25 } });

	CHECK((mesh.vertexCount()) == (size_t{ 12 }));
	CHECK((mesh.triangleCount()) == (size_t{ 12 }));
	Mesh3DTest::CheckMeshGeometry(mesh, TangentHandedness::Positive);
	CHECK((mesh.vertices[0].tex) == (Float2{ -0.5f, 0.25f }));
	CHECK((mesh.vertices[11].tex) == (Float2{ 2.5f, 2.25f }));
	CHECK((mesh.vertices[5].pos) == (Float3{ -1.0f, 0.8f, 0.0f }));
}

TEST_CASE("Mesh3D::HeightField supplied gradients follow column and row spacing")
{
	// h(c, r) = c^2 + 3r^2. One column spans +2 in X, one row spans -6 in Z.
	const Grid<HeightFieldSample> samples{
		{ { 0, { 0, 0 } }, { 1, { 2, 0 } }, { 4, { 4, 0 } } },
		{ { 3, { 0, 6 } }, { 4, { 2, 6 } }, { 7, { 4, 6 } } }
	};
	const SizeF sizeXZ{ 4, 6 };
	const HeightFieldOptions options{ .uvScale = Vec2{ -2, 0 }, .uvOffset = Vec2{ 0.5, 1 } };
	const Mesh3D mesh = Mesh3D::HeightField(samples, sizeXZ, options);
	Mesh3DTest::CheckMeshGeometry(mesh);
	REQUIRE(mesh.vertexCount() == 6);
	CHECK(mesh.triangleCount() == 4);
	CHECK(mesh.vertices.front().normal == Float3::UnitY());
	const auto& corner = mesh.vertices.back();
	CHECK((corner.pos == Float3{ 2, 7, -3 }));
	CHECK((corner.tex == Float2{ -1.5f, 1 }));
	CHECK(corner.normal.epsilonEquals(Float3{ -2, 1, 1 }.normalized(), FrameEpsilon));
	CHECK(corner.tangent.xyz().epsilonEquals(Float3{ -1, -2, 0 }.normalized(), FrameEpsilon));
	CHECK(corner.tangent.w == -1);

	Array<Point> calls;
	const Mesh3D generated = Mesh3D::HeightField(samples.size(), sizeXZ, [&](Point p)
	{
		calls.push_back(p);
		return samples[p];
	}, options);
	Mesh3DTest::CheckMeshDataEqual(generated, mesh);
	CHECK((calls == Array<Point>{ { 0, 0 }, { 1, 0 }, { 2, 0 }, { 0, 1 }, { 1, 1 }, { 2, 1 } }));
}

TEST_CASE("Mesh3D::HeightField Perlin gradients match across tiles of different resolutions")
{
	const PerlinNoiseF noise{ 42 };
	const auto tile = [&](const int32 n, const float baseX, const float step)
	{
		Grid<HeightFieldSample> samples{ Size{ n, n } };
		noise.batchOctaveMean0_1WithGradient(samples.begin(), samples.size(),
			baseX, 0.25f, step, -step, { 3 }, [step](const auto& s)
			{
				return HeightFieldSample{ s.value, s.gradient * Float2{ step, -step } };
			});
		return Mesh3D::HeightField(samples, SizeF{ 2, 2 });
	};

	const Mesh3D left = tile(3, 0.125f, 0.125f);
	const Mesh3D right = tile(5, 0.375f, 0.0625f);
	REQUIRE(left.vertexCount() == 9);
	REQUIRE(right.vertexCount() == 25);
	for (size_t y = 0; y < 3; ++y)
	{
		const auto& a = left.vertices[y * 3 + 2];
		const auto& b = right.vertices[y * 2 * 5];
		CHECK(a.pos.epsilonEquals(b.pos + Float3{ 2, 0, 0 }, FrameEpsilon));
		CHECK(a.normal.epsilonEquals(b.normal, FrameEpsilon));
		CHECK(a.tangent.epsilonEquals(b.tangent, FrameEpsilon));
	}
}

TEST_CASE("Mesh3D::HeightField boundary values")
{
	const Grid<float> minimum{
		{ 0.0f, 0.0f },
		{ 0.0f, 0.0f }
	};
	const Mesh3D minimumMesh = Mesh3D::HeightField(minimum, SizeF{ 1.0, 1.0 });
	CHECK((minimumMesh.vertexCount()) == (size_t{ 4 }));
	CHECK((minimumMesh.triangleCount()) == (size_t{ 2 }));
	Mesh3DTest::CheckMeshGeometry(minimumMesh, TangentHandedness::Positive);

	const Grid<float> maximum(2, 2, std::numeric_limits<float>::max());
	const Mesh3D maximumMesh = Mesh3D::HeightField(maximum, SizeF{ 1.0, 1.0 });
	REQUIRE(maximumMesh.validate());
	for (const Vertex3D& vertex : maximumMesh.vertices)
	{
		Mesh3DTest::CheckVertexFrame(vertex, TangentHandedness::Positive);
		CHECK((vertex.pos.y) == (std::numeric_limits<float>::max()));
	}
}

TEST_CASE("Mesh3D::HeightField invalid arguments")
{
	const Grid<float> valid{
		{ 0.0f, 0.0f },
		{ 0.0f, 0.0f }
	};

	CHECK(Mesh3D::HeightField(Grid<float>{}, SizeF{ 1.0, 1.0 }).isEmpty());
	CHECK(Mesh3D::HeightField(Grid<float>{ 1, 2, 0.0f }, SizeF{ 1.0, 1.0 }).isEmpty());
	CHECK(Mesh3D::HeightField(Grid<float>{ 2, 1, 0.0f }, SizeF{ 1.0, 1.0 }).isEmpty());
	CHECK(Mesh3D::HeightField(valid, SizeF{ 0.0, 1.0 }).isEmpty());
	CHECK(Mesh3D::HeightField(valid, SizeF{ 1.0, -1.0 }).isEmpty());
	CHECK(Mesh3D::HeightField(valid,
		SizeF{ std::numeric_limits<double>::infinity(), 1.0 }).isEmpty());
	CHECK(Mesh3D::HeightField(valid,
		SizeF{ std::numeric_limits<double>::max(), 1.0 }).isEmpty());
	CHECK(Mesh3D::HeightField(valid,
		SizeF{ std::numeric_limits<double>::denorm_min(), 1.0 }).isEmpty());

	Grid<float> nonFinite = valid;
	nonFinite[0][0] = std::numeric_limits<float>::quiet_NaN();
	CHECK(Mesh3D::HeightField(nonFinite, SizeF{ 1.0, 1.0 }).isEmpty());
	nonFinite[0][0] = std::numeric_limits<float>::infinity();
	CHECK(Mesh3D::HeightField(nonFinite, SizeF{ 1.0, 1.0 }).isEmpty());

	Grid<HeightFieldSample> samples(2, 2, HeightFieldSample{});
	samples[1][1].gradient.x = std::numeric_limits<float>::quiet_NaN();
	CHECK(Mesh3D::HeightField(samples, SizeF{ 1, 1 }).isEmpty());
	samples[1][1] = HeightFieldSample{ std::numeric_limits<float>::infinity(), { 0, 0 } };
	CHECK(Mesh3D::HeightField(samples, SizeF{ 1, 1 }).isEmpty());

	CHECK(Mesh3D::HeightField(valid, SizeF{ 1.0, 1.0 },
		HeightFieldOptions{ .uvScale = Vec2{
			std::numeric_limits<double>::quiet_NaN(), 1.0 } }).isEmpty());
	CHECK(Mesh3D::HeightField(valid, SizeF{ 1.0, 1.0 },
		HeightFieldOptions{
			.uvScale = Vec2{ std::numeric_limits<float>::max(), 1.0 },
			.uvOffset = Vec2{ std::numeric_limits<float>::max(), 0.0 }
		}).isEmpty());
}

TEST_CASE("Mesh3D::HeightField callable")
{
	const Size gridSize{ 3, 2 };
	const SizeF sizeXZ{ 4.0, 2.0 };
	Array<Point> calls;
	const auto heightFunction = [&](const Point point)
	{
		calls.push_back(point);
		return (point.x + point.y * 10.0);
	};
	const HeightFieldOptions options{
		.uvScale = Vec2{ 2.0, 3.0 },
		.uvOffset = Vec2{ 0.25, -0.5 },
	};
	const Mesh3D generated = Mesh3D::HeightField(
		gridSize, sizeXZ, heightFunction, options);
	const Grid<float> heights{
		{ 0.0f, 1.0f, 2.0f },
		{ 10.0f, 11.0f, 12.0f }
	};
	const Mesh3D expected = Mesh3D::HeightField(heights, sizeXZ, options);

	Mesh3DTest::CheckMeshDataEqual(generated, expected);
	CHECK((calls) == (Array<Point>{
		{ 0, 0 }, { 1, 0 }, { 2, 0 }, { 0, 1 }, { 1, 1 }, { 2, 1 }
	}));
}

TEST_CASE("Mesh3D::HeightField callable invalid arguments")
{
	size_t callCount = 0;
	const auto finiteHeight = [&](const Point)
	{
		++callCount;
		return 0.0;
	};

	CHECK(Mesh3D::HeightField(Size{ 1, 2 }, SizeF{ 1.0, 1.0 }, finiteHeight).isEmpty());
	CHECK((callCount) == (size_t{ 0 }));
	CHECK(Mesh3D::HeightField(Size{ 2, 2 }, SizeF{ 0.0, 1.0 }, finiteHeight).isEmpty());
	CHECK((callCount) == (size_t{ 0 }));
	Array<Point> invalidCalls;
	CHECK(Mesh3D::HeightField(Size{ 2, 2 }, SizeF{ 1.0, 1.0 },
		[&](const Point point)
		{
			invalidCalls.push_back(point);
			return (point == Point{ 1, 0 }
				? std::numeric_limits<double>::infinity()
				: 0.0);
		}).isEmpty());
	CHECK((invalidCalls) == (Array<Point>{ { 0, 0 }, { 1, 0 } }));
	CHECK(Mesh3D::HeightField(Size{ 2, 2 }, SizeF{ 1.0, 1.0 },
		[](const Point)
		{
			return std::numeric_limits<double>::max();
		}).isEmpty());
}
