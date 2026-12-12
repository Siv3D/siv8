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

# include "P2WorldDetail.hpp"
# include "P2Wake.h"

namespace s3d::detail
{
	void P2WorldDetail::teleport(const b2BodyId body, const Vec2 pos, const b2Rot rotation)
	{
		b2Body_WakeTouching(body);
		b2Body_SetAwake(body, true);
		b2Body_SetTransform(body, P2Vector(pos), rotation);

		// Never wake bodies or allocate from the tree callback. Repeat only
		// when the destination has more sleeping neighbours than seen so far.
		const size_t count = s3d_P2CollectWakeTargets(handle, body, wakeScratch.data(), wakeScratch.size());
		if (wakeScratch.size() < count)
		{
			wakeScratch.resize(count);
			s3d_P2CollectWakeTargets(handle, body, wakeScratch.data(), count);
		}

		for (size_t i = 0; i < count; ++i)
		{
			b2Body_SetAwake(wakeScratch[i], true);
		}
	}
}
