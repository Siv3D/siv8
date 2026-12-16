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
# include <cmath>

namespace
{
	using Mesh3DTest::CheckMeshDataEqual;
	using Mesh3DTest::CheckMeshGeometry;

	[[nodiscard]]
	constexpr RevolveOptions FullRevolve(
		const uint32 segments,
		const double smoothingAngle = 0.0) noexcept
	{
		return RevolveOptions{
			.segments = segments,
			.smoothingAngle = smoothingAngle,
		};
	}

	[[nodiscard]]
	constexpr RevolveOptions PartialRevolve(
		const double startAngle,
		const double sweepAngle,
		const uint32 segments,
		const double smoothingAngle = 0.0,
		const CloseEnds closeSweepEnds = CloseEnds::No) noexcept
	{
		return RevolveOptions{
			.startAngle = startAngle,
			.sweepAngle = sweepAngle,
			.segments = segments,
			.smoothingAngle = smoothingAngle,
			.closeSweepEnds = closeSweepEnds,
		};
	}

	static_assert(requires
	{
		static_cast<Mesh3D (*)(std::span<const Vec2>, const RevolveOptions&)>(&Mesh3D::Revolve);
		static_cast<Mesh3D (*)(std::initializer_list<Vec2>, const RevolveOptions&)>(&Mesh3D::Revolve);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(std::span<const Vec2>, const RevolveOptions&)>(&Mesh3DBuilder::addRevolve);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(std::initializer_list<Vec2>, const RevolveOptions&)>(&Mesh3DBuilder::addRevolve);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(std::span<const Vec2>, const Mesh3DPlacement&, const RevolveOptions&)>(&Mesh3DBuilder::addRevolve);
	});

}

TEST_CASE("Mesh3D::Revolve initializer list")
{
	const Array<Vec2> profile{ { 0.0, -1.0 }, { 2.0, -1.0 }, { 1.0, 2.0 } };
	CheckMeshDataEqual(
		Mesh3D::Revolve({ { 0.0, -1.0 }, { 2.0, -1.0 }, { 1.0, 2.0 } }, FullRevolve(12)),
		Mesh3D::Revolve(profile, FullRevolve(12)));
	CheckMeshDataEqual(
		Mesh3D::Revolve({ { 0.0, -1.0 }, { 2.0, -1.0 }, { 1.0, 2.0 } }, FullRevolve(12, Math::QuarterPi)),
		Mesh3D::Revolve(profile, FullRevolve(12, Math::QuarterPi)));
	CHECK(Mesh3D::Revolve({}, FullRevolve(12)).isEmpty());
}

TEST_CASE("Mesh3DBuilder::addRevolve initializer list")
{
	const Array<Vec2> profile{ { 0.0, -1.0 }, { 2.0, -1.0 }, { 1.0, 2.0 } };
	Mesh3DBuilder builder;
	REQUIRE(builder.addRevolve(
		{ { 0.0, -1.0 }, { 2.0, -1.0 }, { 1.0, 2.0 } }, FullRevolve(12)));
	REQUIRE(builder.addRevolve(
		{ { 0.0, -1.0 }, { 2.0, -1.0 }, { 1.0, 2.0 } }, FullRevolve(12, Math::QuarterPi)));
	REQUIRE(builder.addRevolve(
		{ { 0.0, -1.0 }, { 2.0, -1.0 }, { 1.0, 2.0 } },
		PartialRevolve(0.25, Math::Pi, 6, 0.0, CloseEnds::Yes)));
	REQUIRE(builder.addRevolve(
		{ { 0.0, -1.0 }, { 2.0, -1.0 }, { 1.0, 2.0 } },
		PartialRevolve(0.25, Math::Pi, 6, Math::QuarterPi, CloseEnds::Yes)));

	Mesh3D expected = Mesh3D::Revolve(profile, FullRevolve(12));
	REQUIRE(expected.append(Mesh3D::Revolve(profile, FullRevolve(12, Math::QuarterPi))));
	REQUIRE(expected.append(Mesh3D::Revolve(
		profile, PartialRevolve(0.25, Math::Pi, 6, 0.0, CloseEnds::Yes))));
	REQUIRE(expected.append(Mesh3D::Revolve(
		profile, PartialRevolve(0.25, Math::Pi, 6, Math::QuarterPi, CloseEnds::Yes))));
	CheckMeshDataEqual(builder.getMesh(), expected);
	CHECK_FALSE(builder.addRevolve({}, FullRevolve(12)));
}

