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

# include "P2ChainData.hpp"
# include <Siv3D/Format.hpp>
# include <Siv3D/Geometry2D/Intersects.hpp>
# include <Siv3D/Utility.hpp>
# include <algorithm>
# include <limits>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		bool FoldsBack(const Vec2 a, const Vec2 b, const Vec2 c) noexcept
		{
			const Vec2 in = (b - a);
			const Vec2 out = (c - b);
			return ((in.cross(out) == 0) && (in.dot(out) < 0));
		}

		[[nodiscard]]
		bool TooClose(const b2Vec2 a, const b2Vec2 b) noexcept
		{
			return (b2DistanceSquared(a, b) <= (B2_LINEAR_SLOP * B2_LINEAR_SLOP));
		}

		void CheckPath(const LineString& points, const bool closed, const bool checkSpacing)
		{
			const size_t n = points.size();
			const size_t count = (closed ? n : (n - 1));
			const auto end = [n](const size_t i) { return (((i + 1) == n) ? 0 : (i + 1)); };

			// Sweep along the longer axis. Keep the final open vertex as a
			// zero-width interval for the non-neighbour distance check.
			struct Interval
			{
				double lower;
				double upper;
				size_t index;
			};
			const RectF bounds = points.computeBoundingRect();
			const auto project = [vertical = (bounds.w < bounds.h)](const Vec2 p) { return (vertical ? p.y : p.x); };
			Array<Interval> intervals;
			intervals.reserve(n);
			for (size_t i = 0; i < n; ++i)
			{
				if ((i < count) && (closed || (0 < i))
					&& FoldsBack(points[(i == 0) ? (n - 1) : (i - 1)], points[i], points[end(i)]))
				{
					throw Error{ Format(U"P2Chain: the path doubles back at vertex ", i, U".") };
				}

				const double a = project(points[i]);
				const double b = ((i < count) ? project(points[end(i)]) : a);
				intervals.push_back({ Min(a, b), Max(a, b), i });
			}

			std::sort(intervals.begin(), intervals.end(), [](const Interval& a, const Interval& b)
				{
					return (a.lower < b.lower);
				});

			const double margin = (checkSpacing ? B2_LINEAR_SLOP : 0.0);
			for (size_t i = 0; i < n; ++i)
			{
				const size_t a = intervals[i].index;
				const double limit = (intervals[i].upper + margin);
				for (size_t j = (i + 1); (j < n) && (intervals[j].lower <= limit); ++j)
				{
					const size_t b = intervals[j].index;
					if (checkSpacing && TooClose(detail::P2Vector(points[a]), detail::P2Vector(points[b])))
					{
						throw Error{ Format(U"P2Chain: vertices ", a, U" and ", b, U" must be more than 0.5 cm apart.") };
					}
					if ((a == count) || (b == count) || (end(a) == b) || (end(b) == a))
					{
						continue;
					}
					if (Geometry2D::Intersects(Line{ points[a], points[end(a)] }, Line{ points[b], points[end(b)] }))
					{
						throw Error{ Format(U"P2Chain: edges ", a, U" and ", b, U" intersect.") };
					}
				}
			}
		}

		[[nodiscard]]
		b2Vec2 GhostPoint(const Vec2 point, const Vec2 endpoint, const Vec2 adjacent)
		{
			const auto ghost = detail::P2Vector(point);
			if (not b2IsValidVec2(ghost) || TooClose(ghost, detail::P2Vector(endpoint))
				|| FoldsBack(Vec2{ Float2{ point } }, Vec2{ Float2{ endpoint } }, Vec2{ Float2{ adjacent } }))
			{
				throw Error{ "P2Chain: a ghost point must extend the path by more than 0.5 cm without doubling back." };
			}
			return ghost;
		}

		[[nodiscard]]
		std::shared_ptr<const detail::P2ChainData> Prepare(LineString points, const bool closed,
			const bool oneSided, const Optional<Vec2> previous = none, const Optional<Vec2> next = none)
		{
			if (closed && (1 < points.size()) && (points.front() == points.back()))
			{
				points.pop_back();
			}
			const size_t n = points.size();
			if (n < (closed ? 3u : 2u))
			{
				throw Error{ "P2Chain: an open chain needs at least 2 vertices and a loop at least 3." };
			}
			if (std::numeric_limits<int32>::max() < n)
			{
				throw Error{ "P2Chain: too many vertices." };
			}

			bool needsRounding = false;
			for (size_t i = 0; i < n; ++i)
			{
				const auto point = detail::P2Vector(points[i]);
				if (not b2IsValidVec2(point))
				{
					throw Error{ Format(U"P2Chain: invalid coordinates at vertex ", i, U".") };
				}
				const size_t edge = ((i == 0) ? (n - 1) : (i - 1));
				if ((closed || (0 < i)) && TooClose(point, detail::P2Vector(points[edge])))
				{
					throw Error{ Format(U"P2Chain: edge ", edge, U" must be longer than 0.5 cm in local coordinates.") };
				}
				needsRounding = (needsRounding || (points[i] != Vec2{ point.x, point.y }));
			}

			if (2 < n)
			{
				CheckPath(points, closed, (oneSided && not needsRounding));
				if (needsRounding)
				{
					LineString rounded;
					rounded.reserve(n);
					for (const Vec2 point : points)
					{
						rounded.push_back(Vec2{ Float2{ point } });
					}
					CheckPath(rounded, closed, oneSided);
				}
			}

			auto data = std::make_shared<detail::P2ChainData>();
			data->closed = closed;
			data->oneSided = oneSided;
			if (oneSided)
			{
				if (closed)
				{
					data->previous = detail::P2Vector(points.back());
					data->next = detail::P2Vector(points.front());
				}
				else
				{
					const Vec2 before = previous.value_or(points.front() * 2 - points[1]);
					const Vec2 after = next.value_or(points.back() * 2 - points[n - 2]);
					data->previous = GhostPoint(before, points.front(), points[1]);
					data->next = GhostPoint(after, points.back(), points[n - 2]);
				}
			}
			data->points = std::move(points);
			return data;
		}
	}

	P2Chain::P2Chain(std::shared_ptr<const detail::P2ChainData> data) noexcept
		: m_data{ std::move(data) } {}

	P2Chain P2Chain::OneSided(LineString points, const CloseRing closeRing)
	{
		return P2Chain{ Prepare(std::move(points), static_cast<bool>(closeRing), true) };
	}

	P2Chain P2Chain::OneSided(LineString points, const Vec2 previous, const Vec2 next)
	{
		return P2Chain{ Prepare(std::move(points), false, true, previous, next) };
	}

	P2Chain P2Chain::TwoSided(LineString points, const CloseRing closeRing)
	{
		return P2Chain{ Prepare(std::move(points), static_cast<bool>(closeRing), false) };
	}

	size_t P2Chain::numChildren() const noexcept
	{
		return (m_data ? m_data->numChildren() : 0);
	}

	bool P2Chain::isOneSided() const noexcept
	{
		return (m_data && m_data->oneSided);
	}

	bool P2Chain::isClosed() const noexcept
	{
		return (m_data && m_data->closed);
	}
}
