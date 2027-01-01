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

# include <Siv3D/Scene.hpp>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/Error.hpp>
# include "IScene.hpp"
# include "SceneTime.hpp"
# include "SceneStyle.hpp"
# include "SceneUtility.hpp"
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace Scene
	{
		void Configure(const SceneConfig& config)
		{
			SIV3D_ENGINE(Renderer)->configureScene(config);
		}

		SceneConfig GetConfig() noexcept
		{
			return SIV3D_ENGINE(Renderer)->getSceneConfig();
		}

		s3d::Size RenderResolution() noexcept
		{
			return SIV3D_ENGINE(Renderer)->getSceneBufferSize();
		}

		////////////////////////////////////////////////////////////////
		//
		//	Size
		//
		////////////////////////////////////////////////////////////////

		s3d::Size Size() noexcept
		{
			return SIV3D_ENGINE(Renderer)->getSceneSize();
		}

		////////////////////////////////////////////////////////////////
		//
		//	Width
		//
		////////////////////////////////////////////////////////////////

		int32 Width() noexcept
		{
			return Size().x;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Height
		//
		////////////////////////////////////////////////////////////////

		int32 Height() noexcept
		{
			return Size().y;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Center, CenterF
		//
		////////////////////////////////////////////////////////////////

		Point Center() noexcept
		{
			return (Size() / 2);
		}

		Vec2 CenterF() noexcept
		{
			return (Size() * 0.5);
		}

		////////////////////////////////////////////////////////////////
		//
		//	Rect
		//
		////////////////////////////////////////////////////////////////

		s3d::Rect Rect() noexcept
		{
			return s3d::Rect{ Size() };
		}

		////////////////////////////////////////////////////////////////
		//
		//	SetBackground
		//
		////////////////////////////////////////////////////////////////

		void SetBackground(const ColorF& color)
		{
			SIV3D_ENGINE(Renderer)->getSceneStyle().backgroundColor = color;
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetBackground
		//
		////////////////////////////////////////////////////////////////

		const ColorF& GetBackground() noexcept
		{
			return SIV3D_ENGINE(Renderer)->getSceneStyle().backgroundColor;
		}

		////////////////////////////////////////////////////////////////
		//
		//	SetLetterbox
		//
		////////////////////////////////////////////////////////////////

		void SetLetterbox(const ColorF& color)
		{
			SIV3D_ENGINE(Renderer)->getSceneStyle().letterboxColor = color;
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetLetterbox
		//
		////////////////////////////////////////////////////////////////

		const ColorF& GetLetterbox() noexcept
		{
			return SIV3D_ENGINE(Renderer)->getSceneStyle().letterboxColor;
		}

		////////////////////////////////////////////////////////////////
		//
		//	SetMSAASampleCount
		//
		////////////////////////////////////////////////////////////////

		void SetMSAASampleCount(const MSAASampleCount sampleCount)
		{
			switch (sampleCount)
			{
			case MSAASampleCount::NoMSAA:
			case MSAASampleCount::X2MSAA:
			case MSAASampleCount::X4MSAA:
				break;
			default:
				throw Error{ "Scene::SetMSAASampleCount(): Invalid sample count" };
			}
			SIV3D_ENGINE(Renderer)->setSceneSampleCount(FromEnum(sampleCount));
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetMSAASampleCount
		//
		////////////////////////////////////////////////////////////////

		MSAASampleCount GetMSAASampleCount() noexcept
		{
			return static_cast<MSAASampleCount>(SIV3D_ENGINE(Renderer)->getSceneSampleCount());
		}

		////////////////////////////////////////////////////////////////
		//
		//	SetMaxDeltaTime
		//
		////////////////////////////////////////////////////////////////

		void SetMaxDeltaTime(const double timeSec)
		{
			SIV3D_ENGINE(Scene)->getSceneTime().setMaxDeltaTimeSec(timeSec);
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetMaxDeltaTime
		//
		////////////////////////////////////////////////////////////////

		double GetMaxDeltaTime() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().getMaxDeltaTimeSec();
		}

		////////////////////////////////////////////////////////////////
		//
		//	SetFixedDeltaTime, GetFixedDeltaTime
		//
		////////////////////////////////////////////////////////////////

		void SetFixedDeltaTime(const Optional<Duration> step)
		{
			SIV3D_ENGINE(Scene)->getSceneTime().setFixedDeltaTime(step);
		}

		void SetFixedDeltaTime(const Hertz frequency)
		{
			SIV3D_ENGINE(Scene)->getSceneTime().setFixedDeltaTime(frequency);
		}

		void SetFixedDeltaTime(const double seconds)
		{
			SetFixedDeltaTime(Duration{ seconds });
		}

		Optional<Duration> GetFixedDeltaTime() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().getFixedDeltaTime();
		}

		////////////////////////////////////////////////////////////////
		//
		//	SetPaused, IsPaused
		//
		////////////////////////////////////////////////////////////////

		void SetPaused(const bool paused) noexcept
		{
			SIV3D_ENGINE(Scene)->getSceneTime().setPaused(paused);
		}

		bool IsPaused() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().isPaused();
		}

		////////////////////////////////////////////////////////////////
		//
		//	SetTimeScale, GetTimeScale
		//
		////////////////////////////////////////////////////////////////

		void SetTimeScale(const double scale)
		{
			SIV3D_ENGINE(Scene)->getSceneTime().setTimeScale(scale);
		}

		double GetTimeScale() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().getTimeScale();
		}

		////////////////////////////////////////////////////////////////
		//
		//	AppDeltaTime, AppTime
		//
		////////////////////////////////////////////////////////////////

		double AppDeltaTime() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().getAppDeltaTimeSec();
		}

		double AppTime() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().getAppTimeSec();
		}

		////////////////////////////////////////////////////////////////
		//
		//	DeltaTime
		//
		////////////////////////////////////////////////////////////////

		double DeltaTime() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().getDeltaTimeSec();
		}

		////////////////////////////////////////////////////////////////
		//
		//	Time
		//
		////////////////////////////////////////////////////////////////

		double Time() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().getTimeSec();
		}

		////////////////////////////////////////////////////////////////
		//
		//	FrameCount
		//
		////////////////////////////////////////////////////////////////

		int32 FrameCount() noexcept
		{
			return SIV3D_ENGINE(Scene)->getSceneTime().getFrameCount();
		}

		////////////////////////////////////////////////////////////////
		//
		//	ClientToScene
		//
		////////////////////////////////////////////////////////////////

		Vec2 ClientToScene(const Vec2 pos) noexcept
		{
			const auto [scale, viewRect] = SIV3D_ENGINE(Renderer)->getLetterboxComposition();
			return ((pos - viewRect.pos) / scale);
		}
	}
}
