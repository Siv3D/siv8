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
# include <Siv3D/Common.hpp>
# include <Siv3D/Hertz.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/Scene.hpp>

namespace s3d
{
	class SceneTime
	{
	public:

		void update(int64 currentNanoSec);

		int32 getFrameCount() const noexcept;

		double getDeltaTimeSec() const noexcept;

		double getTimeSec() const noexcept;

		double getAppDeltaTimeSec() const noexcept;

		double getAppTimeSec() const noexcept;

		void setPaused(bool paused) noexcept;

		bool isPaused() const noexcept;

		void setTimeScale(double scale);

		double getTimeScale() const noexcept;

		void setFixedDeltaTime(Optional<Duration> step);

		void setFixedDeltaTime(Hertz frequency);

		Optional<Duration> getFixedDeltaTime() const noexcept;

		void setMaxDeltaTimeSec(double timeSec) noexcept;

		double getMaxDeltaTimeSec() const noexcept;

	private:

		struct FixedStep
		{
			double seconds = 0.0; // 0 のときは実測
			double frequency = 0.0; // Hz 指定のときだけ保持
		};

		struct Timeline
		{
			double time = 0.0;
			double delta = 0.0;

			double origin = 0.0;
			int32 steps = 0;

			void beginInterval() noexcept
			{
				origin = time;
				steps = 0;
			}

			void advanceFixed(const FixedStep& step, const double scale) noexcept
			{
				// 丸めた周期を繰り返し足さず、同じ設定が続く区間の開始時刻から求める。
				++steps;
				delta = (step.seconds * scale);
				const double elapsed = (step.frequency ? (steps / step.frequency) : (steps * step.seconds));
				time = (origin + elapsed * scale);
			}
		};

		Timeline m_app, m_scene;

		FixedStep m_step, m_nextStep;

		double m_timeScale = 1.0;

		double m_nextTimeScale = 1.0;

		double m_maxDeltaTimeSec = Scene::DefaultMaxDeltaTime;

		int64 m_previousFrameTimeNanosec = 0;

		int32 m_userFrameCount = 0;

		bool m_paused = false;

		bool m_nextPaused = false;
	};
}
