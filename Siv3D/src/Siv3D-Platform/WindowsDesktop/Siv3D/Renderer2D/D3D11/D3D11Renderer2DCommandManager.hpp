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
# include <Siv3D/Optional.hpp>
# include "D3D11Renderer2DCommand.hpp"
# include <Siv3D/Renderer2D/Renderer2DCommandManager.hpp>

namespace s3d
{
	class D3D11Renderer2DCommandManager : public Renderer2DCommandManager<D3D11Renderer2DCommand, D3D11DrawCommand>
	{
	public:

		D3D11Renderer2DCommandManager();

		void reset(const Renderer2DCustomShaders& shaders = {});

		void pushDraw(uint32 indexCount);

		void deferUpdateBuffers(uint32 batchIndex);

	private:

		// 描画を伴わない確保が続いた場合も、最後の切り替え先だけを保持する。
		Optional<uint32> m_pendingBatchIndex;
	};
}
