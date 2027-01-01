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

# include "MetalRenderer2DCommandManager.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	MetalRenderer2DCommandManager::MetalRenderer2DCommandManager()
	{
		reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	reset
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::reset(const Renderer2DCustomShaders& shaders)
	{
		resetCommands(shaders);
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushDraw
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushDraw(const uint32 indexCount)
	{
		if (m_stateTracker.hasStateChange())
		{
			flush();
		}

		m_currentDraw.indexCount += indexCount;
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushBaseVertex
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushBaseVertex(const uint32 baseVertex)
	{
		if (m_currentDraw.baseVertex == baseVertex)
		{
			return;
		}

		// 描画状態が同じでも、異なる頂点区間のインデックスを一つの Draw にまとめない。
		if (m_currentDraw.indexCount)
		{
			flush();
		}

		// 頂点だけの図形は Draw を登録しないため、基準位置は確保時に更新する。
		m_currentDraw.baseVertex = baseVertex;
	}
}
