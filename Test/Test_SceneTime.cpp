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