TEST_CASE("Mesh3D::Revolve open cylinder side")
{
	constexpr uint32 Segments = 8;
	const Array<Vec2> profile{ { 1.0, -2.0 }, { 1.0, 3.0 } };
	const Mesh3D mesh = Mesh3D::Revolve(profile, FullRevolve(Segments));
	const size_t ringStride = (Segments + 1);

	CHECK((mesh.vertexCount()) == ((ringStride * 2)));
	CHECK((mesh.triangleCount()) == ((Segments * 2)));
	CheckMeshGeometry(mesh);
	CHECK((mesh.vertices[0].pos) == (Float3{ 1.0f, -2.0f, 0.0f }));
	CHECK((mesh.vertices[0].normal) == (Float3::UnitX()));
	CHECK((mesh.vertices[0].tex) == (Float2{ 0.0f, 0.0f }));
	CHECK((mesh.vertices[0].tangent) == (Float4{ 0.0f, 0.0f, -1.0f, 1.0f }));
	CHECK((mesh.vertices[0].bitangent()) == (Float3::UnitY()));
	CHECK((mesh.vertices[Segments].pos) == (mesh.vertices[0].pos));
	CHECK((mesh.vertices[Segments].normal) == (mesh.vertices[0].normal));
	CHECK((mesh.vertices[Segments].tangent) == (mesh.vertices[0].tangent));
	CHECK((mesh.vertices[Segments].tex) == (Float2{ 1.0f, 0.0f }));
	CHECK((mesh.vertices[ringStride].pos) == (Float3{ 1.0f, 3.0f, 0.0f }));
	CHECK((mesh.vertices[ringStride].tex) == (Float2{ 0.0f, 1.0f }));
	CheckMeshGeometry(Mesh3D::Revolve(profile));

	const Mesh3D reversed = Mesh3D::Revolve(
		Array<Vec2>{ { 1.0, 3.0 }, { 1.0, -2.0 } }, FullRevolve(Segments));
	CheckMeshGeometry(reversed);
	CHECK((reversed.vertices[0].normal) == (-Float3::UnitX()));
}

TEST_CASE("Mesh3D::Revolve solid cylinder")
{
	constexpr uint32 Segments = 8;
	const Array<Vec2> profile{
		{ 0.0, -1.0 }, { 2.0, -1.0 }, { 2.0, 1.0 }, { 0.0, 1.0 }
	};
	const Mesh3D mesh = Mesh3D::Revolve(profile, FullRevolve(Segments));
	const size_t firstSegmentVertexCount = ((Segments * 2) + 1);
	const size_t secondSegmentBase = firstSegmentVertexCount;
	const size_t thirdSegmentBase = (secondSegmentBase + (2 * (Segments + 1)));

	CHECK((mesh.vertexCount()) == (size_t{ (6 * Segments) + 4 }));
	CHECK((mesh.triangleCount()) == (size_t{ 4 * Segments }));
	CheckMeshGeometry(mesh);
	CHECK((mesh.vertices[0].pos) == (Float3{ 0.0f, -1.0f, 0.0f }));
	CHECK((mesh.vertices[0].normal) == (-Float3::UnitY()));
	CHECK((mesh.vertices[Segments].pos) == (Float3{ 2.0f, -1.0f, 0.0f }));
	CHECK((mesh.vertices[Segments].normal) == (-Float3::UnitY()));
	CHECK((mesh.vertices[secondSegmentBase].normal) == (Float3::UnitX()));
	CHECK((mesh.vertices[thirdSegmentBase].normal) == (Float3::UnitY()));
}

