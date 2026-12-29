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
# include <sstream>

namespace
{
	using ManualStopwatch = BasicStopwatch<ISteadyClock>;
	using ManualTimer = BasicTimer<ISteadyClock>;

	template <class T>
	concept BuiltInClock = std::copyable<T> && std::default_initializable<T>
		&& std::constructible_from<T, Duration, StartImmediately>
		&& (not std::constructible_from<T, double>)
		&& (not std::constructible_from<T, ISteadyClock&, StartImmediately>)
		&& (not std::constructible_from<T, StartImmediately, ISteadyClock*>)
		&& (not std::constructible_from<T, ISteadyClock&, Duration, StartImmediately>)
		&& (not std::constructible_from<T, Duration, StartImmediately, ISteadyClock*>);

	template <class A, class B>
	concept SeparateClocks = (not std::convertible_to<A, B>) && (not std::convertible_to<B, A>)
		&& (not std::is_assignable_v<A&, B>) && (not std::is_assignable_v<B&, A>);

	static_assert(BuiltInClock<Stopwatch> && BuiltInClock<AppStopwatch> && BuiltInClock<RealtimeStopwatch>);
	static_assert(BuiltInClock<Timer> && BuiltInClock<AppTimer> && BuiltInClock<RealtimeTimer>);
	static_assert(SeparateClocks<Stopwatch, AppStopwatch> && SeparateClocks<Stopwatch, RealtimeStopwatch>);
	static_assert(SeparateClocks<AppStopwatch, RealtimeStopwatch>);
	static_assert(SeparateClocks<Timer, AppTimer> && SeparateClocks<Timer, RealtimeTimer>);
	static_assert(SeparateClocks<AppTimer, RealtimeTimer>);
	static_assert(not std::constructible_from<ManualStopwatch, StartImmediately>);
	static_assert(not std::constructible_from<ManualTimer, Duration>);
	static_assert(not std::default_initializable<ManualStopwatch>);
	static_assert(not std::default_initializable<ManualTimer>);

	struct ManualClock final : ISteadyClock
	{
		Nanoseconds now = 7s;
		int32 reads = 0;

		uint64 getMicrosec() noexcept override
		{
			return static_cast<uint64>(DurationCast<Microseconds>(now).count());
		}

		uint64 getNanosec() noexcept override
		{
			++reads;
			return static_cast<uint64>(now.count());
		}
	};

	void CheckStopwatch()
	{
		ManualClock clock;
		ManualStopwatch watch{ clock };
		watch.pause();
		watch.resume();
		CHECK_FALSE(watch.isStarted());
		CHECK_FALSE(watch.isPaused());
		CHECK_FALSE(watch.isRunning());
		CHECK(watch.elapsed() == 0s);

		watch.start();
		clock.now += 250ms;
		watch.start();
		watch.resume();
		clock.now += 750ms;
		CHECK(watch.isStarted());
		CHECK(watch.isRunning());
		CHECK(watch.elapsed() == 1s);

		watch.pause();
		clock.now += 2s;
		watch.pause();
		CHECK(watch.isStarted());
		CHECK(watch.isPaused());
		CHECK_FALSE(watch.isRunning());
		CHECK(watch.elapsed() == 1s);
		watch.resume();
		clock.now += 1s;
		CHECK(watch.elapsed() == 2s);

		watch.set(5s);
		clock.now += 1s;
		CHECK(watch.elapsed() == 6s);
		watch.reset();
		CHECK_FALSE(watch.isStarted());
		CHECK_FALSE(watch.isPaused());
		clock.now += 1s;
		CHECK(watch.elapsed() == 0s);

		watch.set(-500ms);
		CHECK(watch.isPaused());
		clock.now += 1s;
		CHECK(watch.elapsed() == -500ms);
		watch.start();
		clock.now += 1s;
		CHECK(watch.elapsed() == 500ms);
		watch.restart();
		CHECK(watch.elapsed() == 0s);
		clock.now += 2s;
		CHECK(watch.elapsed() == 2s);
	}

