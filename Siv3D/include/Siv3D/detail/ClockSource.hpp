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

# pragma once
# include <cmath>
# include <concepts>
# include <type_traits>
# include <utility>
# include "../ISteadyClock.hpp"

namespace s3d::detail
{
	struct SceneClock
	{
		[[nodiscard]]
		static double now() noexcept;
	};

	struct AppClock
	{
		[[nodiscard]]
		static double now() noexcept;
	};

	struct RealtimeClock
	{
		[[nodiscard]]
		static uint64 now() noexcept
		{
			return static_cast<uint64>(Time::GetNanosec());
		}
	};

	struct CustomClock
	{
		ISteadyClock* clock;

		[[nodiscard]]
		uint64 now() const noexcept
		{
			return clock->getNanosec();
		}
	};

	template <class Source>
	concept BuiltinClockSource = (std::same_as<Source, SceneClock>
		|| std::same_as<Source, AppClock> || std::same_as<Source, RealtimeClock>);

	template <class Source>
	concept ClockSource = (BuiltinClockSource<Source> || std::same_as<Source, ISteadyClock>);

	template <ClockSource Source>
	using ClockStorage = std::conditional_t<std::same_as<Source, ISteadyClock>, CustomClock, Source>;

	template <ClockSource Source>
	using ClockTimePoint = decltype(std::declval<const ClockStorage<Source>&>().now());

	[[nodiscard]]
	inline int64 ToClockNanosec(const double seconds) noexcept
	{
		return std::llround(seconds * 1'000'000'000.0);
	}

	// フレーム時計は区間の両端を別々に丸めると、1/60 秒のタイマーが 1 ns 残ることがある。
	[[nodiscard]]
	inline int64 ClockElapsedNanosec(const double now, const double start) noexcept
	{
		return ToClockNanosec(now - start);
	}

	[[nodiscard]]
	inline int64 ClockElapsedNanosec(const uint64 now, const uint64 start) noexcept
	{
		return static_cast<int64>(now - start);
	}
}