TEST_CASE("Mesh3D::Revolve cone and annulus")
{
	constexpr uint32 Segments = 8;
	const Array<Vec2> coneProfile{ { 2.0, -1.0 }, { 0.0, 2.0 } };
	const Mesh3D cone = Mesh3D::Revolve(coneProfile, FullRevolve(Segments));
	CHECK((cone.vertexCount()) == (size_t{ (2 * Segments) + 1 }));
	CHECK((cone.triangleCount()) == (size_t{ Segments }));
	CheckMeshGeometry(cone);

	const Array<Vec2> annulusProfile{ { 0.5, 0.0 }, { 2.0, 0.0 } };
	const Mesh3D annulus = Mesh3D::Revolve(annulusProfile, FullRevolve(Segments));
	CHECK((annulus.vertexCount()) == (size_t{ 2 * (Segments + 1) }));
	CHECK((annulus.triangleCount()) == (size_t{ 2 * Segments }));
	CheckMeshGeometry(annulus);
	CHECK((annulus.vertices[0].normal) == (-Float3::UnitY()));
}

TEST_CASE("Mesh3D::Revolve endpoint radius near zero")
{
	constexpr uint32 Segments = 8;
	constexpr auto options = FullRevolve(Segments);
	Mesh3DBuilder builder;
	REQUIRE(builder.addRevolve({ { 0.0, 0.0 }, { 1.0, 1.0 } }, options));
	const Mesh3D closed = builder.getMesh();
	CHECK(closed.triangleCount() == Segments);

	for (const double radius : { 1e-6, std::numeric_limits<double>::epsilon() })
	{
		CAPTURE(radius);
		const Mesh3D open = Mesh3D::Revolve({ { radius, 0.0 }, { 1.0, 1.0 } }, options);
		CHECK(open.triangleCount() == (2 * Segments));
		REQUIRE_FALSE(open.vertices.isEmpty());
		CHECK(open.vertices.front().pos.x == static_cast<float>(radius));
	}

	constexpr double Underflow = 1e-50;
	CHECK(Mesh3D::Revolve({ { Underflow, 0.0 }, { 1.0, 1.0 } }, options).isEmpty());
	const auto result = builder.addRevolve({ { 1.0, 0.0 }, { Underflow, 1.0 } }, options);
	REQUIRE_FALSE(result);
	CHECK(result.error().code == Mesh3DErrorCode::NumericRange);
	CheckMeshDataEqual(builder.getMesh(), closed);
}

TEST_CASE("Mesh3D::Revolve closed hollow profile")
{
	constexpr uint32 Segments = 8;
	const Array<Vec2> profile{
		{ 2.0, -1.0 }, { 2.0, 1.0 }, { 1.0, 1.0 }, { 1.0, -1.0 }, { 2.0, -1.0 }
	};
	const Mesh3D hard = Mesh3D::Revolve(profile, FullRevolve(Segments));
	const size_t segmentVertexCount = (2 * (Segments + 1));
	const size_t lastEndRingBase = ((3 * segmentVertexCount) + (Segments + 1));

	CHECK((hard.vertexCount()) == ((4 * segmentVertexCount)));
	CHECK((hard.triangleCount()) == (size_t{ 8 * Segments }));
	CheckMeshGeometry(hard);
	CHECK((hard.vertices[0].pos) == (hard.vertices[lastEndRingBase].pos));
	CHECK((hard.vertices[0].tex) == (Float2{ 0.0f, 0.0f }));
	CHECK((hard.vertices[lastEndRingBase].tex) == (Float2{ 0.0f, 1.0f }));
	CHECK((hard.vertices[0].normal) != (hard.vertices[lastEndRingBase].normal));

	const Mesh3D smooth = Mesh3D::Revolve(profile, FullRevolve(Segments, Math::HalfPi));
	CheckMeshGeometry(smooth);
	CHECK((smooth.vertices[0].normal) == (smooth.vertices[lastEndRingBase].normal));
	CHECK(smooth.vertices[0].normal.x == Test::Approx(Math::InvSqrt2));
	CHECK(smooth.vertices[0].normal.y == Test::Approx(-Math::InvSqrt2));
}

