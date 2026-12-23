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
# include <limits>
# include <stdexcept>
# include "../Duration.hpp"
# include "../MinMax.hpp"
# include "../StereoSamples.hpp"

namespace s3d::detail
{
	// 44,100 Hz で 30ms + 5ms と 35ms が同じ境界になるよう、秒への変換と加算の丸め誤差を吸収する。
	[[nodiscard]]
	constexpr size_t RoundWaveFrames(const double frames) noexcept
	{
		const size_t whole = static_cast<size_t>(frames);
		const double tolerance = Min(1e-6, (frames * (2 * std::numeric_limits<double>::epsilon())));
		return (whole + ((frames - static_cast<double>(whole)) >= (0.5 - tolerance)));
	}

	[[nodiscard]]
	constexpr size_t WaveFrameCount(const Duration duration, const uint32 sampleRate)
	{
		const double frames = (duration.count() * sampleRate);
		if (frames <= 0.0)
		{
			return 0;
		}

		constexpr size_t MaxFrames = (std::numeric_limits<size_t>::max() / sizeof(StereoSampleFloat32));
		if (not (frames < static_cast<double>(MaxFrames)))
		{
			throw std::length_error{ "Wave: duration exceeds the maximum frame count" };
		}

		return RoundWaveFrames(frames);
	}

	[[nodiscard]]
	constexpr size_t WaveSampleIndex(const Duration time, const uint32 sampleRate, const size_t size) noexcept
	{
		const double frames = (time.count() * sampleRate);
		if (frames <= 0.0)
		{
			return 0;
		}

		return (frames < static_cast<double>(size)) ? RoundWaveFrames(frames) : size;
	}
}
