//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------
# include "Siv3DTest.hpp"
# include <algorithm>
# include <random>

namespace
{
	Polygon MakePolygonWithHole()
	{
		return Polygon{
			Array<Vec2>{ { 0, 0 }, { 20, 0 }, { 20, 20 }, { 0, 20 } },
			Array<Array<Vec2>>{ { { 6, 6 }, { 6, 14 }, { 14, 14 }, { 14, 6 } } }
		};
	}

	void CheckPolygonRings(const Polygon& polygon, const size_t holeCount)
	{
		REQUIRE(not polygon.isEmpty());
		REQUIRE(polygon.outer().size() >= 3);
		CHECK(polygon.triangleCount() > 0);
		CHECK(polygon.holeCount() == holeCount);
		CHECK(Geometry2D::IsClockwise(polygon.outer()));
		CHECK(polygon.outer().front() != polygon.outer().back());

		for (const auto& hole : polygon.inners())
		{
			REQUIRE(hole.size() >= 3);
			CHECK_FALSE(Geometry2D::IsClockwise(hole));
			CHECK(hole.front() != hole.back());
		}

		CHECK(Polygon::Validate(polygon.outer(), polygon.inners()) == PolygonFailureType::Ok);

		const auto parsed = Polygon::Parse(Format(polygon));
		REQUIRE(parsed);
		CHECK(parsed->outer() == polygon.outer());
		CHECK(parsed->inners() == polygon.inners());
	}

	Array<Vec2> MakeDumbbellOuter()
	{
		// Two 20 x 20 regions connected by a strip of width 2.
		return {
			{ 0, 0 }, { 20, 0 }, { 20, 9 }, { 30, 9 }, { 30, 0 }, { 50, 0 },
			{ 50, 20 }, { 30, 20 }, { 30, 11 }, { 20, 11 }, { 20, 20 }, { 0, 20 }
		};
	}

	void CheckTriangleArea(const Polygon& polygon)
	{
		double area = 0.0;
		for (size_t i = 0; i < polygon.triangleCount(); ++i)
		{
			area += polygon.triangleAtIndex(i).area();
		}
		CHECK(area == Test::Approx(polygon.area()).epsilon(1e-5));
	}

	void CheckTriangleIndices(const Polygon& polygon, const Polygon& reference)
	{
		REQUIRE(polygon.indices().size() == reference.indices().size());
		for (size_t i = 0; i < polygon.indices().size(); ++i)
		{
			CAPTURE(i);
			CHECK(polygon.indices()[i].i0 == reference.indices()[i].i0);
			CHECK(polygon.indices()[i].i1 == reference.indices()[i].i1);
			CHECK(polygon.indices()[i].i2 == reference.indices()[i].i2);
		}
	}

	void CheckSubdividedPolygon(const Polygon& polygon, const size_t vertexCount, const size_t holeCount = 0)
	{
		REQUIRE(polygon.vertices().size() == vertexCount);
		CHECK(polygon.holeCount() == holeCount);
		CHECK(polygon.triangleCount() == (vertexCount + 2 * holeCount - 2));

		Array<bool> referenced(vertexCount, false);
		for (const auto& t : polygon.indices())
		{
			if ((vertexCount <= Max(t.i0, t.i1, t.i2)) || (t.i0 == t.i1) || (t.i1 == t.i2) || (t.i2 == t.i0))
			{
				CAPTURE(t.i0, t.i1, t.i2);
				FAIL("Invalid triangle indices");
			}
			referenced[t.i0] = true;
			referenced[t.i1] = true;
			referenced[t.i2] = true;
		}
		CHECK(referenced.all());
	}

	template <class PointType>
	void CheckConvexHullCases()
	{
		const Array<Array<PointType>> degenerateCases{
			{},
			{ { 1, 2 } },
			{ { 0, 0 }, { 4, 4 } },
			{ { 1, 2 }, { 1, 2 }, { 1, 2 } },
			{ { 0, 0 }, { 4, 4 }, { 0, 0 }, { 4, 4 } },
			{ { 4, 0 }, { 0, 0 }, { 2, 0 }, { 1, 0 } },
			{ { 3, 4 }, { 3, 0 }, { 3, 2 }, { 3, 1 } },
			{ { -2, -2 }, { 2, 2 }, { 0, 0 }, { 1, 1 } },
		};

		for (size_t i = 0; i < degenerateCases.size(); ++i)
		{
			CAPTURE(i);
			const Polygon hull = Geometry2D::ConvexHull(std::span<const PointType>{ degenerateCases[i] });
			CHECK(hull.isEmpty());
			CHECK(hull.vertices().isEmpty());
			CHECK(hull.indices().isEmpty());
			CHECK(hull.holeCount() == 0);
		}

		const Array<PointType> points{
			{ 4, 4 }, { 2, 2 }, { 0, 0 }, { 4, 0 }, { 0, 4 }, { 2, 0 }, { 0, 0 },
		};
		const Polygon hull = Geometry2D::ConvexHull(std::span<const PointType>{ points });
		CheckPolygonRings(hull, 0);
		CHECK(hull.area() == Test::Approx(16.0));
		CHECK(hull.boundingRect() == RectF{ 0, 0, 4, 4 });
		for (const auto& point : points)
		{
			CHECK(Geometry2D::Contains(hull, Vec2{ point }));
		}
	}
}

TEST_CASE("Polygon.EnsureClockwise")
{
	Array<Vec2> ring{ { 1, 2 }, { 1, 8 }, { 5, 8 }, { 5, 2 } };
	CHECK(Geometry2D::EnsureClockwise(ring));
	CHECK(ring == Array<Vec2>{ { 1, 2 }, { 5, 2 }, { 5, 8 }, { 1, 8 } });
	CHECK_FALSE(Geometry2D::EnsureClockwise(ring));
	CHECK(Polygon::Validate(ring) == PolygonFailureType::Ok);

	Array<Point> closed{ { 0, 0 }, { 0, 100000 }, { 100000, 0 }, { 0, 0 } };
	CHECK(Geometry2D::EnsureClockwise(closed));
	CHECK(Geometry2D::IsClockwise(closed));
	CHECK(closed.front() == closed.back());
	Array<Float2> line{ { 0, 0 }, { 1, 0 }, { 2, 0 } };
	CHECK_FALSE(Geometry2D::EnsureClockwise(line));
	CHECK(line.back() == Float2{ 2, 0 });
	CHECK_FALSE(Geometry2D::EnsureClockwise(std::span<Vec2>{}));
}

TEST_CASE("Polygon.points_per_circle.circle_and_ellipse")
{
	const Circle circle{ 100 };
	const Ellipse ellipse{ 100, 60 };
	constexpr PointsPerCircle limit{ 65535 };
	CheckSubdividedPolygon(circle.asPolygon(limit), 65535);
	CheckSubdividedPolygon(ellipse.asPolygon(limit), 65535);
	for (const uint32 count : { 65536u, 65537u, 65538u, 0xFFFFFFFFu })
	{
		CAPTURE(count);
		CHECK(circle.asPolygon(PointsPerCircle{ count }).isEmpty());
		CHECK(ellipse.asPolygon(PointsPerCircle{ count }).isEmpty());
	}
	CHECK(circle.outer(PointsPerCircle{ 65536 }).size() == 65536);
	CHECK(ellipse.outer(PointsPerCircle{ 65536 }).size() == 65536);
}

TEST_CASE("Polygon.points_per_circle.pie")
{
	const Circle circle{ 100 };
	// A half turn uses ceil(points / 2) segments, both endpoints and the center.
	CheckSubdividedPolygon(circle.pieAsPolygon(0, Math::Pi, PointsPerCircle{ 131066 }), 65535);
	CHECK(circle.pieAsPolygon(0, -Math::Pi, PointsPerCircle{ 131067 }).isEmpty());
	CheckSubdividedPolygon(circle.pieAsPolygon(0, Math::TwoPi, PointsPerCircle{ 65535 }), 65535);
	CHECK(circle.pieAsPolygon(0, Math::TwoPi, PointsPerCircle{ 65536 }).isEmpty());
}

TEST_CASE("Polygon.points_per_circle.arc")
{
	const Circle circle{ 100 };
	// Only a partial turn includes both endpoints on each ring.
	CheckSubdividedPolygon(circle.arcAsPolygon(0, -Math::Pi, 5, 5, PointsPerCircle{ 65532 }), 65534);
	CHECK(circle.arcAsPolygon(0, Math::Pi, 5, 5, PointsPerCircle{ 65533 }).isEmpty());
	CHECK(circle.arcAsPolygon(0, Math::Pi, 5, 5, PointsPerCircle{ 0xFFFFFFFFu }).isEmpty());
	CheckSubdividedPolygon(circle.arcAsPolygon(0, Math::TwoPi, 5, 5, PointsPerCircle{ 32 }), 64, 1);
	CheckSubdividedPolygon(circle.arcAsPolygon(0, Math::TwoPi, 5, 5, PointsPerCircle{ 32767 }), 65534, 1);
	CHECK(circle.arcAsPolygon(0, Math::TwoPi, 5, 5, PointsPerCircle{ 32768 }).isEmpty());

	// An inner radius of zero produces a pie, with only one center vertex.
	CheckSubdividedPolygon(circle.arcAsPolygon(0, Math::Pi, 100, 0, PointsPerCircle{ 131066 }), 65535);
	CHECK(circle.arcAsPolygon(0, Math::Pi, 100, 0, PointsPerCircle{ 131067 }).isEmpty());
}

TEST_CASE("Polygon.points_per_circle.round_rect")
{
	const RoundRect rounded{ 0, 0, 100, 60, 10 };
	const RoundRect capsule{ 0, 0, 100, 60, 30 };
	const RoundRect disk{ 0, 0, 60, 60, 30 };

	// At 65529 divisions the four corners need 65536 vertices before merging endpoints.
	CheckSubdividedPolygon(rounded.asPolygon(PointsPerCircle{ 65528 }), 65532);
	CHECK(rounded.asPolygon(PointsPerCircle{ 65529 }).isEmpty());
	CHECK(rounded.outer(PointsPerCircle{ 65529 }).size() == 65536);
	CheckSubdividedPolygon(capsule.asPolygon(PointsPerCircle{ 65529 }), 65534);
	CheckSubdividedPolygon(disk.asPolygon(PointsPerCircle{ 65529 }), 65532);
	CHECK(capsule.asPolygon(PointsPerCircle{ 65533 }).isEmpty());
	CHECK(disk.asPolygon(PointsPerCircle{ 65533 }).isEmpty());

	constexpr PointsPerCircle maximum{ 0xFFFFFFFFu };
	CHECK(rounded.asPolygon(maximum).isEmpty());
	CheckSubdividedPolygon(RoundRect{ 0, 0, 100, 60, 0 }.asPolygon(maximum), 4);
	CHECK(RoundRect{ 0, 0, 0, 60, 10 }.asPolygon().isEmpty());
	CHECK(RoundRect{ 0, 0, 100, 0, 10 }.asPolygon().isEmpty());
}

