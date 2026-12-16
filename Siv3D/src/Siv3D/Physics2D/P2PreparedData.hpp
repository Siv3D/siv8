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
# include "P2WorldDetail.hpp"
# include <Siv3D/Physics2D/P2PreparedShape.hpp>
# include <Siv3D/MultiPolygon.hpp>

namespace s3d::detail
{
	struct P2PreparedData
	{
		MultiPolygon drawing;
		Array<b2Polygon> pieces;
		Array<uint32> islandOffsets;
	};

	[[nodiscard]]
	Result<void, P2Error> P2Partition(std::span<const Vec2> outer, const Array<Array<Vec2>>& holes,
		std::span<const TriangleIndex> triangles, size_t island, Array<b2Polygon>& pieces);
}
