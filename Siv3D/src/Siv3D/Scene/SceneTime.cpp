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

# include "SceneTime.hpp"
# include <Siv3D/Error.hpp>
# include <cmath>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	void SceneTime::update(const int64 currentNanoSec)
	{
		const int64 previous = m_previousFrameTimeNanosec;
		m_previousFrameTimeNanosec = currentNanoSec;
		m_paused = m_nextPaused;

		const FixedStep step = ((m_maxDeltaTimeSec < m_nextStep.seconds)
			? FixedStep{ m_maxDeltaTimeSec } : m_nextStep);
		if (m_step.seconds != step.seconds)
		{
			m_step = step;
			m_app.beginInterval();
			m_scene.beginInterval();
		}

		if (m_timeScale != m_nextTimeScale)
		{
			m_timeScale = m_nextTimeScale;
			m_scene.beginInterval();
		}

		if (++m_userFrameCount == 1)
		{
			return;
		}

		if (m_step.seconds == 0.0)
		{
			const double measured = ((currentNanoSec - previous) / 1'000'000'000.0);
			m_app.delta = Min(measured, m_maxDeltaTimeSec);
			m_app.time += m_app.delta;
			m_scene.delta = (m_paused ? 0.0 : (m_app.delta * m_timeScale));
			m_scene.time += m_scene.delta;
		}
		else
		{
			m_app.advanceFixed(m_step, 1.0);
			if (m_paused || (m_timeScale == 0.0))
			{
				m_scene.delta = 0.0;
			}
			else
			{
				m_scene.advanceFixed(m_step, m_timeScale);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFrameCount
	//
	////////////////////////////////////////////////////////////////

	int32 SceneTime::getFrameCount() const noexcept
	{
		return m_userFrameCount;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getDeltaTimeSec
	//
	////////////////////////////////////////////////////////////////

	double SceneTime::getDeltaTimeSec() const noexcept
	{
		return m_scene.delta;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getTimeSec
	//
	////////////////////////////////////////////////////////////////

	double SceneTime::getTimeSec() const noexcept
	{
		return m_scene.time;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAppDeltaTimeSec, getAppTimeSec
	//
	////////////////////////////////////////////////////////////////

	double SceneTime::getAppDeltaTimeSec() const noexcept
	{
		return m_app.delta;
	}

	double SceneTime::getAppTimeSec() const noexcept
	{
		return m_app.time;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setPaused, isPaused
	//
	////////////////////////////////////////////////////////////////

	void SceneTime::setPaused(const bool paused) noexcept
	{
		m_nextPaused = paused;
	}

	bool SceneTime::isPaused() const noexcept
	{
		return m_paused;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTimeScale, getTimeScale
	//
	////////////////////////////////////////////////////////////////

	void SceneTime::setTimeScale(const double scale)
	{
		if ((scale < 0.0) || (not std::isfinite(scale)))
		{
			throw Error{ "Scene::SetTimeScale(): The scale must be finite and non-negative." };
		}

		m_nextTimeScale = scale;
	}

	double SceneTime::getTimeScale() const noexcept
	{
		return m_timeScale;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setFixedDeltaTime, getFixedDeltaTime
	//
	////////////////////////////////////////////////////////////////

	void SceneTime::setFixedDeltaTime(const Optional<Duration> step)
	{
		if (step && ((step->count() <= 0.0) || (not std::isfinite(step->count()))))
		{
			throw Error{ "Scene::SetFixedDeltaTime(): The step must be finite and positive." };
		}

		m_nextStep = { step ? step->count() : 0.0, 0.0 };
	}

	void SceneTime::setFixedDeltaTime(const Hertz frequency)
	{
		setFixedDeltaTime(frequency.period());
		m_nextStep.frequency = frequency.count();
	}

	Optional<Duration> SceneTime::getFixedDeltaTime() const noexcept
	{
		if (m_nextStep.seconds == 0.0)
		{
			return none;
		}

		return Duration{ m_nextStep.seconds };
	}

	////////////////////////////////////////////////////////////////
	//
	//	setMaxDeltaTimeSec
	//
	////////////////////////////////////////////////////////////////

	void SceneTime::setMaxDeltaTimeSec(const double timeSec) noexcept
	{
		m_maxDeltaTimeSec = Max(timeSec, 0.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getMaxDeltaTimeSec
	//
	////////////////////////////////////////////////////////////////

	double SceneTime::getMaxDeltaTimeSec() const noexcept
	{
		return m_maxDeltaTimeSec;
	}
}
