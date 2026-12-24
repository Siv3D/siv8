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

namespace s3d::detail
{
	[[nodiscard]]
	constexpr float ClampSample(const float value) noexcept
	{
		if ((-1.0f <= value) && (value <= 1.0f))
		{
			return value;
		}

		if (value < -1.0f)
		{
			return -1.0f;
		}

		if (1.0f < value)
		{
			return 1.0f;
		}

		return 0.0f; // NaN の場合は無音
	}
}
