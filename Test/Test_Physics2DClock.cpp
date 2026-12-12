//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("Physics2DClock.caps_steps_and_keeps_fraction")
{
	P2StepClock clock;
	const auto frame = clock.advance(0.1);
	CHECK(frame.count == 4);
	CHECK(frame.alpha == 0.0);
	CHECK(frame.droppedTime == (2.0 / 60));
	CHECK(clock.advance(0.0).count == 0);

	P2StepClock slow{ 4, 2 };
	const auto capped = slow.advance(0.875);
	CHECK(capped.count == 2);
	CHECK(capped.alpha == 0.5);
	CHECK(capped.droppedTime == 0.25);

	const auto paused = slow.advance(0.0);
	CHECK(paused.count == 0);
	CHECK(paused.alpha == 0.5);
	CHECK(paused.droppedTime == 0.0);
	CHECK(slow.advance(0.125).count == 1);

	const auto longPause = slow.advance(10'000'000'000.375);
	CHECK(longPause.count == 2);
	CHECK(longPause.alpha == 0.5);
	CHECK(longPause.droppedTime == 9'999'999'999.75);

	slow.reset();
	const auto resumed = slow.advance(0.125);
	CHECK(resumed.count == 0);
	CHECK(resumed.alpha == 0.5);
}

TEST_CASE("Physics2DClock.carries_subnanosecond_rounding_until_reset")
{
	P2StepClock clock{ 1'000'000'000 };
	CHECK(clock.advance(0.4e-9).count == 0);
	CHECK(clock.advance(0.4e-9).count == 1);
	clock.reset();
	CHECK(clock.advance(0.6e-9).count == 1);
	CHECK(clock.advance(0.0).count == 0);
}

TEST_CASE("Physics2DClock.matches_each_frame_at_common_rates")
{
	for (const int32 hz : { 30, 60, 120, 200, 240 })
	{
		for (const int32 fps : { 30, 60, 90, 120, 144, 165, 240 })
		{
			for (const bool roundedTimestamps : { false, true })
			{
				CAPTURE(hz, fps, roundedTimestamps);
				P2StepClock clock{ hz, 8 };
				int64 previous = 0;
				int32 total = 0;

				for (int32 i = 1; i <= (60 * fps); ++i)
				{
					const int64 current = ((i * 1'000'000'000LL + fps / 2) / fps);
					const double elapsed = roundedTimestamps
						? ((current - previous) / 1'000'000'000.0) : (1.0 / fps);
					previous = current;
					const auto frame = clock.advance(elapsed);
					total += frame.count;
					const int32 expected = ((i * hz) / fps);

					if ((total != expected) || (frame.droppedTime != 0.0)
						|| not ((0.0 <= frame.alpha) && (frame.alpha < 1.0)))
					{
						CAPTURE(i, total, expected, frame.alpha, frame.droppedTime);
						FAIL("Unexpected fixed-step frame");
					}
				}

				CHECK(total == (60 * hz));
				CHECK(clock.advance(0.0).alpha == 0.0);
			}
		}
	}
}

TEST_CASE("Physics2DClock.rejects_invalid_input_without_advancing")
{
	CHECK_THROWS_AS((void)P2StepClock{ 0 }, Error);
	CHECK_THROWS_AS((void)P2StepClock{ 1'000'000'001 }, Error);
	CHECK_THROWS_AS((void)(P2StepClock{ 60, 0 }), Error);

	P2StepClock clock{ 4 };
	CHECK(clock.advance(0.125).alpha == 0.5);
	CHECK_THROWS_AS((void)clock.advance(-0.25), Error);
	CHECK(clock.advance(0.125).count == 1);
}