TEST_CASE("Mesh3D::Revolve profile normal smoothing")
{
	constexpr uint32 Segments = 8;
	const Array<Vec2> profile{ { 1.0, -1.0 }, { 2.0, 0.0 }, { 1.0, 1.0 } };
	const size_t segmentVertexCount = (2 * (Segments + 1));
	const size_t firstEndRingBase = (Segments + 1);
	const size_t secondStartRingBase = segmentVertexCount;
	const Mesh3D hard = Mesh3D::Revolve(profile, FullRevolve(Segments));
	const Mesh3D zeroAngle = Mesh3D::Revolve(profile, FullRevolve(Segments, 0.0));
	const Mesh3D belowCornerAngle = Mesh3D::Revolve(
		profile, FullRevolve(Segments, Math::QuarterPi));
	const Mesh3D smooth = Mesh3D::Revolve(profile, FullRevolve(Segments, Math::HalfPi));

	CheckMeshGeometry(hard);
	REQUIRE((zeroAngle.vertexCount()) == (hard.vertexCount()));
	REQUIRE((zeroAngle.triangleCount()) == (hard.triangleCount()));
	for (size_t i = 0; i < hard.vertexCount(); ++i)
	{
		CHECK((zeroAngle.vertices[i].normal) == (hard.vertices[i].normal));
		CHECK((zeroAngle.vertices[i].tangent) == (hard.vertices[i].tangent));
	}
	CheckMeshGeometry(belowCornerAngle);
	CheckMeshGeometry(smooth);
	CHECK((hard.vertices[firstEndRingBase].normal) != (hard.vertices[secondStartRingBase].normal));
	CHECK((belowCornerAngle.vertices[firstEndRingBase].normal) == (hard.vertices[firstEndRingBase].normal));
	CHECK((belowCornerAngle.vertices[secondStartRingBase].normal) == (hard.vertices[secondStartRingBase].normal));
	CHECK((smooth.vertices[firstEndRingBase].normal) == (smooth.vertices[secondStartRingBase].normal));
	CHECK(smooth.vertices[firstEndRingBase].normal.x == Test::Approx(1.0f));
	CHECK(smooth.vertices[firstEndRingBase].normal.y == Test::Approx(0.0f).scale(1.0));
	CHECK(smooth.vertices[firstEndRingBase].normal.z == Test::Approx(0.0f).scale(1.0));
}

TEST_CASE("Mesh3D::Revolve interior axis point")
{
	constexpr uint32 Segments = 8;
	const Array<Vec2> profile{ { 1.0, -1.0 }, { 0.0, 0.0 }, { 1.0, 1.0 } };
	const Mesh3D mesh = Mesh3D::Revolve(profile, FullRevolve(Segments, Math::HalfPi));

	CHECK((mesh.vertexCount()) == (size_t{ 2 * ((2 * Segments) + 1) }));
	CHECK((mesh.triangleCount()) == (size_t{ 2 * Segments }));
	CheckMeshGeometry(mesh);
}

TEST_CASE("Mesh3D::Revolve partial angle")
{
	constexpr uint32 Segments = 4;
	const Array<Vec2> profile{ { 1.0, -2.0 }, { 1.0, 3.0 } };
	const Mesh3D mesh = Mesh3D::Revolve(
		profile, PartialRevolve(0.0, Math::HalfPi, Segments));
	const size_t ringStride = (Segments + 1);

	CHECK((mesh.vertexCount()) == ((ringStride * 2)));
	CHECK((mesh.triangleCount()) == ((Segments * 2)));
	CheckMeshGeometry(mesh);
	CHECK((mesh.vertices[0].pos) == (Float3{ 1.0f, -2.0f, 0.0f }));
	CHECK(mesh.vertices[Segments].pos.x == Test::Approx(0.0f).scale(1.0));
	CHECK((mesh.vertices[Segments].pos.y) == (-2.0f));
	CHECK(mesh.vertices[Segments].pos.z == Test::Approx(-1.0f));
	CHECK((mesh.vertices[Segments].tex) == (Float2{ 1.0f, 0.0f }));

	const Mesh3D oneSegment = Mesh3D::Revolve(
		profile, PartialRevolve(Math::QuarterPi, Math::HalfPi, 1));
	CHECK((oneSegment.vertexCount()) == (size_t{ 4 }));
	CHECK((oneSegment.triangleCount()) == (size_t{ 2 }));
	CheckMeshGeometry(oneSegment);

	CheckMeshDataEqual(
		Mesh3D::Revolve(
			{ { 1.0, -2.0 }, { 1.0, 3.0 } },
			PartialRevolve(0.0, Math::HalfPi, Segments)),
		mesh);
}