	void CheckUnitsAndFormatting(const auto& value)
	{
		CHECK(value.d() == 1);
		CHECK(value.d64() == 1);
		CHECK(value.dF() == (90'123.125 / 86'400));
		CHECK(value.h() == 25);
		CHECK(value.h64() == 25);
		CHECK(value.hF() == (90'123.125 / 3'600));
		CHECK(value.min() == 1'502);
		CHECK(value.min64() == 1'502);
		CHECK(value.minF() == (90'123.125 / 60));
		CHECK(value.s() == 90'123);
		CHECK(value.s64() == 90'123);
		CHECK(value.sF() == 90'123.125);
		CHECK(value.ms() == 90'123'125);
		CHECK(value.ms64() == 90'123'125);
		CHECK(value.msF() == 90'123'125.0);
		CHECK(value.us() == 90'123'125'000LL);
		CHECK(value.us64() == 90'123'125'000LL);
		CHECK(value.usF() == 90'123'125'000.0);
		CHECK((value > 25h));
		CHECK((26h > value));
		CHECK(std::is_eq(value <=> 90'123'125ms));

		CHECK(value.format() == U"25:02:03.12");
		CHECK(value.format(U"D hh:mm:ss.xxx") == U"1 01:02:03.125");
		CHECK(Format(U"t=", value) == U"t=25:02:03.12");

		std::ostringstream ascii;
		std::wostringstream wide;
		std::basic_ostringstream<char32> utf32;
		ascii << value;
		wide << value;
		utf32 << value;
		CHECK(ascii.str() == "25:02:03.12");
		CHECK(wide.str() == L"25:02:03.12");
		CHECK(utf32.str() == std::u32string{ U"25:02:03.12" });
	}
}

TEST_CASE("ISteadyClock.time_sources")
{
	struct MicroClock final : ISteadyClock
	{
		uint64 now = 123;
		uint64 getMicrosec() noexcept override { return now; }
	};

	MicroClock coarse;
	CHECK(ISteadyClock::GetMicrosec(&coarse) == 123);
	CHECK(ISteadyClock::GetNanosec(&coarse) == 123'000);
	const ManualStopwatch watch{ coarse, StartImmediately::Yes };
	const ManualTimer timer{ coarse, 3us, StartImmediately::Yes };
	coarse.now += 2;
	CHECK(watch.us() == 2);
	CHECK(timer.us() == 1);

	ManualClock clock;
	clock.now += 1'234ns;
	CHECK(ISteadyClock::GetMicrosec(&clock) == 7'000'001);
	CHECK(ISteadyClock::GetNanosec(&clock) == 7'000'001'234ULL);

	const auto us = Time::GetMicrosec();
	const auto ns = Time::GetNanosec();
	CHECK(static_cast<int64>(ISteadyClock::GetMicrosec(nullptr)) >= us);
	CHECK(static_cast<int64>(ISteadyClock::GetNanosec(nullptr)) >= ns);
}

TEST_CASE("Stopwatch.state_transitions")
{
	CheckStopwatch();

	ManualClock clock;
	const ManualStopwatch watch{ clock, 2s, StartImmediately::Yes };
	auto variable = watch;
	variable.setSpeed(0.5);
	clock.now += 1s;
	CHECK(watch.elapsed() == 3s);
	CHECK(variable.elapsed() == 2500ms);
}

TEST_CASE("Stopwatch.units_comparison_and_formatting")
{
	constexpr Duration time = 90'123'125ms;
	const Stopwatch watch{ time };
	RealtimeStopwatch variable{ time };
	variable.setSpeed(0.5);
	CHECK(watch.isPaused());
	CHECK(variable.isPaused());
	CheckUnitsAndFormatting(watch);
	CheckUnitsAndFormatting(AppStopwatch{ time });
	CheckUnitsAndFormatting(variable);
	CheckUnitsAndFormatting(Timer{ time });
	CheckUnitsAndFormatting(AppTimer{ time });
	CheckUnitsAndFormatting(RealtimeTimer{ time });

	ManualClock clock;
	CheckUnitsAndFormatting(ManualStopwatch{ clock, time });
	CheckUnitsAndFormatting(ManualTimer{ clock, time });
}

TEST_CASE("Stopwatch.read_frequency")
{
	ManualClock clock;
	ManualStopwatch frequent{ clock, StartImmediately::Yes };
	frequent.setSpeed(0.5);
	const auto once = frequent;
	for (int32 i = 0; i < 1'000; ++i)
	{
		clock.now += 16'666'667ns;
		(void)frequent.elapsed();
	}
	CHECK(frequent.usF() == 8'333'333.5);
	CHECK(frequent.usF() == once.usF());
	CHECK(frequent.us() == 8'333'333);
}

TEST_CASE("Stopwatch.nanosecond_precision")
{
	ManualClock clock;
	ManualStopwatch watch{ clock, -1'999ns, StartImmediately::Yes };
	CHECK(watch.us() == -1);
	CHECK(watch.usF() == -1.999);
	CHECK(std::is_eq(watch <=> -1'999ns));
	clock.now += 2'000ns;
	CHECK(watch.us() == 0);
	CHECK(watch.usF() == 0.001);
	CHECK((watch > 0s));

	// A conversion to double before scaling by 1 would round up to the next microsecond.
	watch.restart();
	clock.now += 9'007'199'254'740'999ns;
	CHECK(watch.us() == 9'007'199'254'740LL);
	watch.pause();
	watch.resume();
	clock.now += 1ns;
	CHECK(watch.us() == 9'007'199'254'741LL);
}

TEST_CASE("Stopwatch.speed_changes")
{
	ManualClock clock;
	ManualStopwatch watch{ clock, StartImmediately::No };
	CHECK(watch.getSpeed() == 1.0);
	watch.setSpeed(0.5);
	CHECK(clock.reads == 0);
	CHECK_FALSE(watch.isStarted());
	watch.start();
	clock.now += 1ns;
	watch.setSpeed(0.5);
	CHECK(clock.reads == 1);
	clock.now += 1ns;
	CHECK(watch.usF() == 0.001);
	const auto reads = clock.reads;
	watch.setSpeed(2.0);
	CHECK(clock.reads == (reads + 1));
	clock.now += 1'000ns;
	CHECK(watch.usF() == 2.001);
	watch.setSpeed(0.0);
	clock.now += 3s;
	CHECK(watch.isRunning());
	CHECK(watch.usF() == 2.001);

	watch.pause();
	watch.setSpeed(1.5);
	clock.now += 2s;
	CHECK(watch.isPaused());
	CHECK(watch.usF() == 2.001);
	watch.resume();
	clock.now += 1s;
	CHECK(watch.us() == 1'500'002);
	watch.restart();
	CHECK(watch.getSpeed() == 1.5);
	CHECK(watch.elapsed() == 0s);
	watch.reset();
	CHECK(watch.getSpeed() == 1.5);
	CHECK_FALSE(watch.isStarted());
}

TEST_CASE("Timer.remaining_and_restarts")
{
	ManualClock clock;
	ManualTimer timer{ clock, 10s, StartImmediately::No };
	timer.setRemaining(3s);
	timer.pause();
	timer.resume();
	clock.now += 1s;
	CHECK_FALSE(timer.isStarted());
	CHECK_FALSE(timer.isRunning());
	CHECK_FALSE(timer.isPaused());
	CHECK(timer.remaining() == 3s);
	CHECK(timer.duration() == 10s);
	CHECK(timer.progress1_0() == 0.3);

	timer.start();
	CHECK(timer.remaining() == 3s);
	clock.now += 1s;
	timer.start();
	CHECK(timer.remaining() == 2s);
	timer.pause();
	clock.now += 1s;
	CHECK(timer.isPaused());
	CHECK_FALSE(timer.isRunning());
	CHECK(timer.remaining() == 2s);
	timer.set(4s);
	CHECK(timer.isPaused());
	CHECK(timer.duration() == 4s);
	timer.resume();
	clock.now += 1s;
	CHECK(timer.progress0_1() == 0.25);
	timer.setRemaining(5s);
	CHECK(timer.remaining() == 5s);
	CHECK(timer.progress1_0() == 1.0);
	CHECK(timer.progress0_1() == 0.0);
	clock.now += 2s;
	CHECK(timer.remaining() == 3s);

	timer.restart();
	CHECK(timer.remaining() == 4s);
	clock.now += 1s;
	timer.set(8s);
	clock.now += 2s;
	CHECK(timer.remaining() == 6s);
	timer.reset();
	CHECK_FALSE(timer.isStarted());
	CHECK(timer.remaining() == 8s);
	timer.restart(2s);
	CHECK(timer.isRunning());
	CHECK(timer.remaining() == 2s);
	CHECK(timer.duration() == 2s);
}

TEST_CASE("Timer.countdown_boundaries")
{
	const Timer empty;
	CHECK(empty.reachedZero());
	CHECK(empty.progress1_0() == 0.0);
	CHECK(empty.progress0_1() == 1.0);

	ManualClock clock;
	ManualTimer timer{ clock, 2s, StartImmediately::Yes };
	clock.now += 999'999us;
	CHECK(timer.s() == 1);
	CHECK(timer.s_ceil() == 2);
	clock.now += 1us;
	CHECK(timer.s64_ceil() == 1);
	clock.now += 999'999us;
	CHECK(timer.us() == 1);
	CHECK(timer.s() == 0);
	CHECK(timer.s_ceil() == 1);
	CHECK(timer.isRunning());
	CHECK_FALSE(timer.reachedZero());
	clock.now += 1us;
	CHECK(timer.reachedZero());
	CHECK(timer.isStarted());
	CHECK_FALSE(timer.isRunning());
	CHECK(timer.s_ceil() == 0);
	CHECK(timer.progress0_1() == 1.0);
	clock.now += 1s;
	CHECK(timer.remaining() == 0s);
	timer.setRemaining(1s);
	CHECK(timer.isRunning());
	CHECK(timer.remaining() == 1s);
}

TEST_CASE("Timer.sub_microsecond_countdown")
{
	ManualClock clock;
	ManualTimer timer{ clock, 16'667us, StartImmediately::Yes };
	clock.now += 16'666'667ns;
	CHECK(timer.us() == 0);
	CHECK(timer.usF() == 0.333);
	CHECK(std::is_eq(timer <=> 333ns));
	CHECK((timer > 0s));
	CHECK(timer.s_ceil() == 1);
	CHECK(timer.isRunning());
	CHECK_FALSE(timer.reachedZero());
	CHECK(timer.progress1_0() == (333.0 / 16'667'000));
	CHECK(timer.progress0_1() < 1.0);

	auto copy = timer;
	timer.pause();
	clock.now += 333ns;
	CHECK(copy.reachedZero());
	CHECK(timer.usF() == 0.333);
	timer.resume();
	clock.now += 332ns;
	CHECK(timer.remaining() == 1ns);
	CHECK(timer.s64_ceil() == 1);
	CHECK_FALSE(timer.reachedZero());
	clock.now += 1ns;
	CHECK(timer.reachedZero());
	CHECK_FALSE(timer.isRunning());
	CHECK(timer.progress1_0() == 0.0);
	CHECK(timer.progress0_1() == 1.0);
	CHECK(timer.s64_ceil() == 0);
	CHECK(std::is_eq(timer <=> 0s));

	timer.restart(2ns);
	clock.now += 1ns;
	CHECK(timer.progress0_1() == 0.5);
	timer.setRemaining(-1ns);
	CHECK(timer.reachedZero());
	CHECK(timer.remaining() == 0s);
}

TEST_CASE("Clocks.within_frame")
{
	const Stopwatch scene{ StartImmediately::Yes };
	const AppStopwatch app{ StartImmediately::Yes };
	const RealtimeStopwatch real{ StartImmediately::Yes };
	const Timer sceneTimer{ 1ns, StartImmediately::Yes };
	const AppTimer appTimer{ 1ns, StartImmediately::Yes };
	const RealtimeTimer realTimer{ 1ns, StartImmediately::Yes };
	System::Sleep(2ms);
	CHECK(scene.elapsed() == 0s);
	CHECK(app.elapsed() == 0s);
	CHECK((real > 0s));
	CHECK_FALSE(sceneTimer.reachedZero());
	CHECK_FALSE(appTimer.reachedZero());
	CHECK(realTimer.reachedZero());
}

TEST_CASE("Clocks.duration_comparisons")
{
	// A round trip through floating-point microseconds changes both of these values.
	for (const Duration time : { Duration{ 1001ms }, Duration{ 333ns } })
	{
		CAPTURE(time);
		const Stopwatch watch{ time };
		const Timer timer{ time };
		CHECK(std::is_eq(watch <=> watch.elapsed()));
		CHECK(std::is_eq(timer <=> timer.remaining()));
		CHECK(std::is_eq(timer <=> timer.duration()));
	}
}

TEST_CASE("Clocks.fractional_nanosecond_periods")
{
	for (const int32 hz : { 30, 60, 120 })
	{
		CAPTURE(hz);
		const Duration period = Hertz{ hz }.period();
		const auto tick = std::chrono::round<Nanoseconds>(period);
		const Duration rounded = tick;
		ManualClock clock;
		const ManualStopwatch watch{ clock, StartImmediately::Yes };
		const ManualTimer timer{ clock, period, StartImmediately::Yes };

		CHECK(timer.duration() == rounded);
		CHECK((timer <=> period) == (rounded <=> period));
		clock.now += (tick - 1ns);
		CHECK_FALSE(timer.reachedZero());
		clock.now += 1ns;
		CHECK(timer.reachedZero());
		CHECK(watch.elapsed() == rounded);
		CHECK((watch <=> period) == (rounded <=> period));
	}
}

// Run alone in a fresh process to include objects started before the first update.
TEST_CASE("Clocks.frame_time", "[.startup]")
{
	REQUIRE(Scene::FrameCount() == 0);
	const auto step = Scene::GetFixedDeltaTime();
	const double scale = Scene::GetTimeScale();
	const bool paused = Scene::IsPaused();
	const bool vsync = Graphics::IsVSyncEnabled();
	const ScopeExit restore{ [=]
	{
		Scene::SetFixedDeltaTime(step);
		Scene::SetTimeScale(scale);
		Scene::SetPaused(paused);
		Graphics::SetVSyncEnabled(vsync);
	} };
	Graphics::SetVSyncEnabled(false);
	Scene::SetFixedDeltaTime(60_Hz);
	Scene::SetTimeScale(0.5);

	const Stopwatch scene{ StartImmediately::Yes };
	const AppStopwatch app{ StartImmediately::Yes };
	Stopwatch animation{ StartImmediately::Yes };
	animation.setSpeed(2.0);
	const Timer cooldown{ 1s, StartImmediately::Yes };
	FixedStepClock physics;
	int32 ticks = 0;
	REQUIRE(System::Update());
	CHECK(scene.elapsed() == 0s);
	CHECK(app.elapsed() == 0s);
	CHECK(cooldown.remaining() == 1s);

	auto advance = [&](const int32 intervals)
	{
		for (int32 i = 0; i < intervals; ++i)
		{
			REQUIRE(System::Update());
			ticks += physics.advance().count;
		}
	};
	advance(60);
	CHECK(scene.elapsed() == 500ms);
	CHECK(app.elapsed() == 1s);
	CHECK(animation.elapsed() == 1s);
	CHECK(cooldown.remaining() == 500ms);
	CHECK(ticks == 60);

	Scene::SetPaused(true);
	const AppTimer hitStop{ 1s, StartImmediately::Yes };
	advance(59);
	CHECK_FALSE(hitStop.reachedZero());
	advance(1);
	CHECK(hitStop.reachedZero());
	CHECK(scene.isRunning());
	CHECK(scene.elapsed() == 500ms);
	CHECK(app.elapsed() == 2s);
	CHECK(animation.elapsed() == 1s);
	CHECK(cooldown.isRunning());
	CHECK(cooldown.remaining() == 500ms);
	CHECK(ticks == 60);

	Scene::SetPaused(false);
	advance(59);
	CHECK_FALSE(cooldown.reachedZero());
	advance(1);
	CHECK(cooldown.reachedZero());
	CHECK(scene.elapsed() == 1s);
	CHECK(app.elapsed() == 3s);
	CHECK(animation.elapsed() == 2s);
	CHECK(ticks == 120);

	// Start between whole seconds. Rounding each interval independently would drift.
	Scene::SetTimeScale(1.0);
	for (const int32 hz : { 30, 60, 120 })
	{
		CAPTURE(hz);
		Scene::SetFixedDeltaTime(Hertz{ hz });
		advance(1);
		const Stopwatch watch{ StartImmediately::Yes };
		const AppStopwatch menu{ StartImmediately::Yes };
		const Timer timer{ 100ms, StartImmediately::Yes };
		const AppTimer timeout{ 100ms, StartImmediately::Yes };
		advance((hz / 10) - 1);
		CHECK_FALSE(timer.reachedZero());
		CHECK_FALSE(timeout.reachedZero());
		advance(1);
		CHECK(timer.reachedZero());
		CHECK(timeout.reachedZero());
		CHECK(watch.elapsed() == 100ms);
		CHECK(menu.elapsed() == 100ms);

		// One period has a fractional nanosecond. Cover all three possible start phases.
		const Duration period = Hertz{ hz }.period();
		const Duration rounded = std::chrono::round<Nanoseconds>(period);
		for (int32 phase = 0; phase < 3; ++phase)
		{
			CAPTURE(phase);
			const Stopwatch frame{ StartImmediately::Yes };
			const AppStopwatch appFrame{ StartImmediately::Yes };
			const Timer wait{ period, StartImmediately::Yes };
			const AppTimer appWait{ period, StartImmediately::Yes };
			CHECK_FALSE(wait.reachedZero());
			CHECK_FALSE(appWait.reachedZero());
			advance(1);
			CHECK(wait.reachedZero());
			CHECK(appWait.reachedZero());
			CHECK(frame.elapsed() == rounded);
			CHECK(appFrame.elapsed() == rounded);
			CHECK((frame >= period) == (rounded >= period));
			CHECK((appFrame >= period) == (rounded >= period));
		}
	}
}
