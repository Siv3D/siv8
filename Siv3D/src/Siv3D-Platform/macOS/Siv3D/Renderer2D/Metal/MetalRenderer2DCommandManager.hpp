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
# include "MetalRenderer2DCommand.hpp"
# include <Siv3D/Renderer2D/Renderer2DCommandManager.hpp>

namespace s3d
{
	class MetalRenderer2DCommandManager : public Renderer2DCommandManager<MetalRenderer2DCommand, MetalDrawCommand>
	{
	public:

		MetalRenderer2DCommandManager();

		void reset(const Renderer2DCustomShaders& shaders = {});

		void pushDraw(uint32 indexCount);

		void pushBaseVertex(uint32 baseVertex);
	};
}
