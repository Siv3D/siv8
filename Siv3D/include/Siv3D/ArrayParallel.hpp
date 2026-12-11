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
# include "Platform.hpp"
# if SIV3D_PLATFORM(WINDOWS)
#	include <atomic>
#	include <exception>
#	include <execution>
#	include <limits>
#	include <numeric>
#	include <ranges>
# endif
# include <future>
# include "Array.hpp"
# include "Threading.hpp"

# include "detail/ArrayParallel.ipp"
