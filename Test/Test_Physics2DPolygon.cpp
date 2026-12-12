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
	Polygon MakeFrame()
	{
		return Polygon{
			{ { -0.5, -0.5 }, { 0.5, -0.5 }, { 0.5, 0.5 }, { -0.5, 0.5 } },
			Array<Array<Vec2>>{ { { -0.25, -0.25 }, { -0.25, 0.25 }, { 0.25, 0.25 }, { 0.25, -0.25 } } }
		};
	}
}

TEST_CASE("Physics2DPolygon.regular_octagon_and_thin_ears")
{
	for (const int32 n : { 8, 64 })
	{
		CAPTURE(n);
		const double step = (Math::TwoPi / n);
		Array<Vec2> points;
		for (int32 i = 0; i < n; ++i)
		{
			const double angle = ((i + 0.5) * step);
			points.emplace_back(0.5 * std::cos(angle), 0.5 * std::sin(angle));
		}

		const auto prepared = P2PreparedShape::Prepare(Polygon{ points });
		REQUIRE(prepared);
		CHECK(prepared->numIslands() == 1);
		if (n == 8)
		{
			CHECK(prepared->numChildren() == 1);
		}
		else
		{
			CHECK(prepared->numChildren() > 1);
		}
		P2World world;
		const auto body = world.createBody({ .type = P2Dynamic }, *prepared);
		const double area = (0.125 * n * std::sin(step));
		CHECK(body.getMass() == Test::Approx(area));
		CHECK(body.getInertia() == Test::Approx(area * (2 + std::cos(step)) / 24));
		CHECK(body.getLocalCenter().length() < 1e-6);
		for (const Vec2 point : points)
		{
			CHECK_FALSE(world.overlapShape(Circle{ (point * 0.98), 0.005 }).isEmpty());
		}
	}
}

