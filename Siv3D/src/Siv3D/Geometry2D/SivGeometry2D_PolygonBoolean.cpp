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

# include <utility>
# include <Siv3D/Geometry2D/PolygonBoolean.hpp>
# include <Siv3D/Polygon/GeometryCommon.hpp>

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4100 5311)
# include <boost/geometry/algorithms/difference.hpp>
# include <boost/geometry/algorithms/intersection.hpp>
# include <boost/geometry/algorithms/sym_difference.hpp>
# include <boost/geometry/algorithms/union.hpp>
# include <boost/geometry/geometries/box.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	[[nodiscard]]
	static constexpr boost::geometry::model::box<Vec2> ToGBox(const RectF& rect) noexcept
	{
		return{ rect.pos, rect.br() };
	}

	namespace Geometry2D
	{
		////////////////////////////////////////////////////////////////
		//
		//	And
		//
		////////////////////////////////////////////////////////////////

		MultiPolygon And(const RectF& a, const Polygon& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::intersection(ToGBox(a), detail::ToCwOpenPolygon(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}

		MultiPolygon And(const Polygon& a, const RectF& b)
		{
			return And(b, a);
		}

		MultiPolygon And(const Polygon& a, const Polygon& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::intersection(detail::ToCwOpenPolygon(a), detail::ToCwOpenPolygon(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}

		//////////////////////////////////////////////////
		//
		//	Or
		//
		//////////////////////////////////////////////////

		MultiPolygon Or(const RectF& a, const Polygon& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::union_(ToGBox(a), detail::ToCwOpenPolygon(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}

		MultiPolygon Or(const Polygon& a, const RectF& b)
		{
			return Or(b, a);
		}

		MultiPolygon Or(const Polygon& a, const Polygon& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::union_(detail::ToCwOpenPolygon(a), detail::ToCwOpenPolygon(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}

		MultiPolygon Or(const MultiPolygon& a, const Polygon& b)
		{
			boost::geometry::model::multi_polygon<CwOpenPolygon> polygons;
			{
				for (const auto& ap : a)
				{
					polygons.push_back(detail::ToCwOpenPolygon(ap));
				}
			}

			boost::geometry::model::multi_polygon<CwOpenPolygon> unions;
			boost::geometry::union_(polygons, detail::ToCwOpenPolygon(b), unions);

			MultiPolygon results;
			{
				for (auto& polygon : unions)
				{
					if (Polygon newPolygon = detail::ValidateAndConvertPolygon(polygon))
					{
						results.push_back(std::move(newPolygon));
					}
				}
			}

			return results;
		}

		//////////////////////////////////////////////////
		//
		//	Xor
		//
		//////////////////////////////////////////////////

		MultiPolygon Xor(const RectF& a, const Polygon& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::sym_difference(ToGBox(a), detail::ToCwOpenPolygon(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}

		MultiPolygon Xor(const Polygon& a, const RectF& b)
		{
			return Xor(b, a);
		}

		MultiPolygon Xor(const Polygon& a, const Polygon& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::sym_difference(detail::ToCwOpenPolygon(a), detail::ToCwOpenPolygon(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}

		//////////////////////////////////////////////////
		//
		//	Subtract
		//
		//////////////////////////////////////////////////

		MultiPolygon Subtract(const RectF& a, const Polygon& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::difference(ToGBox(a), detail::ToCwOpenPolygon(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}

		MultiPolygon Subtract(const Polygon& a, const RectF& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::difference(detail::ToCwOpenPolygon(a), ToGBox(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}

		MultiPolygon Subtract(const Polygon& a, const Polygon& b)
		{
			Array<CwOpenPolygon> results;
			boost::geometry::difference(detail::ToCwOpenPolygon(a), detail::ToCwOpenPolygon(b), results);
			return results.map([](const CwOpenPolygon& polygon) { return detail::ToPolygon(polygon); });
		}
	}
}