TEST_CASE("Mesh3D::Revolve requires less than a half turn per segment")
{
	const Array<Vec2> profile{ { 1.0, 0.0 }, { 1.0, 1.0 } };
	Mesh3DBuilder builder;
	REQUIRE(builder.addRevolve(profile, PartialRevolve(0.0, Math::HalfPi, 1)));
	const Mesh3D original = builder.getMesh();

	for (auto options : { PartialRevolve(0.0, Math::Pi, 1),
		PartialRevolve(0.0, (1.5 * Math::Pi), 1), FullRevolve(2) })
	{
		CAPTURE(options.sweepAngle, options.segments);
		CHECK(Mesh3D::Revolve(profile, options).isEmpty());
		const auto result = builder.addRevolve(profile, options);
		REQUIRE_FALSE(result);
		CHECK(result.error().code == Mesh3DErrorCode::InvalidArgument);
		CheckMeshDataEqual(builder.getMesh(), original);

		++options.segments;
		const Mesh3D mesh = Mesh3D::Revolve(profile, options);
		CHECK(mesh.triangleCount() == (2 * options.segments));
		CheckMeshGeometry(mesh);
	}

	for (const uint32 segments : { 1u, 2u })
	{
		const double sweep = std::nextafter((Math::Pi * segments), 0.0);
		CHECK(Mesh3D::Revolve(profile, PartialRevolve(0.0, sweep, segments)).triangleCount() == (2 * segments));
	}
}

TEST_CASE("Mesh3D::Revolve follows the Y-axis rotation convention")
{
	const Array<Vec2> profile{ { 1.0, -2.0 }, { 1.0, 3.0 } };
	constexpr double StartAngle = Math::QuarterPi;
	constexpr double SweepAngle = Math::HalfPi;
	const Mesh3D mesh = Mesh3D::Revolve(
		profile, PartialRevolve(StartAngle, SweepAngle, 1));
	const Float3 basePosition{ 1.0f, -2.0f, 0.0f };

	REQUIRE((mesh.vertexCount()) == (size_t{ 4 }));
	CHECK(mesh.vertices[0].pos.epsilonEquals(
		Quaternion::RotateY(static_cast<float>(StartAngle)).rotate(basePosition), 1e-5f));
	CHECK(mesh.vertices[1].pos.epsilonEquals(
		Quaternion::RotateY(static_cast<float>(StartAngle + SweepAngle)).rotate(basePosition), 1e-5f));
	CHECK(mesh.vertices[0].tangent.xyz().epsilonEquals(
		Quaternion::RotateY(static_cast<float>(StartAngle)).rotate(-Float3::UnitZ()), 1e-5f));
	CHECK((mesh.vertices[0].tex.x) == (0.0f));
	CHECK((mesh.vertices[1].tex.x) == (1.0f));
	CheckMeshGeometry(mesh);
}

TEST_CASE("Mesh3D::Revolve UV transform")
{
	const Array<Vec2> profile{
		{ 0.0, -1.0 }, { 2.0, -1.0 }, { 2.0, 1.0 }, { 0.0, 1.0 }
	};
	constexpr Vec2 UVScale{ 2.0, -3.0 };
	constexpr Vec2 UVOffset{ 0.25, 1.0 };

	for (const RevolveOptions& geometryOptions : {
		FullRevolve(8, Math::QuarterPi),
		PartialRevolve(0.25, Math::Pi, 6, Math::QuarterPi, CloseEnds::Yes) })
	{
		Mesh3D expected = Mesh3D::Revolve(profile, geometryOptions);
		for (Vertex3D& vertex : expected.vertices)
		{
			vertex.tex = (vertex.tex * Float2{ UVScale } + Float2{ UVOffset });
			vertex.tangent.w = -vertex.tangent.w; // UVScale reflects V.
		}

		RevolveOptions options = geometryOptions;
		options.uvScale = UVScale;
		options.uvOffset = UVOffset;
		CheckMeshDataEqual(Mesh3D::Revolve(profile, options), expected);
	}
}

