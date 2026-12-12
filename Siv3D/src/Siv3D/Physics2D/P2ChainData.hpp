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
# include <Siv3D/Physics2D/P2Chain.hpp>

namespace s3d::detail
{
	struct P2ChainData
	{
		LineString points;
		bool closed;
		bool oneSided;
		b2Vec2 previous{};
		b2Vec2 next{};

		[[nodiscard]]
		size_t numChildren() const noexcept
		{
			return (closed ? points.size() : (points.size() - 1));
		}

		[[nodiscard]]
		b2ShapeId create(const b2BodyId body, const b2ShapeDef& def, const uint32 child) const
		{
			const size_t start = child;
			const size_t end = (((start + 1) < points.size()) ? (start + 1) : 0);
			const b2Segment edge{ P2Vector(points[start]), P2Vector(points[end]) };
			if (not oneSided)
			{
				return b2CreateSegmentShape(body, &def, &edge);
			}

			// Standalone chain segments keep the full shape definition and can
			// be rolled back individually if registration of the part fails.
			const b2ChainSegment segment{
				((start == 0) ? previous : P2Vector(points[start - 1])),
				edge,
				(((end + 1) == points.size()) ? next : P2Vector(points[end + 1])),
				0
			};
			return b2CreateChainSegmentShape(body, &def, &segment);
		}
	};
}
