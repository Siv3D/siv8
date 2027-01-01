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

# include <Siv3D/Geometry2D/IsClockwise.hpp>
# include <algorithm>

namespace s3d
{
	namespace
	{
		template <class PointType>
		[[nodiscard]]
		static double ClockwiseArea2(const std::span<const PointType> points) noexcept
		{
			if (points.size() < 3)
			{
				return 0.0;
			}

			double sum = 0.0;
			const auto addEdge = [&](const PointType& a, const PointType& b)
			{
				sum += ((static_cast<double>(a.x) - b.x) * (static_cast<double>(b.y) + a.y));
			};
			for (size_t i = 1; i < points.size(); ++i)
			{
				addEdge(points[i - 1], points[i]);
			}
			addEdge(points.back(), points.front());
			return sum;
		}

		template <class PointType>
		static bool EnsureClockwiseImpl(const std::span<PointType> points) noexcept
		{
			if (ClockwiseArea2<PointType>(points) >= 0.0)
			{
				return false;
			}
			const auto end = ((points.front() == points.back()) ? (points.end() - 1) : points.end());
			std::reverse(points.begin() + 1, end);
			return true;
		}
	}

	namespace Geometry2D
	{
		////////////////////////////////////////////////////////////////
		//
		//	IsClockwise
		//
		////////////////////////////////////////////////////////////////
		
		bool IsClockwise(const std::span<const Point> points) noexcept
		{
			return (ClockwiseArea2(points) > 0.0);
		}

		bool IsClockwise(const std::span<const Float2> points) noexcept
		{
			return (ClockwiseArea2(points) > 0.0);
		}

		bool IsClockwise(const std::span<const Vec2> points) noexcept
		{
			return (ClockwiseArea2(points) > 0.0);
		}

		////////////////////////////////////////////////////////////////
		//
		//	EnsureClockwise
		//
		////////////////////////////////////////////////////////////////

		bool EnsureClockwise(const std::span<Vec2> points) noexcept
		{
			return EnsureClockwiseImpl(points);
		}

		bool EnsureClockwise(const std::span<Float2> points) noexcept
		{
			return EnsureClockwiseImpl(points);
		}

		bool EnsureClockwise(const std::span<Point> points) noexcept
		{
			return EnsureClockwiseImpl(points);
		}
	}
}
