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

TEST_CASE("Mesh3DBuilder::placement validation precedes generation")
{
	Mesh3DBuilder builder;
	REQUIRE(builder.addBox());
	const Mesh3D original = builder.getMesh();
	const auto checkFailure = [&](const Mesh3DAddResult& result, const Mesh3DErrorCode code)
	{
		REQUIRE_FALSE(result);
		CHECK(result.error().code == code);
		CHECK_FALSE(result.error().message.isEmpty());
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), original);
	};

	checkFailure(builder.addBox(Vec3::One(), Vec3{ std::numeric_limits<double>::infinity(), 0, 0 }),
		Mesh3DErrorCode::NumericRange);
	const Mat4x4 nonFinite{ 1, 0, 0, std::numeric_limits<float>::quiet_NaN(),
		0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
	checkFailure(builder.addMesh(original, nonFinite), Mesh3DErrorCode::NumericRange);

	const Mat4x4 projective{ 1, 0, 0, 0.125f, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
	size_t calls = 0;
	checkFailure(builder.addHeightField(Size{ 2, 2 }, SizeF{ 1, 1 },
		[&](Point) { ++calls; return 0.0; }, projective), Mesh3DErrorCode::InvalidArgument);
	checkFailure(builder.addHeightField(Size{ 2, 2 }, SizeF{ 1, 1 },
		[&](Point) { ++calls; return HeightFieldSample{}; }, projective), Mesh3DErrorCode::InvalidArgument);
	CHECK(calls == 0);

	// The default affine tolerance permits rounding from operations such as Mesh3DPlacement::Align().
	const Mat4x4 rounded{ 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, (1.0f + std::numeric_limits<float>::epsilon()) };
	REQUIRE_FALSE(rounded.isAffine(0));
	REQUIRE(builder.addBox(Vec3::One(), rounded));
	const Mat4x4 singular = Mat4x4::Scale(Float3{ 0, 1, 1 });
	REQUIRE(builder.addMesh(original, singular));
	Mesh3D expected = original;
	REQUIRE(expected.append(original, rounded));
	REQUIRE(expected.append(original, singular));
	Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
}

TEST_CASE("Mesh3DBuilder::addMesh")
{
	static_assert(requires
	{
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(const Mesh3D&)>(&Mesh3DBuilder::addMesh);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(const Mesh3D&, const Mesh3DPlacement&)>(&Mesh3DBuilder::addMesh);
	});

	const Mesh3D source = Mesh3D::Wedge(Vec3{ 2.0, 4.0, 6.0 });
	const Vec3 offset{ 3.0, 4.0, 5.0 };
	const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
	const Mat4x4 transform = Mat4x4::AffineTransform(
		Float3{ -2.0f, 3.0f, 4.0f },
		Quaternion::RotateZ(Math::QuarterPiF),
		Float3{ 5.0f, 6.0f, 7.0f });

	SECTION("Placement overloads append in source order and reuse reserved storage")
	{
		Mesh3DBuilder builder;
		builder.reserve((source.vertexCount() * 4), (source.triangleCount() * 4));
		REQUIRE(builder.addMesh(source));
		const Vertex3D* const vertexData = builder.getMesh().vertices.data();
		const TriangleIndex32* const indexData = builder.getMesh().indices.data();
		REQUIRE(builder.addMesh(source, offset));
		REQUIRE(builder.addMesh(source, { offset, rotation }));
		REQUIRE(builder.addMesh(source, transform));
		CHECK((builder.getMesh().vertices.data()) == (vertexData));
		CHECK((builder.getMesh().indices.data()) == (indexData));

		Mesh3D expected = source;
		REQUIRE(expected.append(source, Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			source, Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(source, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("The builder can append its current mesh")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addMesh(source));
		REQUIRE(builder.addMesh(builder.getMesh()));

		Mesh3D expected = source;
		REQUIRE(expected.append(source));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		Mesh3D invalid = source;
		invalid.indices.front().i0 = std::numeric_limits<uint32>::max();
		CHECK_FALSE(builder.addMesh(Mesh3D{}));
		CHECK_FALSE(builder.addMesh(invalid));
		CHECK_FALSE(builder.addMesh(invalid, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addHeightField")
{
	static_assert(requires (Mesh3DBuilder& builder)
	{
		builder.addHeightField({ 2, 2 }, SizeF{ 1, 1 });
		builder.addHeightField({ 2, 2 }, SizeF{ 1, 1 }, Vec3::Zero());
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(
			const Grid<float>&, SizeF, const HeightFieldOptions&)>(&Mesh3DBuilder::addHeightField);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(
			const Grid<float>&, SizeF, const Mesh3DPlacement&,
			const HeightFieldOptions&)>(&Mesh3DBuilder::addHeightField);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(
			Size, SizeF, FunctionRef<double(Point)>,
			const HeightFieldOptions&)>(&Mesh3DBuilder::addHeightField);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(
			Size, SizeF, FunctionRef<double(Point)>, const Mesh3DPlacement&,
			const HeightFieldOptions&)>(&Mesh3DBuilder::addHeightField);
	});

	const Grid<float> heights{
		{ 0.0f, 1.0f, 2.0f },
		{ -1.0f, 0.5f, 3.0f }
	};
	const SizeF sizeXZ{ 4.0, 2.0 };
	const Vec2 uvScale{ 2.0, 3.0 };
	const Vec2 uvOffset{ 0.25, -0.5 };
	const HeightFieldOptions options{ .uvScale = uvScale, .uvOffset = uvOffset };
	const Vec3 offset{ 3.0, 4.0, 5.0 };
	const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
	const Mat4x4 transform = Mat4x4::AffineTransform(
		Float3{ -2.0f, 3.0f, 4.0f }, rotation, Float3{ offset });

	SECTION("Appends directly and supports placement overloads")
	{
		const Mesh3D source = Mesh3D::HeightField(heights, sizeXZ, options);
		Mesh3DBuilder builder;
		builder.reserve((source.vertexCount() * 4), (source.triangleCount() * 4));
		REQUIRE(builder.addHeightField(heights, sizeXZ, options));
		const Vertex3D* const vertexData = builder.getMesh().vertices.data();
		const TriangleIndex32* const indexData = builder.getMesh().indices.data();
		REQUIRE(builder.addHeightField(heights, sizeXZ, offset));
		REQUIRE(builder.addHeightField(heights, sizeXZ, { offset, rotation }));
		REQUIRE(builder.addHeightField(heights, sizeXZ, transform, options));
		CHECK((builder.getMesh().vertices.data()) == (vertexData));
		CHECK((builder.getMesh().indices.data()) == (indexData));

		Mesh3D expected = source;
		REQUIRE(expected.append(
			Mesh3D::HeightField(heights, sizeXZ), Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			Mesh3D::HeightField(heights, sizeXZ),
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(source, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Callable supports direct append and placement overloads")
	{
		const Size gridSize{ heights.width(), heights.height() };
		const auto heightFunction = [&](const Point point)
		{
			return static_cast<double>(heights[point]);
		};
		const Mesh3D source = Mesh3D::HeightField(
			gridSize, sizeXZ, heightFunction, options);
		Mesh3DBuilder builder;
		builder.reserve((source.vertexCount() * 4), (source.triangleCount() * 4));
		REQUIRE(builder.addHeightField(
			gridSize, sizeXZ, heightFunction, options));
		const Vertex3D* const vertexData = builder.getMesh().vertices.data();
		const TriangleIndex32* const indexData = builder.getMesh().indices.data();
		REQUIRE(builder.addHeightField(
			gridSize, sizeXZ, heightFunction, offset));
		REQUIRE(builder.addHeightField(
			gridSize, sizeXZ, heightFunction, { offset, rotation }));
		REQUIRE(builder.addHeightField(
			gridSize, sizeXZ, heightFunction, transform, options));
		CHECK((builder.getMesh().vertices.data()) == (vertexData));
		CHECK((builder.getMesh().indices.data()) == (indexData));

		Mesh3D expected = source;
		REQUIRE(expected.append(
			Mesh3D::HeightField(gridSize, sizeXZ, heightFunction),
			Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			Mesh3D::HeightField(gridSize, sizeXZ, heightFunction),
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(source, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("The height function cannot replace the validated placement")
	{
		Mesh3DBuilder builder;
		Mesh3DPlacement placement{ transform };
		const auto sample = [&](const Point point)
		{
			placement = Vec3{ std::numeric_limits<double>::infinity(), 0, 0 };
			return static_cast<double>(heights[point]);
		};
		REQUIRE(builder.addHeightField(heights.size(), sizeXZ, sample, placement, options));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), Mesh3D::HeightField(heights, sizeXZ, options).transformed(transform));
	}

	SECTION("Supplied gradients use the same placement and append rules")
	{
		const Grid<HeightFieldSample> samples(2, 2, HeightFieldSample{ 3, { 1, -2 } });
		const Mesh3D source = Mesh3D::HeightField(samples, sizeXZ, options);
		Mesh3DBuilder builder;
		Mesh3DPlacement placement{ transform };
		const auto sample = [&](Point p)
		{
			placement = Vec3::Zero();
			return samples[p];
		};
		REQUIRE(builder.addHeightField(samples, sizeXZ, options));
		REQUIRE(builder.addHeightField(samples, sizeXZ, transform, options));
		REQUIRE(builder.addHeightField(samples.size(), sizeXZ, sample, placement, options));
		Mesh3D expected = source;
		REQUIRE(expected.append(source, transform));
		REQUIRE(expected.append(source, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Invalid gradients stop sampling and preserve earlier geometry")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();
		Grid<HeightFieldSample> samples(3, 2, HeightFieldSample{});
		samples[1][0].gradient.y = std::numeric_limits<float>::infinity();
		const auto result = builder.addHeightField(samples, sizeXZ);
		REQUIRE_FALSE(result);
		CHECK(result.error().code == Mesh3DErrorCode::NumericRange);
		Array<Point> calls;
		const auto generated = builder.addHeightField(samples.size(), sizeXZ, [&](Point p)
		{
			calls.push_back(p);
			return samples[p];
		});
		REQUIRE_FALSE(generated);
		CHECK(generated.error().code == Mesh3DErrorCode::NumericRange);
		CHECK((calls == Array<Point>{ { 0, 0 }, { 1, 0 }, { 2, 0 }, { 0, 1 } }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();
		CHECK_FALSE(builder.addHeightField(Grid<float>{}, sizeXZ));
		CHECK_FALSE(builder.addHeightField(heights, SizeF{ 0.0, 2.0 }, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addLoft")
{
	static_assert(requires
	{
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(std::span<const LoftSection>, const LoftOptions&)>(&Mesh3DBuilder::addLoft);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(std::span<const LoftSection>, const Mesh3DPlacement&, const LoftOptions&)>(&Mesh3DBuilder::addLoft);
	});

	const Array<Array<Vec2>> sections{
		{ Vec2{ -2.0, -1.0 }, Vec2{ 2.0, -1.0 }, Vec2{ 2.0, 1.0 }, Vec2{ -2.0, 1.0 } },
		{ Vec2{ -1.5, -0.75 }, Vec2{ 1.5, -0.75 }, Vec2{ 1.5, 0.75 }, Vec2{ -1.5, 0.75 } },
		{ Vec2{ -1.0, -0.5 }, Vec2{ 1.0, -0.5 }, Vec2{ 1.0, 0.5 }, Vec2{ -1.0, 0.5 } }
	};
	const Array<double> heights{ -1.0, 1.0, 4.0 };
	const Vec2 uvScale{ 2.0, 0.5 };
	const Vec2 uvOffset{ 0.25, -0.5 };
	const Vec3 offset{ 3.0, 4.0, 5.0 };
	const Quaternion rotation = Quaternion::RotateZ(Math::QuarterPiF);
	const Mat4x4 transform = Mat4x4::AffineTransform(
		Float3{ -2.0f, 3.0f, 4.0f }, rotation, Float3{ offset });

	SECTION("Section entries append directly and support placement overloads")
	{
		const Mesh3D source = Mesh3D::Loft(Mesh3DTest::LoftSections(sections, heights), { .uvScale = uvScale, .uvOffset = uvOffset });
		Mesh3DBuilder builder;
		builder.reserve((source.vertexCount() * 4), (source.triangleCount() * 4));
		REQUIRE(builder.addLoft(Mesh3DTest::LoftSections(sections, heights), { .uvScale = uvScale, .uvOffset = uvOffset }));
		const Vertex3D* const vertexData = builder.getMesh().vertices.data();
		const TriangleIndex32* const indexData = builder.getMesh().indices.data();
		REQUIRE(builder.addLoft(Mesh3DTest::LoftSections(sections, heights), offset));
		REQUIRE(builder.addLoft(Mesh3DTest::LoftSections(sections, heights), { offset, rotation }));
		REQUIRE(builder.addLoft(Mesh3DTest::LoftSections(sections, heights), transform, { .uvScale = uvScale, .uvOffset = uvOffset }));
		CHECK((builder.getMesh().vertices.data()) == (vertexData));
		CHECK((builder.getMesh().indices.data()) == (indexData));

		Mesh3D expected = source;
		REQUIRE(expected.append(
			Mesh3D::Loft(Mesh3DTest::LoftSections(sections, heights)), Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			Mesh3D::Loft(Mesh3DTest::LoftSections(sections, heights)),
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(source, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Span overload and transactional failure")
	{
		Array<std::span<const Vec2>> sectionViews(sections.size());
		for (size_t i = 0; i < sections.size(); ++i)
		{
			sectionViews[i] = sections[i];
		}

		Mesh3DBuilder builder;
		REQUIRE(builder.addLoft(Mesh3DTest::LoftSections(sectionViews, heights)));
		const Mesh3D expected = builder.getMesh();
		CHECK_FALSE(builder.addLoft(Mesh3DTest::LoftSections(sectionViews, std::array{ 0.0, 0.0, 1.0 })));
		CHECK_FALSE(builder.addLoft(std::span<const LoftSection>{}, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addBox")
{
	SECTION("Single box matches Mesh3D::Box")
	{
		Mesh3DBuilder builder;
		CHECK(builder.addBox(Vec3{ 2.0, 4.0, 6.0 }));

		Mesh3DTest::CheckMeshDataEqual(
			builder.getMesh(),
			Mesh3D::Box(Vec3{ 2.0, 4.0, 6.0 }));
	}

	SECTION("Multiple boxes reuse reserved storage")
	{
		Mesh3DBuilder builder;
		builder.reserve(48, 24);
		REQUIRE(builder.addBox());
		const Vertex3D* const vertexData = builder.getMesh().vertices.data();
		const TriangleIndex32* const indexData = builder.getMesh().indices.data();

		const Vec3 offset{ 3.0, 4.0, 5.0 };
		REQUIRE(builder.addBox(Vec3{ 2.0, 2.0, 2.0 }, offset));
		CHECK((builder.getMesh().vertices.data()) == (vertexData));
		CHECK((builder.getMesh().indices.data()) == (indexData));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(
			Mesh3D::Box(Vec3{ 2.0, 2.0, 2.0 }),
			Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset and rotation")
	{
		const Vec3 size{ 2.0, 4.0, 6.0 };
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox(size, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Box(size).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix and custom UV mapping")
	{
		BoxUVMapping uvMapping;
		uvMapping.positiveY = FloatRect{ 0.1f, 0.2f, 0.8f, 0.7f };
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox(Vec3{ 2.0, 4.0, 6.0 }, uvMapping, transform));

		const Mesh3D expected = Mesh3D::Box(Vec3{ 2.0, 4.0, 6.0 }, uvMapping).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Face masks and transforms")
	{
		const BoxFace faces = (BoxFace::NegativeX | BoxFace::PositiveY | BoxFace::PositiveZ);
		const Vec3 size{ 2.0, 4.0, 6.0 };
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f }, rotation, Float3{ offset });

		Mesh3DBuilder builder;
		REQUIRE(builder.addBox(size, offset, faces));
		REQUIRE(builder.addBox(size, { offset, rotation }, faces));
		REQUIRE(builder.addBox(size, transform, faces));

		Mesh3D expected = Mesh3D::Box(size, faces).translated(offset);
		REQUIRE(expected.append(
			Mesh3D::Box(size, faces),
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(Mesh3D::Box(size, faces), transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Custom UV mapping and face mask")
	{
		BoxUVMapping uvMapping;
		uvMapping.positiveY = FloatRect{ 0.1f, 0.2f, 0.8f, 0.7f };
		uvMapping.negativeX.left = std::numeric_limits<float>::quiet_NaN();
		const BoxFace faces = (BoxFace::PositiveX | BoxFace::PositiveY);
		const Vec3 size{ 2.0, 4.0, 6.0 };
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateZ(Math::QuarterPiF);
		const Mat4x4 transform = Mat4x4::Translate(Float3{ offset });

		Mesh3DBuilder builder;
		REQUIRE(builder.addBox(size, uvMapping, offset, faces));
		REQUIRE(builder.addBox(size, uvMapping, { offset, rotation }, faces));
		REQUIRE(builder.addBox(size, uvMapping, transform, faces));

		Mesh3D expected = Mesh3D::Box(size, uvMapping, faces).translated(offset);
		REQUIRE(expected.append(
			Mesh3D::Box(size, uvMapping, faces),
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(Mesh3D::Box(size, uvMapping, faces), transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("No faces is a successful no-op")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK(builder.addBox(Vec3{ 2.0, 4.0, 6.0 }, BoxFace::None_));
		CHECK(builder.addBox(
			Vec3{ 2.0, 4.0, 6.0 }, Mat4x4::Identity(), BoxFace::None_));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addBox(Vec3{ 0.0, 1.0, 1.0 }));
		CHECK_FALSE(builder.addBox(
			Vec3{ 1.0, 1.0, 1.0 }, static_cast<BoxFace>(0x80)));
		CHECK_FALSE(builder.addBox(Vec3{ 0.0, 1.0, 1.0 }, BoxFace::None_));

		BoxUVMapping invalidMapping;
		invalidMapping.negativeX.left = std::numeric_limits<float>::quiet_NaN();
		CHECK_FALSE(builder.addBox(
			Vec3{ 1.0, 1.0, 1.0 }, invalidMapping, BoxFace::NegativeX));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addRoundedBox")
{
	constexpr Vec3 Size{ 2.0, 4.0, 6.0 };
	constexpr double Radius = 0.5;
	constexpr uint32 Subdivisions = 2;

	SECTION("Single rounded box matches Mesh3D::RoundedBox")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addRoundedBox(Size, Radius, Subdivisions));
		Mesh3DTest::CheckMeshDataEqual(
			builder.getMesh(),
			Mesh3D::RoundedBox(Size, Radius, Subdivisions));
	}

	SECTION("Appends indices with an offset")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addRoundedBox(Size, Radius, Subdivisions, offset));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(
			Mesh3D::RoundedBox(Size, Radius, Subdivisions),
			Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset and rotation")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addRoundedBox(Size, Radius, Subdivisions, { offset, rotation }));

		const Mesh3D expected = Mesh3D::RoundedBox(Size, Radius, Subdivisions).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix and custom UV mapping")
	{
		BoxUVMapping uvMapping;
		uvMapping.positiveY = FloatRect{ 0.1f, 0.2f, 0.8f, 0.7f };
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addRoundedBox(Size, Radius, Subdivisions, uvMapping, transform));

		const Mesh3D expected = Mesh3D::RoundedBox(Size, Radius, Subdivisions, uvMapping).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Zero radius delegates to addBox")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addRoundedBox(Size, 0.0, Subdivisions));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), Mesh3D::Box(Size));
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addRoundedBox(Size, -0.1, Subdivisions));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addChamferedBox")
{
	constexpr Vec3 Size{ 2.0, 4.0, 6.0 };
	constexpr double Chamfer = 0.5;

	SECTION("Single chamfered box matches Mesh3D::ChamferedBox")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addChamferedBox(Size, Chamfer));
		Mesh3DTest::CheckMeshDataEqual(
			builder.getMesh(),
			Mesh3D::ChamferedBox(Size, Chamfer));
	}

	SECTION("Multiple shapes reuse reserved storage")
	{
		Mesh3DBuilder builder;
		builder.reserve(192, 88);
		REQUIRE(builder.addChamferedBox(Size, Chamfer));
		const Vertex3D* const vertexData = builder.getMesh().vertices.data();
		const TriangleIndex32* const indexData = builder.getMesh().indices.data();
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		REQUIRE(builder.addChamferedBox(Size, Chamfer, offset));
		CHECK((builder.getMesh().vertices.data()) == (vertexData));
		CHECK((builder.getMesh().indices.data()) == (indexData));

		Mesh3D expected = Mesh3D::ChamferedBox(Size, Chamfer);
		REQUIRE(expected.append(
			Mesh3D::ChamferedBox(Size, Chamfer),
			Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset, rotation, matrix, and custom UV mapping")
	{
		BoxUVMapping uvMapping;
		uvMapping.positiveY = FloatRect{ 0.1f, 0.2f, 0.8f, 0.7f };
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });

		Mesh3DBuilder builder;
		REQUIRE(builder.addChamferedBox(Size, Chamfer, { offset, rotation }));
		REQUIRE(builder.addChamferedBox(Size, Chamfer, transform));
		REQUIRE(builder.addChamferedBox(Size, Chamfer, uvMapping, offset));
		REQUIRE(builder.addChamferedBox(Size, Chamfer, uvMapping, { offset, rotation }));
		REQUIRE(builder.addChamferedBox(Size, Chamfer, uvMapping, transform));

		const Mesh3D plain = Mesh3D::ChamferedBox(Size, Chamfer);
		const Mesh3D mapped = Mesh3D::ChamferedBox(Size, Chamfer, uvMapping);
		Mesh3D expected;
		REQUIRE(expected.append(
			plain, Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(plain, transform));
		REQUIRE(expected.append(mapped, Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			mapped, Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(mapped, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Zero chamfer delegates to addBox")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addChamferedBox(Size, 0.0));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), Mesh3D::Box(Size));
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addChamferedBox(Size, -0.1));
		CHECK_FALSE(builder.addChamferedBox(Size, 1.0));
		BoxUVMapping invalidMapping;
		invalidMapping.positiveY.left = std::numeric_limits<float>::quiet_NaN();
		CHECK_FALSE(builder.addChamferedBox(Size, Chamfer, invalidMapping));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addWedge")
{
	const Vec3 size{ 4.0, 2.0, 6.0 };

	SECTION("Appends indices with an offset")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addWedge(size, offset));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::Wedge(size), Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset, rotation, and custom UV mapping")
	{
		BoxUVMapping uvMapping;
		uvMapping.positiveY = FloatRect{ 0.1f, 0.2f, 0.8f, 0.7f };
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addWedge(size, uvMapping, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Wedge(size, uvMapping).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addWedge(Vec3{ 0.0, 1.0, 1.0 }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addTriangularPrism")
{
	const Vec3 size{ 4.0, 2.0, 6.0 };

	SECTION("Appends indices with an offset")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addTriangularPrism(size));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::TriangularPrism(size)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix and custom UV mapping")
	{
		BoxUVMapping uvMapping;
		uvMapping.negativeX = FloatRect{ 0.9f, 0.8f, 0.5f, 0.2f };
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addTriangularPrism(size, uvMapping, transform));

		const Mesh3D expected = Mesh3D::TriangularPrism(size, uvMapping).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addTriangularPrism(Vec3{ 1.0, -1.0, 1.0 }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addStairs")
{
	const Vec3 size{ 4.0, 3.0, 6.0 };
	constexpr uint32 Steps = 3;

	SECTION("Appends indices with an offset")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addStairs(size, Steps, offset));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(
			Mesh3D::Stairs(size, Steps),
			Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset, rotation, and custom UV mapping")
	{
		BoxUVMapping uvMapping;
		uvMapping.negativeZ = FloatRect{ 0.1f, 0.2f, 0.8f, 0.7f };
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateX(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addStairs(size, Steps, uvMapping, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Stairs(size, Steps, uvMapping).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addStairs(size, 0));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addRectangularFrustum")
{
	const SizeF bottomSizeXZ{ 4.0, 6.0 };
	const SizeF topSizeXZ{ 2.0, 3.0 };
	constexpr double Height = 5.0;

	SECTION("Appends indices with an offset")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addRectangularFrustum(bottomSizeXZ, topSizeXZ, Height));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::RectangularFrustum(bottomSizeXZ, topSizeXZ, Height)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix and custom UV mapping")
	{
		BoxUVMapping uvMapping;
		uvMapping.positiveX = FloatRect{ 0.9f, 0.8f, 0.5f, 0.2f };
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addRectangularFrustum(bottomSizeXZ, topSizeXZ, Height, uvMapping, transform));

		const Mesh3D expected = Mesh3D::RectangularFrustum(
			bottomSizeXZ, topSizeXZ, Height, uvMapping).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Equal ends delegate to addBox")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addRectangularFrustum(bottomSizeXZ, bottomSizeXZ, Height));
		Mesh3DTest::CheckMeshDataEqual(
			builder.getMesh(),
			Mesh3D::Box(Vec3{ bottomSizeXZ.x, Height, bottomSizeXZ.y }));
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addRectangularFrustum(bottomSizeXZ, topSizeXZ, 0.0));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addPyramid")
{
	const SizeF baseSizeXZ{ 4.0, 6.0 };
	constexpr double Height = 5.0;

	SECTION("Appends indices with an offset")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addPyramid(baseSizeXZ, Height));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::Pyramid(baseSizeXZ, Height)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Square base with offset and rotation")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addPyramid(4.0, Height, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Pyramid(4.0, Height).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addPyramid(baseSizeXZ, 0.0));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder regular polyhedra")
{
	SECTION("Appends all regular polyhedra with vertex offsets")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addTetrahedron(1.0));
		REQUIRE(builder.addOctahedron(1.5));
		REQUIRE(builder.addIcosahedron(2.0));
		REQUIRE(builder.addDodecahedron(2.5));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::Tetrahedron(1.0)));
		REQUIRE(expected.append(Mesh3D::Octahedron(1.5)));
		REQUIRE(expected.append(Mesh3D::Icosahedron(2.0)));
		REQUIRE(expected.append(Mesh3D::Dodecahedron(2.5)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Transform overloads")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateZ(Math::QuarterPiF);
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f }, rotation, Float3{ offset });

		Mesh3DBuilder builder;
		REQUIRE(builder.addTetrahedron(1.0, offset));
		REQUIRE(builder.addOctahedron(1.5, { offset, rotation }));
		REQUIRE(builder.addIcosahedron(2.0, transform));
		REQUIRE(builder.addDodecahedron(2.5, transform));

		Mesh3D expected;
		REQUIRE(expected.append(Mesh3D::Tetrahedron(1.0), Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(
			Mesh3D::Octahedron(1.5),
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(Mesh3D::Icosahedron(2.0), transform));
		REQUIRE(expected.append(Mesh3D::Dodecahedron(2.5), transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addTetrahedron(0.0));
		CHECK_FALSE(builder.addOctahedron(-1.0));
		CHECK_FALSE(builder.addIcosahedron(std::numeric_limits<double>::infinity()));
		CHECK_FALSE(builder.addDodecahedron(std::numeric_limits<double>::quiet_NaN()));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addIcoSphere")
{
	static_assert(requires
	{
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(double, uint32)>(
			&Mesh3DBuilder::addIcoSphere);
		static_cast<Mesh3DAddResult (Mesh3DBuilder::*)(
			double, uint32, const Mesh3DPlacement&)>(&Mesh3DBuilder::addIcoSphere);
	});

	constexpr double Radius = 2.0;
	constexpr uint32 Subdivisions = 2;
	const Mesh3D source = Mesh3D::IcoSphere(Radius, Subdivisions);
	const Vec3 offset{ 3.0, 4.0, 5.0 };
	const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
	const Mat4x4 transform = Mat4x4::AffineTransform(
		Float3{ -2.0f, 3.0f, 4.0f }, rotation, Float3{ offset });

	SECTION("Placement overloads append in source order and reuse reserved storage")
	{
		Mesh3DBuilder builder;
		builder.reserve((source.vertexCount() * 4), (source.triangleCount() * 4));
		REQUIRE(builder.addIcoSphere(Radius, Subdivisions));
		const Vertex3D* const vertexData = builder.getMesh().vertices.data();
		const TriangleIndex32* const indexData = builder.getMesh().indices.data();
		REQUIRE(builder.addIcoSphere(Radius, Subdivisions, offset));
		REQUIRE(builder.addIcoSphere(Radius, Subdivisions, { offset, rotation }));
		REQUIRE(builder.addIcoSphere(Radius, Subdivisions, transform));
		CHECK((builder.getMesh().vertices.data()) == (vertexData));
		CHECK((builder.getMesh().indices.data()) == (indexData));

		Mesh3D expected = source;
		REQUIRE(expected.append(source, Mat4x4::Translate(Float3{ offset })));
		REQUIRE(expected.append(source,
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset })));
		REQUIRE(expected.append(source, transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addIcoSphere(0.0, Subdivisions));
		CHECK_FALSE(builder.addIcoSphere(Radius, 9));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addPlane")
{
	const SizeF sizeXZ{ 4.0, 6.0 };

	SECTION("Appends indices with an offset")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addPlane(sizeXZ));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::Plane(sizeXZ)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("UV transform, offset, and rotation")
	{
		const Vec2 uvScale{ 2.0, 3.0 };
		const Vec2 uvOffset{ -0.25, 0.5 };
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateX(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addPlane(sizeXZ, uvScale, uvOffset, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Plane(sizeXZ, uvScale, uvOffset).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addPlane(SizeF{ 0.0, 1.0 }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addGrid")
{
	const SizeF sizeXZ{ 4.0, 6.0 };
	constexpr uint32 SegmentsX = 3;
	constexpr uint32 SegmentsZ = 2;

	SECTION("Appends indices with an offset")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addGrid(sizeXZ, SegmentsX, SegmentsZ, offset));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(
			Mesh3D::Grid(sizeXZ, SegmentsX, SegmentsZ),
			Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("UV transform and matrix")
	{
		const Vec2 uvScale{ 2.0, 3.0 };
		const Vec2 uvOffset{ 0.25, -0.5 };
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addGrid(
			sizeXZ, SegmentsX, SegmentsZ, uvScale, uvOffset, transform));

		const Mesh3D expected = Mesh3D::Grid(
			sizeXZ, SegmentsX, SegmentsZ, uvScale, uvOffset).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addGrid(sizeXZ, 0, SegmentsZ));
		CHECK_FALSE(builder.addGrid(
			sizeXZ,
			std::numeric_limits<uint32>::max(),
			std::numeric_limits<uint32>::max()));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addDisc")
{
	constexpr double Radius = 2.0;
	constexpr uint32 Segments = 8;

	SECTION("Appends indices with an offset")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addDisc(Radius, Segments));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::Disc(Radius, Segments)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix transform")
	{
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addDisc(Radius, Segments, transform));

		const Mesh3D expected = Mesh3D::Disc(Radius, Segments).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addDisc(0.0, Segments));
		CHECK_FALSE(builder.addDisc(Radius, 2));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addAnnulus")
{
	constexpr double InnerRadius = 1.0;
	constexpr double OuterRadius = 2.0;
	constexpr uint32 Segments = 8;

	SECTION("Appends indices with an offset")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addAnnulus(InnerRadius, OuterRadius, Segments, offset));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(
			Mesh3D::Annulus(InnerRadius, OuterRadius, Segments),
			Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset and rotation")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateX(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addAnnulus(
			InnerRadius, OuterRadius, Segments, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Annulus(
			InnerRadius, OuterRadius, Segments).transformed(
				Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Zero inner radius delegates to disc generation")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addAnnulus(0.0, OuterRadius, Segments));
		Mesh3DTest::CheckMeshDataEqual(
			builder.getMesh(), Mesh3D::Disc(OuterRadius, Segments));
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addAnnulus(-1.0, OuterRadius, Segments));
		CHECK_FALSE(builder.addAnnulus(OuterRadius, InnerRadius, Segments));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addHollowCylinder")
{
	constexpr double InnerRadius = 1.0;
	constexpr double OuterRadius = 2.0;
	constexpr double Height = 4.0;
	constexpr uint32 Segments = 8;

	SECTION("Appends indices with an offset")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addHollowCylinder(
			InnerRadius, OuterRadius, Height, Segments));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::HollowCylinder(
			InnerRadius, OuterRadius, Height, Segments)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset and rotation")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateZ(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addHollowCylinder(
			InnerRadius, OuterRadius, Height, Segments, { offset, rotation }));

		const Mesh3D expected = Mesh3D::HollowCylinder(
			InnerRadius, OuterRadius, Height, Segments).transformed(
				Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addHollowCylinder(0.0, OuterRadius, Height, Segments));
		CHECK_FALSE(builder.addHollowCylinder(
			OuterRadius, InnerRadius, Height, Segments));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addConicalFrustum")
{
	constexpr double BottomRadius = 2.0;
	constexpr double TopRadius = 1.0;
	constexpr double Height = 4.0;
	constexpr uint32 Segments = 8;

	SECTION("Appends indices with an offset")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addConicalFrustum(
			BottomRadius, TopRadius, Height, Segments, offset));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(
			Mesh3D::ConicalFrustum(BottomRadius, TopRadius, Height, Segments),
			Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix transform")
	{
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateX(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addConicalFrustum(
			BottomRadius, TopRadius, Height, Segments, transform));

		const Mesh3D expected = Mesh3D::ConicalFrustum(
			BottomRadius, TopRadius, Height, Segments).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addConicalFrustum(
			BottomRadius, -1.0, Height, Segments));
		CHECK_FALSE(builder.addConicalFrustum(
			BottomRadius, TopRadius, 0.0, Segments));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addCylinder and addCone")
{
	constexpr double Radius = 2.0;
	constexpr double Height = 4.0;
	constexpr uint32 Segments = 8;

	SECTION("Delegate to conical frustum generation")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addCylinder(Radius, Height, Segments));
		REQUIRE(builder.addCone(Radius, Height, Segments));

		Mesh3D expected = Mesh3D::Cylinder(Radius, Height, Segments);
		REQUIRE(expected.append(Mesh3D::Cone(Radius, Height, Segments)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Transform overloads")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateY(Math::QuarterPiF);
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f }, rotation, Float3{ offset });
		Mesh3DBuilder builder;
		REQUIRE(builder.addCylinder(Radius, Height, Segments, { offset, rotation }));
		REQUIRE(builder.addCone(Radius, Height, Segments, transform));

		Mesh3D expected = Mesh3D::Cylinder(Radius, Height, Segments).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		REQUIRE(expected.append(Mesh3D::Cone(Radius, Height, Segments), transform));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addCylinder(0.0, Height, Segments));
		CHECK_FALSE(builder.addCone(Radius, -1.0, Segments));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addTorus")
{
	constexpr double MajorRadius = 3.0;
	constexpr double TubeRadius = 1.0;
	constexpr uint32 RingSegments = 8;
	constexpr uint32 TubeSegments = 6;

	SECTION("Appends indices with an offset")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addTorus(
			MajorRadius, TubeRadius, RingSegments, TubeSegments));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::Torus(
			MajorRadius, TubeRadius, RingSegments, TubeSegments)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset and rotation")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateX(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addTorus(
			MajorRadius, TubeRadius, RingSegments, TubeSegments, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Torus(
			MajorRadius, TubeRadius, RingSegments, TubeSegments).transformed(
				Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix transform")
	{
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addTorus(
			MajorRadius, TubeRadius, RingSegments, TubeSegments, transform));

		const Mesh3D expected = Mesh3D::Torus(
			MajorRadius, TubeRadius, RingSegments, TubeSegments).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addTorus(TubeRadius, MajorRadius, RingSegments, TubeSegments));
		CHECK_FALSE(builder.addTorus(MajorRadius, TubeRadius, 2, TubeSegments));
		CHECK_FALSE(builder.addTorus(
			MajorRadius,
			TubeRadius,
			std::numeric_limits<uint32>::max(),
			std::numeric_limits<uint32>::max()));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addSphere")
{
	constexpr double Radius = 2.0;
	constexpr uint32 Slices = 8;
	constexpr uint32 Stacks = 4;

	SECTION("Appends indices with an offset")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addSphere(Radius, Slices, Stacks));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::Sphere(Radius, Slices, Stacks)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset and rotation")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateZ(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addSphere(Radius, Slices, Stacks, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Sphere(Radius, Slices, Stacks).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix transform")
	{
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateX(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addSphere(Radius, Slices, Stacks, transform));

		const Mesh3D expected = Mesh3D::Sphere(Radius, Slices, Stacks).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addSphere(0.0, Slices, Stacks));
		CHECK_FALSE(builder.addSphere(Radius, 2, Stacks));
		CHECK_FALSE(builder.addSphere(
			Radius,
			std::numeric_limits<uint32>::max(),
			std::numeric_limits<uint32>::max()));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addHemisphere")
{
	constexpr double Radius = 2.0;
	constexpr uint32 Slices = 8;
	constexpr uint32 Stacks = 3;

	SECTION("Appends open and closed hemispheres with index offsets")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addHemisphere(Radius, Slices, Stacks));
		REQUIRE(builder.addHemisphere(
			Radius, CloseBottom::Yes, Slices, Stacks));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(Mesh3D::Hemisphere(Radius, Slices, Stacks)));
		REQUIRE(expected.append(Mesh3D::Hemisphere(
			Radius, CloseBottom::Yes, Slices, Stacks)));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Open hemisphere offset and rotation")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateX(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addHemisphere(
			Radius, Slices, Stacks, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Hemisphere(Radius, Slices, Stacks).transformed(
			Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Closed hemisphere matrix transform")
	{
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateZ(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addHemisphere(
			Radius, CloseBottom::Yes, Slices, Stacks, transform));

		const Mesh3D expected = Mesh3D::Hemisphere(
			Radius, CloseBottom::Yes, Slices, Stacks).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addHemisphere(0.0, Slices, Stacks));
		CHECK_FALSE(builder.addHemisphere(Radius, 2, Stacks));
		CHECK_FALSE(builder.addHemisphere(
			Radius,
			CloseBottom::Yes,
			std::numeric_limits<uint32>::max(),
			std::numeric_limits<uint32>::max()));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder::addCapsule")
{
	constexpr double Radius = 1.0;
	constexpr double CylinderHeight = 2.0;
	constexpr uint32 Slices = 8;
	constexpr uint32 HemisphereStacks = 3;

	SECTION("Appends indices with an offset")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		REQUIRE(builder.addCapsule(
			Radius, CylinderHeight, Slices, HemisphereStacks, offset));

		Mesh3D expected = Mesh3D::Box();
		REQUIRE(expected.append(
			Mesh3D::Capsule(Radius, CylinderHeight, Slices, HemisphereStacks),
			Mat4x4::Translate(Float3{ offset })));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Offset and rotation")
	{
		const Vec3 offset{ 3.0, 4.0, 5.0 };
		const Quaternion rotation = Quaternion::RotateZ(Math::QuarterPiF);
		Mesh3DBuilder builder;
		REQUIRE(builder.addCapsule(
			Radius, CylinderHeight, Slices, HemisphereStacks, { offset, rotation }));

		const Mesh3D expected = Mesh3D::Capsule(
			Radius, CylinderHeight, Slices, HemisphereStacks).transformed(
				Mat4x4::AffineTransform(Float3::One(), rotation, Float3{ offset }));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Matrix transform")
	{
		const Mat4x4 transform = Mat4x4::AffineTransform(
			Float3{ -2.0f, 3.0f, 4.0f },
			Quaternion::RotateX(Math::QuarterPiF),
			Float3{ 5.0f, 6.0f, 7.0f });
		Mesh3DBuilder builder;
		REQUIRE(builder.addCapsule(
			Radius, CylinderHeight, Slices, HemisphereStacks, transform));

		const Mesh3D expected = Mesh3D::Capsule(
			Radius, CylinderHeight, Slices, HemisphereStacks).transformed(transform);
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}

	SECTION("Zero cylinder height delegates to UV sphere generation")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addCapsule(Radius, 0.0, Slices, HemisphereStacks));
		Mesh3DTest::CheckMeshDataEqual(
			builder.getMesh(),
			Mesh3D::Sphere(Radius, Slices, (HemisphereStacks * 2)));
	}

	SECTION("Failure leaves existing content unchanged")
	{
		Mesh3DBuilder builder;
		REQUIRE(builder.addBox());
		const Mesh3D expected = builder.getMesh();

		CHECK_FALSE(builder.addCapsule(0.0, CylinderHeight, Slices, HemisphereStacks));
		CHECK_FALSE(builder.addCapsule(Radius, -1.0, Slices, HemisphereStacks));
		CHECK_FALSE(builder.addCapsule(
			Radius,
			CylinderHeight,
			std::numeric_limits<uint32>::max(),
			std::numeric_limits<uint32>::max()));
		Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), expected);
	}
}

TEST_CASE("Mesh3DBuilder storage")
{
	Mesh3DBuilder builder;
	builder.reserve(48, 24);
	REQUIRE(builder.addBox());

	const size_t vertexCapacity = builder.getMesh().vertices.capacity();
	const size_t triangleCapacity = builder.getMesh().indices.capacity();
	builder.clear();
	CHECK(builder.getMesh().vertices.isEmpty());
	CHECK(builder.getMesh().indices.isEmpty());
	CHECK((builder.getMesh().vertices.capacity()) == (vertexCapacity));
	CHECK((builder.getMesh().indices.capacity()) == (triangleCapacity));

	REQUIRE(builder.addBox());
	const Vertex3D* const vertexData = builder.getMesh().vertices.data();
	const TriangleIndex32* const indexData = builder.getMesh().indices.data();
	const Mesh3D mesh = builder.obtainMesh();
	CHECK((mesh.vertices.data()) == (vertexData));
	CHECK((mesh.indices.data()) == (indexData));
	CHECK((mesh.vertices.capacity()) == (vertexCapacity));
	CHECK((mesh.indices.capacity()) == (triangleCapacity));
	CHECK(builder.getMesh().vertices.isEmpty());
	CHECK(builder.getMesh().indices.isEmpty());
	CHECK((builder.getMesh().vertices.capacity()) == (0));
	CHECK((builder.getMesh().indices.capacity()) == (0));
	Mesh3DTest::CheckMeshGeometry(mesh);
	Mesh3DTest::CheckMeshDataEqual(mesh, Mesh3D::Box());

	const Mesh3D empty = builder.obtainMesh();
	CHECK(empty.vertices.isEmpty());
	CHECK(empty.indices.isEmpty());

	const auto added = builder.addBox(Vec3{ 2.0, 3.0, 4.0 });
	REQUIRE(added);
	CHECK((added->vertexOffset) == (0));
	CHECK((added->triangleOffset) == (0));
	const Mesh3D next = builder.obtainMesh();
	builder.clear();
	Mesh3DTest::CheckMeshDataEqual(next, Mesh3D::Box(Vec3{ 2.0, 3.0, 4.0 }));
	Mesh3DTest::CheckMeshDataEqual(mesh, Mesh3D::Box());
}

TEST_CASE("Mesh3DBuilder::obtainMesh empty storage")
{
	static_assert(noexcept(std::declval<Mesh3DBuilder&>().obtainMesh()));
	static_assert(noexcept(Mesh3DBuilder{}.obtainMesh()));

	Mesh3DBuilder builder;
	SECTION("New builder") {}
	SECTION("Reserved builder") { builder.reserve(48, 24); }
	SECTION("Cleared builder")
	{
		REQUIRE(builder.addBox());
		builder.clear();
	}

	const size_t vertexCapacity = builder.getMesh().vertices.capacity();
	const size_t triangleCapacity = builder.getMesh().indices.capacity();
	const Mesh3D mesh = builder.obtainMesh();
	CHECK(mesh.vertices.isEmpty());
	CHECK(mesh.indices.isEmpty());
	CHECK((mesh.vertices.capacity()) == (vertexCapacity));
	CHECK((mesh.indices.capacity()) == (triangleCapacity));
	CHECK(builder.getMesh().vertices.isEmpty());
	CHECK(builder.getMesh().indices.isEmpty());
	CHECK((builder.getMesh().vertices.capacity()) == (0));
	CHECK((builder.getMesh().indices.capacity()) == (0));

	REQUIRE(builder.addBox());
	Mesh3DTest::CheckMeshDataEqual(builder.getMesh(), Mesh3D::Box());
}
