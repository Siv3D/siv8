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
# include <Siv3D/Common.hpp>
# include <Siv3D/Array.hpp>
# include <Siv3D/PointsAndVectors.hpp>
# include <Siv3D/JoinStyle.hpp>

namespace s3d
{
	namespace detail
	{
		// Only a simple concave quad has three strict turns in one direction
		// and one in the other. Crossings split 2:2. Exclude flat corners.
		[[nodiscard]]
		inline int32 ConcaveQuadOrientation(const std::span<const Vec2> points) noexcept
		{
			if (points.size() != 4) return 0;
			int32 sum = 0;
			for (size_t i = 0; i < 4; ++i)
			{
				const Vec2 a = (points[i] - points[(i + 3) % 4]);
				const Vec2 b = (points[(i + 1) % 4] - points[i]);
				const double lhs = (a.x * b.y);
				const double rhs = (a.y * b.x);
				if (lhs == rhs) return 0;
				sum += (lhs > rhs) ? 1 : -1;
			}
			return ((sum == 2) - (sum == -2));
		}
	}

	// All inputs are Triangle / Quad vertices without repeated closure points.
	void DrawClosedLineStringFallback(std::span<const Vec2> points, JoinStyle joinStyle, double thickness, const ColorF& color);

	void DrawClosedLineStringFallback(std::span<const Vec2> points, JoinStyle joinStyle, double thickness, const PatternParameters& pattern);

	void DrawClosedLineString(std::span<const Vec2> points, JoinStyle joinStyle, double thickness, const ColorF& color);

	void DrawClosedLineString(std::span<const Vec2> points, JoinStyle joinStyle, double thickness, const PatternParameters& pattern);
	// Unique Triangle / Quad vertices; widths refer to the original filled region.
	void DrawSmallPolygonFrame(std::span<const Vec2> points, JoinStyle joinStyle, double innerThickness, double outerThickness, const ColorF& color);

	void DrawSmallPolygonFrame(std::span<const Vec2> points, JoinStyle joinStyle, double innerThickness, double outerThickness, const PatternParameters& pattern);

	void DrawSmallPolygonFrameFallback(std::span<const Vec2> points, JoinStyle joinStyle, double innerThickness, double outerThickness, const ColorF& color);

	void DrawSmallPolygonFrameFallback(std::span<const Vec2> points, JoinStyle joinStyle, double innerThickness, double outerThickness, const PatternParameters& pattern);
}
