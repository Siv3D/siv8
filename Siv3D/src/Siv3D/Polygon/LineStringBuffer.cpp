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

# include "LineStringBuffer.hpp"
# include "GeometryCommon.hpp"
# include "BoostGeometryBuffer.hpp"
# include <Siv3D/LineString.hpp>
# include <Siv3D/LineString/SimplifyLineString.hpp>
# include <algorithm>

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(5311)
# include <boost/geometry/algorithms/correct.hpp>
# include <boost/geometry/algorithms/is_valid.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		bool IsClosedLineString(const LineString& points)
		{
			return ((1 < points.size()) && (points.front() == points.back()));
		}

		void NormalizeRing(CWOpenRing& ring)
		{
			ring.erase(std::unique(ring.begin(), ring.end()), ring.end());
			ring.resize(detail::OpenRingView(ring).size());
		}

		using BufferDistance = boost::geometry::strategy::buffer::distance_symmetric<double>;

		// 正負のバッファで同じ輪郭を使う。Boost 内で再び簡略化すると細い閉領域が 1 点に縮退しうる。
		struct RingDistance : BufferDistance
		{
			using BufferDistance::BufferDistance;

			double simplify_distance() const { return -1.0; }
		};

		[[nodiscard]]
		CWOpenRing MakeStrokeRing(const std::span<const Vec2> points)
		{
			CWOpenRing ring{ points.begin(), points.end() };
			NormalizeRing(ring);

			// 単純性の検査に渡す前に直線の分割点を省く。継ぎ目も同じ条件で判定し、折り返しは残す。
			const size_t count = ring.size();
			if (3 <= count)
			{
				const Vec2 first = ring.front();
				Vec2 previous = ring.back();
				size_t kept = 0;
				for (size_t i = 0; i < count; ++i)
				{
					const Vec2 current = ring[i];
					const Vec2 next = ((i + 1 < count) ? ring[i + 1] : first);
					const Vec2 a = (current - previous);
					const Vec2 b = (next - current);
					if (((a.x * b.y) != (a.y * b.x)) || (a.dot(b) <= 0.0))
					{
						ring[kept++] = current;
					}
					previous = current;
				}
				ring.resize(kept);
			}

			boost::geometry::correct(ring);
			return ring;
		}

		void SimplifyStrokeRing(CWOpenRing& ring, const double distance)
		{
			if (ring.size() <= 4)
			{
				return;
			}

			// 閉じた折れ線の簡略化で残す頂点を、入力の開始位置に依存させない。
			const auto first = std::min_element(ring.begin(), ring.end(), [](const Vec2 a, const Vec2 b)
				{
					return ((a.x == b.x) ? (a.y < b.y) : (a.x < b.x));
				});
			std::rotate(ring.begin(), first, ring.end());

			CWOpenRing simplified;
			Array<size_t> pendingEnds;
			detail::SimplifyLineString(ring, BufferDistance{ distance }.simplify_distance(), CloseRing::Yes, simplified, pendingEnds);
			if ((3 <= simplified.size()) && (simplified.size() < ring.size()) && boost::geometry::is_valid(simplified))
			{
				ring = std::move(simplified);
			}
		}

		template <class Join, class PointStrategy>
		void BufferClosedStroke(const std::span<const Vec2> points, CwOpenMultiPolygon& result,
			const double distance, const Join& join, const PointStrategy& point)
		{
			using namespace boost::geometry::strategy::buffer;

			CWOpenRing ring = MakeStrokeRing(points);
			if (not boost::geometry::is_valid(ring))
			{
				// 自己交差や折り返しは線として扱い、継ぎ目にも join を適用する。
				LineString stroke;
				stroke.reserve(points.size() + 2);
				stroke.append_range(points);
				stroke.push_back(points[0]);
				stroke.push_back(points[1]);
				boost::geometry::buffer(stroke, result, BufferDistance{ distance }, side_straight{}, join, end_flat{}, point);
				return;
			}

			// 先頭辺を二度通ると、入力順によっては穴が外周になる。単純な閉領域は
			// 外側から縮小領域を引く。くびれで分裂した縮小領域はすべて穴として残す。
			SimplifyStrokeRing(ring, distance);
			boost::geometry::buffer(ring, result, RingDistance{ distance }, side_straight{}, join, end_flat{}, point);
			if (result.size() != 1)
			{
				return;
			}

			CwOpenMultiPolygon inside;
			boost::geometry::buffer(ring, inside, RingDistance{ -distance }, side_straight{}, join, end_flat{}, point);
			// 縮小領域は拡張領域の内部にあるため、交点を計算せずに差を構成できる。
			auto& holes = result.front().inners();
			holes.reserve(holes.size() + inside.size());
			for (auto& part : inside)
			{
				if (not part.inners().isEmpty())
				{
					// 穴の内側は独立した成分になり、単一の Polygon では表せない。
					result.clear();
					return;
				}
				std::reverse(part.outer().begin(), part.outer().end());
				holes.push_back(std::move(part.outer()));
			}
		}

		[[nodiscard]]
		Polygon ToPolygonFromBufferedLineString(CwOpenPolygon& polygon)
		{
			NormalizeRing(polygon.outer());

			if (polygon.outer().size() < 3)
			{
				return{};
			}

			for (auto& inner : polygon.inners())
			{
				NormalizeRing(inner);
			}

			polygon.inners().erase_all_if([](const auto& hole) { return (hole.size() < 3); });
			return detail::ValidateAndConvertPolygon(polygon);
		}

		template <class Join, class End, class PointStrategy>
		[[nodiscard]]
		Polygon BufferLineString(const LineString& vertices, const double distance, const CloseRing closeRing,
			const Join& join, const End& end, const PointStrategy& point)
		{
			CwOpenMultiPolygon result;
			const auto ring = (closeRing ? detail::OpenRingView(vertices) : std::span<const Vec2>{});
			if (2 < ring.size())
			{
				BufferClosedStroke(ring, result, distance, join, point);
			}
			else
			{
				boost::geometry::buffer(vertices, result, BufferDistance{ distance },
					boost::geometry::strategy::buffer::side_straight{}, join, end, point);
			}

			if (result.size() != 1)
			{
				return{};
			}
			return ToPolygonFromBufferedLineString(result.front());
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	ComputeMiterBufferPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon ComputeMiterBufferPolygon(const LineString& vertices, const double distance, const CloseRing closeRing)
	{
		if (vertices.isEmpty() || (distance <= 0.0))
		{
			return{};
		}

		using namespace boost::geometry::strategy::buffer;
		return BufferLineString(vertices, distance, closeRing, join_miter{}, end_flat{}, point_square{});
	}

	////////////////////////////////////////////////////////////////
	//
	//	ComputeRoundBufferPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon ComputeRoundBufferPolygon(const LineString& vertices, const double distance, const CloseRing closeRing, const CurveQuality& curveQuality)
	{
		if (vertices.isEmpty() || (distance <= 0.0))
		{
			return{};
		}

		using namespace boost::geometry::strategy::buffer;
		const size_t quality = detail::CalculateCircleQuality(Abs(distance) * curveQuality.value());
		if (IsClosedLineString(vertices))
		{
			return BufferLineString(vertices, distance, closeRing, join_round{ quality }, end_flat{}, point_circle{ quality });
		}
		return BufferLineString(vertices, distance, closeRing, join_round{ quality }, end_round{ quality }, point_circle{ quality });
	}
}
