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
# include "IRenderer2D.hpp"
# include "Renderer2DDrawSubmission.hpp"

namespace s3d
{
	// 描画の入口を共通化し、バッファの確保とコマンドの記録先はバックエンドごとに静的に決める。
	template <class Renderer>
	class SIV3D_NOVTABLE Renderer2DDrawing : public ISiv3DRenderer2D
	{
		friend Renderer;

		Renderer2DDrawing() = default;

	public:

		void addProceduralVertices(const uint32 vertexCount) override
		{
			auto& renderer = backend();
			Renderer2DDrawSubmission::SubmitProcedural(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, vertexCount);
		}

		void addTriangle(const Float2(&points)[3], const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildTriangle(bufferCreator(), points, color);
			submitShape(indexCount);
		}

		void addTriangle(const Float2(&points)[3], const Float4(&colors)[3]) override
		{
			const auto indexCount = Vertex2DBuilder::BuildTriangle(bufferCreator(), points, colors);
			submitShape(indexCount);
		}

		void addTriangle(const Float2(&points)[3], const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildTriangle(bufferCreator(), points, pattern.primaryColor);
			submitPattern(indexCount, pattern);
		}

		void addRect(const FloatRect& rect, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRect(bufferCreator(), rect, color);
			submitShape(indexCount);
		}

		void addRect(const FloatRect& rect, const Float4(&colors)[4]) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRect(bufferCreator(), rect, colors);
			submitShape(indexCount);
		}

		void addRect(const FloatRect& rect, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRect(bufferCreator(), rect, pattern.primaryColor);
			submitPattern(indexCount, pattern);
		}

		void addRectFrame(const FloatRect& innerRect, const float thickness,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRectFrame(bufferCreator(), innerRect, thickness, colorType, color0, color1);
			submitShape(indexCount);
		}

		void addRectFrame(const FloatRect& innerRect, const float thickness, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRectFrame(bufferCreator(),
				innerRect, thickness, ColorFillDirection::InOut, pattern.primaryColor, pattern.primaryColor);
			submitPattern(indexCount, pattern);
		}

		void addRectDashedFrame(const FloatRect& innerRect,
			const float offset, const float thickness, const float dashRatio, const uint32 dashCount, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRectDashedFrame(bufferCreator(),
				innerRect, offset, thickness, dashRatio, dashCount, color);
			submitShape(indexCount);
		}

		void addQuad(const FloatQuad& quad, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildQuad(bufferCreator(), quad, color);
			submitShape(indexCount);
		}

		void addQuad(const FloatQuad& quad, const Float4(&colors)[4]) override
		{
			const auto indexCount = Vertex2DBuilder::BuildQuad(bufferCreator(), quad, colors);
			submitShape(indexCount);
		}

		void addQuad(const FloatQuad& quad, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildQuad(bufferCreator(), quad, pattern.primaryColor);
			submitPattern(indexCount, pattern);
		}

