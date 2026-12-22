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
# include <Siv3D/ConstantBuffer.hpp>
# include <Siv3D/Renderer2D/Renderer2DDrawing.hpp>
# include <Siv3D/Renderer/D3D11/CRenderer_D3D11.hpp>
# include <Siv3D/Shader/D3D11/CShader_D3D11.hpp>
# include <Siv3D/Renderer2D/Renderer2DCommon.hpp>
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
		//	addPolygon
		//
		////////////////////////////////////////////////////////////////

		void addPolygon(std::span<const Float2> vertices, std::span<const TriangleIndex> triangleIndices, const Optional<Float2>& offset, const Float4& color) override;

		void addPolygon(std::span<const Float2> vertices, std::span<const TriangleIndex> triangleIndices, const Optional<Float2>& offset, const PatternParameters& pattern) override;

		void addPolygon(std::span<const Float2> vertices, std::span<const Vertex2D::IndexType> indices, const Float4& color) override;

		void addPolygon(std::span<const Float2> vertices, std::span<const Vertex2D::IndexType> indices, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addPolygonTransformed
		//
		////////////////////////////////////////////////////////////////

		void addPolygonTransformed(std::span<const Float2> vertices, std::span<const TriangleIndex> triangleIndices, float s, float c, const Float2& offset, const Float4& color) override;

		void addPolygonTransformed(std::span<const Float2> vertices, std::span<const TriangleIndex> triangleIndices, float s, float c, const Float2& offset, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addTexturedCircle
		//
		////////////////////////////////////////////////////////////////

		void addTexturedCircle(const Texture& texture, const Circle& circle, const FloatRect& uv, const Float4& color) override;

		void addTexturedCircle(const Texture& texture, const Circle& circle, const FloatRect& uv, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		////////////////////////////////////////////////////////////////
		//
		//	addTexturedCirclePie
		//
		////////////////////////////////////////////////////////////////

		void addTexturedCirclePie(const Texture& texture, const Float2& center, float r, float startAngle, float angle, const FloatRect& uv, const Float4& innerColor, const Float4& outerColor) override;

		////////////////////////////////////////////////////////////////
		//
		//	addTexturedRoundRect
		//
		////////////////////////////////////////////////////////////////

		void addTexturedRoundRect(const Texture& texture, const FloatRect& rect, float w, float h, float r, const FloatRect& uvRect, const Float4& color) override;

		void addTexturedRoundRect(const Texture& texture, const FloatRect& rect, float w, float h, float r, const FloatRect& uvRect, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		////////////////////////////////////////////////////////////////
		//
		//	addShadow
		//
		////////////////////////////////////////////////////////////////

		void addShadow(const Float2& center, const Float2& halfSize, float radius, float blur, const Float4& color, bool fill) override;

		void addRotatedShadow(const Float2& center, const Float2& halfSize, const Float2& axis, float radius, float blur, const Float4& color, bool fill) override;

		////////////////////////////////////////////////////////////////
		//
		//	addMesh2D
		//
		////////////////////////////////////////////////////////////////

		void addMesh2D(std::span<const Vertex2D> vertices, std::span<const TriangleIndex> indices, const Optional<Float2>& offset) override;

		void addMesh2D(const Texture& texture, std::span<const Vertex2D> vertices, std::span<const TriangleIndex> indices, const Optional<Float2>& offset) override;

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

		////////////////////////////////////////////////////////////////
		//
		//	getSceneScale, setSceneScale
		//
		////////////////////////////////////////////////////////////////

		Float2 getSceneScale() const noexcept override { return m_commandManager.getSceneScale(); }

		void setSceneScale(Float2 scale) override
		{
			m_sceneScale = scale;
			m_commandManager.setSceneScale(m_renderTargets ? Float2{ 1.0f, 1.0f } : scale);
		}

		////////////////////////////////////////////////////////////////
		//
		//	getColorMul, setColorMul
		//
		////////////////////////////////////////////////////////////////

		Float4 getColorMul() const override;

		void setColorMul(const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	getColorAdd, setColorAdd
		//
		////////////////////////////////////////////////////////////////

		Float3 getColorAdd() const override;

		void setColorAdd(const Float3& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	getBlendState, setBlendState
		//
		////////////////////////////////////////////////////////////////

		BlendState getBlendState() const override;

		void setBlendState(const BlendState& state) override;

		////////////////////////////////////////////////////////////////
		//
		//	getRasterizerState, setRasterizerState
		//
		////////////////////////////////////////////////////////////////

		RasterizerState getRasterizerState() const override;

		void setRasterizerState(const RasterizerState& state) override;

		////////////////////////////////////////////////////////////////
		//
		//	getVSSamplerState, setVSSamplerState
		//
		////////////////////////////////////////////////////////////////

		SamplerState getVSSamplerState(uint32 slot) const override;

		void setVSSamplerState(uint32 slot, const SamplerState& state) override;

		////////////////////////////////////////////////////////////////
		//
		//	getPSSamplerState, setPSSamplerState
		//
		////////////////////////////////////////////////////////////////

		SamplerState getPSSamplerState(uint32 slot) const override;

		void setPSSamplerState(uint32 slot, const SamplerState& state) override;

		////////////////////////////////////////////////////////////////
		//
		//	getScissorRect, setScissorRect
		//
		////////////////////////////////////////////////////////////////

		Optional<Rect> getScissorRect() const override;

		void setScissorRect(const Optional<Rect>& rect) override;

		////////////////////////////////////////////////////////////////
		//
		//	getViewport, setViewport
		//
		////////////////////////////////////////////////////////////////

		Optional<Rect> getViewport() const override;

		void setViewport(const Optional<Rect>& viewport) override;

		////////////////////////////////////////////////////////////////
		//
		//	setSDFParameters
		//
		////////////////////////////////////////////////////////////////

		void setSDFParameters(const std::array<Float4, 3>& params) override;

		////////////////////////////////////////////////////////////////
		//
		//	getCustomVS, setCustomVS
		//
		////////////////////////////////////////////////////////////////

		Optional<VertexShader> getCustomVS() const override;

		void setCustomVS(const Optional<VertexShader>& vs) override;

		////////////////////////////////////////////////////////////////
		//
		//	getCustomPS, setCustomPS
		//
		////////////////////////////////////////////////////////////////

		Optional<PixelShader> getCustomPS() const override;

		void setCustomPS(const Optional<PixelShader>& ps) override;

		////////////////////////////////////////////////////////////////
		//
		//	getLocalTransform, setLocalTransform
		//
		////////////////////////////////////////////////////////////////

		const Mat3x2& getLocalTransform() const override;

		void setLocalTransform(const Mat3x2& matrix) override;

		////////////////////////////////////////////////////////////////
		//
		//	getCameraTransform, setCameraTransform
		//
		////////////////////////////////////////////////////////////////

		const Mat3x2& getCameraTransform() const override;

		void setCameraTransform(const Mat3x2& matrix) override;

		////////////////////////////////////////////////////////////////
		//
		//	getQuadWarpTransform, setQuadWarpTransform
		//
		////////////////////////////////////////////////////////////////

		const Mat3x3& getQuadWarpTransform() const override;

		void setQuadWarpTransform(const Mat3x3& matrix) override;

		////////////////////////////////////////////////////////////////
		//
		//	getRMSScaling
		//
		////////////////////////////////////////////////////////////////

		float getRMSScaling() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	getRasterScaling
		//
		////////////////////////////////////////////////////////////////

		float getRasterScaling() const noexcept override { return m_commandManager.getCurrentRasterScaling(); }

	private:

		CRenderer_D3D11* m_pRenderer	= nullptr;

		CShader_D3D11* m_pShader		= nullptr;

		CTexture_D3D11* m_pTexture		= nullptr;

		ID3D11Device* m_device			= nullptr;

		ID3D11DeviceContext* m_context	= nullptr;

		ComPtr<ID3D11InputLayout> m_inputLayout;

		D3D11VertexBufferManager2D m_vertexBufferManager2D;

		D3D11Renderer2DCommandManager m_commandManager;

		struct CustomConstantBuffer
		{
			std::unique_ptr<IConstantBuffer> buffer;
			size_t capacity = 0;
		};

		// 各スロットが独立した値を保持し、転送先はフレームをまたいで再利用する。
		std::array<std::array<CustomConstantBuffer, Graphics::ConstantBufferSlotCount>, 2> m_customConstantBuffers;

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
	};
}