TEST_CASE("Physics2DPolygon.star_preserves_tips_and_valleys")
{
	constexpr int32 n = 64;
	constexpr double step = (Math::TwoPi / n);
	Array<Vec2> points;
	for (int32 i = 0; i < n; ++i)
	{
		const double radius = ((i % 2 == 0) ? 0.5 : 0.75);
		points.emplace_back(radius * std::cos(i * step), radius * std::sin(i * step));
	}
	const Polygon star{ points };
	const double area = (n * 0.5 * 0.75 * std::sin(step) / 2);
	CHECK(star.area() == Test::Approx(area));
	const auto prepared = P2PreparedShape::Prepare(star);
	REQUIRE(prepared);
	P2World world;
	const auto body = world.createBody({ .type = P2Dynamic }, *prepared, { .density = 2 });
	CHECK(body.getMass() == Test::Approx(2 * area));
	CHECK(body.getLocalCenter().length() < 1e-6);
	CHECK(world.overlapShape(Circle{ 0.65, 0, 0.005 }).isEmpty());
	CHECK_FALSE(world.overlapShape(Circle{ (points[1] * 0.9), 0.005 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.concave_offset_and_initial_velocity")
{
	const Polygon polygon{ { 0, 0 }, { 2, 0 }, { 2, 1 }, { 1, 1 }, { 1, 2 }, { 0, 2 } };
	P2World world;
	const auto body = world.createBody({ .type = P2Dynamic, .pos = { 2, 3 }, .angle = 90_deg,
		.velocity = { 3, 4 }, .angularVelocity = 2 }, polygon, { .density = 2 });
	CHECK(body.shape().numChildren() >= 2);
	CHECK(body.shape().numChildren() < polygon.triangleCount());
	CHECK(body.getMass() == Test::Approx(6));
	CHECK(body.getInertia() == Test::Approx(11.0 / 3));
	CHECK(body.getLocalCenter().distanceFrom(Vec2{ 5.0 / 6, 5.0 / 6 }) < 1e-5);
	CHECK(body.getWorldCenter().distanceFrom(Vec2{ 2 - 5.0 / 6, 3 + 5.0 / 6 }) < 1e-5);
	CHECK(body.getVelocity() == Vec2(3, 4));
	CHECK(world.overlapShape(Circle{ 0.5, 4.5, 0.1 }).isEmpty());
	CHECK_FALSE(world.overlapShape(Circle{ 1.5, 4.5, 0.1 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.world_coordinates_rotate_about_area_centroid")
{
	const Polygon frame{
		{ { 0, 0 }, { 5, 0 }, { 5, 4 }, { 0, 4 } },
		Array<Array<Vec2>>{ { { 2, 1 }, { 2, 3 }, { 4, 3 }, { 4, 1 } } }
	};
	const Vec2 center{ (20 * 2.5 - 4 * 3) / 16, 2 };
	P2World world;
	CHECK(world.createStatic(frame).getPos() == center);
	CHECK(world.createKinematic(frame).getPos() == center);
	auto body = world.createDynamic(frame);
	CHECK(body.getPos() == center);
	CHECK(body.getLocalCenter().length() < 1e-6);
	CHECK(body.getMass() == Test::Approx(16));
	CHECK(world.overlapShape(Circle{ 3.75, 2, 0.05 }).isEmpty());
	body.setTransform(body.getPos(), 90_deg);
	CHECK_FALSE(world.overlapShape(Circle{ 3.75, 2, 0.05 }).isEmpty());
	CHECK(world.overlapShape(Circle{ 1.625, 2, 0.05 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.world_coordinates_weight_islands_before_rounding")
{
	const Vec2 offset{ 65536, 65536 };
	const MultiPolygon islands{
		RectF{ -3, -0.55, 2, 1.1 }.asPolygon().movedBy(offset),
		RectF{ 0.5, -0.55, 1, 1.1 }.asPolygon().movedBy(offset)
	};
	const Vec2 center = (offset + Vec2{ -1, 0 });
	P2World world;
	CHECK(world.createStatic(islands).getPos() == center);
	CHECK(world.createKinematic(islands).getPos() == center);
	const auto body = world.createDynamic(islands, { .density = 2 });
	CHECK(body.getPos() == center);
	CHECK(body.getLocalCenter().length() < 1e-6);
	CHECK(body.getMass() == Test::Approx(6.6));
}

TEST_CASE("Physics2DPolygon.reordered_mesh_and_shared_preparation")
{
	const Polygon frame = MakeFrame();
	auto indices = frame.indices();
	const auto last = static_cast<TriangleIndex::value_type>(frame.vertices().size() - 1);
	for (auto& t : indices)
	{
		t = { static_cast<TriangleIndex::value_type>(last - t.i0),
			static_cast<TriangleIndex::value_type>(last - t.i1),
			static_cast<TriangleIndex::value_type>(last - t.i2) };
	}
	Polygon source{ frame.outer(), frame.inners(), frame.vertices().reversed(), indices, frame.boundingRect() };
	const auto prepared = P2PreparedShape::Prepare(source);
	REQUIRE(prepared);
	source.clear();
	const P2PreparedShape copy = *prepared;
	CHECK(copy.numChildren() < frame.triangleCount());
	P2World first, second;
	const auto a = first.createBody({ .type = P2Dynamic }, *prepared);
	const auto b = second.createBody({ .type = P2Dynamic }, copy, { .density = 2 });
	CHECK(a.getMass() == Test::Approx(0.75));
	CHECK(a.getInertia() == Test::Approx(5.0 / 32));
	CHECK(first.overlapShape(Circle{ 0, 0, 0.1 }).isEmpty());
	CHECK_FALSE(first.overlapShape(Circle{ 0.375, 0, 0.05 }).isEmpty());
	a.shape().setDensity(3);
	CHECK(a.getMass() == Test::Approx(2.25));
	CHECK(b.getMass() == Test::Approx(1.5));
	CHECK_THROWS_AS(a.shape().setDensity(0), Error);
	CHECK(a.shape().getDensity() == 3);
	CHECK(a.getMass() == Test::Approx(2.25));

	// A separate island may fit inside the hole even though its bounds overlap the frame.
	const auto nested = P2PreparedShape::Prepare(MultiPolygon{ frame, RectF{ -0.1, -0.1, 0.2, 0.2 }.asPolygon() });
	REQUIRE(nested);
	REQUIRE(nested->numChildren() == (copy.numChildren() + 1));
	CHECK(nested->islandIndex(copy.numChildren() - 1) == 0);
	CHECK(nested->islandIndex(copy.numChildren()) == 1);
}

TEST_CASE("Physics2DPolygon.islands_and_compound_mass")
{
	const MultiPolygon islands{ RectF{ -2.5, -0.5, 1, 1 }.asPolygon(), RectF{ 1.5, -0.5, 1, 1 }.asPolygon() };
	const auto prepared = P2PreparedShape::Prepare(islands);
	REQUIRE(prepared);
	CHECK(prepared->numIslands() == 2);
	REQUIRE(prepared->numChildren() == 2);
	CHECK(prepared->islandIndex(0) == 0);
	CHECK(prepared->islandIndex(1) == 1);
	CHECK_THROWS_AS((void)prepared->islandIndex(2), Error);

	P2World world;
	auto body = world.createBody({ .type = P2Dynamic }, RectF{ -0.5, 1.5, 1, 1 }, { .density = 2 });
	const auto id = body.addShape(islands);
	auto shape = body.shape(id);
	CHECK(shape.numChildren() == 2);
	CHECK(body.getMass() == Test::Approx(4));
	CHECK(body.getLocalCenter() == Vec2(0, 1));
	CHECK(body.getInertia() == Test::Approx(38.0 / 3));
	CHECK(world.overlapShape(Circle{ 0, 0, 0.25 }).isEmpty());
	shape.setDensity(3);
	CHECK(body.getMass() == Test::Approx(8));
	CHECK(body.getLocalCenter() == Vec2(0, 0.5));
	CHECK(body.getInertia() == Test::Approx(94.0 / 3));
	CHECK_THROWS_AS(shape.setDensity(-1), Error);
	CHECK(shape.getDensity() == 3);
	shape.setDensity(0);
	CHECK(body.getMass() == Test::Approx(2));
	CHECK(body.getLocalCenter() == Vec2(0, 2));
	CHECK(body.getInertia() == Test::Approx(1.0 / 3));
	CHECK_FALSE(world.overlapShape(Circle{ 2, 0, 0.1 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.glyph_holes")
{
	const Font font{ 40 };
	REQUIRE(font);
	auto glyph = font.generatePolygonGlyph(U'田');
	auto& polygons = glyph.polygons.scaleFromOrigin(0.05);
	REQUIRE(polygons.size() == 1);
	REQUIRE(polygons.front().holeCount() == 4);
	const Vec2 origin = polygons.boundingRect().center();
	const auto prepared = P2PreparedShape::Prepare(polygons, origin);
	REQUIRE(prepared);
	P2World world;
	const auto body = world.createBody({ .type = P2Dynamic }, *prepared);
	CHECK(body.getMass() == Test::Approx(polygons.area()));
	REQUIRE(polygons.centroid());
	CHECK(body.getLocalCenter().distanceFrom(*polygons.centroid() - origin) < 1e-5);
	for (const auto& hole : polygons.front().inners())
	{
		const Vec2 center = (Geometry2D::BoundingRect(hole).center() - origin);
		CHECK(world.overlapShape(Circle{ center, 0.01 }).isEmpty());
	}
}

TEST_CASE("Physics2DPolygon.clean_contours_and_reject_invalid_rings")
{
	const Polygon redundant{ { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 2, 1 }, { 0, 1 }, { 0, 0 } },
		Array<TriangleIndex>{}, RectF{ 0, 0, 2, 1 }, SkipValidation::Yes };
	const auto cleaned = P2PreparedShape::Prepare(redundant);
	REQUIRE(cleaned);
	CHECK(cleaned->numChildren() == 1);

	const auto empty = P2PreparedShape::Prepare(Polygon{});
	REQUIRE_FALSE(empty);
	CHECK(empty.error().code == P2ErrorCode::Empty);
	const Polygon crossing{ { { 0, 0 }, { 1, 1 }, { 0, 1 }, { 1, 0 } },
		Array<TriangleIndex>{}, RectF{ 0, 0, 1, 1 }, SkipValidation::Yes };
	const auto crossed = P2PreparedShape::Prepare(crossing);
	REQUIRE_FALSE(crossed);
	CHECK(crossed.error().code == P2ErrorCode::InvalidPolygon);

	// Every turn of the pentagram is clockwise, but its edges cross.
	const Polygon pentagram{ { { 0, -10 }, { 6, 8 }, { -10, -3 }, { 10, -3 }, { -6, 8 } },
		Array<TriangleIndex>{}, RectF{ -10, -10, 20, 18 }, SkipValidation::Yes };
	const auto star = P2PreparedShape::Prepare(pentagram);
	REQUIRE_FALSE(star);
	CHECK(star.error().code == P2ErrorCode::InvalidPolygon);
	CHECK(star.error().ring == 0);

	const Polygon outside{ MakeFrame().outer(), Array<Array<Vec2>>{ { { 1, 1 }, { 1, 2 }, { 2, 2 }, { 2, 1 } } },
		{}, {}, RectF{ -0.5, -0.5, 1, 1 }, SkipValidation::Yes };
	const auto badHole = P2PreparedShape::Prepare(outside);
	REQUIRE_FALSE(badHole);
	CHECK(badHole.error().code == P2ErrorCode::InvalidHole);
	CHECK(badHole.error().ring == 1);

	const Polygon emptyHole{ MakeFrame().outer(), Array<Array<Vec2>>{ {} },
		{}, {}, RectF{ -0.5, -0.5, 1, 1 }, SkipValidation::Yes };
	P2World world;
	CHECK_THROWS_AS((void)world.createDynamic(emptyHole), Error);
	CHECK_THROWS_AS((void)world.createStatic(MultiPolygon{ emptyHole }), Error);
	CHECK(world.numBodies() == 0);
}

TEST_CASE("Physics2DPolygon.failed_island_keeps_world_and_body_unchanged")
{
	const Polygon unit = RectF{ 1, 0, 1, 1 }.asPolygon();
	const auto overlap = P2PreparedShape::Prepare(MultiPolygon{ unit, unit.movedBy(0.5, 0) });
	REQUIRE_FALSE(overlap);
	CHECK(overlap.error().code == P2ErrorCode::OverlappingIslands);
	const MultiPolygon invalid{ unit, Polygon{ { 3, 0 }, { 4, 0 }, { 3.5, 0.005 } } };
	const auto failed = P2PreparedShape::Prepare(invalid);
	REQUIRE_FALSE(failed);
	CHECK(failed.error().code == P2ErrorCode::Unrepresentable);
	CHECK(failed.error().island == 1);
	CHECK(failed.error().ring == 0);
	CHECK(failed.error().vertex);
	CHECK_FALSE(failed.error().message().isEmpty());

	P2World world;
	auto body = world.createDynamic(RectF{ -0.5, -0.5, 1, 1 });
	const auto original = body.shape();
	CHECK_THROWS_AS((void)world.createStatic(Polygon{}), Error);
	CHECK_THROWS_AS((void)world.createDynamic(invalid), Error);
	CHECK_THROWS_AS((void)world.createBody({ .type = P2Dynamic }, invalid), Error);
	CHECK_THROWS_AS(body.addShape(invalid), Error);
	CHECK(world.numBodies() == 1);
	CHECK(original.isValid());
	CHECK(body.shape().id() == original.id());
	CHECK(body.getMass() == 1);
	CHECK(body.getLocalCenter() == Vec2(0, 0));
	CHECK(world.overlapShape(Circle{ 1.5, 0.5, 0.1 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.rounding_can_make_disjoint_islands_overlap")
{
	const Polygon a{ { 0, 0.06 }, { 2, 2.06 }, { 0, 2 } };
	const Polygon b{ { 0.06, -1 }, { 2.06, -1 }, { 1.06, 1.08 } };
	const Vec2 offset{ 1048576, 1048576 };
	const MultiPolygon islands{ a.movedBy(offset), b.movedBy(offset) };
	const auto far = P2PreparedShape::Prepare(islands);
	REQUIRE_FALSE(far);
	CHECK(far.error().code == P2ErrorCode::PrecisionLoss);
	CHECK(far.error().island == 1);
	CHECK(P2PreparedShape::Prepare(islands, offset));
}

TEST_CASE("Physics2DPolygon.rebase_before_float_conversion_and_draw_only_contours")
{
	const Vec2 offset{ 134217728, 134217728 };
	const Polygon far = MakeFrame().scaledFromOrigin(2, 1).movedBy(offset);
	const auto collapsed = P2PreparedShape::Prepare(far);
	REQUIRE_FALSE(collapsed);
	CHECK(collapsed.error().code == P2ErrorCode::PrecisionLoss);
	const auto prepared = P2PreparedShape::Prepare(far, offset);
	REQUIRE(prepared);
	P2World world;
	const auto body = world.createBody({ .type = P2Dynamic, .pos = { 0.25, 0 }, .angle = 90_deg }, *prepared);
	CHECK(body.getMass() == Test::Approx(1.5));

	const RenderTexture texture{ Size{ 96, 96 }, Palette::Black };
	const BasicCamera2D camera{ { 0, 0 }, 32 };
	{
		const ScopedRenderTarget2D target{ texture };
		const ScopedViewport2D viewport{ none };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D transform{ camera.getMat3x2(texture.size()), Transformer2D::Target::SetCamera };
		body.draw(Palette::Red);
		body.drawFrame(0.125, Palette::White);
		Graphics2D::Flush();
	}
	Image image;
	REQUIRE(texture.readAsImage(image));
	CHECK(image[48][56] == Palette::Black);
	CHECK(image[48][64] == Palette::White);
	CHECK(image[48][72] == Palette::White);
	CHECK(image[48][80] == Palette::Black);
	CHECK(image[72][56] == Palette::Red);
	CHECK(image[72][68] == Palette::Red); // Internal edge between the outer and inner corners.
}
