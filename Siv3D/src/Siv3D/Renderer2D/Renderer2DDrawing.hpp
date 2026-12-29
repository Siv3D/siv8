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
# include <Siv3D/BlendState.hpp>
# include <Siv3D/LineStyle.hpp>
# include <Siv3D/RasterizerState.hpp>
# include <Siv3D/SamplerState.hpp>
# include "IRenderer2D.hpp"
# include "Renderer2DDrawSubmission.hpp"

namespace s3d
{
	// 描画と状態操作の入口を共通化し、バッファの確保とコマンドの記録先はバックエンドごとに静的に決める。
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

		void addLine(const LineCap startCap, const LineCap endCap, const Float2& start, const Float2& end,
			const float thickness, const Float4(&colors)[2]) override
		{
			const auto indexCount = Vertex2DBuilder::BuildLine(bufferCreator(),
				startCap, endCap, start, end, thickness, colors, rasterScaling());
			submitShape(indexCount);
		}

		void addLine(const LineStyle& style, const Float2& start, const Float2& end, const float thickness, const Float4(&colors)[2]) override
		{
			auto& renderer = backend();
			Renderer2DDrawSubmission::AddStyledLine(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader,
				bufferCreator(), style, start, end, thickness, colors);
		}

		void addRoundDot(const Float2& start, const Float2& end, const float thickness, const Float2& uRange, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundDot(bufferCreator(), start, end, thickness, uRange, color);
			submitStyledPath(indexCount, LinePattern::RoundDot);
		}

		void addArrow(const LineCap startCap, const Float2& start, const Float2& end,
			const float thickness, const Float2& headSize, const Float4(&colors)[2]) override
		{
			const auto indexCount = Vertex2DBuilder::BuildArrow(bufferCreator(),
				startCap, start, end, thickness, headSize, colors, rasterScaling());
			submitShape(indexCount);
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

		void addCirclePie(const Float2& center, const float r, const float startAngle, const float angle,
			const Float4& innerColor, const Float4& outerColor) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCirclePie(bufferCreator(),
				center, r, startAngle, angle, innerColor, outerColor, rasterScaling());
			submitShape(indexCount);
		}

