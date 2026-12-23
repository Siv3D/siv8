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

# include "PolygonBuffer.hpp"
# include "GeometryCommon.hpp"

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(5311)
# include <boost/geometry.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ComputeRoundPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon ComputeRoundPolygon(const std::span<const Vec2> outer, const double distance, const CurveQuality& curveQuality)
	{
		const CWOpenRing polygon{ outer.begin(), outer.end() };

		boost::geometry::model::multi_polygon<CwOpenPolygon> insetPolygon;

		boost::geometry::buffer(polygon, insetPolygon,
			boost::geometry::strategy::buffer::distance_symmetric<double>{ -distance },
			boost::geometry::strategy::buffer::side_straight{},
			boost::geometry::strategy::buffer::join_miter{},
			boost::geometry::strategy::buffer::end_flat{},
			boost::geometry::strategy::buffer::point_circle{ 0 });

		if (insetPolygon.size() != 1)
		{
			return{};
		}

		boost::geometry::model::multi_polygon<CwOpenPolygon> multiPolygon;

		boost::geometry::buffer(insetPolygon.front(), multiPolygon,
			boost::geometry::strategy::buffer::distance_symmetric<double>{ distance },
			boost::geometry::strategy::buffer::side_straight{},
			boost::geometry::strategy::buffer::join_round{ detail::CalculateCircleQuality(Abs(distance) * curveQuality.value()) },
			boost::geometry::strategy::buffer::end_round{},
			boost::geometry::strategy::buffer::point_circle{ 0 });

		if (multiPolygon.size() != 1)
		{
			return{};
		}

		// 異常なポリゴンを除外
		if (multiPolygon.front().outer().size() <= 4)
		{
			return{};
		}

		return detail::ToPolygon(multiPolygon.front());
	}

	////////////////////////////////////////////////////////////////
	//
	//	ComputeMiterBufferPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon ComputeMiterBufferPolygon(const std::span<const Vec2> outer, const double distance)
	{
		const CWOpenRing polygon{ outer.begin(), outer.end() };

		boost::geometry::model::multi_polygon<CwOpenPolygon> multiPolygon;

		boost::geometry::buffer(polygon, multiPolygon,
			boost::geometry::strategy::buffer::distance_symmetric<double>{ distance },
			boost::geometry::strategy::buffer::side_straight{},
			boost::geometry::strategy::buffer::join_miter{},
			boost::geometry::strategy::buffer::end_flat{},
			boost::geometry::strategy::buffer::point_circle{ 0 });

		if (multiPolygon.size() != 1)
		{
			return{};
		}

		return detail::ToPolygon(multiPolygon.front());
	}

	////////////////////////////////////////////////////////////////
	//
	//	ComputeRoundBufferPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon ComputeRoundBufferPolygon(const std::span<const Vec2> outer, const double distance, const CurveQuality& curveQuality)
	{
		const CWOpenRing polygon{ outer.begin(), outer.end() };

		boost::geometry::model::multi_polygon<CwOpenPolygon> multiPolygon;

		boost::geometry::buffer(polygon, multiPolygon,
			boost::geometry::strategy::buffer::distance_symmetric<double>{ distance },
			boost::geometry::strategy::buffer::side_straight{},
			boost::geometry::strategy::buffer::join_round{ detail::CalculateCircleQuality(Abs(distance) * curveQuality.value()) },
			boost::geometry::strategy::buffer::end_round{},
			boost::geometry::strategy::buffer::point_circle{ 0 });

		if (multiPolygon.size() != 1)
		{
			return{};
		}

		return detail::ToPolygon(multiPolygon.front());
	}
}