TEST_CASE("Polygon.points_per_circle.superellipse")
{
	const Ellipse ellipse{ 100, 60 };
	const SuperEllipse concave{ ellipse, 0.875 };
	const SuperEllipse diamond{ ellipse, 1.0 };
	const SuperEllipse convex{ ellipse, 4.0 };

	CheckSubdividedPolygon(concave.asPolygon(PointsPerCircle{ 32 }), 64);
	CheckSubdividedPolygon(concave.asPolygon(PointsPerCircle{ 32767 }), 65534);
	CHECK(concave.asPolygon(PointsPerCircle{ 32768 }).isEmpty());
	CHECK(concave.asPolygon(PointsPerCircle{ 0x80000020u }).isEmpty()); // Doubling in uint32 would yield 64.
	CheckSubdividedPolygon(diamond.asPolygon(PointsPerCircle{ 0xFFFFFFFFu }), 4);
	CheckSubdividedPolygon(convex.asPolygon(PointsPerCircle{ 65535 }), 65535);
	CHECK(convex.asPolygon(PointsPerCircle{ 65536 }).isEmpty());
}

TEST_CASE("Polygon.generated_rings.boolean_operations")
{
	const RectF outer{ 0, 0, 20, 20 };
	const RectF hole{ 6, 6, 8, 8 };
	const Polygon outerPolygon = outer.asPolygon();
	const Polygon holePolygon = hole.asPolygon();
	const Polygon donut = MakePolygonWithHole();
	const RectF contained{ 1, 1, 2, 2 };

	const Array<MultiPolygon> results{
		Geometry2D::Subtract(outer, holePolygon),
		Geometry2D::Subtract(outerPolygon, hole),
		Geometry2D::Subtract(outerPolygon, holePolygon),
		Geometry2D::Xor(outer, holePolygon),
		Geometry2D::Xor(holePolygon, outer),
		Geometry2D::Xor(outerPolygon, holePolygon),
		Geometry2D::And(outer, donut),
		Geometry2D::And(donut, outer),
		Geometry2D::And(outerPolygon, donut),
		Geometry2D::Or(contained, donut),
		Geometry2D::Or(donut, contained),
		Geometry2D::Or(donut, contained.asPolygon()),
		Geometry2D::Or(MultiPolygon{ donut }, contained.asPolygon()),
	};

	for (size_t i = 0; i < results.size(); ++i)
	{
		CAPTURE(i);
		REQUIRE(results[i].size() == 1);
		const Polygon& result = results[i][0];
		CheckPolygonRings(result, 1);
		CHECK(result.area() == Test::Approx(336.0));
		CHECK(Geometry2D::Contains(result, Vec2{ 2, 2 }));
		CHECK_FALSE(Geometry2D::Contains(result, Vec2{ 10, 10 }));

		const MultiPolygon filled = Geometry2D::Or(result, hole);
		REQUIRE(filled.size() == 1);
		CheckPolygonRings(filled[0], 0);
		CHECK(filled[0].area() == Test::Approx(400.0));

		const MultiPolygon twoHoles = Geometry2D::Subtract(result, contained);
		REQUIRE(twoHoles.size() == 1);
		CheckPolygonRings(twoHoles[0], 2);
		CHECK(twoHoles[0].area() == Test::Approx(332.0));
	}
}

TEST_CASE("Polygon.scale.winding_and_mesh")
{
	const Polygon donut = MakePolygonWithHole();
	Array<Float2> vertices = donut.vertices().reversed();
	Array<TriangleIndex> indices = donut.indices();
	const auto last = static_cast<TriangleIndex::value_type>(vertices.size() - 1);
	for (auto& t : indices)
	{
		t = { static_cast<TriangleIndex::value_type>(last - t.i0),
			static_cast<TriangleIndex::value_type>(last - t.i1),
			static_cast<TriangleIndex::value_type>(last - t.i2) };
	}
	std::rotate(indices.begin(), indices.begin() + 1, indices.end());
	const Polygon suppliedMesh{ donut.outer(), donut.inners(), vertices, indices, donut.boundingRect() };
	const Vec2 pivot{ 7, 9 };

	for (const Polygon& source : { donut, suppliedMesh })
	{
		for (const Vec2 scale : { Vec2{ -2, 3 }, Vec2{ 2, -3 }, Vec2{ -2, -3 }, Vec2{ 2, 3 } })
		{
			CAPTURE(scale);
			const Array<Polygon> results{
				source.scaledFromOrigin(scale), Polygon{ source }.scaledFromOrigin(scale.x, scale.y),
				source.scaledFrom(pivot, scale), Polygon{ source }.scaledFrom(pivot, scale.x, scale.y)
			};
			for (size_t i = 0; i < results.size(); ++i)
			{
				CAPTURE(i);
				const Polygon& result = results[i];
				const Vec2 center = ((i < 2) ? Vec2{ 0, 0 } : pivot);
				CheckPolygonRings(result, source.holeCount());
				CHECK(result.outer().front() == (center + (source.outer().front() - center) * scale));
				CHECK(result.inners().front().front() == (center + (source.inners().front().front() - center) * scale));
				CHECK(result.area() == Test::Approx(source.area() * 6.0));
				CHECK(result.boundingRect() == Geometry2D::BoundingRect(result.outer()));
				REQUIRE(result.vertices().size() == source.vertices().size());
				for (size_t j = 0; j < result.vertices().size(); ++j)
				{
					CHECK(result.vertices()[j] == (Float2{ center } + (source.vertices()[j] - Float2{ center }) * Float2{ scale }));
				}
				REQUIRE(result.triangleCount() == source.triangleCount());
				for (size_t j = 0; j < result.triangleCount(); ++j)
				{
					const auto a = source.indices()[j];
					const auto b = result.indices()[j];
					CHECK((Array{ a.i0, a.i1, a.i2 }.sorted() == Array{ b.i0, b.i1, b.i2 }.sorted()));
					const Triangle triangle = result.triangleAtIndex(j);
					CHECK(0.0 < (triangle.p1 - triangle.p0).cross(triangle.p2 - triangle.p0));
				}
			}
		}
		const Polygon restored = source.scaledFrom(pivot, Vec2{ -1, 1 }).scaledFrom(pivot, Vec2{ -1, 1 });
		CHECK(restored.outer() == source.outer());
		CHECK(restored.inners() == source.inners());
		CHECK(restored.vertices() == source.vertices());
		CheckTriangleIndices(restored, source);
		CheckPolygonRings(source.scaledFromOrigin(-2.0), source.holeCount());
		CheckPolygonRings(source.scaledFrom(pivot, -2.0), source.holeCount());
	}
}

TEST_CASE("Polygon.scale.reflection_operations")
{
	for (const Polygon& source : { RectF{ 0, 0, 20, 20 }.asPolygon(), MakePolygonWithHole() })
	{
		for (const Vec2 scale : { Vec2{ -1, 1 }, Vec2{ 1, -1 } })
		{
			CAPTURE(scale);
			const Polygon polygon = source.scaledFrom(Vec2{ 10, 10 }, scale);
			CheckPolygonRings(polygon, source.holeCount());
			const Polygon rebuilt{ polygon.outer(), polygon.inners() };
			CHECK(rebuilt.area() == source.area());
			CHECK(Geometry2D::Or(polygon, RectF{ 1, 1, 2, 2 }).area() == source.area());
			CHECK(Geometry2D::And(polygon, RectF{ 0, 0, 20, 20 }).area() == source.area());
			CHECK(polygon.computeMiterBufferPolygon(1.0).area() == Test::Approx(source.hasHoles() ? 448.0 : 484.0));
			const MultiPolygon multi = MultiPolygon{ Polygon{}, source }.scaledFrom(Vec2{ 10, 10 }, scale);
			REQUIRE(multi.size() == 2);
			CHECK(multi[0].isEmpty());
			CheckPolygonRings(multi[1], source.holeCount());
			CHECK(Geometry2D::Or(multi, RectF{ 1, 1, 2, 2 }.asPolygon()).area() == source.area());
		}
	}
}

TEST_CASE("Polygon.scale.zero_and_empty")
{
	const Polygon source = MakePolygonWithHole();
	const Vec2 pivot{ 7, 9 };
	for (const Vec2 scale : { Vec2{ 0, -2 }, Vec2{ -2, 0 }, Vec2{ -0.0, -2 }, Vec2{ 0, 0 } })
	{
		CAPTURE(scale);
		CHECK(Polygon{}.scaledFromOrigin(scale).isEmpty());
		CHECK(Polygon{}.scaledFrom(pivot, scale).isEmpty());
		const Polygon collapsed = source.scaledFrom(pivot, scale);
		CHECK(not collapsed.isEmpty());
		CHECK(collapsed.area() == 0.0);
		CHECK(collapsed.intersects(pivot + (source.outer().front() - pivot) * scale));
	}
}

TEST_CASE("Polygon.generated_rings.buffers_and_simplification")
{
	const Polygon donut = MakePolygonWithHole();
	for (const double distance : { -1.0, 1.0 })
	{
		CAPTURE(distance);
		const Polygon miter = donut.computeMiterBufferPolygon(distance);
		CheckPolygonRings(miter, 1);
		CHECK(miter.area() == Test::Approx(distance > 0.0 ? 448.0 : 224.0));

		const Polygon round = donut.computeRoundBufferPolygon(distance);
		CheckPolygonRings(round, 1);
		CHECK(Geometry2D::Contains(round, Vec2{ 3, 3 }));
		CHECK_FALSE(Geometry2D::Contains(round, Vec2{ 10, 10 }));
		CHECK((round.area() > donut.area()) == (distance > 0.0));
	}

	const Polygon simplified = donut.simplified(0.25);
	CheckPolygonRings(simplified, 1);
	CHECK(simplified.area() == Test::Approx(336.0));
}

TEST_CASE("Polygon.buffer.single_component")
{
	const Polygon source = MakePolygonWithHole();
	for (const bool round : { false, true })
	{
		for (const double distance : { -1.0, 1.0 })
		{
			CAPTURE(round, distance);
			const MultiPolygon result = round
				? source.computeRoundBufferMultiPolygon(distance)
				: source.computeMiterBufferMultiPolygon(distance);
			const Polygon single = round
				? source.computeRoundBufferPolygon(distance)
				: source.computeMiterBufferPolygon(distance);
			REQUIRE(result.size() == 1);
			CheckPolygonRings(result[0], 1);
			CHECK(result[0].outer() == single.outer());
			CHECK(result[0].inners() == single.inners());
			CHECK(result[0].vertices() == single.vertices());
			CheckTriangleIndices(result[0], single);
			CHECK(result[0].boundingRect() == RectF{ -distance, -distance, (20 + 2 * distance), (20 + 2 * distance) });
			CHECK(result[0].contains(Vec2{ 3, 3 }));
			CHECK_FALSE(result[0].contains(Vec2{ 10, 10 }));
			CHECK((result[0].area() > source.area()) == (distance > 0.0));
			if (not round)
			{
				CHECK(result[0].area() == Test::Approx(distance > 0.0 ? 448.0 : 224.0));
			}
		}
	}
	CHECK(source.outer() == MakePolygonWithHole().outer());
	CHECK(source.inners() == MakePolygonWithHole().inners());
}

