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
# include "Common.hpp"
# include "Array.hpp"
# include "PointsAndVectors.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	VoronoiCell
	//
	////////////////////////////////////////////////////////////////

	struct VoronoiCell
	{
		Array<Vec2> vertices;

		Vec2 site;
	};
}
