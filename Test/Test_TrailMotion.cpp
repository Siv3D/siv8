//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("TrailMotion.records_samples_and_ages_between_ticks")
{
	TrailMotion motion{ 500ms, 4_Hz };
	const auto& trail = motion.getTrail();
	motion.setPositionFunction([](double t) { return Vec2{ t, 0 }; });
	motion.update(125ms);
	CHECK(trail.isEmpty());
	motion.update(125ms).setCenter({ 10, 20 }).update(0.375);
	REQUIRE(trail.size() == 2);
	CHECK(trail.front().pos == Vec2(0.25, 0));
	CHECK(trail.front().color == ColorF(1.0));
	CHECK(trail.front().width == 1.0);
	CHECK(trail.back().pos == Vec2(10.5, 20));
	CHECK(trail.remainingLife(0) == 0.125);
	CHECK(trail.remainingLife(1) == 0.375);

	motion.setSampleFunction([](double t)
	{
		return TrailMotion::Sample{ { 0, t }, ColorF{ t, 0, 1 }, (4 * t) };
	}).update(125ms);
	REQUIRE(trail.size() == 2);
	CHECK(trail.back().pos == Vec2(10, 20.75));
	CHECK(trail.back().color == ColorF(0.75, 0, 1));
	CHECK(trail.back().width == 3.0);
	motion.setPositionFunction({}).update(500ms);
	CHECK(trail.isEmpty());
}

TEST_CASE("TrailMotion.rebuild_updates_culling_and_preserves_sampling_phase")
{
	TrailMotion motion{ 1s, 4_Hz };
	motion.setPositionFunction([](double t) { return Vec2{ (64 * t - 16), 8 }; }).update(1.375);
	const auto& trail = motion.getTrail();
	REQUIRE(trail.size() == 4);
	CHECK(trail.front().pos.x == 16);
	CHECK(trail.remainingLife(0) == 0.125);

	// The first sample at x = 0 has expired. Only the old bounds still intersect the strip.
	const RenderTexture output{ Size{ 80, 24 }, Palette::Black };
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedCullingRect2D culling{ RectF{ 0, 0, 2, 24 } };
		const TrailStyle solid{ .scale = nullptr, .alpha = nullptr, .maxScale = 1 };
		motion.draw(4, Palette::White, solid);
		const Transformer2D transform{ Mat3x2::Translate(0, 10) };
		motion.rebuildBounds().draw(4, Palette::White, solid);
	}
	Image pixels;
	REQUIRE(output.readAsImage(pixels));
	CHECK(pixels[8][32] == Palette::White);
	CHECK(pixels[18][32] == Palette::Black);
	motion.update(125ms);
	REQUIRE(trail.size() == 4);
	CHECK(trail.back().pos.x == 80);
}

TEST_CASE("TrailMotion.clear_keeps_phase_and_restart_keeps_callable")
{
	TrailMotion motion;
	CHECK(motion.getFrequency() == 120_Hz);
	CHECK(motion.setFrequency(0_Hz).getFrequency() == 1_Hz);
	CHECK(motion.setFrequency(800_Hz).getFrequency() == 512_Hz);
	motion.setFrequency(4_Hz).setPositionFunction([n = 0.0](double t) mutable { return Vec2{ t, ++n }; });
	const auto& trail = motion.getTrail();
	motion.update(0.375).clear();
	CHECK(trail.isEmpty());
	motion.setFrequency(4_Hz).update(0.125);
	REQUIRE(trail.size() == 1);
	CHECK(trail.front().pos == Vec2(0.5, 2));
	motion.update(0.0625).setFrequency(8_Hz).update(0.0625);
	CHECK(trail.size() == 1);
	motion.update(0.0625);
	REQUIRE(trail.size() == 2);
	CHECK(trail.back().pos == Vec2(0.6875, 3));
	motion.restart().update(0.0);
	CHECK(trail.isEmpty());
	motion.update(0.125);
	REQUIRE(trail.size() == 1);
	CHECK(trail.front().pos == Vec2(0.125, 4));
}

TEST_CASE("TrailMotion.sample_times_are_independent_of_frame_rate")
{
	for (const Hertz frequency : { 300_Hz, 59.94_Hz })
	{
		CAPTURE(frequency.count());
		TrailMotion single{ 1.5, frequency };
		single.setPositionFunction([](double t) { return Vec2{ t, 0 }; });
		TrailMotion split = single;
		single.update(1.5);
		for (int32 i = 0; i < 216; ++i)
		{
			split.update(1.0 / 144);
		}

		const auto& a = single.getTrail();
		const auto& b = split.getTrail();
		REQUIRE(a.size() == (frequency == 300_Hz ? 450u : 89u));
		REQUIRE(b.size() == a.size());
		for (size_t i = 0; i < a.size(); ++i)
		{
			if ((a[i].pos.x != (static_cast<double>(i + 1) / frequency.count()))
				|| (a[i].pos != b[i].pos)
				|| (std::abs(a.remainingLife(i) - b.remainingLife(i)) > 1e-12))
			{
				CAPTURE(i, a[i].pos.x, b[i].pos.x, a.remainingLife(i), b.remainingLife(i));
				FAIL("A generated sample depends on frame timing");
			}
		}
	}
}

TEST_CASE("TrailMotion.expires_the_sample_at_the_lifetime_boundary")
{
	TrailMotion single{ 500ms, 120_Hz };
	single.setPositionFunction([](double t) { return Vec2{ t, 0 }; });
	TrailMotion split = single;
	single.update(1s);
	for (int32 i = 0; i < 60; ++i)
	{
		split.update(1.0 / 60);
	}

	const auto& a = single.getTrail();
	const auto& b = split.getTrail();
	REQUIRE(a.size() == 60);
	REQUIRE(b.size() == 60);
	for (size_t i = 0; i < a.size(); ++i)
	{
		const double t = (static_cast<double>(61 + i) / 120);
		CHECK(a[i].pos.x == t);
		CHECK(b[i].pos.x == t);
		CHECK(a.remainingLife(i) == Test::Approx(t - 0.5));
		CHECK(b.remainingLife(i) == Test::Approx(t - 0.5));
	}
}

TEST_CASE("TrailMotion.long_pause_only_generates_the_latest_samples")
{
	int32 calls = 0;
	TrailMotion motion{ 250ms, 512_Hz };
	motion.setPositionFunction([&calls](double t) { ++calls; return Vec2{ t, 0 }; });
	constexpr double seconds = 10'000'000'000.0;
	motion.update(seconds + (1.0 / 1024));
	CHECK(calls == TrailMotion::MaxSamplesPerUpdate);
	REQUIRE_FALSE(motion.getTrail().isEmpty());
	CHECK(motion.getTrail().back().pos.x == seconds);
	motion.update(1.0 / 1024);
	CHECK(calls == (TrailMotion::MaxSamplesPerUpdate + 1));
	REQUIRE_FALSE(motion.getTrail().isEmpty());
	CHECK(motion.getTrail().back().pos.x == (seconds + (1.0 / 512)));

	// A skipped interval must separate even two identical positions.
	TrailMotion held{ 5s, 512_Hz };
	held.setPositionFunction([](double) { return Vec2{ 1, 0 }; });
	held.update(1.0 / 512).update(2s);
	CHECK(held.getTrail().size() == 1);
	held.update(2.25);
	CHECK(held.getTrail().size() == 2);
}
