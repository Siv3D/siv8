//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("Physics2DClock.default_and_custom_world_rates")
{
	static_assert(P2WorldSettings{}.frequency == 120_Hz);
	static_assert(P2WorldSettings{}.subSteps == 2);
	static_assert(not std::is_invocable_v<decltype(&P2World::makeClock), P2World&, Hertz>);
	static_assert(not std::is_constructible_v<FixedStepClock, Hertz, Hertz>);
	P2World world;
	CHECK(world.makeClock().advance(1.0 / 24).count == 5);
	CHECK(world.makeClock().advance(0.1).count == 8);
	CHECK(world.makeClock(1).advance(1.0 / 60).count == 1);
	CHECK_THROWS_AS((void)world.makeClock(0), Error);

	P2World custom{ { .frequency = 60_Hz, .subSteps = 4 } };
	CHECK(custom.makeClock().advance(1.0 / 60).count == 1);
}

TEST_CASE("Physics2DClock.frequency_and_gravity_constructors")
{
	P2World world{ 90_Hz };
	CHECK(world.getGravity() == Vec2(0, 980));
	CHECK(world.makeClock().advance(1.0 / 30).count == 3);
	auto ball = world.createDynamicCircle({ 0, 0 }, 10);
	world.step();
	CHECK(ball.getVelocity().y == Test::Approx(980.0 / 90));
	world.clear();
	CHECK(world.makeClock().advance(1.0 / 30).count == 3);

	P2World gravity{ 90 };
	CHECK(gravity.getGravity() == Vec2(0, 90));
	CHECK(gravity.makeClock().advance(1.0 / 30).count == 4);
}

TEST_CASE("FixedStepClock.scaled_animation_without_world")
{
	FixedStepClock clock{ 120_Hz, 12 };
	for (const int32 count : { 2, 2, 3, 2, 3 })
	{
		CHECK(clock.advance(1.2 / 60).count == count);
	}
	CHECK(clock.advance(0).alpha == 0.0);
	const auto frame = clock.advance(0.125);
	CHECK(frame.count == 12);
	CHECK(frame.droppedTime == Test::Approx(0.025));
}

TEST_CASE("Physics2DClock.iterates_only_scheduled_steps")
{
	static_assert(std::same_as<std::ranges::range_value_t<const FixedStepFrame>, int32>);
	static_assert(std::ranges::empty(FixedStepFrame{}));
	FixedStepClock clock;
	CHECK(std::ranges::empty(clock.advance(1.0 / 240)));
	CHECK(std::ranges::equal(clock.advance(1.0 / 240), std::array{ 0 }));

	int32 steps = 0;
	for (const auto i : clock.advance(1.0 / 60))
	{
		CHECK(i == steps);
		++steps;
	}
	CHECK(steps == 2);
}

TEST_CASE("Physics2DClock.uses_scene_delta_time_when_omitted")
{
	FixedStepClock clock, explicitClock;
	const auto expected = explicitClock.advance(Scene::DeltaTime());
	const auto frame = clock.advance();
	CHECK(frame.count == expected.count);
	CHECK(frame.alpha == expected.alpha);
	CHECK(frame.droppedTime == expected.droppedTime);
}

TEST_CASE("Physics2DClock.caps_steps_and_keeps_fraction")
{
	FixedStepClock clock;
	const auto frame = clock.advance(0.1);
	CHECK(std::ranges::equal(frame, std::array{ 0, 1, 2, 3, 4, 5, 6, 7 }));
	CHECK(frame.count == 8);
	CHECK(frame.alpha == 0.0);
	CHECK(frame.droppedTime == (4.0 / 120));
	CHECK(clock.advance(0.0).count == 0);

	FixedStepClock slow{ 4, 2 };
	const auto capped = slow.advance(0.875);
	CHECK(std::ranges::equal(capped, std::array{ 0, 1 }));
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
	FixedStepClock clock{ 1'000'000'000_Hz };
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
				FixedStepClock clock{ hz, 8 };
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
	for (const Hertz rate : { 0_Hz, 59.94_Hz, 1'000'000'001_Hz, Hertz{ -1 }, Hertz{ 1e50 } })
	{
		CAPTURE(rate.count());
		CHECK_THROWS_AS((void)P2World{ rate }, Error);
		CHECK_THROWS_AS((void)FixedStepClock{ rate }, Error);
	}
	CHECK_THROWS_AS((void)P2World{ { .frequency = 59.94 } }, Error);
	CHECK_THROWS_AS((void)(FixedStepClock{ 60, 0 }), Error);

	FixedStepClock clock{ 4 };
	CHECK(clock.advance(0.125).alpha == 0.5);
	CHECK_THROWS_AS((void)clock.advance(-0.25), Error);
	CHECK(clock.advance(0.125).count == 1);
}
