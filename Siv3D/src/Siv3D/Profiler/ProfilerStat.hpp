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
# include <Siv3D/Common.hpp>

namespace s3d
{
	// Count issued triangle-list draws, including the prefix of an interrupted replay.
	struct ProfilerStat
	{
		int64 drawCalls = 0;

		int64 triangleCount = 0;

		void addDraw(const uint32 indexOrVertexCount) noexcept
		{
			++drawCalls;
			triangleCount += (indexOrVertexCount / 3);
		}
	};
}