TEST_CASE("Polygon.buffer.split_components")
{
	const auto outer = MakeDumbbellOuter();
	const Array<Array<Vec2>> holes{
		{ { 6, 6 }, { 6, 8 }, { 8, 8 }, { 8, 6 } },
		{ { 42, 6 }, { 42, 8 }, { 44, 8 }, { 44, 6 } }
	};
	for (const bool withHoles : { false, true })
	{
		const Polygon source{ outer, withHoles ? holes : Array<Array<Vec2>>{} };
		REQUIRE(source);
		for (const bool round : { false, true })
		{
			for (const double distance : { -0.5, -1.0, -1.5 })
			{
				CAPTURE(withHoles, round, distance);
				const MultiPolygon result = round
					? source.computeRoundBufferMultiPolygon(distance)
					: source.computeMiterBufferMultiPolygon(distance);
				const Polygon single = round
					? source.computeRoundBufferPolygon(distance)
					: source.computeMiterBufferPolygon(distance);
				const bool split = (distance <= -1.0);
				REQUIRE(result.size() == (split ? 2 : 1));
				CHECK(single.isEmpty() == split);
				size_t leftCount = 0, rightCount = 0;
				for (const auto& component : result)
				{
					CheckPolygonRings(component, withHoles ? (split ? 1 : 2) : 0);
					leftCount += component.contains(Vec2{ 10, 15 });
					rightCount += component.contains(Vec2{ 40, 15 });
					if (split)
					{
						CHECK_FALSE(component.contains(Vec2{ 25, 10 }));
					}
					if (withHoles)
					{
						CHECK_FALSE(component.contains(Vec2{ 7, 7 }));
						CHECK_FALSE(component.contains(Vec2{ 43, 7 }));
					}
				CheckTriangleArea(component);
				}
				CHECK(leftCount == 1);
				CHECK(rightCount == 1);
			}
		}
	}
}

TEST_CASE("Polygon.buffer.empty_and_disappearing")
{
	for (const double distance : { -2.0, -0.0, 0.0, 2.0 })
	{
		CAPTURE(distance);
		const Polygon empty;
		CHECK(empty.computeMiterBufferPolygon(distance).isEmpty());
		CHECK(empty.computeRoundBufferPolygon(distance).isEmpty());
		CHECK(empty.computeMiterBufferMultiPolygon(distance).isEmpty());
		CHECK(empty.computeRoundBufferMultiPolygon(distance).isEmpty());
	}
	const Polygon source = RectF{ 0, 0, 10, 10 }.asPolygon();
	for (const double distance : { -4.5, -5.0, -6.0 })
	{
		CAPTURE(distance);
		const bool disappears = (distance <= -5.0);
		CHECK(source.computeMiterBufferPolygon(distance).isEmpty() == disappears);
		CHECK(source.computeRoundBufferPolygon(distance).isEmpty() == disappears);
		CHECK(source.computeMiterBufferMultiPolygon(distance).size() == (disappears ? 0 : 1));
		CHECK(source.computeRoundBufferMultiPolygon(distance).size() == (disappears ? 0 : 1));
	}
}

TEST_CASE("Polygon.buffer.zero_preserves_mesh")
{
	const Polygon donut = MakePolygonWithHole();
	Array<TriangleIndex> indices = donut.indices();
	std::rotate(indices.begin(), indices.begin() + 1, indices.end());
	const Polygon source{ donut.outer(), donut.inners(), donut.vertices(), indices, donut.boundingRect() };
	for (const double distance : { -0.0, 0.0 })
	{
		const MultiPolygon miter = source.computeMiterBufferMultiPolygon(distance);
		const MultiPolygon round = source.computeRoundBufferMultiPolygon(distance);
		REQUIRE(miter.size() == 1);
		REQUIRE(round.size() == 1);
		for (const auto& result : Array<Polygon>{ source.computeMiterBufferPolygon(distance),
			source.computeRoundBufferPolygon(distance), miter[0], round[0] })
		{
			CheckPolygonRings(result, 1);
			CHECK(result.outer() == source.outer());
			CHECK(result.inners() == source.inners());
			CHECK(result.vertices() == source.vertices());
			CHECK(result.boundingRect() == source.boundingRect());
			CheckTriangleIndices(result, source);
		}
	}
}

TEST_CASE("Polygon.buffer.disappearing_hole")
{
	const Polygon source = MakePolygonWithHole();
	for (const double distance : { 4.0, 5.0 })
	{
		CAPTURE(distance);
		for (const auto& result : Array<MultiPolygon>{ source.computeMiterBufferMultiPolygon(distance),
			source.computeRoundBufferMultiPolygon(distance) })
		{
			REQUIRE(result.size() == 1);
			CheckPolygonRings(result[0], 0);
			CHECK(result[0].contains(Vec2{ 10, 10 }));
		}
	}
	CHECK(source.holeCount() == 1);
}

TEST_CASE("Polygon.buffer.round_quality")
{
	const Polygon source = RectF{ 0, 0, 20, 20 }.asPolygon();
	const MultiPolygon low = source.computeRoundBufferMultiPolygon(8.0, CurveQuality{ 1.0 });
	const MultiPolygon high = source.computeRoundBufferMultiPolygon(8.0, CurveQuality{ 4.0 });
	REQUIRE(low.size() == 1);
	REQUIRE(high.size() == 1);
	CheckPolygonRings(low[0], 0);
	CheckPolygonRings(high[0], 0);
	CHECK(high[0].outer().size() > low[0].outer().size());
	const double exactArea = (400.0 + 80.0 * 8.0 + Math::Pi * 8.0 * 8.0);
	CHECK(Abs(high[0].area() - exactArea) < Abs(low[0].area() - exactArea));
	const Polygon single = source.computeRoundBufferPolygon(8.0, CurveQuality{ 4.0 });
	CHECK(high[0].outer() == single.outer());
}

TEST_CASE("Polygon.generated_rings.other_construction_paths")
{
	const Polygon donut = MakePolygonWithHole();
	CheckPolygonRings(donut, 1);
	Polygon appended = donut;
	REQUIRE(appended.append(RectF{ 1, 1, 2, 2 }));
	CheckPolygonRings(appended, 1);
	REQUIRE(appended.append(RectF{ 2, 2, 2, 2 }.asPolygon()));
	CheckPolygonRings(appended, 1);
	CHECK(appended.area() == Test::Approx(336.0));

	const auto corrected = Polygon::Correct(donut.outer(), donut.inners());
	REQUIRE(corrected.size() == 1);
	CheckPolygonRings(corrected[0], 1);
	const auto repaired = Polygon::Correct(donut.outer().reversed(), donut.inners());
	REQUIRE(repaired.size() == 1);
	CheckPolygonRings(repaired[0], 1);
	CHECK(repaired[0].area() == Test::Approx(336.0));

	const LineString ring{ donut.outer() };
	CheckPolygonRings(ring.computeMiterBufferPolygon(2.0, CloseRing::Yes), 1);
	CheckPolygonRings(ring.computeRoundBufferPolygon(2.0, CloseRing::Yes), 1);
}

TEST_CASE("Geometry2D.ConvexHull.Point")
{
	CheckConvexHullCases<Point>();
}

TEST_CASE("Geometry2D.ConvexHull.Float2")
{
	CheckConvexHullCases<Float2>();
}

TEST_CASE("Geometry2D.ConvexHull.Vec2")
{
	CheckConvexHullCases<Vec2>();
}

TEST_CASE("Polygon.computeConvexHull")
{
	CHECK(Polygon{}.computeConvexHull().isEmpty());
	const Polygon donut = MakePolygonWithHole();
	const Polygon hull = donut.computeConvexHull();
	CheckPolygonRings(hull, 0);
	CHECK(hull.area() == Test::Approx(400.0));
	CHECK(hull.boundingRect() == donut.boundingRect());

	for (const Vec2 scale : { Vec2{ 0, 0 }, Vec2{ 1, 0 }, Vec2{ 0, 1 } })
	{
		const Polygon collapsedHull = donut.scaledFromOrigin(scale).computeConvexHull();
		CHECK(collapsedHull.isEmpty());
		CHECK(collapsedHull.vertices().isEmpty());
		CHECK(collapsedHull.indices().isEmpty());
	}
}

TEST_CASE("Polygon.outline.empty")
{
	const Polygon polygon;
	CHECK(polygon.outline().isEmpty());
	CHECK(polygon.outline(CloseRing::Yes).isEmpty());
	CHECK(polygon.outline(0.0, 10.0).isEmpty());
	CHECK(polygon.outline(0.0, 0.0).isEmpty());
	CHECK(polygon.outline(-5.0, -10.0).isEmpty());
}

TEST_CASE("Polygon.outline.segment")
{
	const Polygon polygon{ { { 0, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } } };
	const LineString firstCorner{ { 5, 0 }, { 10, 0 }, { 10, 5 } };
	CHECK(polygon.outline(5.0, 10.0) == firstCorner);
	CHECK(polygon.outline(15.0, -10.0) == firstCorner);
	const LineString closingCorner{ { 0, 5 }, { 0, 0 }, { 5, 0 } };
	CHECK(polygon.outline(35.0, 10.0) == closingCorner);
	CHECK(polygon.outline(-5.0, 10.0) == closingCorner);
	CHECK(polygon.outline(5.0, 0.0) == LineString{ { 5, 0 }, { 5, 0 } });

	const LineString firstHalfEdge{ { 0, 0 }, { 5, 0 } };
	for (const double start : { -80.0, -40.0, 0.0, 40.0 })
	{
		CAPTURE(start);
		CHECK(polygon.outline(start, 5.0) == firstHalfEdge);
		CHECK(polygon.outline(start + 5.0, -5.0) == firstHalfEdge);
	}
	CHECK(polygon.outline(10.0, 5.0) == LineString{ { 10, 0 }, { 10, 5 } });
	CHECK(polygon.outline(-30.0, 0.0) == LineString{ { 10, 0 }, { 10, 0 } });
	CHECK(polygon.outline(-40.0, 45.0) == polygon.outline(CloseRing::Yes));
	CHECK(polygon.scaledFromOrigin(0.0).outline(0.0, 5.0).isEmpty());
}

TEST_CASE("Polygon.construction.moves_owned_holes")
{
	for (const auto skipValidation : { SkipValidation::No, SkipValidation::Yes })
	{
		for (const bool suppliedBounds : { false, true })
		{
			CAPTURE(suppliedBounds, skipValidation);
			const Polygon reference = MakePolygonWithHole();
			Array<Vec2> outer = reference.outer();
			Array<Array<Vec2>> holes = reference.inners();
			const auto* holeArrayStorage = holes.data();
			const auto* holeVertexStorage = holes.front().data();
			const RectF bounds{ -1, -1, 22, 22 };

			const Polygon polygon = suppliedBounds
				? Polygon{ outer, std::move(holes), bounds, skipValidation }
				: Polygon{ outer, std::move(holes), skipValidation };
			CheckPolygonRings(polygon, 1);
			CHECK(polygon.inners().data() == holeArrayStorage);
			CHECK(polygon.inners().front().data() == holeVertexStorage);
			CHECK(polygon.outer().data() != outer.data());
			CHECK(polygon.boundingRect() == (suppliedBounds ? bounds : reference.boundingRect()));
			CHECK(polygon.vertices() == reference.vertices());
			CheckTriangleIndices(polygon, reference);

			outer.front() = Vec2{ -100, -100 };
			CHECK(polygon.outer() == reference.outer());
		}
	}
}

