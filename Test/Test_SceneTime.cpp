//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Scene/SceneTime.hpp"

TEST_CASE("SceneTime.set_max_delta_time_preserves_current_frame")
{
	const double previousMax = Scene::GetMaxDeltaTime();
	const ScopeExit restore{ [previousMax] { Scene::SetMaxDeltaTime(previousMax); } };
	const double delta = Scene::DeltaTime();
	const double time = Scene::Time();

	Scene::SetMaxDeltaTime(0.03);
	CHECK(Scene::GetMaxDeltaTime() == 0.03);
	CHECK(Scene::DeltaTime() == delta);
	CHECK(Scene::Time() == time);

	Scene::SetMaxDeltaTime(-1.0);
	CHECK(Scene::GetMaxDeltaTime() == 0.0);
	CHECK(Scene::DeltaTime() == delta);
	CHECK(Scene::Time() == time);
}

TEST_CASE("SceneTime.clamps_each_frame_at_the_current_limit")
{
	SceneTime scene;
	CHECK(scene.getMaxDeltaTimeSec() == Scene::DefaultMaxDeltaTime);
	scene.update(1'000'000'000);
	scene.update(1'016'000'000);
	scene.setMaxDeltaTimeSec(0.03);
	CHECK(scene.getDeltaTimeSec() == 0.016);
	CHECK(scene.getTimeSec() == 0.016);

	scene.update(1'166'000'000);
	CHECK(scene.getDeltaTimeSec() == 0.03);
	CHECK(scene.getTimeSec() == Test::Approx(0.046));

	scene.update(1'176'000'000);
	CHECK(scene.getDeltaTimeSec() == 0.01);
	CHECK(scene.getTimeSec() == Test::Approx(0.056));

	scene.setMaxDeltaTimeSec(0.0);
	scene.update(1'226'000'000);
	CHECK(scene.getDeltaTimeSec() == 0.0);
	CHECK(scene.getTimeSec() == Test::Approx(0.056));

	scene.setMaxDeltaTimeSec(Scene::DefaultMaxDeltaTime);
	scene.update(1'376'000'000);
	CHECK(scene.getDeltaTimeSec() == Scene::DefaultMaxDeltaTime);
	CHECK(scene.getTimeSec() == Test::Approx(0.156));
}

TEST_CASE("SceneTime.measured_intervals_are_capped_before_scaling")
{
	SceneTime scene;
	scene.setMaxDeltaTimeSec(0.03);
	scene.update(0);
	scene.setTimeScale(2.0);
	scene.update(50'000'000);
	CHECK(scene.getAppDeltaTimeSec() == 0.03);
	CHECK(scene.getDeltaTimeSec() == 0.06);

	scene.setPaused(true);
	scene.update(90'000'000);
	CHECK(scene.getAppTimeSec() == 0.06);
	CHECK(scene.getTimeSec() == 0.06);
	CHECK(scene.getDeltaTimeSec() == 0.0);

	scene.setPaused(false);
	scene.update(100'000'000);
	CHECK(scene.getAppDeltaTimeSec() == 0.01);
	CHECK(scene.getDeltaTimeSec() == 0.02);
	CHECK(scene.getTimeSec() == Test::Approx(0.08));
}

TEST_CASE("SceneTime.fixed_step_units_preserve_current_frame")
{
	const auto previousStep = Scene::GetFixedDeltaTime();
	const ScopeExit restore{ [previousStep] { Scene::SetFixedDeltaTime(previousStep); } };
	const double time = Scene::Time(), delta = Scene::DeltaTime();
	const double appTime = Scene::AppTime(), appDelta = Scene::AppDeltaTime();

	Scene::SetFixedDeltaTime(60_Hz);
	CHECK(Scene::GetFixedDeltaTime() == (60_Hz).period());
	Scene::SetFixedDeltaTime(20ms);
	CHECK(Scene::GetFixedDeltaTime() == 20ms);
	Scene::SetFixedDeltaTime(1.0 / 60);
	CHECK(Scene::GetFixedDeltaTime() == (60_Hz).period());
	CHECK_THROWS_AS(Scene::SetFixedDeltaTime(0.0), Error);
	CHECK(Scene::GetFixedDeltaTime() == (60_Hz).period());
	CHECK(Scene::AppTime() == appTime);
	CHECK(Scene::AppDeltaTime() == appDelta);
	CHECK(Scene::Time() == time);
	CHECK(Scene::DeltaTime() == delta);
	Scene::SetFixedDeltaTime(none);
	CHECK_FALSE(Scene::GetFixedDeltaTime());
}

TEST_CASE("SceneTime.fixed_frequency_uses_the_frame_index")
{
	SceneTime scene;
	CHECK_FALSE(scene.getFixedDeltaTime());
	scene.setFixedDeltaTime(60_Hz);
	scene.update(0);
	CHECK(scene.getFrameCount() == 1);
	CHECK(scene.getAppDeltaTimeSec() == 0.0);
	CHECK(scene.getDeltaTimeSec() == 0.0);
	CHECK(scene.getAppTimeSec() == 0.0);
	CHECK(scene.getTimeSec() == 0.0);

	// 23.0 / 60 and 23 * (1.0 / 60) round to different doubles.
	for (const int32 frame : { 1, 23, 60, 899, 900, 216'001 })
	{
		for (int32 i = scene.getFrameCount(); i <= frame; ++i)
		{
			scene.update(i);
		}
		CAPTURE(frame);
		CHECK(scene.getFrameCount() == (frame + 1));
		CHECK(scene.getAppDeltaTimeSec() == (1.0 / 60));
		CHECK(scene.getDeltaTimeSec() == (1.0 / 60));
		CHECK(scene.getAppTimeSec() == (frame / 60.0));
		CHECK(scene.getTimeSec() == (frame / 60.0));
		scene.setFixedDeltaTime(60_Hz);
	}
}

TEST_CASE("SceneTime.fixed_step_keeps_the_requested_period_when_limited")
{
	SceneTime scene;
	scene.setFixedDeltaTime(5_Hz);
	scene.update(0);
	scene.update(1);
	CHECK(scene.getAppDeltaTimeSec() == Scene::DefaultMaxDeltaTime);
	CHECK(scene.getFixedDeltaTime() == 200ms);

	scene.setMaxDeltaTimeSec(0.0);
	scene.update(2);
	CHECK(scene.getDeltaTimeSec() == 0.0);
	scene.setMaxDeltaTimeSec(0.25);
	scene.update(3);
	CHECK(scene.getAppDeltaTimeSec() == 0.2);
	CHECK(scene.getAppTimeSec() == Test::Approx(0.3));
}

TEST_CASE("SceneTime.switching_steps_uses_only_the_last_real_interval")
{
	SceneTime scene;
	scene.update(1'000'000'000);
	scene.update(1'010'000'000);
	scene.setFixedDeltaTime(20ms);
	CHECK(scene.getDeltaTimeSec() == 0.01);
	scene.update(4'000'000'000);
	CHECK(scene.getDeltaTimeSec() == 0.02);
	CHECK(scene.getTimeSec() == Test::Approx(0.03));
	scene.setFixedDeltaTime(25_Hz);
	scene.update(4'000'000'001);
	CHECK(scene.getAppDeltaTimeSec() == 0.04);
	CHECK(scene.getTimeSec() == Test::Approx(0.07));
	scene.setFixedDeltaTime(none);
	scene.update(4'003'000'001);
	CHECK(scene.getDeltaTimeSec() == 0.003);
	CHECK(scene.getTimeSec() == Test::Approx(0.073));
	CHECK(scene.getAppTimeSec() == scene.getTimeSec());
}

TEST_CASE("SceneTime.pause_and_scale_are_applied_at_frame_boundaries")
{
	SceneTime scene;
	scene.setFixedDeltaTime(20ms);
	scene.setTimeScale(0.5);
	CHECK(scene.getTimeScale() == 1.0);
	scene.update(1);
	CHECK(scene.getTimeScale() == 0.5);
	scene.update(2);
	CHECK(scene.getDeltaTimeSec() == 0.01);

	scene.setPaused(true);
	CHECK_FALSE(scene.isPaused());
	CHECK(scene.getDeltaTimeSec() == 0.01);
	scene.update(3);
	CHECK(scene.isPaused());
	CHECK(scene.getTimeScale() == 0.5);
	CHECK(scene.getDeltaTimeSec() == 0.0);
	scene.setTimeScale(2.0);
	scene.update(4);
	CHECK(scene.getTimeScale() == 2.0);
	CHECK(scene.getTimeSec() == 0.01);
	CHECK(scene.getAppTimeSec() == 0.06);

	scene.setPaused(false);
	CHECK(scene.isPaused());
	scene.update(5);
	CHECK_FALSE(scene.isPaused());
	CHECK(scene.getDeltaTimeSec() == 0.04);
	CHECK(scene.getTimeSec() == Test::Approx(0.05));
	scene.setTimeScale(0.0);
	scene.update(6);
	CHECK_FALSE(scene.isPaused());
	CHECK(scene.getDeltaTimeSec() == 0.0);
	CHECK(scene.getTimeSec() == Test::Approx(0.05));
	CHECK(scene.getAppDeltaTimeSec() == 0.02);
	CHECK(scene.getAppTimeSec() == 0.1);
	CHECK(scene.getFrameCount() == 6);
}

TEST_CASE("SceneTime.fixed_app_and_paused_scene_drive_separate_updates")
{
	SceneTime scene;
	scene.setFixedDeltaTime(60_Hz);
	scene.setTimeScale(0.5);
	scene.update(0);
	FixedStepClock physics;
	int32 ticks = 0;

	for (int32 frame = 1; frame <= 180; ++frame)
	{
		scene.setPaused((60 < frame) && (frame <= 120));
		scene.update(frame);
		ticks += physics.advance(scene.getDeltaTimeSec()).count;
		if (frame == 120)
		{
			CHECK(ticks == 60);
			CHECK(scene.getTimeSec() == 0.5);
			CHECK(scene.getAppTimeSec() == 2.0);
		}
	}

	CHECK(ticks == 120);
	CHECK(scene.getTimeSec() == 1.0);
	CHECK(scene.getAppTimeSec() == 3.0);
}

TEST_CASE("SceneTime.invalid_settings_keep_pending_values")
{
	SceneTime scene;
	scene.update(1);
	scene.setFixedDeltaTime(50_Hz);
	scene.setTimeScale(0.5);
	for (const double invalid : { -1.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN() })
	{
		CHECK_THROWS_AS(scene.setFixedDeltaTime(Duration{ invalid }), Error);
		CHECK_THROWS_AS(scene.setFixedDeltaTime(Hertz{ invalid }), Error);
		CHECK_THROWS_AS(scene.setTimeScale(invalid), Error);
	}
	CHECK_THROWS_AS(scene.setFixedDeltaTime(0_Hz), Error);
	CHECK_THROWS_AS(scene.setFixedDeltaTime(0ms), Error);
	CHECK_THROWS_AS(scene.setFixedDeltaTime(Hertz{ std::numeric_limits<double>::denorm_min() }), Error);
	CHECK(scene.getFixedDeltaTime() == 20ms);
	scene.update(2);
	CHECK(scene.getTimeScale() == 0.5);
	CHECK(scene.getDeltaTimeSec() == 0.01);
}
