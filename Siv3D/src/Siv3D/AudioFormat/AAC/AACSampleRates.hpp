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
# include <array>
# include <Siv3D/Types.hpp>

namespace s3d::detail
{
	// ADTS と MPEG-4 AudioSpecificConfig の samplingFrequencyIndex は共通。
	inline constexpr std::array<uint32, 13> AACSampleRates = {
		96000, 88200, 64000, 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000, 7350
	};

	[[nodiscard]]
	inline constexpr uint8 AACSampleRateIndex(const uint32 sampleRate) noexcept
	{
		for (uint8 i = 0; i < AACSampleRates.size(); ++i)
		{
			if (AACSampleRates[i] == sampleRate)
			{
				return i;
			}
		}

		return 0xFF;
	}
}
