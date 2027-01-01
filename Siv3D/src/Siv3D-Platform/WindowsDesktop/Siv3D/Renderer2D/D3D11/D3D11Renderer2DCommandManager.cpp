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

# include "D3D11Renderer2DCommandManager.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	D3D11Renderer2DCommandManager::D3D11Renderer2DCommandManager()
	{
		reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	reset
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::reset(const Renderer2DCustomShaders& shaders)
	{
		m_pendingBatchIndex.reset();
		resetCommands(shaders, {
			{ D3D11Renderer2DCommandType::SetBuffers, 0 },
			{ D3D11Renderer2DCommandType::UpdateBuffers, 0 },
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	deferUpdateBuffers
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::deferUpdateBuffers(const uint32 batchIndex)
	{
		// 確保だけでは描画されるとは限らないため、切り替えは次の pushDraw() まで保留する。
		// その間に別のバッチへ進んだ場合、中間のバッチには Draw がないので転送を省略できる。
		m_pendingBatchIndex = batchIndex;
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushDraw
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::pushDraw(const uint32 indexCount)
	{
		// 描画状態またはバッチを切り替える前に、それまでの Draw を確定する。
		if (m_stateTracker.hasStateChange() || m_pendingBatchIndex)
		{
			flush();
		}

		if (m_pendingBatchIndex)
		{
			m_commands.emplace_back(D3D11Renderer2DCommandType::UpdateBuffers, *m_pendingBatchIndex);
			m_currentDraw.startIndex = 0;
			m_pendingBatchIndex.reset();
		}

		// 各 Build は図形全体を一度に確保するため、今回のインデックスはすべて同じバッチに属する。
		m_currentDraw.indexCount += indexCount;
	}
}
