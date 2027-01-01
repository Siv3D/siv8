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
# include <Siv3D/Types.hpp>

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

	// 正負それぞれの最大振幅に合わせる。24 / 32 ビットでも丸める前の積を double で保持する。
	template <uint32 Bits>
	[[nodiscard]]
	constexpr int32 QuantizeSignedPCM(const float sample) noexcept
	{
		static_assert((Bits == 8) || (Bits == 16) || (Bits == 24) || (Bits == 32));
		constexpr double Scale = (uint32{ 1 } << (Bits - 1));
		const double x = ClampSample(sample);
		return static_cast<int32>((x < 0) ? (x * Scale - 0.5) : (x * (Scale - 1) + 0.5));
	}
}
