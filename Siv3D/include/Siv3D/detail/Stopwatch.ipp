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
# include <cassert>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline BasicStopwatch<Source>::BasicStopwatch(const StartImmediately startImmediately) noexcept
		requires detail::BuiltinClockSource<Source>
	{
		if (startImmediately)
		{
			start();
		}
	}

	template <detail::ClockSource Source>
	inline BasicStopwatch<Source>::BasicStopwatch(const Duration& startTime, const StartImmediately startImmediately) noexcept
		requires detail::BuiltinClockSource<Source>
	{
		set(startTime);

		if (startImmediately)
		{
			start();
		}
	}

	template <detail::ClockSource Source>
	inline BasicStopwatch<Source>::BasicStopwatch(ISteadyClock& clock, const StartImmediately startImmediately) noexcept
		requires std::same_as<Source, ISteadyClock>
		: m_clock{ &clock }
	{
		if (startImmediately)
		{
			start();
		}
	}

	template <detail::ClockSource Source>
	inline BasicStopwatch<Source>::BasicStopwatch(ISteadyClock& clock, const Duration& startTime, const StartImmediately startImmediately) noexcept
		requires std::same_as<Source, ISteadyClock>
		: m_clock{ &clock }
	{
		set(startTime);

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
	inline bool BasicStopwatch<Source>::isStarted() const noexcept
	{
		return m_isStarted;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isPaused
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline bool BasicStopwatch<Source>::isPaused() const noexcept
	{
		return (m_isStarted && m_pausing);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isRunning
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline bool BasicStopwatch<Source>::isRunning() const noexcept
	{
		return (m_isStarted && (not m_pausing));
	}

	////////////////////////////////////////////////////////////////
	//
	//	start
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicStopwatch<Source>::start() noexcept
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
	inline void BasicStopwatch<Source>::pause() noexcept
	{
		m_accumulatedNanosec = elapsedNanosec();

		m_pausing = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	resume
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicStopwatch<Source>::resume() noexcept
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
	inline void BasicStopwatch<Source>::reset() noexcept
	{
		m_accumulatedNanosec = 0;

		m_isStarted = false;

		m_pausing = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	restart
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicStopwatch<Source>::restart() noexcept
	{
		reset();

		start();
	}

	////////////////////////////////////////////////////////////////
	//
	//	set
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicStopwatch<Source>::set(const Duration& time) noexcept
	{
		m_isStarted = true;

		m_accumulatedNanosec = detail::ToClockNanosec(time.count());

		if (not m_pausing)
		{
			m_startTime = m_clock.now();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	setSpeed, getSpeed
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline void BasicStopwatch<Source>::setSpeed(const double speed) noexcept
	{
		assert(std::isfinite(speed) && (0.0 <= speed));

		if (speed == m_speed)
		{
			return;
		}

		if (not m_pausing)
		{
			const time_point now = m_clock.now();
			m_accumulatedNanosec = elapsedNanosecAt(now);
			m_startTime = now;
		}

		m_speed = speed;
	}

	template <detail::ClockSource Source>
	inline double BasicStopwatch<Source>::getSpeed() const noexcept
	{
		return m_speed;
	}

	////////////////////////////////////////////////////////////////
	//
	//	d, d64, dF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicStopwatch<Source>::d() const noexcept
	{
		return static_cast<int32>(d64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::d64() const noexcept
	{
		return (elapsedNanosec() / 86'400'000'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicStopwatch<Source>::dF() const noexcept
	{
		return (elapsedNanosec() / 86'400'000'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	h, h64, hF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicStopwatch<Source>::h() const noexcept
	{
		return static_cast<int32>(h64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::h64() const noexcept
	{
		return (elapsedNanosec() / 3'600'000'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicStopwatch<Source>::hF() const noexcept
	{
		return (elapsedNanosec() / 3'600'000'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	min, min64, minF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicStopwatch<Source>::min() const noexcept
	{
		return static_cast<int32>(min64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::min64() const noexcept
	{
		return (elapsedNanosec() / 60'000'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicStopwatch<Source>::minF() const noexcept
	{
		return (elapsedNanosec() / 60'000'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	s, s64, sF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicStopwatch<Source>::s() const noexcept
	{
		return static_cast<int32>(s64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::s64() const noexcept
	{
		return (elapsedNanosec() / 1'000'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicStopwatch<Source>::sF() const noexcept
	{
		return (elapsedNanosec() / 1'000'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	ms, ms64, msF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int32 BasicStopwatch<Source>::ms() const noexcept
	{
		return static_cast<int32>(ms64());
	}

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::ms64() const noexcept
	{
		return (elapsedNanosec() / 1'000'000LL);
	}

	template <detail::ClockSource Source>
	inline double BasicStopwatch<Source>::msF() const noexcept
	{
		return (elapsedNanosec() / 1'000'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	us, us64, usF
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::us() const noexcept
	{
		return (elapsedNanosec() / 1'000LL);
	}

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::us64() const noexcept
	{
		return us();
	}

	template <detail::ClockSource Source>
	inline double BasicStopwatch<Source>::usF() const noexcept
	{
		return (elapsedNanosec() / 1'000.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	elapsed
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline Duration BasicStopwatch<Source>::elapsed() const noexcept
	{
		return SecondsF{ sF() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	format
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline String BasicStopwatch<Source>::format(const StringView format) const
	{
		return FormatTime(elapsed(), format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	private
	//
	////////////////////////////////////////////////////////////////

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::elapsedNanosecAt(const time_point now) const noexcept
	{
		const int64 delta = detail::ClockElapsedNanosec(now, m_startTime);
		if (m_speed == DefaultSpeed) [[likely]]
		{
			return (m_accumulatedNanosec + delta);
		}

		return (m_accumulatedNanosec + static_cast<int64>(delta * m_speed));
	}

	template <detail::ClockSource Source>
	inline int64 BasicStopwatch<Source>::elapsedNanosec() const noexcept
	{
		return (m_pausing ? m_accumulatedNanosec : elapsedNanosecAt(m_clock.now()));
	}
}
