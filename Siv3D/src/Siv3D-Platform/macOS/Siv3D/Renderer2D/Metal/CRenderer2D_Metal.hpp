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
# include <Siv3D/ConstantBuffer.hpp>
# include <Siv3D/Renderer2D/Renderer2DDrawing.hpp>
# include <Siv3D/Renderer/Metal/CRenderer_Metal.hpp>
# include <Siv3D/Renderer2D/Renderer2DCommon.hpp>
# include <Siv3D/Renderer2D/Renderer2DEngineShaders.hpp>
# include <Siv3D/Renderer2D/Renderer2DCustomShaders.hpp>
# include "MetalVertexBufferManager2D.hpp"
# include "MetalRenderer2DCommandManager.hpp"

namespace s3d
{
	class CShader_Metal;
	class CTexture_Metal;

	class CRenderer2D_Metal final : public Renderer2DDrawing<CRenderer2D_Metal>
	{
		friend class Renderer2DDrawing<CRenderer2D_Metal>;

	public:

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		~CRenderer2D_Metal() override;

		////////////////////////////////////////////////////////////////
		//
		//	init
		//
		////////////////////////////////////////////////////////////////

		void init() override;

		////////////////////////////////////////////////////////////////
		//
		//	setConstantBuffer
		//
		////////////////////////////////////////////////////////////////

		void setConstantBuffer(ShaderStage stage, uint32 slot, const void* data, size_t size) override;

		////////////////////////////////////////////////////////////////
		//
		//	beginConstantBufferScope, endConstantBufferScope
		//
		////////////////////////////////////////////////////////////////

		uint32 beginConstantBufferScope(ShaderStage stage, uint32 slot, const void* data, size_t size, size_t capacity = 0) override;

		void endConstantBufferScope(ShaderStage stage, uint32 slot, uint32 previous) override;

		////////////////////////////////////////////////////////////////
		//
		//	flush
		//
		////////////////////////////////////////////////////////////////

		void flush() override;

		// フレーム末尾では、後続の描画に備えた MSAA サンプルの保存を省く。
		void flush(bool finalScenePass);

		////////////////////////////////////////////////////////////////
		//
		//	resetScenePass
		//
		////////////////////////////////////////////////////////////////

		void resetScenePass() noexcept { m_scenePassStarted = false; }

		////////////////////////////////////////////////////////////////
		//
		//	prepareFrame
		//
		////////////////////////////////////////////////////////////////

		void prepareFrame(size_t frameIndex);

	private:

		MTL::Device* m_device			= nullptr;

		CRenderer_Metal* m_pRenderer	= nullptr;
		
		CShader_Metal* m_pShader		= nullptr;

		CTexture_Metal* m_pTexture		= nullptr;

		MetalVertexBufferManager2D m_vertexBufferManager;

		MetalRenderer2DCommandManager m_commandManager;

		struct ConstantBufferFrame
		{
			Array<NS::SharedPtr<MTL::Buffer>> pages;
			size_t pageIndex = 0;
			size_t offset = 0;
		};

		std::array<ConstantBufferFrame, MetalFrameContext::MaxInflightFrames> m_constantBufferFrames;

		size_t m_constantBufferFrameIndex = 0;

		uint32 m_indexReadPos = 0;

		bool m_scenePassStarted = false;

		Renderer2DEngineShaders m_engineShader;
		
		Renderer2DCustomShaders m_currentCustomShader;
		
		ConstantBuffer<VSConstants2D> m_vsConstants;

		ConstantBuffer<PSConstants2D> m_psConstants;

		ConstantBuffer<PSEffectConstants2D> m_psEffectConstants;

		////////////////////////////////////////////////////////////////
		//
		//	createBuffer
		//
		////////////////////////////////////////////////////////////////

		Vertex2DBufferPointer createBuffer(uint16 vertexCount, uint32 indexCount);

		////////////////////////////////////////////////////////////////
		//
		//	bindCustomConstantBuffer
		//
		////////////////////////////////////////////////////////////////

		void bindCustomConstantBuffer(MTL::RenderCommandEncoder* encoder, const ConstantBuffer2DCommand& command, const void* data);
	};
}