TEST_CASE("Polygon.construction.multiple_holes_triangulation")
{
	const Array<Vec2> outer{ { 0, 0 }, { 12, 0 }, { 12, 4 }, { 8, 4 }, { 8, 12 }, { 0, 12 } };
	const Array<Array<Vec2>> holes{
		{ { 1, 1 }, { 1, 3 }, { 3, 3 }, { 3, 1 } },
		{ { 1, 7 }, { 1, 10 }, { 4, 10 }, { 4, 7 } },
	};
	const Polygon polygon{ outer, holes };
	CheckPolygonRings(polygon, 2);
	CHECK(polygon.area() == Test::Approx(99.0));
	CHECK(polygon.outer() == outer);
	CHECK(polygon.inners() == holes);

	Array<Float2> expectedVertices;
	expectedVertices.append_range(outer);
	for (const auto& hole : holes)
	{
		expectedVertices.append_range(hole);
	}
	CHECK(polygon.vertices() == expectedVertices);

	double triangleArea = 0.0;
	for (const auto& index : polygon.indices())
	{
		REQUIRE(index.i0 < expectedVertices.size());
		REQUIRE(index.i1 < expectedVertices.size());
		REQUIRE(index.i2 < expectedVertices.size());
		const Vec2 p0 = expectedVertices[index.i0];
		const Vec2 p1 = expectedVertices[index.i1];
		const Vec2 p2 = expectedVertices[index.i2];
		const double area2x = (p1 - p0).cross(p2 - p0);
		CHECK(area2x > 0.0);
		triangleArea += (area2x * 0.5);
	}
	CHECK(triangleArea == Test::Approx(99.0));
	CHECK(Geometry2D::Contains(polygon, Vec2{ 6, 6 }));
	CHECK_FALSE(Geometry2D::Contains(polygon, Vec2{ 2, 2 }));
	CHECK_FALSE(Geometry2D::Contains(polygon, Vec2{ 2, 8 }));
	CHECK_FALSE(Geometry2D::Contains(polygon, Vec2{ 10, 8 }));
}

TEST_CASE("Polygon.construction.validation_failure")
{
	const Polygon reference = MakePolygonWithHole();
	for (const bool suppliedBounds : { false, true })
	{
		CAPTURE(suppliedBounds);
		Array<Array<Vec2>> holes = reference.inners();
		holes.front().reverse();
		const Polygon polygon = suppliedBounds
			? Polygon{ reference.outer(), std::move(holes), reference.boundingRect() }
			: Polygon{ reference.outer(), std::move(holes) };
		CHECK(polygon.isEmpty());
		CHECK(polygon.inners().isEmpty());
		CHECK(polygon.vertices().isEmpty());
		CHECK(polygon.indices().isEmpty());
		CHECK(polygon.boundingRect() == RectF::Empty());
	}
}

TEST_CASE("Polygon.construction.vertex_limit")
{
	const Circle circle{ 100 };
	const auto outer = circle.outer(PointsPerCircle{ 65537 });
	const std::span<const Vec2> points{ outer };
	CheckSubdividedPolygon(Polygon{ points.first(65535), SkipValidation::Yes }, 65535);

	const Array<Array<Vec2>> holes{
		{ { -8, 0 }, { -8, 4 }, { -4, 0 } },
		{ { 4, 0 }, { 4, 4 }, { 8, 4 }, { 8, 0 } },
	};
	for (const size_t count : { 65536u, 65537u })
	{
		CAPTURE(count);
		CHECK(Polygon{ points.first(count), SkipValidation::Yes }.isEmpty());
		// Each ring fits separately. Together the two holes take the total over the limit.
		const Polygon polygon{ points.first(count - 7), holes, circle.boundingRect(), SkipValidation::Yes };
		CHECK(polygon.isEmpty());
		CHECK(polygon.indices().isEmpty());
		CHECK(polygon.boundingRect() == RectF::Empty());
	}
	CHECK(Polygon{ points.first(65536) }.isEmpty());
}

TEST_CASE("Polygon.addHole.vertex_limit")
{
	Polygon polygon = MakePolygonWithHole();
	const Polygon original = polygon;
	const Circle circle{ 3, 3, 2 };

	// The outer ring and existing hole each use four vertices, leaving 65527.
	CHECK_FALSE(polygon.addHole(circle.outer(PointsPerCircle{ 65528 })));
	CHECK_FALSE(polygon.addHole(circle, PointsPerCircle{ 65528 }));
	CHECK_FALSE(polygon.addHole(RoundRect{ 1, 1, 4, 4, 1 }, PointsPerCircle{ 65524 }));
	CHECK(polygon.outer() == original.outer());
	CHECK(polygon.inners() == original.inners());
	CHECK(polygon.vertices() == original.vertices());
	CheckTriangleIndices(polygon, original);

	Polygon large = Circle{ 100 }.asPolygon(PointsPerCircle{ 65528 });
	REQUIRE(large.addHole(circle, PointsPerCircle{ 7 }));
	CHECK(large.vertices().size() == 65535);
	CHECK(large.holeCount() == 1);
}

TEST_CASE("Polygon.addHole.extreme_subdivision")
{
	Polygon polygon = MakePolygonWithHole();
	constexpr PointsPerCircle maximum{ 0xFFFFFFFFu };
	CHECK_FALSE(polygon.addHole(Circle{ 3, 3, 2 }, maximum));
	CHECK_FALSE(polygon.addHole(Ellipse{ 3, 3, 2, 1 }, maximum));
	CHECK_FALSE(polygon.addHole(RoundRect{ 1, 1, 4, 4, 1 }, maximum));
	// With no rounded corners the ring still has only four vertices.
	REQUIRE(polygon.addHole(RoundRect{ 1, 1, 4, 4, 0 }, maximum));
	CHECK(polygon.vertices().size() == 12);
}

TEST_CASE("Polygon.addHoles.vertex_limit")
{
	Polygon polygon = MakePolygonWithHole();
	const Polygon original = polygon;
	const Array<Vec2> square{ { 15, 15 }, { 19, 15 }, { 19, 19 }, { 15, 19 } };

	// Each new hole fits alone, but together they bring the total to 65536.
	CHECK_FALSE(polygon.addHoles({ square, Circle{ 3, 3, 2 }.outer(PointsPerCircle{ 65524 }) }));
	CHECK(polygon.outer() == original.outer());
	CHECK(polygon.inners() == original.inners());
	CHECK(polygon.vertices() == original.vertices());
	CheckTriangleIndices(polygon, original);

	Polygon large = Circle{ 100 }.asPolygon(PointsPerCircle{ 65528 });
	const Array<Vec2> triangle{ { 1, 1 }, { 1, 5 }, { 5, 1 } };
	// Rings with fewer than three vertices are discarded before counting.
	REQUIRE(large.addHoles({ square, { { 0, 0 }, { 1, 0 } }, triangle }));
	CHECK(large.vertices().size() == 65535);
	CHECK(large.inners() == Array<Array<Vec2>>{ square.reversed(), triangle });
}

TEST_CASE("Polygon.append.vertex_limit")
{
	constexpr PointsPerCircle subdivisions{ 40000 };
	const Polygon original = Circle{ 100 }.asPolygon(subdivisions);
	Polygon polygon = original;
	// The disks overlap, but the combined outer contour exceeds 65,535 vertices.
	CHECK_FALSE(polygon.append(Circle{ 190, 0, 100 }.asPolygon(subdivisions)));
	CHECK(polygon.outer() == original.outer());
	CHECK(polygon.vertices() == original.vertices());
	CHECK(polygon.indices().size() == original.indices().size());
	CHECK(polygon.boundingRect() == original.boundingRect());
}

TEST_CASE("Polygon.append.disconnected_preserves_original")
{
	Polygon polygon = MakePolygonWithHole();
	const Polygon original = polygon;
	CHECK_FALSE(polygon.append(RectF{ 30, 30, 5, 5 }));
	CHECK_FALSE(polygon.append(RectF{ 30, 30, 5, 5 }.asPolygon()));
	CHECK(polygon.outer() == original.outer());
	CHECK(polygon.inners() == original.inners());
	CHECK(polygon.vertices() == original.vertices());
	CheckTriangleIndices(polygon, original);
}

TEST_CASE("Polygon.generated_rings.disconnected_union")
{
	const Polygon donut = MakePolygonWithHole();
	const Polygon other = RectF{ 30, 30, 5, 5 }.asPolygon();
	const Array<MultiPolygon> results{
		Geometry2D::Or(donut, other),
		Geometry2D::Or(MultiPolygon{ donut }, other),
	};
	for (const auto& result : results)
	{
		REQUIRE(result.size() == 2);
		size_t holes = 0;
		double area = 0.0;
		for (const auto& polygon : result)
		{
			CheckPolygonRings(polygon, polygon.holeCount());
			holes += polygon.holeCount();
			area += polygon.area();
		}
		CHECK(holes == 1);
		CHECK(area == Test::Approx(361.0));
	}
}

TEST_CASE("Polygon.generated_rings.union_splits_hole")
{
	const MultiPolygon source{ MakePolygonWithHole() };
	const Polygon bridge = RectF{ 9, 4, 2, 12 }.asPolygon();
	const MultiPolygon result = Geometry2D::Or(source, bridge);
	REQUIRE(result.size() == 1);
	const auto& polygon = result[0];
	CheckPolygonRings(polygon, 2);
	CheckTriangleArea(polygon);
	CHECK(polygon.area() == Test::Approx(352.0));
	CHECK_FALSE(polygon.contains(Vec2{ 7, 10 }));
	CHECK(polygon.contains(Vec2{ 10, 10 }));
	CHECK_FALSE(polygon.contains(Vec2{ 13, 10 }));
	CHECK_FALSE(source[0].contains(Vec2{ 10, 10 }));
}

TEST_CASE("Polygon.generated_rings.closed_line_string_duplicates")
{
	const LineString ring{ { 0, 0 }, { 20, 0 }, { 20, 0 }, { 20, 20 }, { 0, 20 }, { 0, 0 } };
	const LineString original = ring;
	const Polygon miter = ring.computeMiterBufferPolygon(2.0, CloseRing::Yes);
	CheckPolygonRings(miter, 1);
	CHECK(miter.area() == Test::Approx(320.0));
	CheckPolygonRings(ring.computeRoundBufferPolygon(2.0, CloseRing::Yes), 1);
	CHECK(ring == original);
}

TEST_CASE("Polygon.buffer.closed_line_string_order")
{
	const Vec2 points[] = { { -70, -45 }, { 70, -30 }, { 0, 0 }, { -60, 45 } };
	for (const bool round : { false, true })
	for (const double distance : { 0.5, 3.0, 6.0 })
	{
		double referenceArea = 0.0;
		for (const double shift : { 0.0, 100.0 })
		for (const int32 step : { 1, -1 })
		for (int32 start = 0; start < 4; ++start)
		{
			CAPTURE(round, distance, shift, step, start);
			const Vec2 offset{ shift, shift };
			LineString ring;
			for (int32 i = 0; i < 4; ++i)
			{
				ring.push_back(points[(start + step * i + 4) % 4] + offset);
			}
			const LineString original = ring;
			const Polygon frame = round
				? ring.computeRoundBufferPolygon(distance, CloseRing::Yes)
				: ring.computeMiterBufferPolygon(distance, CloseRing::Yes);
			CHECK(ring == original);
			CHECK_FALSE(frame.isEmpty());
			if (frame.isEmpty())
			{
				continue;
			}

			CHECK(frame.holeCount() == 1);
			CHECK(Polygon::Validate(frame.outer(), frame.inners()) == PolygonFailureType::Ok);
			CHECK_FALSE(frame.contains(Vec2{ -30, -10 } + offset));
			CHECK_FALSE(frame.contains(Vec2{ 60, 40 } + offset));
			for (int32 i = 0; i < 4; ++i)
			{
				CHECK(frame.contains((points[i] + points[(i + 1) % 4]) * 0.5 + offset));
			}
			CheckTriangleArea(frame);
			if (referenceArea == 0.0)
			{
				referenceArea = frame.area();
			}
			CHECK(frame.area() == Test::Approx(referenceArea).epsilon(1e-9));
		}
	}
}

