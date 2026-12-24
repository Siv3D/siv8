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
# include <algorithm>
# include <Siv3D/Platform.hpp>
# include "GeometryCommon.hpp"

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4100 5311)
# include <boost/geometry/algorithms/buffer.hpp>
# include <boost/geometry/strategies/agnostic/buffer_distance_symmetric.hpp>
# include <boost/geometry/strategies/buffer/cartesian.hpp>
# include <boost/geometry/strategies/cartesian/buffer_end_flat.hpp>
# include <boost/geometry/strategies/cartesian/buffer_end_round.hpp>
# include <boost/geometry/strategies/cartesian/buffer_join_miter.hpp>
# include <boost/geometry/strategies/cartesian/buffer_join_round.hpp>
# include <boost/geometry/strategies/cartesian/buffer_point_circle.hpp>
# include <boost/geometry/strategies/cartesian/buffer_point_square.hpp>
# include <boost/geometry/strategies/cartesian/buffer_side_straight.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d::detail
{
	// The caller has already handled simple concave quads as areas.
	[[nodiscard]]
	inline bool CrossesOppositeEdge(const Vec2 a, const Vec2 b, const Vec2 c, const Vec2 d) noexcept
	{
		const Vec2 edge = (b - a);
		const double sideC = edge.cross(c - a);
		const double sideD = edge.cross(d - a);
		return ((sideC < 0.0) && (0.0 < sideD)) || ((sideD < 0.0) && (0.0 < sideC));
	}

	// Reserve the last two slots for an overlapping edge so both ends get a
	// join. Repeating a crossing edge would duplicate the intersection too.
	template <class Stroke, class Buffer>
	[[nodiscard]]
	CwOpenMultiPolygon BufferJoinedStroke(Stroke& stroke, const double distance, const Buffer& buffer)
	{
		const size_t count = (stroke.size() - 2);
		if ((count == 4) && CrossesOppositeEdge(stroke[0], stroke[1], stroke[2], stroke[3]))
		{
			std::rotate(stroke.begin(), (stroke.begin() + 1), (stroke.begin() + 4));
		}
		stroke[count] = stroke[0];
		stroke[count + 1] = stroke[1];

		auto polygon = buffer(stroke);
		// A positive-width crossing has area. If the overlap loses the exterior
		// ring, try the other non-crossing edge, keeping every join unchanged.
		if (polygon.empty() && (count == 4) && (0.0 < distance)
			&& CrossesOppositeEdge(stroke[1], stroke[2], stroke[3], stroke[0]))
		{
			std::rotate(stroke.begin(), (stroke.begin() + 2), (stroke.begin() + 4));
			stroke[4] = stroke[0];
			stroke[5] = stroke[1];
			return buffer(stroke);
		}
		return polygon;
	}
}
