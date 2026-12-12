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

# include <Siv3D/Physics2D/P2StepClock.hpp>
# include <Siv3D/Error.hpp>
# include <algorithm>
# include <cmath>

namespace s3d
{
	namespace
	{
		constexpr int64 NanosecondsPerSecond = 1'000'000'000;
	}

	P2StepClock::P2StepClock(const int32 frequency, const int32 maxSteps)
		: m_frequency{ frequency }
		, m_maxSteps{ maxSteps }
	{
		if ((frequency < 1) || (NanosecondsPerSecond < frequency))
		{
			throw Error{ "P2StepClock frequency must be between 1 and 1000000000 Hz." };
		}

		if (maxSteps < 1)
		{
			throw Error{ "P2StepClock maxSteps must be positive." };
		}
	}

	P2StepFrame P2StepClock::advance(const double elapsed)
	{
		if (not (0.0 <= elapsed))
		{
			throw Error{ "P2StepClock::advance() requires non-negative elapsed time." };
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
		const int64 wholeSeconds = static_cast<int64>(std::min(seconds, static_cast<double>(m_maxSteps)));
		const int64 steps = ((wholeSeconds * m_frequency) + fractionalSteps);
		const int32 count = static_cast<int32>(std::min<int64>(steps, m_maxSteps));
		const double droppedTime = ((seconds - static_cast<double>(wholeSeconds))
			+ static_cast<double>(steps - count) / m_frequency);

		return{ count, std::max(0.0, static_cast<double>(m_phase) / NanosecondsPerSecond), droppedTime };
	}

	void P2StepClock::reset() noexcept
	{
		m_phase = 0;
		m_fractionalNanoseconds = 0.0;
	}
}
