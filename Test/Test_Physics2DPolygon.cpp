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
			{ { -50, -50 }, { 50, -50 }, { 50, 50 }, { -50, 50 } },
			Array<Array<Vec2>>{ { { -25, -25 }, { -25, 25 }, { 25, 25 }, { 25, -25 } } }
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
			points.emplace_back(50 * std::cos(angle), 50 * std::sin(angle));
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
		const double area = (50.0 * 50.0 * n * std::sin(step) / 2);
		const double mass = (area / 10'000);
		CHECK(body.getMass() == Test::Approx(mass));
		CHECK(body.getInertia() == Test::Approx(mass * (50 * 50) * (2 + std::cos(step)) / 6));
		CHECK(body.getLocalCenter().length() < 1e-4);
		for (const Vec2 point : points)
		{
			CHECK_FALSE(world.overlapShape(Circle{ (point * 0.98), 0.5 }).isEmpty());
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
		const double radius = ((i % 2 == 0) ? 50.0 : 75.0);
		points.emplace_back(radius * std::cos(i * step), radius * std::sin(i * step));
	}
	const Polygon star{ points };
	const double area = (n * 50.0 * 75.0 * std::sin(step) / 2);
	CHECK(star.area() == Test::Approx(area));
	const auto prepared = P2PreparedShape::Prepare(star);
	REQUIRE(prepared);
	P2World world;
	const auto body = world.createBody({ .type = P2Dynamic }, *prepared, { .density = 2 });
	CHECK(body.getMass() == Test::Approx(2 * area / 10'000));
	CHECK(body.getLocalCenter().length() < 1e-4);
	CHECK(world.overlapShape(Circle{ 65, 0, 0.5 }).isEmpty());
	CHECK_FALSE(world.overlapShape(Circle{ (points[1] * 0.9), 0.5 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.concave_offset_and_initial_velocity")
{
	const Polygon polygon{ { 0, 0 }, { 200, 0 }, { 200, 100 }, { 100, 100 }, { 100, 200 }, { 0, 200 } };
	P2World world;
	const auto body = world.createBody({ .type = P2Dynamic, .pos = { 200, 300 }, .angle = 90_deg,
		.velocity = { 300, 400 }, .angularVelocity = 2 }, polygon, { .density = 2 });
	CHECK(body.shape().numChildren() >= 2);
	CHECK(body.shape().numChildren() < polygon.triangleCount());
	CHECK(body.getMass() == Test::Approx(6));
	CHECK(body.getInertia() == Test::Approx(110'000.0 / 3));
	CHECK(body.getLocalCenter().distanceFrom(Vec2{ 500.0 / 6, 500.0 / 6 }) < 1e-3);
	CHECK(body.getWorldCenter().distanceFrom(Vec2{ 200 - 500.0 / 6, 300 + 500.0 / 6 }) < 1e-3);
	CHECK(body.getVelocity() == Vec2(300, 400));
	CHECK(world.overlapShape(Circle{ 50, 450, 10 }).isEmpty());
	CHECK_FALSE(world.overlapShape(Circle{ 150, 450, 10 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.world_coordinates_rotate_about_area_centroid")
{
	const Polygon frame{
		{ { 0, 0 }, { 500, 0 }, { 500, 400 }, { 0, 400 } },
		Array<Array<Vec2>>{ { { 200, 100 }, { 200, 300 }, { 400, 300 }, { 400, 100 } } }
	};
	const Vec2 center{ (20 * 250.0 - 4 * 300.0) / 16, 200 };
	P2World world;
	CHECK(world.createStaticPolygon(frame).getPos() == center);
	CHECK(world.createKinematicPolygon(frame).getPos() == center);
	auto body = world.createDynamicPolygon(frame);
	CHECK(body.getPos() == center);
	CHECK(body.getLocalCenter().length() < 1e-4);
	CHECK(body.getMass() == Test::Approx(16));
	CHECK(world.overlapShape(Circle{ 375, 200, 5 }).isEmpty());
	body.setTransform(body.getPos(), 90_deg);
	CHECK_FALSE(world.overlapShape(Circle{ 375, 200, 5 }).isEmpty());
	CHECK(world.overlapShape(Circle{ 162.5, 200, 5 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.world_coordinates_weight_islands_before_rounding")
{
	// A float at 2^23 cm cannot preserve the quarter-centimeter offsets.
	const Vec2 offset{ 8'388'608, 8'388'608 };
	const MultiPolygon islands{
		RectF{ -300, -55.25, 200, 110.5 }.asPolygon().movedBy(offset),
		RectF{ 50, -55.25, 100, 110.5 }.asPolygon().movedBy(offset)
	};
	const Vec2 center = (offset + Vec2{ -100, 0 });
	P2World world;
	CHECK(world.createStaticMultiPolygon(islands).getPos() == center);
	CHECK(world.createKinematicMultiPolygon(islands).getPos() == center);
	const auto body = world.createDynamicMultiPolygon(islands, { .density = 2 });
	CHECK(body.getPos() == center);
	CHECK(body.getLocalCenter().length() < 1e-4);
	CHECK(body.getMass() == Test::Approx(6.63));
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
	CHECK(a.getInertia() == Test::Approx(1562.5));
	CHECK(first.overlapShape(Circle{ 0, 0, 10 }).isEmpty());
	CHECK_FALSE(first.overlapShape(Circle{ 37.5, 0, 5 }).isEmpty());
	a.shape().setDensity(3);
	CHECK(a.getMass() == Test::Approx(2.25));
	CHECK(b.getMass() == Test::Approx(1.5));
	CHECK_THROWS_AS(a.shape().setDensity(0), Error);
	CHECK(a.shape().getDensity() == Test::Approx(3));
	CHECK(a.getMass() == Test::Approx(2.25));

	// A separate island may fit inside the hole even though its bounds overlap the frame.
	const auto nested = P2PreparedShape::Prepare(MultiPolygon{ frame, RectF{ -10, -10, 20, 20 }.asPolygon() });
	REQUIRE(nested);
	REQUIRE(nested->numChildren() == (copy.numChildren() + 1));
	CHECK(nested->islandIndex(copy.numChildren() - 1) == 0);
	CHECK(nested->islandIndex(copy.numChildren()) == 1);
}

TEST_CASE("Physics2DPolygon.islands_and_compound_mass")
{
	const MultiPolygon islands{ RectF{ -250, -50, 100, 100 }.asPolygon(), RectF{ 150, -50, 100, 100 }.asPolygon() };
	const auto prepared = P2PreparedShape::Prepare(islands);
	REQUIRE(prepared);
	CHECK(prepared->numIslands() == 2);
	REQUIRE(prepared->numChildren() == 2);
	CHECK(prepared->islandIndex(0) == 0);
	CHECK(prepared->islandIndex(1) == 1);
	CHECK_THROWS_AS((void)prepared->islandIndex(2), Error);

	P2World world;
	auto body = world.createBody({ .type = P2Dynamic }, RectF{ -50, 150, 100, 100 }, { .density = 2 });
	const auto id = body.addShape(islands);
	auto shape = body.shape(id);
	CHECK(shape.numChildren() == 2);
	CHECK(body.getMass() == Test::Approx(4));
	CHECK(body.getLocalCenter() == Vec2(0, 100));
	CHECK(body.getInertia() == Test::Approx(380'000.0 / 3));
	CHECK(world.overlapShape(Circle{ 0, 0, 25 }).isEmpty());
	shape.setDensity(3);
	CHECK(body.getMass() == Test::Approx(8));
	CHECK(body.getLocalCenter() == Vec2(0, 50));
	CHECK(body.getInertia() == Test::Approx(940'000.0 / 3));
	CHECK_THROWS_AS(shape.setDensity(-1), Error);
	CHECK(shape.getDensity() == Test::Approx(3));
	shape.setDensity(0);
	CHECK(body.getMass() == Test::Approx(2));
	CHECK(body.getLocalCenter() == Vec2(0, 200));
	CHECK(body.getInertia() == Test::Approx(10'000.0 / 3));
	CHECK_FALSE(world.overlapShape(Circle{ 200, 0, 10 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.glyph_holes")
{
	const Font font{ 40 };
	REQUIRE(font);
	auto glyph = font.generatePolygonGlyph(U'田');
	auto& polygons = glyph.polygons.scaleFromOrigin(5);
	REQUIRE(polygons.size() == 1);
	REQUIRE(polygons.front().holeCount() == 4);
	const Vec2 origin = polygons.boundingRect().center();
	const auto prepared = P2PreparedShape::Prepare(polygons, origin);
	REQUIRE(prepared);
	P2World world;
	const auto body = world.createBody({ .type = P2Dynamic }, *prepared);
	CHECK(body.getMass() == Test::Approx(polygons.area() / 10'000));
	REQUIRE(polygons.centroid());
	CHECK(body.getLocalCenter().distanceFrom(*polygons.centroid() - origin) < 1e-3);
	for (const auto& hole : polygons.front().inners())
	{
		const Vec2 center = (Geometry2D::BoundingRect(hole).center() - origin);
		CHECK(world.overlapShape(Circle{ center, 1 }).isEmpty());
	}
}

TEST_CASE("Physics2DPolygon.clean_contours_and_reject_invalid_rings")
{
	const Polygon redundant{ { { 0, 0 }, { 100, 0 }, { 200, 0 }, { 200, 100 }, { 0, 100 }, { 0, 0 } },
		Array<TriangleIndex>{}, RectF{ 0, 0, 200, 100 }, SkipValidation::Yes };
	const auto cleaned = P2PreparedShape::Prepare(redundant);
	REQUIRE(cleaned);
	CHECK(cleaned->numChildren() == 1);

	const auto empty = P2PreparedShape::Prepare(Polygon{});
	REQUIRE_FALSE(empty);
	CHECK(empty.error().code == P2ErrorCode::Empty);
	const Polygon crossing{ { { 0, 0 }, { 100, 100 }, { 0, 100 }, { 100, 0 } },
		Array<TriangleIndex>{}, RectF{ 0, 0, 100, 100 }, SkipValidation::Yes };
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

	const Polygon outside{ MakeFrame().outer(), Array<Array<Vec2>>{ { { 100, 100 }, { 100, 200 }, { 200, 200 }, { 200, 100 } } },
		{}, {}, RectF{ -50, -50, 100, 100 }, SkipValidation::Yes };
	const auto badHole = P2PreparedShape::Prepare(outside);
	REQUIRE_FALSE(badHole);
	CHECK(badHole.error().code == P2ErrorCode::InvalidHole);
	CHECK(badHole.error().ring == 1);

	const Polygon emptyHole{ MakeFrame().outer(), Array<Array<Vec2>>{ {} },
		{}, {}, RectF{ -50, -50, 100, 100 }, SkipValidation::Yes };
	P2World world;
	CHECK_THROWS_AS((void)world.createDynamicPolygon(emptyHole), Error);
	CHECK_THROWS_AS((void)world.createStaticMultiPolygon(MultiPolygon{ emptyHole }), Error);
	CHECK(world.numBodies() == 0);
}

TEST_CASE("Physics2DPolygon.vertex_limit_after_cleanup")
{
	// A zigzag edge keeps all 65,529 outer vertices after cleanup.
	Array<Vec2> outer;
	for (int32 x = 0; x <= 65526; ++x)
	{
		outer.emplace_back(x, x % 2);
	}
	outer.emplace_back(65526, 100);
	outer.emplace_back(0, 100);
	const RectF bounds{ 0, 0, 65526, 100 };
	Array<Array<Vec2>> holes{
		{ { 10, 10 }, { 10, 20 }, { 20, 10 } },
		{ { 30, 10 }, { 30, 20 }, { 40, 20 }, { 40, 10 } },
	};

	// Supply the mesh explicitly so Polygon retains all 65,536 contour vertices.
	const auto over = P2PreparedShape::Prepare(Polygon{ outer, holes, {}, {}, bounds, SkipValidation::Yes });
	REQUIRE_FALSE(over);
	CHECK(over.error().code == P2ErrorCode::TooManyVertices);
	CHECK(over.error().ring == 2);

	// Dropping the closing point leaves exactly 65,535 vertices. Validation now finds the outside hole.
	holes.back() = { { 30, 110 }, { 30, 120 }, { 40, 110 }, { 30, 110 } };
	const auto atLimit = P2PreparedShape::Prepare(Polygon{ outer, holes, {}, {}, bounds, SkipValidation::Yes });
	REQUIRE_FALSE(atLimit);
	CHECK(atLimit.error().code == P2ErrorCode::InvalidHole);
	CHECK(atLimit.error().ring == 2);
}

TEST_CASE("Physics2DPolygon.failed_island_keeps_world_and_body_unchanged")
{
	const Polygon unit = RectF{ 100, 0, 100, 100 }.asPolygon();
	const auto overlap = P2PreparedShape::Prepare(MultiPolygon{ unit, unit.movedBy(50, 0) });
	REQUIRE_FALSE(overlap);
	CHECK(overlap.error().code == P2ErrorCode::OverlappingIslands);
	const MultiPolygon invalid{ unit, Polygon{ { 300, 0 }, { 400, 0 }, { 350, 0.5 } } };
	const auto failed = P2PreparedShape::Prepare(invalid);
	REQUIRE_FALSE(failed);
	CHECK(failed.error().code == P2ErrorCode::Unrepresentable);
	CHECK(failed.error().island == 1);
	CHECK(failed.error().ring == 0);
	CHECK(failed.error().vertex);
	CHECK_FALSE(failed.error().message().isEmpty());

	P2World world;
	auto body = world.createDynamicRect(RectF{ -50, -50, 100, 100 });
	const auto original = body.shape();
	CHECK_THROWS_AS((void)world.createStaticPolygon(Polygon{}), Error);
	CHECK_THROWS_AS((void)world.createDynamicMultiPolygon(invalid), Error);
	CHECK_THROWS_AS((void)world.createBody({ .type = P2Dynamic }, invalid), Error);
	CHECK_THROWS_AS(body.addShape(invalid), Error);
	CHECK(world.numBodies() == 1);
	CHECK(original.isValid());
	CHECK(body.shape().id() == original.id());
	CHECK(body.getMass() == Test::Approx(1));
	CHECK(body.getLocalCenter() == Vec2(0, 0));
	CHECK(world.overlapShape(Circle{ 150, 50, 10 }).isEmpty());
}

TEST_CASE("Physics2DPolygon.rounding_can_make_disjoint_islands_overlap")
{
	const Polygon a{ { 0, 6 }, { 256, 262 }, { 0, 256 } };
	const Polygon b{ { 6, -128 }, { 262, -128 }, { 134, 138 } };
	// With 16 cm spacing the tip at (134, 138) rounds to (128, 144).
	const Vec2 offset{ 134'217'728, 134'217'728 };
	const MultiPolygon islands{ a.movedBy(offset), b.movedBy(offset) };
	const auto far = P2PreparedShape::Prepare(islands);
	REQUIRE_FALSE(far);
	CHECK(far.error().code == P2ErrorCode::PrecisionLoss);
	CHECK(far.error().island == 1);
	CHECK(P2PreparedShape::Prepare(islands, offset));
}

TEST_CASE("Physics2DPolygon.rebase_before_float_conversion_and_draw_only_contours")
{
	const Vec2 offset{ 17'179'869'184.0, 17'179'869'184.0 };
	const Polygon far = MakeFrame().scaledFromOrigin(2, 1).movedBy(offset);
	const auto collapsed = P2PreparedShape::Prepare(far);
	REQUIRE_FALSE(collapsed);
	CHECK(collapsed.error().code == P2ErrorCode::PrecisionLoss);
	const auto prepared = P2PreparedShape::Prepare(far, offset);
	REQUIRE(prepared);
	P2World world;
	const auto body = world.createBody({ .type = P2Dynamic, .pos = { 25, 0 }, .angle = 90_deg }, *prepared);
	CHECK(body.getMass() == Test::Approx(1.5));

	const RenderTexture texture{ Size{ 96, 96 }, Palette::Black };
	const BasicCamera2D camera{ { 0, 0 }, 0.32 };
	{
		const ScopedRenderTarget2D target{ texture };
		const ScopedViewport2D viewport{ none };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D transform{ camera.getMat3x2(texture.size()), Transformer2D::Target::SetCamera };
		body.draw(Palette::Red);
		body.drawFrame(12.5, Palette::White);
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
