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

# include <Siv3D/FixedStepClock.hpp>
# include "FixedStepFrequency.hpp"
# include <Siv3D/Error.hpp>
# include <Siv3D/Utility.hpp>
# include <cmath>

namespace s3d
{
	namespace
	{
		constexpr int64 NanosecondsPerSecond = detail::FixedStepNanosecondsPerSecond;
	}

	FixedStepClock::FixedStepClock(const Hertz frequency, const int32 maxSteps)
		: m_frequency{ detail::CheckedFixedStepFrequency(frequency) }
		, m_maxSteps{ maxSteps }
	{
		if (maxSteps < 1)
		{
			throw Error{ "FixedStepClock maxSteps must be positive." };
		}
	}

	FixedStepFrame FixedStepClock::advance(const double elapsed)
	{
		if (not (0.0 <= elapsed))
		{
			throw Error{ "FixedStepClock::advance() requires non-negative elapsed time." };
		}

		double seconds;
		const double fraction = std::modf(elapsed, &seconds);
		const double ns = (fraction * NanosecondsPerSecond + m_fractionalNanoseconds);
		const int64 roundedNs = static_cast<int64>(ns + 0.5);
		m_fractionalNanoseconds = (ns - static_cast<double>(roundedNs));

		// One step is 10^9 phase units. Allow half a nanosecond at a boundary
		// to match rounded frame timestamps, retaining any negative remainder.
		m_phase += (roundedNs * m_frequency);
		const int64 fractionalSteps = ((m_phase + (m_frequency / 2)) / NanosecondsPerSecond);
		m_phase -= (fractionalSteps * NanosecondsPerSecond);

		// Each whole second adds at least one step. Drop excess whole seconds
		// before integer conversion so even long pauses fit in the accumulator.
		const int64 wholeSeconds = static_cast<int64>(Min(seconds, static_cast<double>(m_maxSteps)));
		const int64 steps = ((wholeSeconds * m_frequency) + fractionalSteps);
		const int32 count = static_cast<int32>(Min<int64>(steps, m_maxSteps));
		const double droppedTime = ((seconds - static_cast<double>(wholeSeconds))
			+ static_cast<double>(steps - count) / m_frequency);

		return{ count, Max(0.0, static_cast<double>(m_phase) / NanosecondsPerSecond), droppedTime };
	}

	void FixedStepClock::reset() noexcept
	{
		m_phase = 0;
		m_fractionalNanoseconds = 0.0;
	}
}
