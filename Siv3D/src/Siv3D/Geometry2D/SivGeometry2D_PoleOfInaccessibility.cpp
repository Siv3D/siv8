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

# include <cmath>
# include <queue>
# include <Siv3D/Geometry2D/PoleOfInaccessibility.hpp>
# include <Siv3D/MathConstants.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d::Geometry2D
{
	namespace
	{
		struct Cell
		{
			Vec2 center;
			double halfSize;
			double clearance;
			double upperBound;

			[[nodiscard]]
			bool operator <(const Cell& other) const noexcept
			{
				return (upperBound < other.upperBound);
			}
		};

		// Evaluate containment and the nearest edge in one pass. Inside is positive.
		[[nodiscard]]
		double Clearance(const std::span<const Vec2> points, const Vec2 p) noexcept
		{
			bool inside = false;
			double minSq = Math::Inf;
			Vec2 a = points.back();

			for (const Vec2 b : points)
			{
				const Vec2 edge = (b - a);
				const Vec2 offset = (p - a);
				if (((a.y > p.y) != (b.y > p.y)) && (offset.x < (edge.x * offset.y / edge.y)))
				{
					inside = (not inside);
				}

				const double lengthSq = edge.lengthSq();
				const double t = ((0.0 < lengthSq) ? Clamp((offset.dot(edge) / lengthSq), 0.0, 1.0) : 0.0);
				minSq = Min(minSq, (offset - (edge * t)).lengthSq());
				a = b;
			}

			return (inside ? std::sqrt(minSq) : -std::sqrt(minSq));
		}
	}

	Vec2 PoleOfInaccessibility(const std::span<const Vec2> points, const double precision)
	{
		if (points.empty())
		{
			return Vec2::Zero();
		}

		// Compute the centroid relative to a vertex so translating the ring
		// does not introduce large common terms in the cross products.
		const Vec2 origin = points.front();
		Vec2 lo = origin, hi = origin;
		Vec2 weighted = Vec2::Zero();
		double twiceArea = 0.0;
		Vec2 a = Vec2::Zero();
		for (const Vec2 p : points.subspan(1))
		{
			lo.x = Min(lo.x, p.x);
			lo.y = Min(lo.y, p.y);
			hi.x = Max(hi.x, p.x);
			hi.y = Max(hi.y, p.y);

			const Vec2 b = (p - origin);
			const double cross = a.cross(b);
			weighted += ((a + b) * cross);
			twiceArea += cross;
			a = b;
		}

		const Vec2 size = (hi - lo);
		const double side = size.minComponent();
		if (side == 0.0)
		{
			return lo;
		}
		if (twiceArea == 0.0)
		{
			return origin;
		}

		const double tolerance = ((0.0 < precision) ? precision : 0.1);
		Vec2 best = (lo + size * 0.5);
		double bestDistance = Clearance(points, best);
		// No inscribed disk can be wider than the shorter side of the box.
		const double radiusLimit = (side * 0.5);
		if ((0.0 < bestDistance) && ((radiusLimit - bestDistance) <= tolerance))
		{
			return best;
		}

		const Vec2 centroid = (origin + weighted / (3.0 * twiceArea));
		const double centroidDistance = Clearance(points, centroid);
		if (bestDistance < centroidDistance)
		{
			best = centroid;
			bestDistance = centroidDistance;
		}
		if (bestDistance < 0.0)
		{
			best = origin;
			bestDistance = 0.0;
		}

		if ((radiusLimit - bestDistance) <= tolerance)
		{
			return best;
		}

		std::priority_queue<Cell> cells;
		const auto enqueue = [&](const Vec2 p, const double halfSize)
		{
			const double distance = Clearance(points, p);
			const double upperBound = (distance + halfSize * Math::Sqrt2);
			// Keep a better sample even if subdividing it would not pay off.
			if ((bestDistance < distance) || (tolerance < (upperBound - bestDistance)))
			{
				cells.push({ p, halfSize, distance, upperBound });
			}
		};

		// One row of squares along the longer axis covers the bounding box.
		const Vec2 axis = ((size.x < size.y) ? Vec2{ 0, 1 } : Vec2{ 1, 0 });
		const Vec2 first = (lo + Vec2{ radiusLimit, radiusLimit });
		const double extent = size.maxComponent();
		for (double offset = 0.0; offset < extent; offset += side)
		{
			enqueue((first + axis * offset), radiusLimit);
		}

		while (not cells.empty())
		{
			const Cell cell = cells.top();
			cells.pop();
			if (bestDistance < cell.clearance)
			{
				best = cell.center;
				bestDistance = cell.clearance;
			}
			if ((cell.upperBound - bestDistance) <= tolerance)
			{
				continue;
			}

			const double h = (cell.halfSize * 0.5);
			enqueue((cell.center + Vec2{ -h, -h }), h);
			enqueue((cell.center + Vec2{  h, -h }), h);
			enqueue((cell.center + Vec2{ -h,  h }), h);
			enqueue((cell.center + Vec2{  h,  h }), h);
		}

		return best;
	}
}