TEST_CASE("Mesh3D::Revolve partial end caps")
{
	constexpr uint32 Segments = 4;
	const Array<Vec2> profile{
		{ 0.0, -1.0 }, { 2.0, -1.0 }, { 2.0, 1.0 }, { 0.0, 1.0 }
	};
	const Mesh3D mesh = Mesh3D::Revolve(
		profile, PartialRevolve(0.0, Math::HalfPi, Segments, 0.0, CloseEnds::Yes));
	const size_t sideVertexCount = ((6 * Segments) + 4);
	const size_t capVertexCount = 4;

	CHECK((mesh.vertexCount()) == ((sideVertexCount + (capVertexCount * 2))));
	CHECK((mesh.triangleCount()) == (size_t{ (4 * Segments) + 4 }));
	CheckMeshGeometry(mesh);

	for (size_t i = 0; i < capVertexCount; ++i)
	{
		const Vertex3D& start = mesh.vertices[sideVertexCount + i];
		const Vertex3D& end = mesh.vertices[sideVertexCount + capVertexCount + i];
		CHECK((start.normal) == (Float3::UnitZ()));
		CHECK(end.normal.x == Test::Approx(-1.0f));
		CHECK(end.normal.y == Test::Approx(0.0f).scale(1.0));
		CHECK(end.normal.z == Test::Approx(0.0f).scale(1.0));
		CHECK((0.0f <= start.tex.x && start.tex.x <= 1.0f));
		CHECK((0.0f <= start.tex.y && start.tex.y <= 1.0f));
	}

	const Array<Vec2> reversed{
		{ 0.0, 1.0 }, { 2.0, 1.0 }, { 2.0, -1.0 }, { 0.0, -1.0 }
	};
	CheckMeshGeometry(Mesh3D::Revolve(
		reversed, PartialRevolve(0.0, Math::HalfPi, Segments, 0.0, CloseEnds::Yes)));

	const Array<Vec2> hollow{
		{ 2.0, -1.0 }, { 2.0, 1.0 }, { 1.0, 1.0 }, { 1.0, -1.0 }, { 2.0, -1.0 }
	};
	CheckMeshGeometry(Mesh3D::Revolve(
		hollow, PartialRevolve(-Math::QuarterPi, Math::Pi, Segments, 0.0, CloseEnds::Yes)));
}

TEST_CASE("Mesh3D::Revolve full-angle compatibility")
{
	constexpr uint32 Segments = 8;
	const Array<Vec2> profile{
		{ 0.0, -1.0 }, { 2.0, -1.0 }, { 2.0, 1.0 }, { 0.0, 1.0 }
	};

	CheckMeshDataEqual(
		Mesh3D::Revolve(profile, FullRevolve(Segments)),
		Mesh3D::Revolve(profile, PartialRevolve(
			0.0, Math::TwoPi, Segments, 0.0, CloseEnds::Yes)));
	CheckMeshDataEqual(
		Mesh3D::Revolve(profile, FullRevolve(Segments, Math::HalfPi)),
		Mesh3D::Revolve(profile, PartialRevolve(
			0.0, Math::TwoPi, Segments, Math::HalfPi, CloseEnds::Yes)));
}

