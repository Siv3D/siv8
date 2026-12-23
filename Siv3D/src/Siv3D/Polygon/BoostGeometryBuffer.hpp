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
# include <Siv3D/Platform.hpp>

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(5311)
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
