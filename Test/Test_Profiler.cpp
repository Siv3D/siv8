//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Profiler/CProfiler.hpp"
# include <iostream>
# include <limits>

TEST_CASE("Profiler.draw_totals_across_flushes")
{
	CProfiler profiler;
	profiler.init();
	// Exercise the DrawTriangles() limit without issuing a huge GPU draw.
	ProfilerStat first{};
	for (int32 i = 0; i < 3; ++i)
	{
		first.addDraw(std::numeric_limits<uint32>::max());
	}
	first.addDraw(3);
	CHECK(first.triangleCount == (int64{ 1 } << 32));
	profiler.reportStat(first);

	ProfilerStat second{};
	second.addDraw(6);
	profiler.reportStat(second);
	const auto& metrics = profiler.getFrameMetrics();
	CHECK(metrics.drawCalls == 0);
	CHECK(metrics.triangleCount == 0);
	profiler.beginFrame();
	CHECK(metrics.drawCalls == 5);
	CHECK(metrics.triangleCount == ((int64{ 1 } << 32) + 2));
	profiler.beginFrame();
	CHECK(metrics.drawCalls == 0);
	CHECK(metrics.triangleCount == 0);
}

TEST_CASE("Profiler.gpu_memory_preserves_batch")
{
	static_assert(noexcept(Profiler::GetGPUMemoryInfo()));
	REQUIRE(System::Update());
	Rect{ 8, 8 }.draw();
	[[maybe_unused]] const auto memory = Profiler::GetGPUMemoryInfo();
	Rect{ 8, 0, 8, 8 }.draw();
	REQUIRE(System::Update());
	CHECK(Profiler::GetFrameMetrics().drawCalls == 1);
	CHECK(Profiler::GetFrameMetrics().triangleCount == 4);

# if SIV3D_PLATFORM(MACOS)
	REQUIRE(memory);
	CHECK(memory->budgetBytes > 0);
	CHECK(memory->usageBytes > 0);
# endif
}

TEST_CASE("Profiler.gpu_memory_benchmark", "[.benchmark]")
{
	if (not Profiler::GetGPUMemoryInfo())
	{
		SKIP("GPU memory information is unavailable");
	}
	constexpr size_t Warmup = 30, Samples = 600;
	Array<int64> times;
	times.reserve(Samples);
	for (size_t i = 0; i < (Warmup + Samples); ++i)
	{
		REQUIRE(System::Update());
		const int64 start = Time::GetNanosec();
		const auto memory = Profiler::GetGPUMemoryInfo();
		const int64 elapsed = (Time::GetNanosec() - start);
		REQUIRE(memory);
		if (Warmup <= i)
		{
			times.push_back(elapsed);
		}
		Rect{ 64, 64 }.draw();
	}
	times.sort();
	std::cout << "GPU memory query (ns) samples=" << Samples
		<< " median=" << times[Samples / 2] << " p99=" << times[Samples * 99 / 100]
		<< " max=" << times.back() << '\n';
}

TEST_CASE("Profiler.user_update_intervals")
{
	// Use a fresh profiler so the test does not depend on the runner's frame index.
	CProfiler profiler;
	profiler.init();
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
