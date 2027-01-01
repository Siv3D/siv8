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
# include <Siv3D/Hertz.hpp>
# include <Siv3D/Error.hpp>

namespace s3d::detail
{
	inline constexpr int64 FixedStepNanosecondsPerSecond = 1'000'000'000;

	[[nodiscard]]
	inline int32 CheckedFixedStepFrequency(const Hertz frequency)
	{
		const double hz = frequency.count();

		// Check the clock's representable range before converting to an integer.
		if ((1.0 <= hz) && (hz <= FixedStepNanosecondsPerSecond))
		{
			const int32 steps = static_cast<int32>(hz);
			if (hz == steps)
			{
				return steps;
			}
		}

		throw Error{ "The fixed step frequency must be a whole number from 1 to 1000000000 Hz." };
	}
}
