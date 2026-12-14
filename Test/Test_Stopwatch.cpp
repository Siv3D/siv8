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
	struct ManualClock final : ISteadyClock
	{
		Nanoseconds now = 7s;

		uint64 getMicrosec() noexcept override
		{
			return static_cast<uint64>(DurationCast<Microseconds>(now).count());
		}

		uint64 getNanosec() noexcept override
		{
			return static_cast<uint64>(now.count());
		}
	};

	template <class Watch>
	void CheckStopwatch()
	{
		ManualClock clock;
		Watch watch{ StartImmediately::No, &clock };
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
		uint64 getMicrosec() noexcept override { return 123; }
	};

	MicroClock coarse;
	CHECK(ISteadyClock::GetMicrosec(&coarse) == 123);
	CHECK(ISteadyClock::GetNanosec(&coarse) == 123'000);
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
	CheckStopwatch<Stopwatch>();
	CheckStopwatch<VariableSpeedStopwatch>();

	ManualClock clock;
	Stopwatch watch{ 2s, StartImmediately::Yes, &clock };
	VariableSpeedStopwatch variable{ 2s, 0.5, StartImmediately::Yes, &clock };
	clock.now += 1s;
	CHECK(watch.elapsed() == 3s);
	CHECK(variable.elapsed() == 2500ms);
}

TEST_CASE("Stopwatch.units_comparison_and_formatting")
{
	constexpr Duration time = 90'123'125ms;
	const Stopwatch watch{ time };
	const VariableSpeedStopwatch variable{ time, 0.5 };
	CHECK(watch.isPaused());
	CHECK(variable.isPaused());
	CheckUnitsAndFormatting(watch);
	CheckUnitsAndFormatting(variable);
	CheckUnitsAndFormatting(Timer{ time });
}

TEST_CASE("VariableSpeedStopwatch.read_frequency")
{
	ManualClock clock;
	VariableSpeedStopwatch frequent{ 0.5, StartImmediately::Yes, &clock };
	const VariableSpeedStopwatch once{ 0.5, StartImmediately::Yes, &clock };
	for (int32 i = 0; i < 1'000; ++i)
	{
		clock.now += 16'666'667ns;
		(void)frequent.elapsed();
	}
	CHECK(frequent.usF() == 8'333'333.5);
	CHECK(frequent.usF() == once.usF());
	CHECK(frequent.us() == 8'333'333);
}

TEST_CASE("VariableSpeedStopwatch.speed_changes")
{
	ManualClock clock;
	VariableSpeedStopwatch watch{ StartImmediately::No, &clock };
	CHECK(watch.getSpeed() == 1.0);
	watch.setSpeed(0.5);
	CHECK_FALSE(watch.isStarted());
	watch.start();
	clock.now += 1ns;
	watch.setSpeed(0.5);
	clock.now += 1ns;
	CHECK(watch.usF() == 0.001);
	watch.setSpeed(2.0);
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
}

TEST_CASE("Timer.remaining_and_restarts")
{
	ManualClock clock;
	Timer timer{ 10s, StartImmediately::No, &clock };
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
	Timer timer{ 2s, StartImmediately::Yes, &clock };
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