TEST_CASE("Mesh3D::Revolve invalid arguments")
{
	constexpr uint32 Segments = 8;
	const Array<Vec2> valid{ { 1.0, -1.0 }, { 1.0, 1.0 } };

	CHECK(Mesh3D::Revolve(std::span<const Vec2>{}, FullRevolve(Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(
		Array<Vec2>{ { 1.0, 0.0 } }, FullRevolve(Segments)).isEmpty());
	CheckMeshGeometry(Mesh3D::Revolve(valid, FullRevolve(3)));
	CheckMeshGeometry(Mesh3D::Revolve(valid, FullRevolve(Segments, Math::Pi)));
	CHECK(Mesh3D::Revolve(valid, FullRevolve(2)).isEmpty());
	CHECK(Mesh3D::Revolve(
		valid, FullRevolve(std::numeric_limits<uint32>::max())).isEmpty());
	CHECK(Mesh3D::Revolve(
		Array<Vec2>{ { -1.0, 0.0 }, { 1.0, 1.0 } }, FullRevolve(Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(Array<Vec2>{
		{ 1.0, 0.0 }, { std::numeric_limits<double>::infinity(), 1.0 }
	}, FullRevolve(Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(Array<Vec2>{
		{ 1.0, 0.0 }, { std::numeric_limits<double>::max(), 1.0 }
	}, FullRevolve(Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(
		Array<Vec2>{ { 1.0, 0.0 }, { 1.0, 0.0 } }, FullRevolve(Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(
		Array<Vec2>{ { 0.0, 0.0 }, { 0.0, 1.0 } }, FullRevolve(Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(Array<Vec2>{
		{ 1.0, 0.0 }, { 2.0, 0.0 }, { 1.0, 0.0 }
	}, FullRevolve(Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(Array<Vec2>{
		{ 1.0, 0.0 }, { 2.0, 0.0 }, { 3.0, 0.0 }, { 1.0, 0.0 }
	}, FullRevolve(Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(valid, FullRevolve(Segments, -0.001)).isEmpty());
	CHECK(Mesh3D::Revolve(
		valid, FullRevolve(Segments, (Math::Pi + 0.001))).isEmpty());
	CHECK(Mesh3D::Revolve(valid, FullRevolve(
		Segments, std::numeric_limits<double>::quiet_NaN())).isEmpty());
	CHECK(Mesh3D::Revolve(valid, FullRevolve(
		Segments, std::numeric_limits<double>::infinity())).isEmpty());
	CHECK(Mesh3D::Revolve(valid, PartialRevolve(0.0, 0.0, Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(
		valid, PartialRevolve(0.0, -Math::QuarterPi, Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(
		valid, PartialRevolve(0.0, (Math::TwoPi + 0.001), Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(valid, PartialRevolve(
		std::numeric_limits<double>::quiet_NaN(), Math::HalfPi, Segments)).isEmpty());
	CHECK(Mesh3D::Revolve(valid, PartialRevolve(0.0, Math::HalfPi, 0)).isEmpty());
	CHECK(Mesh3D::Revolve(valid, PartialRevolve(0.0, Math::TwoPi, 2)).isEmpty());
	CHECK(Mesh3D::Revolve(valid, PartialRevolve(
		0.0, Math::HalfPi, Segments, 0.0, CloseEnds::Yes)).isEmpty());
	CHECK(Mesh3D::Revolve(valid, RevolveOptions{
		.uvScale = Vec2{ std::numeric_limits<double>::infinity(), 1.0 }
	}).isEmpty());
	CHECK(Mesh3D::Revolve(valid, RevolveOptions{
		.uvOffset = Vec2{ std::numeric_limits<double>::max(), 0.0 }
	}).isEmpty());
	CheckMeshGeometry(Mesh3D::Revolve(valid, PartialRevolve(0.0, Math::HalfPi, 1)));
}

TEST_CASE("Mesh3DBuilder::addRevolve")
{
	constexpr uint32 Segments = 8;
	constexpr double SmoothingAngle = Math::HalfPi;
	const Array<Vec2> profile{
		{ 0.0, -1.0 }, { 2.0, -1.0 }, { 2.0, 1.0 }, { 0.0, 1.0 }
	};

	SECTION("Direct append reuses reserved storage")
	{
		const RevolveOptions options = FullRevolve(Segments);
		const Mesh3D source = Mesh3D::Revolve(profile, options);
		Mesh3DBuilder builder;
		builder.reserve((source.vertexCount() * 2), (source.triangleCount() * 2));
		REQUIRE(builder.addRevolve(profile, options));
		const Vertex3D* const vertexData = builder.getMesh().vertices.data();
		const TriangleIndex32* const indexData = builder.getMesh().indices.data();

		const Mat4x4 transform = Mat4x4::Translate(Float3{ 3.0f, 4.0f, 5.0f });
		REQUIRE(builder.addRevolve(profile, transform, options));
		CHECK((builder.getMesh().vertices.data()) == (vertexData));
		CHECK((builder.getMesh().indices.data()) == (indexData));

		Mesh3D expected = source;
		REQUIRE(expected.append(source, transform));
		CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Smoothing and transform overloads")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f }, rotation, Float3{ offset });
		const RevolveOptions hardOptions = FullRevolve(Segments);
		const RevolveOptions smoothOptions = FullRevolve(Segments, SmoothingAngle);
		const Mesh3D hard = Mesh3D::Revolve(profile, hardOptions);
		const Mesh3D smooth = Mesh3D::Revolve(profile, smoothOptions);

		Mesh3DBuilder builder;
		REQUIRE(builder.addRevolve(profile, offset, hardOptions));
		REQUIRE(builder.addRevolve(profile, { offset, rotation }, hardOptions));
		REQUIRE(builder.addRevolve(profile, transform, hardOptions));
		REQUIRE(builder.addRevolve(profile, smoothOptions));
		REQUIRE(builder.addRevolve(profile, offset, smoothOptions));
		REQUIRE(builder.addRevolve(profile, { offset, rotation }, smoothOptions));
		REQUIRE(builder.addRevolve(profile, transform, smoothOptions));

		Mesh3D expected;
		REQUIRE(expected.append(hard, Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			hard, Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(hard, transform));
		REQUIRE(expected.append(smooth));
		REQUIRE(expected.append(smooth, Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			smooth, Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(smooth, transform));
		CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Partial-angle transform overloads")
	{
		constexpr double StartAngle = -Math::QuarterPi;
		constexpr double SweepAngle = Math::Pi;
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f }, rotation, Float3{ offset });
		const RevolveOptions hardOptions = PartialRevolve(
			StartAngle, SweepAngle, Segments, 0.0, CloseEnds::Yes);
		const RevolveOptions smoothOptions = PartialRevolve(
			StartAngle, SweepAngle, Segments, SmoothingAngle, CloseEnds::Yes);
		const Mesh3D hard = Mesh3D::Revolve(profile, hardOptions);
		const Mesh3D smooth = Mesh3D::Revolve(profile, smoothOptions);

		Mesh3DBuilder builder;
		REQUIRE(builder.addRevolve(profile, hardOptions));
		REQUIRE(builder.addRevolve(profile, offset, hardOptions));
		REQUIRE(builder.addRevolve(profile, { offset, rotation }, hardOptions));
		REQUIRE(builder.addRevolve(profile, transform, hardOptions));
		REQUIRE(builder.addRevolve(profile, smoothOptions));
		REQUIRE(builder.addRevolve(profile, offset, smoothOptions));
		REQUIRE(builder.addRevolve(profile, { offset, rotation }, smoothOptions));
		REQUIRE(builder.addRevolve(profile, transform, smoothOptions));

		Mesh3D expected;
		REQUIRE(expected.append(hard));
		REQUIRE(expected.append(hard, Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			hard, Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(hard, transform));
		REQUIRE(expected.append(smooth));
		REQUIRE(expected.append(smooth, Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			smooth, Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(smooth, transform));
		CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addRevolve(std::span<const Vec2>{}, FullRevolve(Segments)));
		CHECK_FALSE(builder.addRevolve(profile, FullRevolve(2)));
		CHECK_FALSE(builder.addRevolve(profile, FullRevolve(Segments, -0.001)));
		CHECK_FALSE(builder.addRevolve(
			profile,
			Vec3{ 1.0, 2.0, 3.0 },
			FullRevolve(Segments, std::numeric_limits<double>::quiet_NaN())));
		CHECK_FALSE(builder.addRevolve(profile, PartialRevolve(0.0, 0.0, Segments)));
		CHECK_FALSE(builder.addRevolve(profile, PartialRevolve(0.0, Math::TwoPi, 2)));
		const Array<Vec2> openProfile{ { 1.0, -1.0 }, { 1.0, 1.0 } };
		CHECK_FALSE(builder.addRevolve(
			openProfile,
			Mat4x4::Identity(),
			PartialRevolve(0.0, Math::HalfPi, Segments, 0.0, CloseEnds::Yes)));
		CheckMeshDataEqual(builder.getMesh(), expected);
	}
}