		void addCirclePie(const Float2& center, const float r, const float startAngle, const float angle,
			const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCirclePie(bufferCreator(),
				center, r, startAngle, angle, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addCircleArc(const LineCap lineCap, const Float2& center, const float rInner,
			const float startAngle, const float angle, const float thickness,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleArc(bufferCreator(),
				lineCap, center, rInner, startAngle, angle, thickness, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addCircleArc(const LineCap lineCap, const Float2& center, const float rInner,
			const float startAngle, const float angle, const float thickness, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleArc(bufferCreator(),
				lineCap, center, rInner, startAngle, angle, thickness,
				ColorFillDirection::InOut, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addCircleArc(const LineCap startCap, const LineCap endCap, const Float2& center, const float rInner,
			const float startAngle, const float angle, const float thickness,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleArc(bufferCreator(),
				startCap, endCap, center, rInner, startAngle, angle, thickness, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addCircleArc(const LineCap startCap, const LineCap endCap, const Float2& center, const float rInner,
			const float startAngle, const float angle, const float thickness, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleArc(bufferCreator(),
				startCap, endCap, center, rInner, startAngle, angle, thickness,
				ColorFillDirection::InOut, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addCircleTrimmedArc(const Float2& center, const float rInner, const float rOuter,
			const double startAngle, const double angle, const double trim, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleTrimmedArc(bufferCreator(),
				center, rInner, rOuter, startAngle, angle, trim, color, rasterScaling());
			submitShape(indexCount);
		}

		void addCircleSegment(const Float2& center, const float r, const float startAngle, const float angle, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleSegment(bufferCreator(),
				center, r, startAngle, angle, color, rasterScaling());
			submitShape(indexCount);
		}

		void addCircleSegment(const Float2& center, const float r, const float startAngle, const float angle,
			const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildCircleSegment(bufferCreator(),
				center, r, startAngle, angle, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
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

		void addEllipsePie(const Float2& center, const float a, const float b,
			const float startAngle, const float angle, const Float4& innerColor, const Float4& outerColor) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipsePie(bufferCreator(),
				center, a, b, startAngle, angle, innerColor, outerColor, rasterScaling());
			submitShape(indexCount);
		}

		void addEllipsePie(const Float2& center, const float a, const float b,
			const float startAngle, const float angle, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipsePie(bufferCreator(),
				center, a, b, startAngle, angle, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addEllipseArc(const LineCap startCap, const LineCap endCap, const Float2& center, const float a, const float b,
			const float startAngle, const float angle, const float innerThickness, const float outerThickness,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseArc(bufferCreator(),
				startCap, endCap, center, a, b, startAngle, angle, innerThickness, outerThickness, colorType, color0, color1, rasterScaling());
			submitShape(indexCount);
		}

		void addEllipseArc(const LineCap startCap, const LineCap endCap, const Float2& center, const float a, const float b,
			const float startAngle, const float angle, const float innerThickness, const float outerThickness,
			const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildEllipseArc(bufferCreator(),
				startCap, endCap, center, a, b, startAngle, angle, innerThickness, outerThickness,
				ColorFillDirection::InOut, pattern.primaryColor, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addArcStyled(const LineStyle& style, const Float2& center, const float a, const float b,
			const float startAngle, const float angle, const float innerThickness, const float outerThickness, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildArcStyled(bufferCreator(),
				style, center, a, b, startAngle, angle, innerThickness, outerThickness, color, rasterScaling());
			submitStyledPath(indexCount, style.type);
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

		void addRoundRectFrameStyled(const LineStyle& style, const FloatRect& innerRect, const float innerR,
			const FloatRect& outerRect, const float outerR, const float thickness, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildRoundRectFrameStyled(bufferCreator(),
				style, innerRect, innerR, outerRect, outerR, thickness, color, rasterScaling());
			submitStyledPath(indexCount, style.type);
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

		void addPolygon(const std::span<const Float2> vertices, const std::span<const TriangleIndex> triangleIndices,
			const Optional<Float2>& offset, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildPolygon(bufferCreator(), vertices, triangleIndices, offset, color);
			submitShape(indexCount);
		}

		void addPolygon(const std::span<const Float2> vertices, const std::span<const TriangleIndex> triangleIndices,
			const Optional<Float2>& offset, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildPolygon(bufferCreator(),
				vertices, triangleIndices, offset, pattern.primaryColor);
			submitPattern(indexCount, pattern);
		}

		void addPolygon(const std::span<const Float2> vertices, const std::span<const Vertex2D::IndexType> indices,
			const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildPolygon(bufferCreator(), vertices, indices, color);
			submitShape(indexCount);
		}

		void addPolygon(const std::span<const Float2> vertices, const std::span<const Vertex2D::IndexType> indices,
			const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildPolygon(bufferCreator(), vertices, indices, pattern.primaryColor);
			submitPattern(indexCount, pattern);
		}

		void addPolygonTransformed(const std::span<const Float2> vertices, const std::span<const TriangleIndex> triangleIndices,
			const float s, const float c, const Float2& offset, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildPolygonTransformed(bufferCreator(),
				vertices, triangleIndices, s, c, offset, color);
			submitShape(indexCount);
		}

		void addPolygonTransformed(const std::span<const Float2> vertices, const std::span<const TriangleIndex> triangleIndices,
			const float s, const float c, const Float2& offset, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildPolygonTransformed(bufferCreator(),
				vertices, triangleIndices, s, c, offset, pattern.primaryColor);
			submitPattern(indexCount, pattern);
		}

		void addShape2DFrame(const std::span<const Float2> vertices, const Optional<Float2>& offset,
			const float thickness, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildShape2DFrame(bufferCreator(),
				vertices, offset, thickness, color, rasterScaling());
			submitShape(indexCount);
		}

		void addShape2DFrame(const std::span<const Float2> vertices, const Optional<Float2>& offset,
			const float thickness, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildShape2DFrame(bufferCreator(),
				vertices, offset, thickness, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		bool tryAddSmallPolygonFrame(const std::span<const Vec2> points, const JoinStyle joinStyle,
			const double innerThickness, const double outerThickness, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::TryBuildSmallPolygonFrame(bufferCreator(),
				points, joinStyle, innerThickness, outerThickness, color, rasterScaling());
			if (not indexCount)
			{
				return false;
			}

			submitShape(*indexCount);
			return true;
		}

		bool tryAddSmallPolygonFrame(const std::span<const Vec2> points, const JoinStyle joinStyle,
			const double innerThickness, const double outerThickness, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::TryBuildSmallPolygonFrame(bufferCreator(),
				points, joinStyle, innerThickness, outerThickness, pattern.primaryColor, rasterScaling());
			if (not indexCount)
			{
				return false;
			}

			submitPattern(*indexCount, pattern);
			return true;
		}

		void addLineString(const LineCap startCap, const LineCap endCap, const std::span<const Vec2> points, const Optional<Float2>& offset,
			const float thickness, const bool inner, const CloseRing closeRing, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildLineString(bufferCreator(),
				startCap, endCap, points, offset, thickness, inner, closeRing, color, rasterScaling());
			submitShape(indexCount);
		}

		void addLineString(const LineCap startCap, const LineCap endCap, const std::span<const Vec2> points, const Optional<Float2>& offset,
			const float thickness, const bool inner, const Float4& colorStart, const Float4& colorEnd) override
		{
			const auto indexCount = Vertex2DBuilder::BuildLineString(bufferCreator(),
				startCap, endCap, points, offset, thickness, inner, colorStart, colorEnd, rasterScaling());
			submitShape(indexCount);
		}

		void addLineString(const LineCap startCap, const LineCap endCap, const std::span<const Vec2> points, const Optional<Float2>& offset,
			const float thickness, const bool inner, const CloseRing closeRing, const PatternParameters& pattern) override
		{
			const auto indexCount = Vertex2DBuilder::BuildLineString(bufferCreator(),
				startCap, endCap, points, offset, thickness, inner, closeRing, pattern.primaryColor, rasterScaling());
			submitPattern(indexCount, pattern);
		}

		void addLineString(const LineCap startCap, const LineCap endCap, const std::span<const Vec2> points, const Optional<Float2>& offset,
			const float thickness, const bool inner, const CloseRing closeRing, const std::span<const ColorF> colors) override
		{
			const auto indexCount = Vertex2DBuilder::BuildLineString(bufferCreator(),
				startCap, endCap, points, offset, thickness, inner, closeRing, colors, rasterScaling());
			submitShape(indexCount);
		}

		bool addLineStringArrow(const LineCap startCap, const std::span<const Vec2> points,
			const Float2& tip, const float thickness, const float headWidth, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildLineStringArrow(bufferCreator(),
				startCap, points, tip, thickness, headWidth, color, rasterScaling());
			if (not indexCount)
			{
				return false;
			}

			submitShape(*indexCount);
			return true;
		}

		bool addLineStringDoubleHeadedArrow(const std::span<const Vec2> points, const Float2& startTip,
			const Float2& endTip, const float thickness, const float startHeadWidth, const float endHeadWidth, const Float4& color) override
		{
			const auto indexCount = Vertex2DBuilder::BuildLineStringDoubleHeadedArrow(bufferCreator(),
				points, startTip, endTip, thickness, startHeadWidth, endHeadWidth, color, rasterScaling());
			if (not indexCount)
			{
				return false;
			}

			submitShape(*indexCount);
			return true;
		}

		void addTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Float4& color) override
		{
			drawTexturedQuad(texture, quad, uv, color);
		}

		void addTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Float4(&colors)[4]) override
		{
			drawTexturedQuad(texture, quad, uv, colors);
		}

		void addTexturedCircle(const Texture& texture, const Circle& circle, const FloatRect& uv, const Float4& color) override
		{
			checkRenderTargetFeedback(texture);
			const auto indexCount = Vertex2DBuilder::BuildTexturedCircle(bufferCreator(), circle, uv, color, rasterScaling());
			submitTexture(indexCount, texture);
		}

		void addTexturedCircle(const Texture& texture, const Circle& circle, const FloatRect& uv,
			const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			checkRenderTargetFeedback(texture);
			const auto indexCount = Vertex2DBuilder::BuildTexturedCircle(bufferCreator(),
				circle, uv, colorType, color0, color1, rasterScaling());
			submitTexture(indexCount, texture);
		}

		void addTexturedCirclePie(const Texture& texture, const Float2& center, const float r, const float startAngle, const float angle,
			const FloatRect& uv, const Float4& innerColor, const Float4& outerColor) override
		{
			checkRenderTargetFeedback(texture);
			const auto indexCount = Vertex2DBuilder::BuildTexturedCirclePie(bufferCreator(),
				center, r, startAngle, angle, uv, innerColor, outerColor, rasterScaling());
			submitTexture(indexCount, texture);
		}

		void addTexturedRoundRect(const Texture& texture, const FloatRect& rect, const float w, const float h, const float r,
			const FloatRect& uvRect, const Float4& color) override
		{
			checkRenderTargetFeedback(texture);
			const auto indexCount = Vertex2DBuilder::BuildTexturedRoundRect(bufferCreator(),
				rect, w, h, r, uvRect, color, rasterScaling());
			submitTexture(indexCount, texture);
		}

		void addTexturedRoundRect(const Texture& texture, const FloatRect& rect, const float w, const float h, const float r,
			const FloatRect& uvRect, const Float4& color0, const Float4& color1, const ColorFillDirection colorType) override
		{
			checkRenderTargetFeedback(texture);
			const auto indexCount = Vertex2DBuilder::BuildTexturedRoundRect(bufferCreator(),
				rect, w, h, r, uvRect, colorType, color0, color1, rasterScaling());
			submitTexture(indexCount, texture);
		}

		void addMesh2D(const std::span<const Vertex2D> vertices, const std::span<const TriangleIndex> indices,
			const Optional<Float2>& offset) override
		{
			const auto indexCount = Vertex2DBuilder::BuildMesh2D(bufferCreator(), vertices, indices, offset);
			submitShape(indexCount);
		}

		void addMesh2D(const Texture& texture, const std::span<const Vertex2D> vertices, const std::span<const TriangleIndex> indices,
			const Optional<Float2>& offset) override
		{
			checkRenderTargetFeedback(texture);
			const auto indexCount = Vertex2DBuilder::BuildMesh2D(bufferCreator(), vertices, indices, offset);
			submitTexture(indexCount, texture);
		}

		void addShadow(const Float2& center, const Float2& halfSize, const float radius, const float blur, const Float4& color, const bool fill) override
		{
			auto& renderer = backend();
			Renderer2DDrawSubmission::AddShadow(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader,
				bufferCreator(), getShadowTexture(), activeSampleCount(), center, halfSize, radius, blur, color, fill);
		}

		void addRotatedShadow(const Float2& center, const Float2& halfSize, const Float2& axis,
			const float radius, const float blur, const Float4& color, const bool fill) override
		{
			auto& renderer = backend();
			Renderer2DDrawSubmission::AddRotatedShadow(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader,
				bufferCreator(), m_shadowVertices, getShadowTexture(), activeSampleCount(), center, halfSize, axis, radius, blur, color, fill);
		}

		void swapScopedTexture(const ShaderStage stage, const uint32 slot, Optional<Texture>& texture) override
		{
			if (texture)
			{
				checkRenderTargetFeedback(*texture);
			}
			backend().m_commandManager.swapScopedTexture(stage, slot, texture);
		}

		bool hasScopedTexture(const Texture::IDType id) const noexcept override
		{
			return backend().m_commandManager.hasScopedTexture(id);
		}

		Float2 getSceneScale() const noexcept override
		{
			return backend().m_commandManager.getSceneScale();
		}

		void setSceneScale(const Float2 scale) override
		{
			m_sceneScale = scale;
			backend().m_commandManager.setSceneScale(m_renderTargets ? Float2{ 1.0f, 1.0f } : scale);
		}

		Float4 getColorMul() const override
		{
			return backend().m_commandManager.getCurrentColorMul();
		}

		void setColorMul(const Float4& color) override
		{
			backend().m_commandManager.pushColorMul(color);
		}

		Float3 getColorAdd() const override
		{
			return backend().m_commandManager.getCurrentColorAdd();
		}

		void setColorAdd(const Float3& color) override
		{
			backend().m_commandManager.pushColorAdd(color);
		}

		BlendState getBlendState() const override
		{
			return backend().m_commandManager.getCurrentBlendState();
		}

		void setBlendState(const BlendState& state) override
		{
			backend().m_commandManager.pushBlendState(state);
		}

		RasterizerState getRasterizerState() const override
		{
			return backend().m_commandManager.getCurrentRasterizerState();
		}

		void setRasterizerState(const RasterizerState& state) override
		{
			backend().m_commandManager.pushRasterizerState(state);
		}

		SamplerState getVSSamplerState(const uint32 slot) const override
		{
			return backend().m_commandManager.getCurrentVSSamplerState(slot);
		}

		void setVSSamplerState(const uint32 slot, const SamplerState& state) override
		{
			backend().m_commandManager.pushVSSamplerState(state, slot);
		}

		SamplerState getPSSamplerState(const uint32 slot) const override
		{
			return backend().m_commandManager.getCurrentPSSamplerState(slot);
		}

		void setPSSamplerState(const uint32 slot, const SamplerState& state) override
		{
			backend().m_commandManager.pushPSSamplerState(state, slot);
		}

		Optional<Rect> getScissorRect() const override
		{
			return backend().m_commandManager.getCurrentScissorRect();
		}

		void setScissorRect(const Optional<Rect>& rect) override
		{
			backend().m_commandManager.pushScissorRect(rect);
		}

		Optional<Rect> getViewport() const override
		{
			return backend().m_commandManager.getCurrentViewport();
		}

		void setViewport(const Optional<Rect>& viewport) override
		{
			backend().m_commandManager.pushViewport(viewport);
		}

		void setSDFParameters(const std::array<Float4, 3>& params) override
		{
			backend().m_commandManager.pushSDFParameters(params);
		}

		// カスタムシェーダーの解除時は、次の描画内容が決まってから標準シェーダーを選ぶ。
		Optional<VertexShader> getCustomVS() const override
		{
			return backend().m_currentCustomShader.vs;
		}

		void setCustomVS(const Optional<VertexShader>& vs) override
		{
			auto& renderer = backend();
			if (vs && (not vs->isEmpty()))
			{
				renderer.m_currentCustomShader.vs = *vs;
				renderer.m_commandManager.pushCustomVS(*vs);
			}
			else
			{
				renderer.m_currentCustomShader.vs.reset();
			}
		}

		Optional<PixelShader> getCustomPS() const override
		{
			return backend().m_currentCustomShader.ps;
		}

		void setCustomPS(const Optional<PixelShader>& ps) override
		{
			auto& renderer = backend();
			if (ps && (not ps->isEmpty()))
			{
				renderer.m_currentCustomShader.ps = *ps;
				renderer.m_commandManager.pushCustomPS(*ps);
			}
			else
			{
				renderer.m_currentCustomShader.ps.reset();
			}
		}

		const Mat3x2& getLocalTransform() const override
		{
			return backend().m_commandManager.getCurrentLocalTransform();
		}

		void setLocalTransform(const Mat3x2& matrix) override
		{
			backend().m_commandManager.pushLocalTransform(matrix);
		}

		const Mat3x2& getCameraTransform() const override
		{
			return backend().m_commandManager.getCurrentCameraTransform();
		}

		void setCameraTransform(const Mat3x2& matrix) override
		{
			backend().m_commandManager.pushCameraTransform(matrix);
		}

		const Mat3x3& getQuadWarpTransform() const override
		{
			return backend().m_commandManager.getCurrentQuadWarpTransform();
		}

		void setQuadWarpTransform(const Mat3x3& matrix) override
		{
			backend().m_commandManager.pushQuadWarpTransform(matrix);
		}

		float getRMSScaling() const noexcept override
		{
			return backend().m_commandManager.getCurrentRMSScaling();
		}

		float getRasterScaling() const noexcept override
		{
			return rasterScaling();
		}

	private:

		[[nodiscard]]
		Renderer& backend() noexcept
		{
			return static_cast<Renderer&>(*this);
		}

		[[nodiscard]]
		const Renderer& backend() const noexcept
		{
			return static_cast<const Renderer&>(*this);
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
		float rasterScaling() const noexcept
		{
			return backend().m_commandManager.getCurrentRasterScaling();
		}

		[[nodiscard]]
		MSAASampleCount activeSampleCount() noexcept
		{
			return m_renderTargets ? m_targetSampleCount : static_cast<MSAASampleCount>(backend().m_pRenderer->getSceneSampleCount());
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

		// 分割済みのパスでは破線の隙間はジオメトリに含まれ、丸点だけが専用のシェーダーを使う。
		void submitStyledPath(const uint32 indexCount, const LinePattern type)
		{
			if (not indexCount)
			{
				return;
			}

			auto& renderer = backend();
			if (type == LinePattern::RoundDot)
			{
				Renderer2DDrawSubmission::SubmitStyledLine(renderer.m_commandManager, renderer.m_engineShader,
					renderer.m_currentCustomShader, indexCount, LineStyle::RoundDotFlat);
			}
			else
			{
				Renderer2DDrawSubmission::SubmitShape(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, indexCount);
			}
		}

		void submitTexture(const uint32 indexCount, const Texture& texture)
		{
			if (indexCount)
			{
				auto& renderer = backend();
				Renderer2DDrawSubmission::SubmitTexture(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, indexCount, texture);
			}
		}

		template <class Colors>
		void drawTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Colors& colors)
		{
			checkRenderTargetFeedback(texture);
			const auto indexCount = Vertex2DBuilder::BuildTexturedQuad(bufferCreator(), quad, uv, colors);
			submitTexture(indexCount, texture);
		}
	};
}
