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

# include "CScene.hpp"
# include <Siv3D/detail/ClockSource.hpp>
# include <atomic>

namespace s3d
{
	namespace
	{
		// エンジンの生存期間外や別スレッドからも、各時計の最終更新値を読み取れるようにする。
		constinit std::atomic<double> g_sceneTimeSec{ 0.0 };
		constinit std::atomic<double> g_appTimeSec{ 0.0 };
	}

	double detail::SceneClock::now() noexcept
	{
		return g_sceneTimeSec.load(std::memory_order_relaxed);
	}

	double detail::AppClock::now() noexcept
	{
		return g_appTimeSec.load(std::memory_order_relaxed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	void CScene::update()
	{
		m_sceneTime.update(Time::GetNanosec());

		g_sceneTimeSec.store(m_sceneTime.getTimeSec(), std::memory_order_relaxed);
		g_appTimeSec.store(m_sceneTime.getAppTimeSec(), std::memory_order_relaxed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSceneTime
	//
	////////////////////////////////////////////////////////////////

	SceneTime& CScene::getSceneTime() noexcept
	{
		return m_sceneTime;
	}
}