TEST_CASE("Polygon.buffer.closed_line_string_split_and_collapse")
{
	const LineString ring{ MakeDumbbellOuter() };
	for (const bool round : { false, true })
	for (const double distance : { 0.5, 1.0, 1.5, 12.0 })
	{
		CAPTURE(round, distance);
		const Polygon frame = round
			? ring.computeRoundBufferPolygon(distance, CloseRing::Yes)
			: ring.computeMiterBufferPolygon(distance, CloseRing::Yes);
		CheckPolygonRings(frame, (distance < 1.0) ? 1 : (distance < 10.0) ? 2 : 0);
		CHECK(frame.contains(Vec2{ 25, 10 }) == (distance >= 1.0));
		CHECK(frame.contains(Vec2{ 10, 10 }) == (distance >= 10.0));
		CHECK(frame.contains(Vec2{ 40, 10 }) == (distance >= 10.0));
		CheckTriangleArea(frame);
	}

	// Closing a narrow entrance creates an extra hole in the expanded region.
	const LineString notch{
		{ 0, 0 }, { 40, 0 }, { 40, 19 }, { 32, 19 }, { 32, 8 }, { 8, 8 },
		{ 8, 32 }, { 32, 32 }, { 32, 21 }, { 40, 21 }, { 40, 40 }, { 0, 40 }
	};
	for (const auto& frame : { notch.computeMiterBufferPolygon(1.5, CloseRing::Yes),
		notch.computeRoundBufferPolygon(1.5, CloseRing::Yes) })
	{
		CheckPolygonRings(frame, 2);
		CHECK_FALSE(frame.contains(Vec2{ 20, 20 }));
		CHECK(frame.contains(Vec2{ 36, 20 }));
		CheckTriangleArea(frame);
	}
}

TEST_CASE("Polygon.buffer.closed_line_string_thin_and_dense")
{
	// Both rings are narrower than the usual simplification tolerance.
	for (LineString ring : { LineString{ { -100, 0 }, { 100, -0.001 }, { 0, 0 }, { 100, 0.001 } },
		LineString{ { -100, 0 }, { 0, -0.001 }, { 100, -0.001 }, { 100, 0.001 }, { 0, 0.001 } } })
	{
		for (int32 direction = 0; direction < 2; ++direction)
		{
			ring.reverse();
			for (size_t i = 0; i < ring.size(); ++i)
			{
				CAPTURE(direction, i);
				for (const auto& frame : { ring.computeMiterBufferPolygon(4, CloseRing::Yes),
					ring.computeRoundBufferPolygon(4, CloseRing::Yes) })
				{
					CHECK(frame.holeCount() == 0);
					CHECK(frame.contains(Vec2{ -80, 0 }));
					CHECK(frame.contains(Vec2{ 80, 0 }));
					CHECK_FALSE(frame.contains(Vec2{ 0, 6 }));
					CheckTriangleArea(frame);
				}
				std::rotate(ring.begin(), ring.begin() + 1, ring.end());
			}
		}
	}

	const LineString square{ { 0, 0 }, { 20, 0 }, { 20, 20 }, { 0, 20 } };
	const auto dense = square.densified(0.25, CloseRing::Yes);
	const auto miter = dense.computeMiterBufferPolygon(2, CloseRing::Yes);
	CheckPolygonRings(miter, 1);
	CHECK(miter.area() == Test::Approx(320.0));
	const auto low = dense.computeRoundBufferPolygon(2, CloseRing::Yes, CurveQuality{ 1.0 });
	const auto high = dense.computeRoundBufferPolygon(2, CloseRing::Yes, CurveQuality{ 8.0 });
	CHECK(high.outer().size() > low.outer().size());
	CHECK(high.area() > low.area());
	CHECK(high.area() < miter.area());

	const LineString acute{ { 0, 0 }, { 80, 0 }, { 0, 1 } };
	const auto limited = acute.computeMiterBufferPolygon(2, CloseRing::Yes);
	CHECK(limited.contains(Vec2{ 85, 0 }));
	CHECK(limited.boundingRect().rightX() <= 90.0);

	// A straight subdivision at the seam must not change a short, flat end into a sharp tip.
	LineString flat{ { 0, 0 }, { 100, -5 }, { 100, 0 }, { 100, 5 }, { 0, 0.0005 } };
	for (size_t i = 0; i < flat.size(); ++i)
	{
		CAPTURE(i);
		const auto frame = flat.computeMiterBufferPolygon(1, CloseRing::Yes);
		CHECK(frame.boundingRect().x == Test::Approx(-1.0));
		std::rotate(flat.begin(), flat.begin() + 1, flat.end());
	}
}

TEST_CASE("Polygon.buffer.closed_line_string_linear_paths")
{
	const LineString crossed{ { 0, 0 }, { 20, 20 }, { 0, 20 }, { 20, 0 } };
	const LineString spike{ { 0, 0 }, { 20, 0 }, { 30, 0 }, { 20, 0 }, { 20, 20 }, { 0, 20 } };
	const LineString repeatedEnd{ { 0, 0 }, { 20, 0 }, { 20, 20 }, { 0, 20 }, { 0, 0 } };
	for (const bool round : { false, true })
	{
		CAPTURE(round);
		const auto buffer = [round](const LineString& line, const CloseRing closeRing)
		{
			return round ? line.computeRoundBufferPolygon(2, closeRing) : line.computeMiterBufferPolygon(2, closeRing);
		};
		const auto bow = buffer(crossed, CloseRing::Yes);
		CheckPolygonRings(bow, 2);
		CHECK(bow.contains(Vec2{ 10, 10 }));
		CHECK(buffer(spike, CloseRing::Yes).contains(Vec2{ 25, 0 }));
		CHECK_FALSE(buffer(repeatedEnd, CloseRing::No).contains(Vec2{ -1, -1 }));
		CHECK(buffer(repeatedEnd, CloseRing::Yes).contains(Vec2{ -1, -1 }));
		for (const auto& line : { LineString{}, LineString{ { 0, 0 } }, LineString{ { 0, 0 }, { 20, 0 } },
			LineString{ { 0, 0 }, { 20, 0 }, { 0, 0 } } })
		{
			CHECK(buffer(line, CloseRing::Yes).outer() == buffer(line, CloseRing::No).outer());
		}
	}
}

TEST_CASE("Polygon.buffer.closed_line_string_reversal_seam")
{
	for (const Vec2 tip : { Vec2{ 30, 0 }, Vec2{ 10, -10 }, Vec2{ -4, -18 } })
	{
		LineString path{ { 0, 0 }, { 20, 0 }, tip, { 20, 0 }, { 20, 20 }, { 0, 20 } };
		for (const double radius : { 1.0, 2.0, 25.0 })
		for (const bool round : { false, true })
		{
			double area = 0;
			for (int32 direction = 0; direction < 2; ++direction)
			{
				path.reverse();
				for (size_t i = 0; i < path.size(); ++i)
				{
					CAPTURE(tip, radius, round, direction, i);
					const Polygon frame = round
						? path.computeRoundBufferPolygon(radius, CloseRing::Yes)
						: path.computeMiterBufferPolygon(radius, CloseRing::Yes);
					REQUIRE(not frame.isEmpty());
					CHECK(Polygon::Validate(frame.outer(), frame.inners()) == PolygonFailureType::Ok);
					CHECK(frame.contains((Vec2{ 20, 0 } + tip) * 0.5));
					// 同じ面積のまま辺が欠ける場合もあるので、各辺の外側を直接検査する。
					const double d = (radius * 0.5);
					CHECK(frame.contains(Vec2{ -d, 10 }));
					CHECK(frame.contains(Vec2{ 10, -d }));
					CHECK(frame.contains(Vec2{ 20 + d, 10 }));
					CHECK(frame.contains(Vec2{ 10, 20 + d }));
					CHECK(frame.contains(Vec2{ 10, 10 }) == (radius >= 10));
					CheckTriangleArea(frame);
					if (area == 0) area = frame.area();
					CHECK(frame.area() == Test::Approx(area).epsilon(1e-9));
					std::rotate(path.begin(), (path.begin() + 1), path.end());
				}
			}
		}
	}
}

TEST_CASE("Polygon.buffer.retraced_sides_and_flat_ends")
{
	const LineString spikes{
		{ 0, 0 }, { 10, 0 }, { 10, -12 }, { 10, 0 }, { 20, 0 }, { 20, 20 }, { 10, 20 }, { 10, 32 }, { 10, 20 }, { 0, 20 }
	};
	const LineString flat{ { 0, 0 }, { 9, 12 }, { 3, 4 }, { 6, 8 } };
	for (const bool round : { false, true })
	{
		const auto buffer = [round](const LineString& line)
		{
			return round ? line.computeRoundBufferPolygon(2, CloseRing::Yes)
				: line.computeMiterBufferPolygon(2, CloseRing::Yes);
		};
		const auto frame = buffer(spikes);
		CheckPolygonRings(frame, 1);
		CheckTriangleArea(frame);
		CHECK(frame.contains(Vec2{ 10, -11 }));
		CHECK(frame.contains(Vec2{ 10, 31 }));
		CHECK_FALSE(frame.contains(Vec2{ 10, -13 }));
		CHECK_FALSE(frame.contains(Vec2{ 10, 33 }));
		CHECK_FALSE(frame.contains(Vec2{ 10, 10 }));

		const auto band = buffer(flat);
		REQUIRE(not band.isEmpty());
		CHECK(band.area() == Test::Approx(60.0).epsilon(1e-7));
		CHECK_FALSE(band.contains(Vec2{ 9.3, 12.4 }));
		CHECK_FALSE(band.contains(Vec2{ -0.3, -0.4 }));
		CheckTriangleArea(band);
	}
	const auto low = spikes.computeRoundBufferPolygon(2, CloseRing::Yes, CurveQuality{ 1.0 });
	const auto high = spikes.computeRoundBufferPolygon(2, CloseRing::Yes, CurveQuality{ 8.0 });
	CHECK(low.outer().size() < high.outer().size());
	CHECK(low.area() < high.area());
}

TEST_CASE("Polygon.buffer.closed_line_string_crossing_seam")
{
	LineString path{ { 80, 60 }, { 240, 210 }, { 80, 210 }, { 240, 60 } };
	for (const bool round : { false, true })
	{
		double area = 0;
		for (int32 direction = 0; direction < 2; ++direction)
		{
			path.reverse();
			for (size_t i = 0; i < path.size(); ++i)
			{
				CAPTURE(round, direction, i);
				const Polygon frame = round
					? path.computeRoundBufferPolygon(160, CloseRing::Yes)
					: path.computeMiterBufferPolygon(160, CloseRing::Yes);
				REQUIRE(not frame.isEmpty());
				CHECK(frame.contains(Vec2{ 160, 135 }));
				CHECK(Polygon::Validate(frame.outer(), frame.inners()) == PolygonFailureType::Ok);
				if (area == 0) area = frame.area();
				CHECK(frame.area() == Test::Approx(area).epsilon(1e-9));
				std::rotate(path.begin(), (path.begin() + 1), path.end());
			}
		}
	}
}

