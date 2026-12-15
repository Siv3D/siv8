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
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Renderer2D/Renderer2DCommon.hpp>
# include <Siv3D/Renderer2D/Renderer2DEngineShaders.hpp>
# include <Siv3D/Renderer2D/Renderer2DCustomShaders.hpp>
# include "MetalVertexBufferManager2D.hpp"
# include "MetalRenderer2DCommandManager.hpp"

namespace s3d
{
	class CRenderer_Metal;
	class CShader_Metal;
	class CTexture_Metal;

	class CRenderer2D_Metal final : public ISiv3DRenderer2D
	{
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
		//	addProceduralVertices
		//
		////////////////////////////////////////////////////////////////

		void addProceduralVertices(uint32 vertexCount) override;

		////////////////////////////////////////////////////////////////
		//
		//	addLine
		//
		////////////////////////////////////////////////////////////////

		void addLine(LineCap startCap, LineCap endCap, const Float2& start, const Float2& end, float thickness, const Float4(&colors)[2]) override;

		void addLine(const LineStyle& style, const Float2& start, const Float2& end, float thickness, const Float4(&colors)[2]) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRoundDot
		//
		////////////////////////////////////////////////////////////////

		void addRoundDot(const Float2& start, const Float2& end, float thickness, const Float2& uRange, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addArrow
		//
		////////////////////////////////////////////////////////////////

		void addArrow(LineCap startCap, const Float2& start, const Float2& end, float thickness, const Float2& headSize, const Float4(&colors)[2]) override;

		////////////////////////////////////////////////////////////////
		//
		//	addTriangle
		//
		////////////////////////////////////////////////////////////////

		void addTriangle(const Float2(&points)[3], const Float4& color) override;

		void addTriangle(const Float2(&points)[3], const Float4(&colors)[3]) override;

		void addTriangle(const Float2(&points)[3], const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRect
		//
		////////////////////////////////////////////////////////////////

		void addRect(const FloatRect& rect, const Float4& color) override;

		void addRect(const FloatRect& rect, const Float4(&colors)[4]) override;

		void addRect(const FloatRect& rect, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRectFrame
		//
		////////////////////////////////////////////////////////////////

		void addRectFrame(const FloatRect& innerRect, float thickness, const Float4& innerColor, const Float4& outerColor, ColorFillDirection colorType) override;

		void addRectFrame(const FloatRect& innerRect, float thickness, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRectDashedFrame
		//
		////////////////////////////////////////////////////////////////

		void addRectDashedFrame(const FloatRect& innerRect, float offset, float thickness, float dashRatio, uint32 dashCount, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addQuad
		//
		////////////////////////////////////////////////////////////////

		void addQuad(const FloatQuad& quad, const Float4& color) override;

		void addQuad(const FloatQuad& quad, const Float4(&colors)[4]) override;

		void addQuad(const FloatQuad& quad, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircle
		//
		////////////////////////////////////////////////////////////////

		void addCircle(const Float2& center, float r, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addCircle(const Float2& center, float r, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircleFrame
		//
		////////////////////////////////////////////////////////////////

		void addCircleFrame(const Float2& center, float rInner, float thickness, const Float4& innerColor, const Float4& outerColor) override;

		void addCircleFrame(const Float2& center, float rInner, float thickness, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircleDashedFrame
		//
		////////////////////////////////////////////////////////////////

		void addCircleDashedFrame(const Float2& center, float rInner, float startAngle, float thickness, float dashRatio, uint32 dashCount, const Float4& innerColor, const Float4& outerColor) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCirclePie
		//
		////////////////////////////////////////////////////////////////

		void addCirclePie(const Float2& center, float r, float startAngle, float angle, const Float4& innerColor, const Float4& outerColor) override;

		void addCirclePie(const Float2& center, float r, float startAngle, float angle, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircleArc
		//
		////////////////////////////////////////////////////////////////

		void addCircleArc(LineCap lineCap, const Float2& center, float rInner, float startAngle, float angle, float thickness, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addCircleArc(LineCap lineCap, const Float2& center, float rInner, float startAngle, float angle, float thickness, const PatternParameters& pattern) override;

		void addCircleArc(LineCap startCap, LineCap endCap, const Float2& center, float rInner, float startAngle, float angle, float thickness, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addCircleArc(LineCap startCap, LineCap endCap, const Float2& center, float rInner, float startAngle, float angle, float thickness, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircleTrimmedArc
		//
		////////////////////////////////////////////////////////////////

		void addCircleTrimmedArc(const Float2& center, float rInner, float rOuter, double startAngle, double angle, double trim, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircleSegment
		//
		////////////////////////////////////////////////////////////////

		void addCircleSegment(const Float2& center, float r, float startAngle, float angle, const Float4& color) override;

		void addCircleSegment(const Float2& center, float r, float startAngle, float angle, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircleCrescent
		//
		////////////////////////////////////////////////////////////////

		void addCircleCrescent(const Circle& circle, double openingAngle, double width, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircleTeardrop
		//
		////////////////////////////////////////////////////////////////

		void addCircleTeardrop(const Circle& circle, const Vec2& tip, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addEllipse
		//
		////////////////////////////////////////////////////////////////

		void addEllipse(const Float2& center, float a, float b, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addEllipse(const Float2& center, float a, float b, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addEllipseFrame
		//
		////////////////////////////////////////////////////////////////

		void addEllipseFrame(const Float2& center, float a, float b, float innerThickness, float outerThickness, const Float4& innerColor, const Float4& outerColor) override;

		void addEllipseFrame(const Float2& center, float a, float b, float innerThickness, float outerThickness, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addEllipseDashedFrame
		//
		////////////////////////////////////////////////////////////////

		void addEllipseDashedFrame(const Float2& center, float a, float b, float innerThickness, float outerThickness, float offset, float dashRatio, uint32 dashCount, const Float4& innerColor, const Float4& outerColor) override;

		////////////////////////////////////////////////////////////////
		//
		//	addEllipseRotated
		//
		////////////////////////////////////////////////////////////////

		void addEllipseRotated(const Float2& center, float a, float b, float rotation, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addEllipseRotated(const Float2& center, float a, float b, float rotation, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addEllipseFrameRotated
		//
		////////////////////////////////////////////////////////////////

		void addEllipseFrameRotated(const Float2& center, float a, float b, float rotation, float innerThickness, float outerThickness, const Float4& innerColor, const Float4& outerColor) override;

		void addEllipseFrameRotated(const Float2& center, float a, float b, float rotation, float innerThickness, float outerThickness, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addEllipsePie
		//
		////////////////////////////////////////////////////////////////

		void addEllipsePie(const Float2& center, float rx, float ry, float startAngle, float angle, const Float4& innerColor, const Float4& outerColor) override;

		void addEllipsePie(const Float2& center, float rx, float ry, float startAngle, float angle, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addEllipseArc
		//
		////////////////////////////////////////////////////////////////

		void addEllipseArc(LineCap startCap, LineCap endCap, const Float2& center, float a, float b, float startAngle, float angle, float innerThickness, float outerThickness, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addEllipseArc(LineCap startCap, LineCap endCap, const Float2& center, float a, float b, float startAngle, float angle, float innerThickness, float outerThickness, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addArcStyled
		//
		////////////////////////////////////////////////////////////////

		void addArcStyled(const LineStyle& style, const Float2& center, float a, float b, float startAngle, float angle, float innerThickness, float outerThickness, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addSuperEllipse
		//
		////////////////////////////////////////////////////////////////

		void addSuperEllipse(const Float2& center, float a, float b, float n, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addSuperEllipse(const Float2& center, float a, float b, float n, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRoundRect
		//
		////////////////////////////////////////////////////////////////

		void addRoundRect(const FloatRect& rect, float r, const Float4& color) override;

		void addRoundRect(const FloatRect& rect, float r, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addRoundRect(const FloatRect& rect, float r, const PatternParameters& pattern) override;

		void addRoundRect(const FloatRect& rect, const std::array<float, 4>& radii, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRoundRectFrame
		//
		////////////////////////////////////////////////////////////////

		void addRoundRectFrame(const FloatRect& innerRect, const float innerR, const FloatRect& outerRect, const float outerR, const Float4& color) override;

		void addRoundRectFrame(const FloatRect& innerRect, const float innerR, const FloatRect& outerRect, const float outerR, const Float4& color0, const Float4& color1, ColorFillDirection colorType) override;

		void addRoundRectFrame(const FloatRect& innerRect, const float innerR, const FloatRect& outerRect, const float outerR, const PatternParameters& pattern) override;

		void addRoundRectFrame(const FloatRect& innerRect, const std::array<float, 4>& innerRadii, const FloatRect& outerRect, const std::array<float, 4>& outerRadii, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRoundRectFrameStyled
		//
		////////////////////////////////////////////////////////////////

		void addRoundRectFrameStyled(const LineStyle& style, const FloatRect& innerRect, float innerR, const FloatRect& outerRect, float outerR, float thickness, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRoundRectDashedFrame
		//
		////////////////////////////////////////////////////////////////

		void addRoundRectDashedFrame(const FloatRect& innerRect, const float innerR, const FloatRect& outerRect, const float outerR, float offset, float dashRatio, uint32 dashCount, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRoundRectBalloon
		//
		////////////////////////////////////////////////////////////////

		void addRoundRectBalloon(const detail::RoundRectBalloon::Placement& balloon, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRoundRectBalloonFrame
		//
		////////////////////////////////////////////////////////////////

		void addRoundRectBalloonFrame(const detail::RoundRectBalloon::Placement& balloon, float thickness, const Float4& color) override;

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
		//	addShape2DFrame
		//
		////////////////////////////////////////////////////////////////

		void addShape2DFrame(std::span<const Float2> vertices, const Optional<Float2>& offset, float thickness, const Float4& color) override;

		void addShape2DFrame(std::span<const Float2> vertices, const Optional<Float2>& offset, float thickness, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	tryAddSmallPolygonFrame
		//
		////////////////////////////////////////////////////////////////

		bool tryAddSmallPolygonFrame(std::span<const Vec2> points, JoinStyle joinStyle, double innerThickness, double outerThickness, const Float4& color) override;

		bool tryAddSmallPolygonFrame(std::span<const Vec2> points, JoinStyle joinStyle, double innerThickness, double outerThickness, const PatternParameters& pattern) override;

		////////////////////////////////////////////////////////////////
		//
		//	addLineString
		//
		////////////////////////////////////////////////////////////////

		void addLineString(LineCap startCap, LineCap endCap, std::span<const Vec2> points, const Optional<Float2>& offset, float thickness, bool inner, CloseRing closeRing, const Float4& color) override;

		void addLineString(LineCap startCap, LineCap endCap, std::span<const Vec2> points, const Optional<Float2>& offset, float thickness, bool inner, const Float4& colorStart, const Float4& colorEnd) override;

		void addLineString(LineCap startCap, LineCap endCap, std::span<const Vec2> points, const Optional<Float2>& offset, float thickness, bool inner, CloseRing closeRing, const PatternParameters& pattern) override;

		void addLineString(LineCap startCap, LineCap endCap, std::span<const Vec2> points, const Optional<Float2>& offset, float thickness, bool inner, CloseRing closeRing, std::span<const ColorF> colors) override;

		////////////////////////////////////////////////////////////////
		//
		//	addLineStringArrow
		//
		////////////////////////////////////////////////////////////////

		bool addLineStringArrow(LineCap startCap, std::span<const Vec2> points, const Float2& tip, float thickness, float headWidth, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addLineStringDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		bool addLineStringDoubleHeadedArrow(std::span<const Vec2> points, const Float2& startTip, const Float2& endTip, float thickness, float startHeadWidth, float endHeadWidth, const Float4& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	addTexturedQuad
		//
		////////////////////////////////////////////////////////////////

		void addTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Float4& color) override;

		void addTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Float4(&colors)[4]) override;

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
		//	addRectShadow
		//
		////////////////////////////////////////////////////////////////

		void addRectShadow(const FloatRect& rect, float blur, const Float4& color, bool fill) override;

		////////////////////////////////////////////////////////////////
		//
		//	addCircleShadow
		//
		////////////////////////////////////////////////////////////////

		void addCircleShadow(const Circle& circle, float blur, const Float4& color, bool fill) override;

		////////////////////////////////////////////////////////////////
		//
		//	addRoundRectShadow
		//
		////////////////////////////////////////////////////////////////

		void addRoundRectShadow(const RoundRect& roundRect, float blur, const Float4& color, bool fill) override;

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

		// フレーム末尾では、後続の描画に備えた MSAA サンプルの保存を省く。
		void flush(bool finalScenePass);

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
		//	resetScenePass
		//
		////////////////////////////////////////////////////////////////

		void resetScenePass() noexcept { m_scenePassStarted = false; }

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

		////////////////////////////////////////////////////////////////
		//
		//	getShadowTexture
		//
		////////////////////////////////////////////////////////////////

		const Texture& getShadowTexture() const noexcept override;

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

		std::unique_ptr<Texture> m_shadowTexture;
		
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
