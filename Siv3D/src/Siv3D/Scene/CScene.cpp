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
# include <Siv3D/Time.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	void CScene::update()
	{
		m_sceneTime.update(Time::GetNanosec());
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
