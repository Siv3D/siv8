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

# include "GeometryCommon.hpp"
# include "PolygonValidation.hpp"
# include <Siv3D/HashSet.hpp>
# include <algorithm>

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4100 5311)
# include <boost/geometry/algorithms/correct.hpp>

// Operations used by the dissolve extension.
# include <boost/geometry/algorithms/area.hpp>
# include <boost/geometry/algorithms/disjoint.hpp>
# include <boost/geometry/algorithms/envelope.hpp>
# include <boost/geometry/algorithms/intersection.hpp>
# include <boost/geometry/algorithms/sym_difference.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4127)
# include <ThirdParty/boost/geometry/extensions/algorithms/dissolve.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static bool HasDuplicatePoints(const std::span<const Vec2> points)
		{
			// 小さな輪郭は最大 120 組の直接比較で HashSet の確保を省く。
			if (16 < points.size())
			{
				return (HashSet<Vec2>{ points.begin(), points.end() }.size() != points.size());
			}

			for (size_t i = 1; i < points.size(); ++i)
			{
				for (size_t j = 0; j < i; ++j)
				{
					if (points[i] == points[j])
					{
						return true;
					}
				}
			}

			return false;
		}

		template <class InnerRing>
		[[nodiscard]]
		PolygonFailureType ValidateRings(const std::span<const Vec2> outer, const Array<InnerRing>& holes)
		{
			if (HasDuplicatePoints(outer))
			{
				return PolygonFailureType::DuplicatePoints;
			}

			for (const auto& hole : holes)
			{
				if (hole.size() < 3)
				{
					return PolygonFailureType::FewPoints;
				}

				if (HasDuplicatePoints(hole))
				{
					return PolygonFailureType::DuplicatePoints;
				}
			}

			return PolygonFailureType::Ok;
		}

		template <class InnerRing>
		[[nodiscard]]
		PolygonFailureType ValidatePolygonRings(const std::span<const Vec2> outer, const Array<InnerRing>& holes)
		{
			if (const auto failure = ValidateRings(outer, holes); failure != PolygonFailureType::Ok)
			{
				return failure;
			}

			if (holes.isEmpty())
			{
				return detail::ValidateRingTopology({ &outer, 1 });
			}

			Array<std::span<const Vec2>> rings{ Arg::reserve = (holes.size() + 1) };
			rings.push_back(outer);
			for (const auto& hole : holes)
			{
				rings.emplace_back(hole);
			}
			return detail::ValidateRingTopology(rings);
		}
	}

	namespace detail
	{
		std::span<const Vec2> OpenRingView(std::span<const Vec2> ring) noexcept
		{
			if ((2 < ring.size()) && (ring.front() == ring.back()))
			{
				ring = ring.first(ring.size() - 1);
			}

			return ring;
		}

		Array<Array<Vec2>> CopyPolygonHoles(const CwOpenPolygon& polygon)
		{
			Array<Array<Vec2>> holes{ Arg::reserve = polygon.inners().size() };

			for (const auto& inner : polygon.inners())
			{
				const auto ring = OpenRingView(inner);
				holes.emplace_back(ring.begin(), ring.end());
			}

			return holes;
		}

		Polygon ToPolygon(const CwOpenPolygon& polygon)
		{
			return Polygon{ OpenRingView(polygon.outer()), CopyPolygonHoles(polygon), SkipValidation::Yes };
		}

		Polygon ValidateAndConvertPolygon(CwOpenPolygon& polygon)
		{
			// ToPolygon と同じ開いた輪郭を直接検証し、検証用の再コピーを避ける。
			polygon.outer().resize(OpenRingView(polygon.outer()).size());
			for (auto& hole : polygon.inners())
			{
				hole.resize(OpenRingView(hole).size());
			}

			if (ValidatePolygon(polygon) != PolygonFailureType::Ok)
			{
				return{};
			}

			return ToPolygon(polygon);
		}

		CwOpenPolygon ToCwOpenPolygon(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes)
		{
			CwOpenPolygon polygon;
			polygon.outer().assign_range(outer);
			polygon.inners().reserve(holes.size());

			for (const auto& hole : holes)
			{
				polygon.inners().emplace_back(hole.begin(), hole.end());
			}

			return polygon;
		}

		CwOpenPolygon ToCwOpenPolygon(const Polygon& polygon)
		{
			return ToCwOpenPolygon(polygon.outer(), polygon.inners());
		}

		PolygonFailureType ValidatePolygon(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes)
		{
			return ValidatePolygonRings(outer, holes);
		}

		PolygonFailureType ValidatePolygon(const CwOpenPolygon& polygon)
		{
			return ValidatePolygonRings(std::span<const Vec2>{ polygon.outer() }, polygon.inners());
		}

		CwOpenMultiPolygon CorrectPolygonRings(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes)
		{
			CwOpenPolygon polygon = ToCwOpenPolygon(outer, holes);
			CwOpenMultiPolygon results;

			if (ValidatePolygon(polygon) == PolygonFailureType::Ok)
			{
				results.push_back(std::move(polygon));
				return results;
			}

			boost::geometry::correct(polygon);
			boost::geometry::dissolve(polygon, results);
			results.erase(std::remove_if(results.begin(), results.end(), [](const CwOpenPolygon& result)
				{
					return (ValidatePolygon(result) != PolygonFailureType::Ok);
				}), results.end());
			return results;
		}

		size_t CalculateCircleQuality(const double r) noexcept
		{
			if (r <= 2.0)
			{
				return 6;
			}
			else if (r <= 4.0)
			{
				return 10;
			}
			else if (r < 8.0)
			{
				return 12;
			}
			else
			{
				return Min((12 + static_cast<int32>((r - 8.0) / 2.0)), 256);
			}
		}
	}
}