TEST_CASE("Geometry2D.ComposePolygons.empty_and_short_rings")
{
	CHECK(Geometry2D::ComposePolygons({}).isEmpty());
	CHECK(Geometry2D::ComposePolygons({ {}, { { 1, 1 } }, { { 0, 0 }, { 2, 2 } } }).isEmpty());
	const Polygon reference = MakePolygonWithHole();
	const LineString outer{ reference.outer() };
	const LineString hole{ reference.inners().front() };
	CHECK(Geometry2D::ComposePolygons({ hole }).isEmpty());
	const auto result = Geometry2D::ComposePolygons({ {}, outer, { { 1, 1 } }, hole });
	REQUIRE(result.size() == 1);
	CheckPolygonRings(result.front(), 1);
	CHECK(result.front().outer() == reference.outer());
	CHECK(result.front().inners() == reference.inners());
}

TEST_CASE("Geometry2D.ComposePolygons.nested_components")
{
	const LineString outerA{ { 0, 0 }, { 20, 0 }, { 20, 20 }, { 0, 20 } };
	const LineString outerB{ { 30, 30 }, { 40, 30 }, { 40, 40 }, { 30, 40 } };
	const LineString island{ { 9, 9 }, { 11, 9 }, { 11, 11 }, { 9, 11 } };
	const LineString holeA1{ { 2, 2 }, { 2, 4 }, { 4, 4 }, { 4, 2 } };
	const LineString holeA2{ { 8, 8 }, { 8, 12 }, { 12, 12 }, { 12, 8 } };
	const LineString holeB{ { 32, 32 }, { 32, 35 }, { 35, 35 }, { 35, 32 } };
	const LineString islandHole{ { 9.5, 9.5 }, { 9.5, 10.5 }, { 10.5, 10.5 }, { 10.5, 9.5 } };
	const Array<LineString> rings{ islandHole, holeA1, outerB, outerA, holeB, island, holeA2 };
	const Array<LineString> original = rings;
	const auto result = Geometry2D::ComposePolygons(rings);
	REQUIRE(result.size() == 3);
	const Array<Polygon> expected{
		Polygon{ outerB, { holeB.asArray() } },
		Polygon{ outerA, { holeA1.asArray(), holeA2.asArray() } },
		Polygon{ island, { islandHole.asArray() } },
	};
	for (size_t i = 0; i < expected.size(); ++i)
	{
		CAPTURE(i);
		CheckPolygonRings(result[i], expected[i].holeCount());
		CHECK(result[i].outer() == expected[i].outer());
		CHECK(result[i].inners() == expected[i].inners());
		CHECK(result[i].area() == expected[i].area());
	}
	CHECK(rings == original);
}

TEST_CASE("Geometry2D.ComposePolygons.concave_outer")
{
	const LineString outer{ { 0, 0 }, { 12, 0 }, { 12, 4 }, { 8, 4 }, { 8, 12 }, { 0, 12 } };
	const LineString hole{ { 1, 7 }, { 1, 10 }, { 4, 10 }, { 4, 7 } };
	const LineString outside{ { 9, 7 }, { 9, 10 }, { 11, 10 }, { 11, 7 } };
	const auto result = Geometry2D::ComposePolygons({ outside, hole, outer });
	REQUIRE(result.size() == 1);
	CheckPolygonRings(result.front(), 1);
	CHECK(result.front().area() == Test::Approx(103.0));
	CHECK(result.front().inners().front() == hole.asArray());
}

TEST_CASE("Geometry2D.ComposePolygons.many_holes")
{
	Array<LineString> rings{ { { 0, 0 }, { 100, 0 }, { 100, 100 }, { 0, 100 } } };
	for (int32 y = 0; y < 8; ++y)
	{
		for (int32 x = 0; x < 8; ++x)
		{
			const Vec2 p{ 2.0 + (x * 10.0), 2.0 + (y * 10.0) };
			rings.push_back(LineString{ p, p + Vec2{ 0, 2 }, p + Vec2{ 2, 2 }, p + Vec2{ 2, 0 } });
		}
	}
	const auto result = Geometry2D::ComposePolygons(rings);
	REQUIRE(result.size() == 1);
	CheckPolygonRings(result.front(), 64);
	CHECK(result.front().area() == Test::Approx(9744.0));
}

TEST_CASE("Geometry2D.ComposePolygons.invalid_holes_best_effort")
{
	const LineString outer{ { 0, 0 }, { 20, 0 }, { 20, 20 }, { 0, 20 } };
	const LineString first{ { 2, 2 }, { 2, 6 }, { 6, 6 }, { 6, 2 } };
	const LineString overlapping{ { 4, 4 }, { 4, 8 }, { 8, 8 }, { 8, 4 } };
	const LineString crossingOuter{ { 18, 2 }, { 18, 6 }, { 22, 6 }, { 22, 2 } };
	const LineString last{ { 12, 12 }, { 12, 16 }, { 16, 16 }, { 16, 12 } };
	const auto result = Geometry2D::ComposePolygons({ outer, first, overlapping, crossingOuter, last });
	REQUIRE(result.size() == 1);
	CheckPolygonRings(result.front(), 2);
	CHECK(result.front().inners() == Array<Array<Vec2>>{ first.asArray(), last.asArray() });
	CHECK(result.front().area() == Test::Approx(368.0));
}

TEST_CASE("Polygon.Correct.orientation_and_holes")
{
	const Polygon reference = MakePolygonWithHole();
	for (const bool reverseOuter : { false, true })
	{
		for (const bool reverseHole : { false, true })
		{
			CAPTURE(reverseOuter, reverseHole);
			const auto outer = reverseOuter ? reference.outer().reversed() : reference.outer();
			auto holes = reference.inners();
			if (reverseHole)
			{
				holes.front().reverse();
			}
			const auto results = Polygon::Correct(outer, holes);
			REQUIRE(results.size() == 1);
			CheckPolygonRings(results.front(), 1);
			CHECK(results.front().area() == reference.area());
			const Polygon one = Polygon::CorrectOne(outer, holes);
			CHECK(one.outer() == results.front().outer());
			CHECK(one.inners() == results.front().inners());
			CheckTriangleIndices(one, results.front());
		}
	}
}

TEST_CASE("Polygon.Correct.degenerate")
{
	const Array<Array<Vec2>> cases{
		{}, { { 1, 2 } }, { { 0, 0 }, { 4, 4 } },
		{ { 0, 0 }, { 2, 2 }, { 4, 4 } },
		{ { 1, 2 }, { 1, 2 }, { 1, 2 } },
	};
	for (const auto& outer : cases)
	{
		CHECK(Polygon::Correct(outer).isEmpty());
		CHECK(Polygon::CorrectOne(outer).isEmpty());
	}
}

TEST_CASE("Polygon.CorrectOne.multiple_components")
{
	const Array<Array<Vec2>> cases{
		{ { 0, 0 }, { 6, 6 }, { 0, 6 }, { 2, 0 } },
		{ { 0, 0 }, { 4, 4 }, { 0, 4 }, { 4, 0 } },
		{ { 0, 0 }, { 4, 4 }, { 0, 4 }, { (4.0 + 0x1p-16), 0 } },
		{ { 0, 0 }, { 4, 4 }, { 0, 4 }, { (4.0 - 0x1p-16), 0 } },
	};
	for (const Vec2 offset : { Vec2{ 0, 0 }, Vec2{ 134217728, 134217728 } })
	{
		for (size_t i = 0; i < cases.size(); ++i)
		{
			CAPTURE(i, offset);
			const auto outer = cases[i].map([offset](const Vec2& point) { return (point + offset); });
			const auto results = Polygon::Correct(outer);
			REQUIRE(results.size() == 2);
			if (i >= 2)
			{
				CHECK(results[0].area() != results[1].area());
			}
			const Polygon* largest = &results.front();
			for (const auto& polygon : results)
			{
				CheckPolygonRings(polygon, 0);
				if (largest->area() < polygon.area())
				{
					largest = &polygon;
				}
			}
			const Polygon one = Polygon::CorrectOne(outer);
			CHECK(one.outer() == largest->outer());
			CHECK(one.inners() == largest->inners());
			CHECK(one.area() == largest->area());
			CheckTriangleIndices(one, *largest);
		}
	}
}

TEST_CASE("Geometry2D.ComposePolygons.repaired_outer")
{
	const LineString outer{ { 0, 0 }, { 6, 6 }, { 0, 6 }, { 2, 0 } };
	const LineString hole{ { 1.5, 4 }, { 1.5, 5 }, { 2.5, 5 }, { 2.5, 4 } };
	const auto results = Geometry2D::ComposePolygons({ hole, outer });
	REQUIRE(results.size() == 2);
	size_t holeCount = 0;
	double area = 0.0;
	for (const auto& polygon : results)
	{
		CheckPolygonRings(polygon, polygon.holeCount());
		holeCount += polygon.holeCount();
		area += polygon.area();
	}
	CHECK(holeCount == 1);
	CHECK(area == Test::Approx(14.0));
}

TEST_CASE("Polygon.Correct.closed_rings")
{
	const Polygon reference = MakePolygonWithHole();
	auto outer = reference.outer();
	auto holes = reference.inners();
	outer.push_back(outer.front());
	holes.front().push_back(holes.front().front());
	const auto results = Polygon::Correct(outer, holes);
	REQUIRE(results.size() == 1);
	CheckPolygonRings(results.front(), 1);
	CHECK(results.front().area() == reference.area());
}

TEST_CASE("Polygon.Validate.failure_classification")
{
	const Polygon reference = MakePolygonWithHole();
	CHECK(Polygon::Validate({}) == PolygonFailureType::FewPoints);
	CHECK(Polygon::Validate(reference.outer().reversed()) == PolygonFailureType::WrongOrientation);
	auto outer = reference.outer();
	outer.push_back(outer.front());
	CHECK(Polygon::Validate(outer) == PolygonFailureType::DuplicatePoints);
	CHECK(Polygon::Validate(reference.outer(), { { { 1, 1 }, { 2, 2 } } }) == PolygonFailureType::FewPoints);
	auto holes = reference.inners();
	holes.front().push_back(holes.front().front());
	CHECK(Polygon::Validate(reference.outer(), holes) == PolygonFailureType::DuplicatePoints);
}

TEST_CASE("Polygon.Validate.nonadjacent_duplicates")
{
	Array<Vec2> outer{ { 0, 0 }, { 20, 0 }, { 20, 20 }, { 0, 20 } };
	const Array<Vec2> hole{ { 6, 6 }, { 6, 14 }, { 14, 14 }, { 6, 14 }, { 14, 6 } };
	CHECK(Polygon::Validate(outer, { hole }) == PolygonFailureType::DuplicatePoints);

	outer.push_back({ 20, -0.0 });
	CHECK(Polygon::Validate(outer) == PolygonFailureType::DuplicatePoints);

	auto dense = Circle{ 100 }.outer(PointsPerCircle{ 256 });
	dense.back() = dense[3];
	CHECK(Polygon::Validate(dense) == PolygonFailureType::DuplicatePoints);
}

