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
# include <Siv3D/Renderer/FramePacingPolicy.hpp>

namespace
{
	void Advance(FramePacingPolicy& pacing, const double interval, const int32 frames, const double workRatio = 0.2)
	{
		for (int32 i = 0; i < frames; ++i)
		{
			pacing.observe({ interval, interval, (interval * workRatio) });
		}
	}
}

TEST_CASE("FramePacingPolicy.load_recovery_and_backoff")
{
	for (const int32 hz : { 60, 120 })
	{
		CAPTURE(hz);
		const double interval = (1.0 / hz);
		FramePacingPolicy pacing;
		Advance(pacing, interval, 6, 0.9);
		CHECK_FALSE(pacing.isRelaxed());
		Advance(pacing, interval, hz);

		// Repeatedly returning to high load should lengthen the recovery period up to its cap.
		for (const double recovery : { 1.5, 3.0, 6.0, 12.0, 12.0 })
		{
			CAPTURE(recovery);
			Advance(pacing, interval, 3, 0.9);
			CHECK_FALSE(pacing.isRelaxed());
			Advance(pacing, interval, 1, 0.9);
			REQUIRE(pacing.isRelaxed());
			Advance(pacing, interval, (static_cast<int32>(recovery * hz) - 2));
			CHECK(pacing.isRelaxed());
			Advance(pacing, interval, 4);
			REQUIRE_FALSE(pacing.isRelaxed());
		}

		// A sustained light period cancels the backoff.
		Advance(pacing, interval, (6 * hz));
		Advance(pacing, interval, 4, 0.9);
		REQUIRE(pacing.isRelaxed());
		Advance(pacing, interval, (2 * hz));
		CHECK_FALSE(pacing.isRelaxed());
	}
}

TEST_CASE("FramePacingPolicy.forced_relaxation_defers_the_next_attempt")
{
	constexpr double Interval = (1.0 / 120.0);
	FramePacingPolicy pacing;
	Advance(pacing, Interval, 120);
	Advance(pacing, Interval, 4, 0.9);
	REQUIRE(pacing.isRelaxed());
	Advance(pacing, Interval, 181);
	REQUIRE_FALSE(pacing.isRelaxed());

	// D3D11 can fail to reserve a second slot just after recovery.
	pacing.relax();
	Advance(pacing, Interval, 240);
	CHECK(pacing.isRelaxed());
	Advance(pacing, Interval, 121);
	CHECK_FALSE(pacing.isRelaxed());
}

TEST_CASE("FramePacingPolicy.misses_spikes_and_pause")
{
	constexpr double Interval = (1.0 / 60.0);
	FramePacingPolicy pacing;
	Advance(pacing, Interval, 60);
	for (int32 i = 0; i < 4; ++i)
	{
		// A single expensive, late frame ages out of both histories.
		pacing.observe({ Interval, (2 * Interval), Interval });
		CHECK_FALSE(pacing.isRelaxed());
		Advance(pacing, Interval, 32);
	}

	// Late frames also count when CPU work is light.
	pacing.observe({ Interval, (2 * Interval), 0.002 });
	CHECK_FALSE(pacing.isRelaxed());
	Advance(pacing, Interval, 11);
	pacing.observe({ Interval, (2 * Interval), 0.002 });
	REQUIRE(pacing.isRelaxed());

	// An extra frame can hide the misses while periodic load persists.
	for (int32 i = 0; i < 30; ++i)
	{
		Advance(pacing, Interval, 11);
		REQUIRE(pacing.isRelaxed());
		Advance(pacing, Interval, 1, 0.9);
	}

	pacing.observe({ Interval, 0.1, 0.0 });
	CHECK(pacing.isRelaxed());
	pacing.observe({ Interval, 0.101, 0.0 });
	CHECK_FALSE(pacing.isRelaxed());
	Advance(pacing, Interval, 6, 0.9);
	CHECK_FALSE(pacing.isRelaxed());
}

TEST_CASE("FramePacingPolicy.startup_and_work_thresholds")
{
	// At 64 Hz, the startup and recovery durations are exact multiples of the period.
	constexpr double Interval = (1.0 / 64.0);
	FramePacingPolicy pacing;
	Advance(pacing, Interval, 15, 0.9);
	CHECK_FALSE(pacing.isRelaxed());

	// The frame at exactly 0.25 s is the first to count.
	Advance(pacing, Interval, 3, 0.9);
	Advance(pacing, Interval, 1, 0.70);
	CHECK_FALSE(pacing.isRelaxed());
	Advance(pacing, Interval, 1, 0.9);
	REQUIRE(pacing.isRelaxed());

	// One light frame short of recovery, work at exactly 55% costs 32 periods.
	Advance(pacing, Interval, 95);
	Advance(pacing, Interval, 1, 0.55);
	Advance(pacing, Interval, 32);
	CHECK(pacing.isRelaxed());
	Advance(pacing, Interval, 1);
	CHECK_FALSE(pacing.isRelaxed());
}

TEST_CASE("FramePacingPolicy.miss_history_window")
{
	constexpr double Interval = (1.0 / 64.0);
	for (const int32 distance : { 31, 32, 33 })
	{
		CAPTURE(distance);
		FramePacingPolicy pacing;
		Advance(pacing, Interval, 64);
		pacing.observe({ Interval, (1.5 * Interval), 0.0 });
		pacing.observe({ Interval, (2 * Interval), 0.0 });
		CHECK_FALSE(pacing.isRelaxed());
		Advance(pacing, Interval, (distance - 1));
		pacing.observe({ Interval, (2 * Interval), 0.0 });
		CHECK(pacing.isRelaxed() == (distance < 32));
	}
}
