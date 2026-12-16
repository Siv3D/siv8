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
# include <cstddef>
# include <Siv3D/Platform.hpp>
# if SIV3D_PLATFORM(WINDOWS)
#	include <Siv3D/Windows/Windows.hpp>
# else
#	include <unistd.h>
# endif

namespace s3d::detail
{
	// A file can be mapped during dynamic initialization in another translation unit.
	[[nodiscard]]
	inline size_t GetMappingGranularity() noexcept
	{
		# if SIV3D_PLATFORM(WINDOWS)
			static const size_t granularity = []()
			{
				SYSTEM_INFO info{};
				::GetSystemInfo(&info);
				return info.dwAllocationGranularity;
			}();
		# else
			static const size_t granularity = static_cast<size_t>(::getpagesize());
		# endif

		return granularity;
	}
}