TEST_CASE("Geometry2D.ComposePolygons.font_glyphs")
{
	const Font font{ 40 };
	REQUIRE(font);
	for (const char32 ch : StringView{ U"B8@日田語" })
	{
		CAPTURE(static_cast<uint32>(ch));
		const auto glyph = font.generatePolygonGlyph(ch);
		REQUIRE(not glyph.polygons.isEmpty());
		for (const auto& polygon : glyph.polygons)
		{
			CheckPolygonRings(polygon, polygon.holeCount());
		}
	}
}

TEST_CASE("Geometry2D.ComposePolygons.vertex_precision")
{
	const Vec2 offset{ 134217728, 134217728 };
	const LineString outer = LineString{ { 0, 0 }, { 7, 0 }, { 7, 7 }, { 0, 7 } }.movedBy(offset);
	const LineString hole = LineString{ { 1, 1 }, { 1, 2 }, { 2, 2 }, { 2, 1 } }.movedBy(offset);
	const auto result = Geometry2D::ComposePolygons({ hole, outer });
	REQUIRE(result.size() == 1);
	CheckPolygonRings(result.front(), 1);
	// Hole assignment uses Vec2 contours even when Float2 rendering vertices collapse.
	CHECK(result.front().outer() == outer.asArray());
	CHECK(result.front().inners().front() == hole.asArray());
	CHECK(result.front().boundingRect() == RectF{ offset, Vec2{ 7, 7 } });
}

TEST_CASE("Geometry2D.ComposePolygons.touching_hole")
{
	const LineString outer{ { 0, 0 }, { 7, 0 }, { 7, 7 }, { 0, 7 } };
	const LineString hole{ { 0, 3 }, { 2, 5 }, { 2, 1 } };
	const auto result = Geometry2D::ComposePolygons({ outer, hole });
	REQUIRE(result.size() == 1);
	CheckPolygonRings(result.front(), 1);
	CHECK(result.front().area() == Test::Approx(45.0));
}

TEST_CASE("Geometry2D.ConvexHull.input_order_and_types")
{
	std::mt19937 random{ 0xC01234 };
	for (size_t trial = 0; trial < 64; ++trial)
	{
		CAPTURE(trial);
		Array<Point> points;
		for (size_t i = 0; i < 64; ++i)
		{
			points.emplace_back(static_cast<int32>(random() % 201) - 100, static_cast<int32>(random() % 201) - 100);
		}
		const auto original = points;
		const Polygon hull = Geometry2D::ConvexHull(std::span<const Point>{ points });
		CheckPolygonRings(hull, 0);
		CHECK(hull.triangleCount() == (hull.outer().size() - 2));
		CHECK(points == original);
		for (size_t i = 0; i < hull.outer().size(); ++i)
		{
			const Vec2 a = hull.outer()[i];
			const Vec2 b = hull.outer()[(i + 1) % hull.outer().size()];
			const Vec2 c = hull.outer()[(i + 2) % hull.outer().size()];
			CHECK((b - a).cross(c - b) > 0.0);
			CHECK(points.any([a](const Point& point) { return (Vec2{ point } == a); }));
			for (const auto& point : points)
			{
				CHECK((b - a).cross(Vec2{ point } - a) >= 0.0);
			}
		}
		std::shuffle(points.begin(), points.end(), random);
		CHECK(Geometry2D::ConvexHull(std::span<const Point>{ points }).outer() == hull.outer());
		const Array<Float2> floats(points.begin(), points.end());
		const Array<Vec2> doubles(points.begin(), points.end());
		CHECK(Geometry2D::ConvexHull(std::span<const Float2>{ floats }).outer() == hull.outer());
		CHECK(Geometry2D::ConvexHull(std::span<const Vec2>{ doubles }).outer() == hull.outer());
		CHECK(hull.computeConvexHull().outer() == hull.outer());
	}
}

TEST_CASE("Geometry2D.ConvexHull.Point.full_range")
{
	constexpr int32 lo = std::numeric_limits<int32>::min();
	constexpr int32 hi = std::numeric_limits<int32>::max();
	const Array<Point> square{ { lo, lo }, { hi, hi }, { 0, 0 }, { lo, hi }, { hi, lo }, { lo, lo } };
	const Polygon hull = Geometry2D::ConvexHull(std::span<const Point>{ square });
	CHECK(hull.outer() == Array<Vec2>{ { lo, lo }, { hi, lo }, { hi, hi }, { lo, hi } });
	CHECK(hull.triangleCount() == 2);
	CHECK(hull.boundingRect() == RectF{ lo, lo, 4294967295.0, 4294967295.0 });

	// The exact determinant is 1; subtracting rounded double products yields 0.
	const Array<Point> thin{ { lo, lo }, { hi - 1, hi - 2 }, { hi, hi - 1 } };
	const Polygon triangle = Geometry2D::ConvexHull(std::span<const Point>{ thin });
	CHECK(triangle.outer() == Array<Vec2>{ { lo, lo }, { hi - 1, hi - 2 }, { hi, hi - 1 } });
	CHECK(triangle.triangleCount() == 1);
	CHECK(Geometry2D::ConvexHull(std::span<const Point>{ thin.reversed() }).outer() == triangle.outer());
}

TEST_CASE("Geometry2D.ConvexHull.nearly_collinear")
{
	const double offset = std::ldexp(1.0, -40);
	const Array<Vec2> points{ { 0, 0 }, { 1, 1 }, { 2, 2 + offset }, { 1, 1 } };
	const Polygon hull = Geometry2D::ConvexHull(std::span<const Vec2>{ points });
	CHECK(hull.outer() == Array<Vec2>{ { 0, 0 }, { 1, 1 }, { 2, 2 + offset } });
	CHECK(hull.triangleCount() == 1);
}

TEST_CASE("Geometry2D.ConvexHull.boundary_points")
{
	const Array<Vec2> points{
		{ 2, 0 }, { 4, 0 }, { 4, 2 }, { 4, 4 }, { 2, 4 }, { 0, 4 }, { 0, 2 }, { 0, 0 }, { 2, 2 },
	};
	const Polygon hull = Geometry2D::ConvexHull(std::span<const Vec2>{ points });
	CHECK(hull.outer() == Array<Vec2>{ { 0, 0 }, { 4, 0 }, { 4, 4 }, { 0, 4 } });
	CHECK(hull.triangleCount() == 2);
}

TEST_CASE("Geometry2D.ConvexHull.collinear_products")
{
	// With a fused multiply-subtract, two equal products can leave a nonzero residual.
	const Vec2 v{ 2991312382.0, 3062119789.0 };
	const Array<Vec2> points{ v * 2, Vec2{ 0, 0 }, v, v * 3 };
	CHECK(Geometry2D::ConvexHull(std::span<const Vec2>{ points }).isEmpty());
}

TEST_CASE("Polygon.area_and_centroid.concave_with_holes")
{
	const Array<Vec2> outer{ { 0, 0 }, { 12, 0 }, { 12, 4 }, { 8, 4 }, { 8, 12 }, { 0, 12 } };
	const Array<Array<Vec2>> holes{
		{ { 1, 1 }, { 1, 3 }, { 3, 3 }, { 3, 1 } },
		{ { 1, 7 }, { 1, 10 }, { 4, 10 }, { 4, 7 } },
	};
	// A 12 x 12 square minus the lower-right notch and two rectangular holes.
	const double expectedArea = (144.0 - 32.0 - 4.0 - 9.0);
	const Vec2 expectedCentroid = (Vec2{ 6, 6 } * 144.0 - Vec2{ 10, 8 } * 32.0
		- Vec2{ 2, 2 } * 4.0 - Vec2{ 2.5, 8.5 } * 9.0) / expectedArea;

	for (size_t first = 0; first < outer.size(); ++first)
	{
		CAPTURE(first);
		auto shiftedOuter = outer;
		std::rotate(shiftedOuter.begin(), (shiftedOuter.begin() + first), shiftedOuter.end());
		auto shiftedHoles = holes;
		for (auto& hole : shiftedHoles)
		{
			std::rotate(hole.begin(), (hole.begin() + first % hole.size()), hole.end());
		}
		if (first % 2)
		{
			std::reverse(shiftedHoles.begin(), shiftedHoles.end());
		}

		const Polygon polygon{ shiftedOuter, shiftedHoles };
		CheckPolygonRings(polygon, 2);
		CHECK(polygon.area() == expectedArea);
		const auto centroid = polygon.centroid();
		REQUIRE(centroid);
		CHECK(centroid->distanceFrom(expectedCentroid) <= 1.0e-12);

		for (const Vec2 scale : { Vec2{ 2, 3 }, Vec2{ -2, 3 }, Vec2{ 2, -3 }, Vec2{ -2, -3 } })
		{
			const Polygon scaled = polygon.scaledFromOrigin(scale);
			CHECK(scaled.area() == (expectedArea * 6.0));
			const auto scaledCentroid = scaled.centroid();
			REQUIRE(scaledCentroid);
			CHECK(scaledCentroid->distanceFrom(expectedCentroid * scale) <= 1.0e-12);
		}

		const Polygon rotated = polygon.rotated(0.37);
		CHECK(Abs(rotated.area() - expectedArea) <= 1.0e-12);
		const auto rotatedCentroid = rotated.centroid();
		REQUIRE(rotatedCentroid);
		CHECK(rotatedCentroid->distanceFrom(expectedCentroid.rotated(0.37)) <= 1.0e-12);
	}
}

TEST_CASE("Polygon.area_and_centroid.translation")
{
	const Polygon polygon{
		Array<Vec2>{ { 0, 0 }, { 4, 0 }, { 4, 4 }, { 0, 4 } },
		Array<Array<Vec2>>{ { { 1, 1 }, { 1, 2 }, { 2, 2 }, { 2, 1 } } }
	};
	const double expectedArea = 15.0;
	const Vec2 expectedCentroid{ (30.5 / 15.0), (30.5 / 15.0) };

	for (const Vec2 offset : { Vec2{ 0, 0 }, Vec2{ 134217728, -134217728 } })
	{
		const Polygon moved = polygon.movedBy(offset);
		const Polygon rebuilt{ moved.outer(), moved.inners() };
		const Polygon roundTrip = moved.movedBy(-offset);
		for (const Polygon* result : { &moved, &rebuilt, &roundTrip })
		{
			CHECK(result->area() == expectedArea);
			const auto centroid = result->centroid();
			REQUIRE(centroid);
			const Vec2 expected = (expectedCentroid + ((result == &roundTrip) ? Vec2{ 0, 0 } : offset));
			CHECK(centroid->distanceFrom(expected) <= 1.0e-12);
		}
	}
}

