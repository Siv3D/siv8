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
# include <span>
# include <Siv3D/Common.hpp>
# include <Siv3D/PointsAndVectors.hpp>
# include <Siv3D/PolygonFailureType.hpp>

namespace s3d::detail
{
	// rings は外周、穴の順。どの輪郭も開いていて、輪郭内に重複頂点がないことを前提とする。
	// 各輪郭の形、辺の交差、穴の位置、内部の連結性の順に調べ、最初に見つかった理由を返す。
	[[nodiscard]]
	PolygonFailureType ValidateRingTopology(std::span<const std::span<const Vec2>> rings);
}
