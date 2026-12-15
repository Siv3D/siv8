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
# include "../MinMax.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline BasicTimer<Source>::BasicTimer(const Duration& duration, const StartImmediately startImmediately) noexcept
		requires detail::BuiltinClockSource<Source>
		: m_durationNanosec{ detail::ToClockNanosec(duration.count()) }
		, m_remainingNanosec{ m_durationNanosec }
	{
		if (startImmediately)
		{
			start();
		}
	}

	template <detail::ClockSource Source>
	inline BasicTimer<Source>::BasicTimer(ISteadyClock& clock, const Duration& duration, const StartImmediately startImmediately) noexcept
		requires std::same_as<Source, ISteadyClock>
		: m_durationNanosec{ detail::ToClockNanosec(duration.count()) }
		, m_remainingNanosec{ m_durationNanosec }
		, m_clock{ &clock }
	{
		if (startImmediately)
		{
			start();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	isStarted
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline bool BasicTimer<Source>::isStarted() const noexcept
	{
		return m_isStarted;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isPaused
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline bool BasicTimer<Source>::isPaused() const noexcept
	{
		return (m_isStarted && m_pausing);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isRunning
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline bool BasicTimer<Source>::isRunning() const noexcept
	{
		return (m_isStarted && (not m_pausing) && (not reachedZero()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	reachedZero
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline bool BasicTimer<Source>::reachedZero() const noexcept
	{
		return (remainingNanosec() == 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	start
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicTimer<Source>::start() noexcept
	{
		if (not m_pausing)
		{
			return;
		}

		m_isStarted = true;

		m_pausing = false;

		m_startTime = m_clock.now();
	}

	////////////////////////////////////////////////////////////////
	//
	//	pause
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicTimer<Source>::pause() noexcept
	{
		m_remainingNanosec = remainingNanosec();

		m_pausing = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	resume
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicTimer<Source>::resume() noexcept
	{
		if (not isPaused())
		{
			return;
		}

		start();
	}

	////////////////////////////////////////////////////////////////
	//
	//	reset
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicTimer<Source>::reset() noexcept
	{
		m_remainingNanosec = m_durationNanosec;

		m_isStarted = false;

		m_pausing = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	restart
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicTimer<Source>::restart() noexcept
	{
		reset();

		start();
	}

	template <detail::ClockSource Source>
	inline void BasicTimer<Source>::restart(const Duration& duration) noexcept
	{
		reset();

		set(duration);

		start();
	}

	////////////////////////////////////////////////////////////////
	//
	//	set
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicTimer<Source>::set(const Duration& duration) noexcept
	{
		setRemaining(duration);

		m_durationNanosec = m_remainingNanosec;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setRemaining
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicTimer<Source>::setRemaining(const Duration& remaining) noexcept
	{
		m_remainingNanosec = detail::ToClockNanosec(remaining.count());

		if (not m_pausing)
		{
			m_startTime = m_clock.now();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	d, d64, dF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicTimer<Source>::d() const noexcept
	{
		return static_cast<int32>(d64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::d64() const noexcept
	{
		return (remainingNanosec() / 86'400'000'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicTimer<Source>::dF() const noexcept
	{
		return (remainingNanosec() / 86'400'000'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	h, h64, hF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicTimer<Source>::h() const noexcept
	{
		return static_cast<int32>(h64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::h64() const noexcept
	{
		return (remainingNanosec() / 3'600'000'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicTimer<Source>::hF() const noexcept
	{
		return (remainingNanosec() / 3'600'000'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	min, mi64, miF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicTimer<Source>::min() const noexcept
	{
		return static_cast<int32>(min64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::min64() const noexcept
	{
		return (remainingNanosec() / 60'000'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicTimer<Source>::minF() const noexcept
	{
		return (remainingNanosec() / 60'000'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	s, s64, sF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicTimer<Source>::s() const noexcept
	{
		return static_cast<int32>(s64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::s64() const noexcept
	{
		return (remainingNanosec() / 1'000'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicTimer<Source>::sF() const noexcept
	{
		return (remainingNanosec() / 1'000'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	s_ceil, s64_ceil
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicTimer<Source>::s_ceil() const noexcept
	{
		return static_cast<int32>(s64_ceil());
	}

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::s64_ceil() const noexcept
	{
		const int64 ns = remainingNanosec();
		return ((ns / 1'000'000'000) + ((ns % 1'000'000'000) != 0));
	}

	////////////////////////////////////////////////////////////////
	//
	//	ms, ms64, msF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicTimer<Source>::ms() const noexcept
	{
		return static_cast<int32>(ms64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::ms64() const noexcept
	{
		return (remainingNanosec() / 1'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicTimer<Source>::msF() const noexcept
	{
		return (remainingNanosec() / 1'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	us, us64, usF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::us() const noexcept
	{
		return (remainingNanosec() / 1'000LL);
	}

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::us64() const noexcept
	{
		return us();
	}

	template <detail::ClockSource Source>
	inline double BasicTimer<Source>::usF() const noexcept
	{
		return (remainingNanosec() / 1'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	duration
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline Duration BasicTimer<Source>::duration() const noexcept
	{
		return SecondsF{ m_durationNanosec / 1'000'000'000.0 };
	}

	////////////////////////////////////////////////////////////////
	//
	//	remaining
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline Duration BasicTimer<Source>::remaining() const noexcept
	{
		return SecondsF{ sF() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	progress1_0
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline double BasicTimer<Source>::progress1_0() const noexcept
	{
		if (m_durationNanosec <= 0)
		{
			return 0.0;
		}
		else
		{
			return (static_cast<double>(Min(remainingNanosec(), m_durationNanosec)) / m_durationNanosec);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	progress0_1
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline double BasicTimer<Source>::progress0_1() const noexcept
	{
		return (1.0 - progress1_0());
	}

	////////////////////////////////////////////////////////////////
	//
	//	format
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline String BasicTimer<Source>::format(const StringView format) const
	{
		return FormatTime(remaining(), format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	private
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int64 BasicTimer<Source>::remainingNanosec() const noexcept
	{
		const int64 elapsed = (m_pausing ? 0 : detail::ClockElapsedNanosec(m_clock.now(), m_startTime));
		return (Max(m_remainingNanosec, elapsed) - elapsed);
	}
}