TEST_CASE("Polygon.area_and_centroid.small_hole")
{
	constexpr double side = 0x1p-13;
	const Vec2 holeCenter{ 0.25, 0.75 };
	const Polygon polygon{
		Array<Vec2>{ { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } },
		Array<Array<Vec2>>{ {
			holeCenter + Vec2{ (-side * 0.5), (-side * 0.5) },
			holeCenter + Vec2{ (-side * 0.5), ( side * 0.5) },
			holeCenter + Vec2{ ( side * 0.5), ( side * 0.5) },
			holeCenter + Vec2{ ( side * 0.5), (-side * 0.5) },
		} }
	};
	const double expectedArea = (1.0 - side * side);
	const Vec2 expectedCentroid = ((Vec2{ 0.5, 0.5 } - holeCenter * (side * side)) / expectedArea);
	for (const Vec2 offset : { Vec2{ 0, 0 }, Vec2{ 1048576, 1048576 } })
	{
		const Polygon moved = polygon.movedBy(offset);
		REQUIRE(moved);
		CHECK(moved.area() == expectedArea);
		const auto centroid = moved.centroid();
		REQUIRE(centroid);
		CHECK(centroid->distanceFrom(expectedCentroid + offset) <= 1.0e-12);
	}
}

TEST_CASE("Polygon.area_and_centroid.empty_and_collapsed")
{
	CHECK(Polygon{}.area() == 0.0);
	CHECK(not Polygon{}.centroid());
	const Polygon polygon = MakePolygonWithHole();
	for (const Vec2 scale : { Vec2{ 0, 0 }, Vec2{ 0, 1 }, Vec2{ 1, 0 } })
	{
		const Polygon collapsed = polygon.scaledFromOrigin(scale);
		CHECK(collapsed.area() == 0.0);
		CHECK(not collapsed.centroid());
	}
}

TEST_CASE("Polygon.area_and_centroid.supplied_mesh")
{
	const Vec2 offset{ 134217728, 134217728 };
	const Array<Vec2> outer{ offset, (offset + Vec2{ 4, 0 }), (offset + Vec2{ 4, 2 }), (offset + Vec2{ 0, 2 }) };
	const Array<Float2> vertices(outer.begin(), outer.end());
	for (const Array<TriangleIndex>& indices : {
		Array<TriangleIndex>{ { 0, 1, 2 }, { 0, 2, 3 } },
		Array<TriangleIndex>{ { 0, 1, 3 }, { 1, 2, 3 } } })
	{
		const Polygon polygon{ outer, Array<Array<Vec2>>{}, vertices, indices, RectF{ offset, 4, 2 } };
		REQUIRE(polygon);
		CHECK(polygon.area() == 8.0);
		REQUIRE(polygon.centroid());
		CHECK(*polygon.centroid() == (offset + Vec2{ 2, 1 }));
	}
}

TEST_CASE("Polygon.simplified.preserves_small_holes")
{
	const Array<Vec2> outer{ { 0, 0 }, { 50, 0 }, { 100, 0 }, { 100, 50 }, { 100, 100 }, { 50, 100 }, { 0, 100 }, { 0, 50 } };
	const Array<Array<Vec2>> holes{
		{ { 10, 10 }, { 10, 10.5 }, { 10, 11 }, { 10.5, 11 }, { 11, 11 }, { 11, 10.5 }, { 11, 10 }, { 10.5, 10 } },
		{ { 30, 30 }, { 30, 40 }, { 30, 50 }, { 40, 50 }, { 50, 50 }, { 50, 40 }, { 50, 30 }, { 40, 30 } }
	};
	const Polygon source{ outer, holes };
	REQUIRE(source);
	const Polygon result = source.simplified(5.0);
	REQUIRE(result.holeCount() == 2);
	CheckPolygonRings(result, 2);
	CHECK(result.outer().size() < outer.size());
	CHECK(result.inners()[0] == holes[0]);
	CHECK(result.inners()[1].size() < holes[1].size());
	CHECK_FALSE(result.contains(Vec2{ 10.5, 10.5 }));
	CHECK_FALSE(result.contains(Vec2{ 40, 40 }));
	CHECK(source.outer() == outer);
	CHECK(source.inners() == holes);
}

TEST_CASE("Polygon.simplified.hole_near_outer_boundary")
{
	const Polygon source{
		Array<Vec2>{ { 0, 0 }, { 20, 0 }, { 20, 6 }, { 26, 6 }, { 26, 14 }, { 20, 14 }, { 20, 20 }, { 0, 20 } },
		Array<Array<Vec2>>{ { { 21, 8 }, { 21, 12 }, { 24, 12 }, { 24, 8 } } }
	};
	REQUIRE(source);
	for (const double distance : { 0.5, 2.0, 4.0, 8.0, 16.0, 64.0 })
	{
		CAPTURE(distance);
		const Polygon result = source.simplified(distance);
		REQUIRE(result.holeCount() == 1);
		CheckPolygonRings(result, 1);
		CHECK(result.outer().size() <= source.outer().size());
		CHECK(result.inners()[0].size() <= source.inners()[0].size());
	}
}

TEST_CASE("Polygon.simplified.neighboring_holes")
{
	const Array<Vec2> outer{ { 0, 0 }, { 20, 0 }, { 40, 0 }, { 40, 20 }, { 40, 40 }, { 20, 40 }, { 0, 40 }, { 0, 20 } };
	const Array<Vec2> cShape{ { 4, 4 }, { 28, 4 }, { 28, 8 }, { 8, 8 }, { 8, 24 }, { 28, 24 }, { 28, 28 }, { 4, 28 } };
	const Polygon source{ outer, Array<Array<Vec2>>{ cShape.reversed(), { { 16, 12 }, { 16, 18 }, { 20, 18 }, { 20, 12 } } } };
	REQUIRE(source);
	for (const double distance : { 0.5, 2.0, 4.0, 8.0, 16.0, 64.0 })
	{
		CAPTURE(distance);
		CheckPolygonRings(source.simplified(distance), 2);
	}
}

TEST_CASE("Polygon.simplified.rejects_conflicting_ring_only")
{
	const Array<Vec2> outer{ { 0, 0 }, { 20, 0 }, { 40, 0 }, { 40, 20 }, { 40, 40 }, { 20, 40 }, { 0, 40 }, { 0, 20 } };
	const Array<Vec2> cShape{ { 4, 4 }, { 28, 4 }, { 28, 8 }, { 8, 8 }, { 8, 24 }, { 28, 24 }, { 28, 28 }, { 4, 28 } };
	const Array<Array<Vec2>> holes{ cShape.reversed(), { { 16, 12 }, { 16, 18 }, { 20, 18 }, { 20, 12 } } };
	const Polygon source{ outer, holes };
	REQUIRE(source);
	const auto unsafeHole = LineString{ holes[0] }.simplified(16.0, CloseRing::Yes).asArray();
	REQUIRE(unsafeHole.size() >= 3);
	REQUIRE(Polygon::Validate(outer, { unsafeHole, holes[1] }) != PolygonFailureType::Ok);

	const Polygon result = source.simplified(16.0);
	CheckPolygonRings(result, 2);
	CHECK(result.outer().size() < source.outer().size());
	CHECK(result.inners() == source.inners());
}

TEST_CASE("Polygon.simplified.rejects_self_intersection")
{
	const Polygon source{ Array<Vec2>{
		{ 24, 10 }, { 17, 13 }, { 17, 11 }, { 2, 20 }, { 2, 23 }, { 1, 19 }, { 1, 11 }, { 10, 8 },
		{ 26, 4 }, { 25, 15 }, { 17, 18 }, { 20, 17 }, { 15, 21 }, { 21, 21 }, { 6, 26 }, { 4, 26 }
	} };
	REQUIRE(source);
	const LineString unsafe = LineString{ source.outer() }.simplified(10.0, CloseRing::Yes);
	REQUIRE(Polygon::Validate(unsafe.asArray()) == PolygonFailureType::SelfIntersections);
	const Polygon result = source.simplified(10.0);
	CheckPolygonRings(result, 0);
	CHECK(result.outer() == source.outer());
	CheckTriangleIndices(result, source);
}

TEST_CASE("Polygon.simplified.unchanged_preserves_mesh")
{
	CHECK(Polygon{}.simplified(10.0).isEmpty());
	const Polygon donut = MakePolygonWithHole();
	Array<TriangleIndex> indices = donut.indices();
	std::rotate(indices.begin(), indices.begin() + 1, indices.end());
	const Polygon source{ donut.outer(), donut.inners(), donut.vertices(), indices, donut.boundingRect() };
	for (const double distance : { -1.0, 0.0, 100.0 })
	{
		CAPTURE(distance);
		const Polygon result = source.simplified(distance);
		CheckPolygonRings(result, 1);
		CHECK(result.outer() == source.outer());
		CHECK(result.inners() == source.inners());
		CHECK(result.vertices() == source.vertices());
		CheckTriangleIndices(result, source);
	}
	const MultiPolygon multi{ Polygon{}, source };
	const MultiPolygon result = multi.simplified(100.0);
	REQUIRE(result.size() == 2);
	CHECK(result[0].isEmpty());
	CheckPolygonRings(result[1], 1);
}

TEST_CASE("Polygon.simplified.many_holes_and_error_bound")
{
	const Array<Vec2> outer{ { 0, 0 }, { 50, 0 }, { 100, 0 }, { 100, 50 }, { 100, 100 }, { 50, 100 }, { 0, 100 }, { 0, 50 } };
	Array<Array<Vec2>> holes;
	for (int32 y = 0; y < 6; ++y)
	{
		for (int32 x = 0; x < 6; ++x)
		{
			const Vec2 center{ (10.0 + x * 16), (10.0 + y * 16) };
			Array<Vec2> ring;
			for (int32 i = 0; i < 16; ++i)
			{
				const double angle = (-Math::TwoPi * i / 16.0);
				const double radius = ((i % 2) ? 3.0 : 4.0);
				ring.push_back(center + Vec2{ std::cos(angle), std::sin(angle) } * radius);
			}
			holes.push_back(std::move(ring));
		}
	}
	const Polygon original{ outer, holes };
	REQUIRE(original);
	for (const Vec2 offset : { Vec2{ 0, 0 }, Vec2{ 134217728, -134217728 } })
	{
		const Polygon source = original.movedBy(offset);
		REQUIRE(Polygon::Validate(source.outer(), source.inners()) == PolygonFailureType::Ok);
		for (const double distance : { 0.25, 1.0, 3.0, 10.0 })
		{
			CAPTURE(offset, distance);
			const Polygon result = source.simplified(distance);
			CheckPolygonRings(result, holes.size());
			auto CheckError = [distance](const Array<Vec2>& before, const Array<Vec2>& after)
			{
				REQUIRE(after.size() <= before.size());
				REQUIRE(after.front() == before.front());
				size_t begin = 0;
				for (size_t i = 1; i <= after.size(); ++i)
				{
					size_t end = before.size();
					const Vec2 next = after[i % after.size()];
					if (i < after.size())
					{
						end = (begin + 1);
						while ((end < before.size()) && (before[end] != next))
						{
							++end;
						}
						REQUIRE(end < before.size());
					}
					const Line relative{ Vec2{ 0, 0 }, (next - before[begin]) };
					for (size_t j = (begin + 1); j < end; ++j)
					{
						CHECK(relative.distanceFrom(before[j] - before[begin]) <= (distance + 1e-12));
					}
					begin = end;
				}
			};
			CheckError(source.outer(), result.outer());
			REQUIRE(result.holeCount() == source.holeCount());
			for (size_t i = 0; i < source.holeCount(); ++i)
			{
				CheckError(source.inners()[i], result.inners()[i]);
			}
			const Polygon again = source.simplified(distance);
			CHECK(again.outer() == result.outer());
			CHECK(again.inners() == result.inners());
		}
	}
}
