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
# include <Siv3D/Renderer2D/Renderer2DDrawing.hpp>
# include <Siv3D/Renderer/D3D11/CRenderer_D3D11.hpp>
# include <Siv3D/Shader/D3D11/CShader_D3D11.hpp>
# include <Siv3D/Renderer2D/Renderer2DEngineShaders.hpp>
# include <Siv3D/Renderer2D/Renderer2DCustomShaders.hpp>
# include "D3D11VertexBufferManager2D.hpp"
# include "D3D11Renderer2DCommandManager.hpp"

namespace s3d
{
	class CRenderer2D_D3D11 final : public Renderer2DDrawing<CRenderer2D_D3D11>
	{
		friend class Renderer2DDrawing<CRenderer2D_D3D11>;

	public:

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		~CRenderer2D_D3D11() override;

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

	private:

		CRenderer_D3D11* m_pRenderer	= nullptr;

		CShader_D3D11* m_pShader		= nullptr;

		CTexture_D3D11* m_pTexture		= nullptr;

		ID3D11Device* m_device			= nullptr;

		ID3D11DeviceContext1* m_context	= nullptr;

		ComPtr<ID3D11InputLayout> m_inputLayout;

		D3D11VertexBufferManager2D m_vertexBufferManager2D;

		D3D11Renderer2DCommandManager m_commandManager;

		// 各スロットが別のページを使用中でも、次の転送に使えるページを 1 枚確保できる。
		std::array<ComPtr<ID3D11Buffer>, (2 * Graphics::ConstantBufferSlotCount + 1)> m_customConstantPages;

		ComPtr<ID3D11Buffer> m_initialConstants;

		ComPtr<ID3D11Buffer> m_standardConstantPage;

		Renderer2DEngineShaders m_engineShader;

		Renderer2DCustomShaders m_currentCustomShader;

		////////////////////////////////////////////////////////////////
		//
		//	createBuffer
		//
		////////////////////////////////////////////////////////////////

		Vertex2DBufferPointer createBuffer(uint16 vertexCount, uint32 indexCount);
	};
}
