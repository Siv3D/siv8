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
# include <span>
# include <Siv3D/Array.hpp>
# include <Siv3D/PointsAndVectors.hpp>

namespace s3d::detail
{
	// The track is a clockwise convex outline in local coordinates.
	inline void BuildProgressBarFill(Array<Float2>& vertices, const std::span<const Vec2> outline,
		const double width, const double progress)
	{
		vertices.clear();
		if ((progress <= 0.0) || (outline.size() < 3))
		{
			return;
		}

		vertices.reserve(outline.size() + 1);
		// Rounding a cut near a corner to Float2 can collapse or reverse a short edge.
		const auto turnsRight = [](const Vec2 a, const Vec2 b, const Vec2 c)
		{
			return (0.0 < (b - a).cross(c - a));
		};
		const auto append = [&](const Float2 point)
		{
			while ((2 <= vertices.size()) && (not turnsRight(vertices[vertices.size() - 2], vertices.back(), point)))
			{
				vertices.pop_back();
			}
			vertices.push_back(point);
		};

		if (progress == 1.0)
		{
			for (const Vec2 point : outline)
			{
				append(point);
			}
		}
		else
		{
			const double right = (width * progress);
			Vec2 prev = outline.back();
			for (const Vec2 curr : outline)
			{
				// A vertex on the cut is already emitted by the inclusive test below.
				if (((prev.x < right) && (right < curr.x)) || ((curr.x < right) && (right < prev.x)))
				{
					const double t = ((right - prev.x) / (curr.x - prev.x));
					append(Vec2{ right, (prev.y + (curr.y - prev.y) * t) });
				}

				if (curr.x <= right)
				{
					append(curr);
				}
				prev = curr;
			}
		}

		// Check the two turns across the seam.
		while ((3 <= vertices.size()) && (not turnsRight(vertices[vertices.size() - 2], vertices.back(), vertices.front())))
		{
			vertices.pop_back();
		}
		while ((3 <= vertices.size()) && (not turnsRight(vertices.back(), vertices.front(), vertices[1])))
		{
			vertices.pop_front();
		}
	}
}
