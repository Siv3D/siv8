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

# include <Siv3D/TrailMotion.hpp>
# include <Siv3D/Utility.hpp>
# include <algorithm>
# include <cmath>

namespace s3d
{
	TrailMotion::TrailMotion(const double lifeTimeSec, const Hertz frequency) noexcept
		: m_trail{ lifeTimeSec }
		, m_frequency{ std::clamp(frequency, 1_Hz, 512_Hz) } {}

	TrailMotion& TrailMotion::setFrequency(const Hertz frequency) noexcept
	{
		const Hertz next = std::clamp(frequency, 1_Hz, 512_Hz);

		if (m_frequency != next)
		{
			m_frequency = next;
			m_origin += m_elapsed;
			m_elapsed = m_rounding = 0.0;
		}

		return *this;
	}

	TrailMotion& TrailMotion::update(const double deltaSec)
	{
		if (deltaSec <= 0.0)
		{
			return *this;
		}

		// Accumulate frame time with compensation, but derive sample times from
		// their indices so they do not drift with the number of generated points.
		const double before = m_elapsed;
		const double delta = (deltaSec - m_rounding);
		m_elapsed += delta;
		m_rounding = ((m_elapsed - before) - delta);

		if (not (m_positionFunction || m_sampleFunction))
		{
			m_trail.update(deltaSec);
			return *this;
		}

		const double hz = m_frequency.count();
		// As in P2StepClock, accept frame timestamps rounded to the nearest ns.
		const auto indexAt = [hz](const double time) { return std::floor((time + 0.5e-9) * hz); };
		const double last = indexAt(m_elapsed);
		const double count = (last - indexAt(before));
		if (count > MaxSamplesPerUpdate)
		{
			m_trail.startNewSegment();
		}

		double previous = before;
		const int32 samples = static_cast<int32>(Min<double>(count, MaxSamplesPerUpdate));
		for (int32 i = samples; 0 < i; --i)
		{
			const double time = ((last - (i - 1)) / hz);
			const double at = Min(time, m_elapsed);
			m_trail.update(at - previous);
			previous = at;

			const double t = (m_origin + time);
			const Sample sample = m_positionFunction ? Sample{ m_positionFunction(t) } : m_sampleFunction(t);
			m_trail.add((m_center + sample.pos), sample.color, sample.width);
		}

		// Even when the next sample is not due yet, age the recorded points.
		if (previous < m_elapsed)
		{
			m_trail.update(m_elapsed - previous);
		}

		return *this;
	}
}