		void addCircle(const Float2& center, const float r, const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircle(bufferCreator(), center, r, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addCircle(const Float2& center, const float r, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircle(bufferCreator(),
				center, r, ColorFillDirection::InOut, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addCircleFrame(const Float2& center, const float rInner, const float thickness,
			const Float4& innerColor, const Float4& outerColor) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleFrame(bufferCreator(),
				center, rInner, thickness, innerColor, outerColor, rasterScaling());
			submitShape(indexCount);
		}

		void addCircleFrame(const Float2& center, const float rInner, const float thickness, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleFrame(bufferCreator(),
				center, rInner, thickness, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addCircleDashedFrame(const Float2& center, const float rInner, const float startAngle, const float thickness,
			const float dashRatio, const uint32 dashCount, const Float4& innerColor, const Float4& outerColor) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleDashedFrame(bufferCreator(),
				center, rInner, startAngle, thickness, dashRatio, dashCount, innerColor, outerColor, rasterScaling());
			submitShape(indexCount);
		}

		void addCircleCrescent(const Circle& circle, const double openingAngle, const double width, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleCrescent(bufferCreator(), circle, openingAngle, width, color, rasterScaling());
			submitShape(indexCount);
		}

		void addCircleTeardrop(const Circle& circle, const Vec2& tip, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleTeardrop(bufferCreator(), circle, tip, color, rasterScaling());
			submitShape(indexCount);
		}

		void addEllipse(const Float2& center, const float a, const float b,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipse(bufferCreator(), center, a, b, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addEllipse(const Float2& center, const float a, const float b, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipse(bufferCreator(),
				center, a, b, ColorFillDirection::InOut, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addEllipseFrame(const Float2& center, const float a, const float b,
			const float innerThickness, const float outerThickness, const Float4& innerColor, const Float4& outerColor) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseFrame(bufferCreator(),
				center, a, b, innerThickness, outerThickness, innerColor, outerColor, rasterScaling());
			submitShape(indexCount);
		}

		void addEllipseFrame(const Float2& center, const float a, const float b,
			const float innerThickness, const float outerThickness, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseFrame(bufferCreator(),
				center, a, b, innerThickness, outerThickness, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addEllipseDashedFrame(const Float2& center, const float a, const float b, const float innerThickness, const float outerThickness,
			const float offset, const float dashRatio, const uint32 dashCount, const Float4& innerColor, const Float4& outerColor) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseDashedFrame(bufferCreator(),
				center, a, b, innerThickness, outerThickness, offset, dashRatio, dashCount, innerColor, outerColor, rasterScaling());
			submitShape(indexCount);
		}

		void addEllipseRotated(const Float2& center, const float a, const float b, const float rotation,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseRotated(bufferCreator(),
				center, a, b, rotation, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addEllipseRotated(const Float2& center, const float a, const float b, const float rotation, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseRotated(bufferCreator(),
				center, a, b, rotation, ColorFillDirection::InOut, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addEllipseFrameRotated(const Float2& center, const float a, const float b, const float rotation,
			const float innerThickness, const float outerThickness, const Float4& innerColor, const Float4& outerColor) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseFrameRotated(bufferCreator(),
				center, a, b, rotation, innerThickness, outerThickness, innerColor, outerColor, rasterScaling());
			submitShape(indexCount);
		}

		void addEllipseFrameRotated(const Float2& center, const float a, const float b, const float rotation,
			const float innerThickness, const float outerThickness, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseFrameRotated(bufferCreator(),
				center, a, b, rotation, innerThickness, outerThickness, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addSuperEllipse(const Float2& center, const float a, const float b, const float n,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildSuperEllipse(bufferCreator(),
				center, a, b, n, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addSuperEllipse(const Float2& center, const float a, const float b, const float n, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildSuperEllipse(bufferCreator(),
				center, a, b, n, ColorFillDirection::InOut, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addRoundRect(const FloatRect& rect, const float r, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRect(bufferCreator(), rect, r, color, rasterScaling());
			submitShape(indexCount);
		}

		void addRoundRect(const FloatRect& rect, const float r,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRect(bufferCreator(), rect, r, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addRoundRect(const FloatRect& rect, const float r, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRect(bufferCreator(), rect, r, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addRoundRect(const FloatRect& rect, const std::array<float, 4>& radii, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRect(bufferCreator(), rect, radii, color, rasterScaling());
			submitShape(indexCount);
		}

		void addRoundRectFrame(const FloatRect& innerRect, const float innerR,
			const FloatRect& outerRect, const float outerR, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRectFrame(bufferCreator(),
				innerRect, innerR, outerRect, outerR, color, rasterScaling());
			submitShape(indexCount);
		}

		void addRoundRectFrame(const FloatRect& innerRect, const float innerR,
			const FloatRect& outerRect, const float outerR, const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRectFrame(bufferCreator(),
				innerRect, innerR, outerRect, outerR, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addRoundRectFrame(const FloatRect& innerRect, const float innerR,
			const FloatRect& outerRect, const float outerR, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRectFrame(bufferCreator(),
				innerRect, innerR, outerRect, outerR, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addRoundRectFrame(const FloatRect& innerRect, const std::array<float, 4>& innerRadii,
			const FloatRect& outerRect, const std::array<float, 4>& outerRadii, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRectFrame(bufferCreator(),
				innerRect, innerRadii, outerRect, outerRadii, color, rasterScaling());
			submitShape(indexCount);
		}

		void addRoundRectDashedFrame(const FloatRect& innerRect, const float innerR, const FloatRect& outerRect, const float outerR,
			const float offset, const float dashRatio, const uint32 dashCount, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRectDashedFrame(bufferCreator(),
				innerRect, innerR, outerRect, outerR, offset, dashRatio, dashCount, color, rasterScaling());
			submitShape(indexCount);
		}

		void addRoundRectBalloon(const detail::RoundRectBalloon::Placement& balloon, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRectBalloon(bufferCreator(), balloon, color, rasterScaling());
			submitShape(indexCount);
		}

		void addRoundRectBalloonFrame(const detail::RoundRectBalloon::Placement& balloon, const float thickness, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRectBalloonFrame(bufferCreator(), balloon, thickness, color, rasterScaling());
			submitShape(indexCount);
		}

		void addTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Float4& color) override
		{
			drawTexturedQuad(texture, quad, uv, color);
		}

		void addTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Float4(&colors)[4]) override
		{
			drawTexturedQuad(texture, quad, uv, colors);
		}

	private:

		[[nodiscard]]
		Renderer& backend() noexcept
		{
			return static_cast<Renderer&>(*this);
		}

		// BufferCreatorFunc は非所有なので、呼び出し式の終わりまで生きるラムダを返す。
		[[nodiscard]]
		auto bufferCreator() noexcept
		{
			return [this](const uint16 vertexCount, const uint32 indexCount)
			{
				return backend().createBuffer(vertexCount, indexCount);
			};
		}

		[[nodiscard]]
		float rasterScaling() noexcept
		{
			return backend().m_commandManager.getCurrentRasterScaling();
		}

		void submitShape(const uint32 indexCount)
		{
			if (indexCount)
			{
				auto& renderer = backend();
				Renderer2DDrawSubmission::SubmitShape(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, indexCount);
			}
		}

		void submitPattern(const uint32 indexCount, const PatternParameters& pattern)
		{
			if (indexCount)
			{
				auto& renderer = backend();
				Renderer2DDrawSubmission::SubmitPattern(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, indexCount, pattern);
			}
		}

		template <class Colors>
		void drawTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Colors& colors)
		{
			checkRenderTargetFeedback(texture);
			if (const auto indexCount = Vertex2DBuilder::BuildTexturedQuad(bufferCreator(), quad, uv, colors))
			{
				auto& renderer = backend();
				Renderer2DDrawSubmission::SubmitTexture(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, indexCount, texture);
			}
		}
	};
}
