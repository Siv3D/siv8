//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Profiler/CProfiler.hpp"

TEST_CASE("Profiler.user_update_intervals")
{
	// Use a fresh profiler so the test does not depend on the runner's frame index.
	CProfiler profiler;
	profiler.init();
	profiler.reportStat(ProfilerStat::Renderer2D_DrawCalls, 3);
	for (int64 frame = 0; frame < 2; ++frame)
	{
		CAPTURE(frame);
		const int64 before = Time::GetMicrosec();
		profiler.reportEvent(ProfilerEvent::UserUpdate_Start);
		const int64 start = Time::GetMicrosec();
		System::Sleep(1ms);
		const int64 end = Time::GetMicrosec();
		profiler.reportEvent(ProfilerEvent::UserUpdate_End);
		const int64 after = Time::GetMicrosec();
		profiler.beginFrame();

		const auto& metrics = profiler.getFrameMetrics();
		CHECK(metrics.frameIndex == frame);
		CHECK(metrics.drawCalls == ((frame == 0) ? 3 : 0));
		CHECK(metrics.userUpdateTimeUs >= (end - start));
		CHECK(metrics.userUpdateTimeUs <= (after - before));
	}
}

// Run alone so the first update exercises the platform's Main() entry point.
TEST_CASE("Profiler.main_to_first_update", "[.startup]")
{
	REQUIRE(Scene::FrameCount() == 0);
	const int64 inMain = Time::GetMicrosec();
	System::Sleep(1ms);
	const int64 beforeUpdate = Time::GetMicrosec();
	REQUIRE(System::Update());
	const auto& metrics = Profiler::GetFrameMetrics();
	REQUIRE(metrics.frameIndex == 0);
	CHECK(metrics.userUpdateTimeUs >= (beforeUpdate - inMain));
	// A missing start event would count the entire time since application startup.
	CHECK(metrics.userUpdateTimeUs < beforeUpdate);
}
