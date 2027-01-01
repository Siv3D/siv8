//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Culling2D.hpp"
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
	for (int32 i = 0; i < 11; ++i)
	{
		trail.update({ i, 0 }, 1.0);
	}
	REQUIRE(trail.size() == 4);
	for (int32 i = 11; i < 500; ++i)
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
	using s3d::detail::Culling2D;
	using s3d::detail::TrailBoundsStatus;
	using s3d::detail::TrailMeshBuilder;

	Mesh2D MakeRibbon(const Trail& trail, const double width, const TrailStyle& style = {},
		const ColorF& color = Palette::White, const float rasterScale = 1.0f, const Culling2D& culling = {})
	{
		Mesh2D mesh;
		int32 batches = 0;
		TrailMeshBuilder::Build(trail, width, color, style, true, mesh, [&](const Mesh2D& batch)
		{
			++batches;
			REQUIRE(batch.validate());
		}, rasterScale, culling);
		REQUIRE(batches == (mesh.indices.empty() ? 0 : 1));
		return mesh;
	}

	struct SegmentBounds
	{
		RectF current, rebuilt;
		TrailBoundsStatus status;
	};

	Array<SegmentBounds> GetBounds(const Trail& trail, const Culling2D& culling, const double width = 1.0, const TrailStyle& style = {})
	{
		Array<SegmentBounds> result;
		TrailMeshBuilder::VisitBounds(trail, width, style, [&](const RectF& current, const RectF& rebuilt, TrailBoundsStatus status)
		{
			result.push_back({ current, rebuilt, status });
		}, culling);
		return result;
	}

	float TailX(const Trail& trail)
	{
		const auto mesh = MakeRibbon(trail, 2, { .scale = nullptr, .alpha = nullptr });
		REQUIRE_FALSE(mesh.isEmpty());
		return mesh.vertices.front().pos.x;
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

TEST_CASE("Trail.PointSnapshotsPreserveGeometryAndStoreFloatColors")
{
	Trail trail{ 1s };
	static_assert(std::same_as<decltype(trail[0]), Trail::Point>);
	static_assert(std::same_as<decltype(trail.front()), Trail::Point>);
	static_assert(std::same_as<decltype(trail.back()), Trail::Point>);
	const Vec2 pos{ 1000000.001, 0.1 };
	const ColorF color{ 0.1, 1.75, -0.1, 0.7 };
	const HSV hsv{ 23, 0.7, 0.8 };
	const auto stored = [](const ColorF& c) { return ColorF{ Vec4{ c.toFloat4() } }; };
	trail.add(pos, color, 0.1);
	const auto& point = trail.front();
	trail.add(pos, Palette::Orange).add(pos.movedBy(0.001, 0), hsv);
	REQUIRE(trail.size() == 2);
	CHECK(point.pos == pos);
	CHECK(point.width == 0.1);
	CHECK(point.color == stored(color));
	CHECK(trail[0].color == stored(Palette::Orange));
	CHECK(trail.back().color == stored(hsv));

	trail.clear().add({ 0, 0 }, color).update(500ms).add({ 10, 0 }, Palette::Orange).update(750ms);
	const ColorF tint{ 0.35, 0.5, 0.7, 0.8 };
	const auto mesh = MakeRibbon(trail, 1, { .scale = nullptr, .alpha = nullptr }, tint);
	REQUIRE(mesh.vertices.size() == 4);
	CHECK(mesh.vertices.front().color == (stored(point.color.lerp(trail.front().color, 0.5)) * tint).toFloat4());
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

TEST_CASE("Trail.LatestWidthCanShrinkAfterRebuild")
{
	const Culling2D view{ RectF{ 80, -1, 5, 2 } };
	Trail trail;
	trail.rebuildBounds().add({ 100, 0 }).add({ 110, 0 }, Palette::White, 20).rebuildBounds();
	const auto before = GetBounds(trail, view);
	REQUIRE(before.size() == 1);
	CHECK(before[0].status == TrailBoundsStatus::Retained);

	// The pending width is still replaceable. The break makes the next identical position a new point.
	trail.add({ 110, 0 }).startNewSegment().startNewSegment().add({ 110, 0 });
	REQUIRE(trail.size() == 3);
	CHECK(MakeRibbon(trail, 1, {}, Palette::White, 1, view).isEmpty());
	trail.add({ 120, 0 }, Palette::White, 30).startNewSegment().add({ 150, 0 });
	const auto after = GetBounds(trail, view);
	REQUIRE(after.size() == 2);
	CHECK(after[0].status == TrailBoundsStatus::Culled);
	CHECK(after[0].current == after[0].rebuilt);
	CHECK(after[1].status == TrailBoundsStatus::Retained);
}

TEST_CASE("Trail.RebuildOnlyChangesTheExpiredEnvelope")
{
	Trail trail{ 1s };
	trail.add({ 0, 0 }, Palette::White, 4).update(500ms).add({ 100, 0 }, Palette::White, 0).update(875ms);
	REQUIRE(trail.size() == 1);
	const TrailStyle solid{ .scale = nullptr, .alpha = nullptr, .maxScale = 1 };
	const Culling2D left{ RectF{ 0, -1, 5, 2 } };
	const auto before = GetBounds(trail, left, 1, solid);
	REQUIRE(before.size() == 1);
	CHECK(before[0].status == TrailBoundsStatus::RebuildToCull);
	const TrailStyle tiled{ .scale = [](double) { return 3.0; }, .maxScale = 3, .tileLength = 16 };
	const auto scaled = GetBounds(trail, left, 1, tiled);
	REQUIRE(scaled.size() == 1);
	CHECK(scaled[0].current.bottomY() == Catch::Approx(12).margin(1e-4));
	CHECK(scaled[0].rebuilt.bottomY() == Catch::Approx(3).margin(1e-4));
	CHECK_FALSE(MakeRibbon(trail, 1, solid, Palette::White, 1, left).isEmpty());
	CHECK(&trail.rebuildBounds() == &trail);
	const auto after = GetBounds(trail, left, 1, solid);
	REQUIRE(after.size() == 1);
	CHECK(after[0].status == TrailBoundsStatus::Culled);
	CHECK(after[0].current == before[0].rebuilt);
	CHECK(after[0].rebuilt == after[0].current);
	CHECK(MakeRibbon(trail, 1, solid, Palette::White, 1, left).isEmpty());
	CHECK(trail.remainingLife(0) == 0.125);

	// Replacing the last sample also changes the clipped tail's width from 1 to 1.75.
	trail.add({ 100, 0 }).setLifeTime(2s);
	const Culling2D edge{ RectF{ 75, 1.5, 1, 1 } };
	const auto widened = GetBounds(trail, edge, 1, solid);
	REQUIRE(widened.size() == 1);
	CHECK(widened[0].current.bottomY() >= 1.75);
	const auto kept = MakeRibbon(trail, 1, solid, Palette::White, 1, edge);
	REQUIRE(kept.vertices.size() == 4);
	CHECK(kept.vertices[0].pos == Float2(75, -0.875f));

	// Culling the oldest segment must not transfer its tail or UV phase to the next.
	trail.startNewSegment().add({ -4, 0 }).add({ 4, 0 }).reserve(100);
	const auto next = MakeRibbon(trail, 1, tiled, Palette::White, 1, left);
	REQUIRE(next.vertices.size() == 4);
	CHECK(next.vertices[0].pos.x == -4);
	CHECK(next.vertices[0].tex.x == 0);
	CHECK(next.vertices[2].tex.x == 0.5f);
	Trail reference{ 2s };
	reference.add({ -4, 0 }).add({ 4, 0 });
	const auto expected = MakeRibbon(reference, 1, tiled);
	REQUIRE(next.vertices.size() == expected.vertices.size());
	REQUIRE(next.indices.size() == expected.indices.size());
	for (size_t i = 0; i < next.vertices.size(); ++i)
	{
		CHECK(next.vertices[i].pos == expected.vertices[i].pos);
		CHECK(next.vertices[i].color == expected.vertices[i].color);
		CHECK(next.vertices[i].tex == expected.vertices[i].tex);
	}
	for (size_t i = 0; i < next.indices.size(); ++i)
	{
		CHECK(next.indices[i].i0 == expected.indices[i].i0);
		CHECK(next.indices[i].i1 == expected.indices[i].i1);
		CHECK(next.indices[i].i2 == expected.indices[i].i2);
	}
}

TEST_CASE("Trail.SegmentsSurviveRollingExpiryCopyAndMove")
{
	Trail trail{ 4s };
	trail.reserve(8);
	for (int32 i = 0; i < 256; ++i)
	{
		trail.update(1s).startNewSegment().add({ i * 10, 0 }).add({ i * 10 + 4, 0 });
	}
	trail.reserve(16);
	Trail copy;
	copy = trail;
	Trail moved;
	moved = std::move(copy);
	REQUIRE(copy.isEmpty());
	const Culling2D view{ RectF{ 2531, -1, 1, 2 } };
	for (auto* t : { &trail, &moved })
	{
		REQUIRE(t->size() == 8);
		const auto mesh = MakeRibbon(*t, 1, {}, Palette::White, 1, view);
		REQUIRE(mesh.vertices.size() == 4);
		CHECK(mesh.vertices.front().pos.x == 2530);
		t->update(3s);
		REQUIRE(t->size() == 2);
		CHECK(t->front().pos.x == 2550);
		CHECK(GetBounds(t->rebuildBounds(), view).size() == 1);
		t->clear();
		CHECK(GetBounds(*t, view).empty());
	}
}

TEST_CASE("Trail.CullingSizesTheMeshForRetainedSegments")
{
	Trail trail;
	constexpr size_t hidden = 30'000;
	trail.reserve(hidden + 3);
	for (size_t i = 0; i < hidden; ++i)
	{
		trail.add({ i, 100 });
	}
	trail.startNewSegment().add({ 0, 0 }).startNewSegment().add({ -12, 0 }).add({ 12, 0 });
	const Culling2D view{ RectF{ 19, -1, 2, 2 }, Mat3x2::Translate(20, 0) };
	const auto mesh = MakeRibbon(trail, 2, {}, Palette::White, 1, view);
	REQUIRE(mesh.vertices.size() == 4);
	CHECK(mesh.vertices.capacity() < hidden);
	CHECK(mesh.indices.capacity() < hidden);
	CHECK(mesh.vertices[0].pos == Float2(-12, -1));
	CHECK(mesh.vertices[2].pos == Float2(12, -1));
}

TEST_CASE("Trail.MaxScaleOnlyExpandsTheCullingBounds")
{
	Trail trail;
	trail.add({ 0, 0 }).add({ 10, 0 }, Palette::White, 2);
	const Culling2D view{ RectF{ 5, 9, 1, 1 } };
	CHECK(TrailStyle{}.maxScale == 2.0);
	// The default margin is 3 (draw width) * 2 (point width) * 2, even for a constant scale.
	for (const auto& style : { TrailStyle{}, TrailStyle{ .scale = nullptr } })
	{
		const auto bounds = GetBounds(trail, view, 3, style);
		REQUIRE(bounds.size() == 1);
		CHECK(bounds[0].status == TrailBoundsStatus::Retained);
		CHECK(bounds[0].current.bottomY() == Catch::Approx(12).margin(1e-4));
		const auto mesh = MakeRibbon(trail, 3, style, Palette::White, 1, view);
		REQUIRE(mesh.vertices.size() == 4);
		CHECK(mesh.vertices[2].pos.y == -3);
	}
	CHECK(MakeRibbon(trail, 3, { .scale = nullptr, .maxScale = 1 }, Palette::White, 1, view).isEmpty());

	const TrailStyle wide{ .scale = [](double) { return 3.5; }, .maxScale = 3.5 };
	const Culling2D outer{ RectF{ 5, 20, 1, 1 } };
	const auto bounds = GetBounds(trail, outer, 3, wide);
	REQUIRE(bounds.size() == 1);
	CHECK(bounds[0].status == TrailBoundsStatus::Retained);
	CHECK(bounds[0].current.bottomY() == Catch::Approx(21).margin(1e-4));
	const auto mesh = MakeRibbon(trail, 3, wide, Palette::White, 1, outer);
	REQUIRE(mesh.vertices.size() == 4);
	CHECK(mesh.vertices[2].pos.y == -10.5f);
	// With culling disabled the default estimate cannot limit the actual curve.
	const auto full = MakeRibbon(trail, 3, { .scale = wide.scale });
	REQUIRE(full.vertices.size() == 4);
	CHECK(full.vertices[2].pos == mesh.vertices[2].pos);
}

TEST_CASE("Trail.CullingSkipsCurveCallsForExcludedSegments")
{
	Trail trail{ 1s };
	trail.add({ 0, 0 }).update(500ms).add({ 1, 0 }).startNewSegment().add({ 20, 0 }).add({ 24, 0 });
	const Culling2D distant{ RectF{ 100, 0, 10, 10 } };
	static Array<double> calls;
	calls.clear();
	const TrailStyle custom{
		.scale = [](double t) { calls << t; return 2.0; },
		.alpha = [](double t) { calls << -t; return 1.0; }
	};
	const Culling2D first{ RectF{ 0, 1.5, 1, 1 } };
	const auto debug = GetBounds(trail, first, 1, custom);
	REQUIRE(debug.size() == 2);
	CHECK(debug[0].status == TrailBoundsStatus::Retained);
	CHECK(debug[1].status == TrailBoundsStatus::Culled);
	const auto disabled = GetBounds(trail, {}, 1, custom);
	REQUIRE(disabled.size() == 2);
	CHECK(disabled[0].status == TrailBoundsStatus::Unchecked);
	CHECK(disabled[0].current == debug[0].current);
	const Culling2D emptyView{ RectF{ 0, 0, 0, 10 } };
	const auto excluded = GetBounds(trail, emptyView, 1, custom);
	REQUIRE(excluded.size() == 2);
	CHECK(excluded[0].status == TrailBoundsStatus::Culled);
	CHECK(MakeRibbon(trail, 1, custom, Palette::White, 1, emptyView).isEmpty());
	CHECK(MakeRibbon(trail, 1, custom, Palette::White, 1, distant).isEmpty());
	CHECK(MakeRibbon(trail, 1, { .alpha = custom.alpha }, Palette::White, 1, distant).isEmpty());
	CHECK(calls.empty());
	CHECK(MakeRibbon(trail, 1, custom, Palette::White, 1, first).vertices.size() == 4);
	CHECK(calls == Array<double>{ 0.5, -0.5, 1, -1 });
	calls.clear();
	CHECK(MakeRibbon(trail, 1, custom).vertices.size() == 8);
	CHECK(calls == Array<double>{ 0.5, -0.5, 1, -1, 1, -1, 1, -1 });
}

TEST_CASE("Trail.BoundsContainFloatVertices")
{
	const auto check = [](const Trail& trail, const double width)
	{
		const Culling2D view{ RectF{ -10, -10, 20, 20 } };
		for (const auto cap : { LineCap::Flat, LineCap::Square, LineCap::Round })
		{
			const TrailStyle style{ .scale = nullptr, .maxScale = 1, .startCap = cap, .endCap = cap };
			const auto mesh = MakeRibbon(trail, width, style);
			REQUIRE_FALSE(mesh.isEmpty());
			const auto bounds = GetBounds(trail, view, width, style);
			REQUIRE(bounds.size() == 1);
			const auto& rect = bounds[0].current;
			for (const auto& vertex : mesh.vertices)
			{
				CHECK(rect.leftX() <= vertex.pos.x);
				CHECK(vertex.pos.x <= rect.rightX());
				CHECK(rect.topY() <= vertex.pos.y);
				CHECK(vertex.pos.y <= rect.bottomY());
			}
		}
	};
	Trail trail;
	// At large coordinates a float vertex can round farther out than the full stroke width.
	for (const int32 sign : { -1, 1 })
	{
		const double x = (sign * 1048576.061);
		trail.clear().add({ x, 0 }).add({ x, 10 });
		check(trail, 0.01);
		trail.startNewSegment().add({ 0, 0 }); // Also exercise closed segment storage.
		check(trail, 0.01);
	}
	// A 120 degree join can extend a few double ULPs past x = -40 + 40.
	trail.clear().add({ -109.2820323027551, -40 }).add({ -40, 0 }).add({ -109.2820323027551, 40 });
	check(trail, 40);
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
	trail.update(990ms);
	const auto after = MakeRibbon(trail, 4, style);
	REQUIRE(before.vertices.size() == 6);
	REQUIRE(trail.size() == 2);
	REQUIRE(after.vertices.size() == 6);
	CHECK(after.vertices[0].tex.x == Test::Approx(0.024));
	CHECK(after.vertices[2].tex.x == Test::Approx(0.05));
	CHECK(after.vertices[4].tex.x == Test::Approx(2.55));
	CHECK((before.vertices[2].tex.x - after.vertices[2].tex.x) == Test::Approx(2.0));
}

TEST_CASE("Trail.SparseTailFollowsTimeBetweenRecordedPoints")
{
	Trail trail{ 1s };
	trail.add({ 0, 0 }, ColorF{ 1, 0, 0 }, 2).update(500ms).add({ 40, 0 }, ColorF{ 0, 0, 1 }, 6);
	const TrailStyle uniform{ .scale = nullptr, .alpha = nullptr };
	Trail split = trail;
	trail.update(750ms);
	REQUIRE(trail.size() == 1);
	CHECK(trail.front().pos == Vec2(40, 0));
	CHECK(trail.remainingLife(0) == 0.25);
	const auto mesh = MakeRibbon(trail, 1, uniform);
	REQUIRE(mesh.vertices.size() == 4);
	CHECK(mesh.vertices[0].pos == Float2(20, -2));
	CHECK(mesh.vertices[0].color == Float4(0.5f, 0, 0.5f, 1));
	CHECK(mesh.vertices[2].pos == Float2(40, -3));
	const auto fading = MakeRibbon(trail, 1);
	REQUIRE(fading.vertices.size() == 4);
	CHECK(fading.vertices[0].pos == Float2(20, 0));
	CHECK(fading.vertices[0].color.w == 0);

	for (int32 frame = 0; frame < 45; ++frame)
	{
		split.update(1.0 / 60);
	}
	const auto splitMesh = MakeRibbon(split, 1, uniform);
	REQUIRE_FALSE(splitMesh.isEmpty());
	CHECK(splitMesh.vertices.front().pos == mesh.vertices.front().pos);
	trail.update(125ms);
	CHECK(TailX(trail) == 30);
	trail.update(125ms);
	CHECK(MakeRibbon(trail, 1, uniform).isEmpty());
}

TEST_CASE("Trail.ClippedTailRespectsStopsBreaksAndLifetimeChanges")
{
	const TrailStyle uniform{ .scale = nullptr, .alpha = nullptr };
	Trail trail{ 1s };
	trail.reserve(2).add({ 0, 0 }).update({ 100, 0 }, 500ms);
	trail.update({ 100, 0 }, 750ms);
	CHECK(TailX(trail) == 50);
	trail.update({ 100, 0 }, 250ms);
	REQUIRE(trail.size() == 1);
	CHECK(MakeRibbon(trail, 2, uniform).isEmpty());

	trail.startNewSegment().update({ 0, 0 }, 500ms).update(625ms);
	CHECK(MakeRibbon(trail, 2, uniform).isEmpty());
	trail.clear().add({ 0, 0 }).update({ 100, 0 }, 500ms).update(250ms);
	trail.setLifeTime(500ms).setLifeTime(2s);
	CHECK(TailX(trail) == 50);
	trail.add({ 120, 0 }).add({ 130, 0 }); // Grow with a clipped tail.
	Trail moved = std::move(trail);
	CHECK(TailX(moved) == 50);
	CHECK(MakeRibbon(trail.add({ 0, 0 }), 2, uniform).isEmpty());
	CHECK(MakeRibbon(moved.clear().add({ 0, 0 }), 2, uniform).isEmpty());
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

	for (const int32 side : { -1, 1 })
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

TEST_CASE("Trail.BevelOpensContinuouslyAtTheMiterLimit")
{
	const TrailStyle solid{ .scale = nullptr, .alpha = nullptr };
	for (const int32 side : { -1, 1 })
	{
		const auto bend = [&](const double degrees)
		{
			const double angle = Math::ToRadians(degrees * side);
			Trail trail;
			trail.add({ -100, 0 }).add({ 0, 0 }).add({ 100 * std::cos(angle), 100 * std::sin(angle) });
			return MakeRibbon(trail, 40, solid);
		};

		const auto before = bend(119.99);
		const auto after = bend(120.01);
		REQUIRE(before.vertices.size() == 6);
		REQUIRE(after.vertices.size() == 8);
		for (const size_t i : { 2, 3, 4, 5 })
		{
			const auto& vertex = after.vertices[i];
			CHECK(vertex.pos.distanceFrom(before.vertices[2 + (i % 2)].pos) < 0.05f);
			CHECK(vertex.tex.x == 0.5f);
		}
		CheckWinding(before);
		CheckWinding(after);
	}
}

TEST_CASE("Trail.ShorteningTailTrimsTheCornerContinuously")
{
	Trail trail{ 1s };
	trail.add({ 0, 0 }).update({ 100, 0 }, 500ms).update({ 100, 100 }, 250ms);
	const TrailStyle solid{ .scale = nullptr, .alpha = nullptr };
	// Cross the miter limit at a remaining edge length of 20.
	trail.update(650ms);
	const auto before = MakeRibbon(trail, 20, solid);
	trail.update(0.001);
	const auto after = MakeRibbon(trail, 20, solid);
	REQUIRE(before.vertices.size() >= 4);
	REQUIRE(after.vertices.size() == 8);
	for (const size_t i : { 2, 3, 4, 5 })
	{
		CHECK(after.vertices[i].pos.distanceFrom(before.vertices[2 + (i % 2)].pos) < 0.2f);
	}
	CheckWinding(after);
}

TEST_CASE("Trail.CapsFollowEndpointWidthAndTextureMapping")
{
	Trail trail;
	trail.add({ 0, 0 }).add({ 16, 0 }, ColorF{ 0, 0, 1, 0.5 }, 2);
	TrailStyle style{ .edgeAlpha = { 1, 0 } };
	style.startCap = LineCap::Square;
	style.endCap = LineCap::Round;
	const auto stretched = MakeRibbon(trail, 4, style);
	CheckWinding(stretched);
	const auto& v = stretched.vertices;
	CHECK(v[0].pos == Float2(-2, -2));
	CHECK(v[1].pos == Float2(-2, 2));
	CHECK(v[0].tex == Float2(0, 0));
	CHECK(v[1].tex == Float2(0, 1));
	CHECK(v.back().pos == Float2(20, 0));
	CHECK(v.back().tex == Float2(1, 0.5f));
	CHECK(v.back().color == Float4(0, 0, 1, 0.25f));
	CHECK(MakeRibbon(trail, 4, style, Palette::White, 8.0f).vertices.size() > v.size());

	style.tileLength = 8;
	style.uOffset = 0.5;
	const auto tiled = MakeRibbon(trail, 4, style);
	REQUIRE(tiled.vertices.size() == v.size());
	for (const auto& vertex : tiled.vertices)
	{
		CHECK(vertex.tex.x == Test::Approx(style.uOffset + vertex.pos.x / style.tileLength));
		if (16 < vertex.pos.x)
		{
			CHECK(vertex.pos.distanceFromSq(16, 0) == Test::Approx(16));
			CHECK(vertex.tex.y == Test::Approx(0.5 + vertex.pos.y / 8.0));
			CHECK(vertex.color.w == Test::Approx(0.5 * (1.0 - vertex.tex.y)));
		}
	}

	trail.clear().add({ 0, 0 }, Palette::White, 0).add({ 3, 4 });
	const auto diagonal = MakeRibbon(trail, 10, style);
	style.startCap = LineCap::Flat;
	REQUIRE(diagonal.vertices.size() == MakeRibbon(trail, 10, style).vertices.size());
	CheckWinding(diagonal);
	CHECK(diagonal.vertices.back().pos == Float2(6, 8));
}

TEST_CASE("Trail.LargeBatchesShareOneCrossSection")
{
	TrailStyle style{ .endColor = Palette::Blue, .tileLength = 15 };
	size_t count = (Mesh2D::MaxVertexCount / 2);
	SECTION("Split the body")
	{
		count += 8;
	}
	SECTION("Split the round end cap")
	{
		--count; // Leave space for one additional cross-section.
		style.endCap = LineCap::Round;
	}
	Trail trail;
	trail.reserve(count);
	for (size_t i = 0; i < count; ++i)
	{
		trail.add({ i, 0 });
	}
	size_t triangles = 0;
	int32 batches = 0;
	Vertex2D previous{};
	Mesh2D mesh;
	s3d::detail::TrailMeshBuilder::Build(trail, 8, Palette::Red, style, true, mesh,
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
	const auto last = MakeRibbon(Trail{}.add({ 0, 0 }).add({ 1, 0 }), 8, style);
	CHECK(triangles == (2 * (count - 2) + last.indices.size()));
}

TEST_CASE("Trail.ReusedMeshDoesNotCarryDisconnectedSections")
{
	Trail trail;
	Mesh2D mesh;
	struct Batch { size_t vertices, triangles; float firstX; };
	const auto check = [&](std::initializer_list<Batch> expected, const Culling2D& culling = {})
	{
		auto next = expected.begin();
		s3d::detail::TrailMeshBuilder::Build(trail, 2, Palette::White, {}, false, mesh, [&](const Mesh2D& batch)
		{
			REQUIRE(next != expected.end());
			REQUIRE(batch.validate());
			REQUIRE(batch.vertices.size() == next->vertices);
			CHECK(batch.indices.size() == next->triangles);
			CHECK(batch.vertices.front().pos.x == next->firstX);
			++next;
		}, 1.0f, culling);
		CHECK(next == expected.end());
	};

	// Fill a batch exactly. The next stroke must start with its own first pair.
	constexpr size_t count = (Mesh2D::MaxVertexCount / 2);
	trail.reserve(count + 2);
	for (size_t i = 0; i < count; ++i)
	{
		trail.add({ i, 0 });
	}
	trail.startNewSegment().add({ -20, 0 }).add({ -10, 0 });
	check({ { 2 * count, 2 * (count - 1), 0 }, { 4, 2, -20 } });
	trail.startNewSegment().add({ 1, 0 }).add({ 2, 0 });
	check({ { 2 * count, 2 * (count - 1), 0 }, { 4, 2, 1 } }, Culling2D{ RectF{ 0, -5, 3, 10 } });

	// Same vertex count, different triangle counts in the reused arrays.
	trail.clear().add({ 1, 0 }).add({ 2, 0 }).startNewSegment().add({ 3, 0 }).add({ 4, 0 });
	check({ { 8, 4, 1 } });
	trail.clear().add({ 5, 0 }).add({ 6, 0 }).add({ 7, 0 }).add({ 8, 0 });
	check({ { 8, 6, 5 } });
	trail.clear().add({ 9, 0 });
	check({});
	CHECK(mesh.vertices.empty());
	CHECK(mesh.indices.empty());
}

TEST_CASE("Trail.CameraBoundaryMatchesFullDraw")
{
	// Float rounding in the shader can leave a line visible just outside the ideal camera region.
	const BasicCamera2D camera{ { 1200006.875, 0 }, 10.1 };
	Trail trail;
	trail.add({ 1199943.25, -5 }).add({ 1199943.25, 5 });
	trail.startNewSegment().add({ 1200006.875, -5 }).add({ 1200006.875, 5 });
	const auto render = [&](const Optional<RectF>& rect)
	{
		const RenderTexture output{ Size{ 1280, 64 }, Palette::Black };
		{
			const ScopedRenderTarget2D target{ output };
			const ScopedCullingRect2D culling{ rect };
			const Transformer2D transform{ camera.getMat3x2(output.size()), Transformer2D::Target::SetCamera };
			trail.draw(0.18, Palette::White, { .scale = nullptr, .maxScale = 1 });
		}
		Image pixels;
		REQUIRE(output.readAsImage(pixels));
		return pixels;
	};
	const auto full = render(none);
	// Require a visible control line even on devices where the edge line falls outside.
	bool drawn = false;
	for (int32 x = 635; x < 645; ++x)
	{
		drawn |= (full[32][x].r != 0);
	}
	REQUIRE(drawn);
	CHECK(full == render(RectF{ 0, 0, 1280, 64 }));
}

TEST_CASE("Trail.TranslucentCapsMeetBodyWithoutOverdraw")
{
	const RenderTexture output{ Size{ 32, 16 }, Palette::Black };
	Trail trail;
	trail.add({ 8.5, 8.5 }).add({ 24.5, 8.5 });
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Default2D };
		trail.draw(12, ColorF{ 1.0, 0.5 }, { .startCap = LineCap::Round, .endCap = LineCap::Square });
	}
	Image pixels;
	REQUIRE(output.readAsImage(pixels));
	CHECK(pixels[3][3].r == 0);
	CHECK(pixels[3][29].r == Catch::Approx(128).margin(1));
	for (int32 x = 3; x <= 29; ++x)
	{
		CHECK(pixels[8][x].r == Catch::Approx(128).margin(1));
	}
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
		const ScopedCullingRect2D culling{ RectF{ 15, 0, 2, 12 } };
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
