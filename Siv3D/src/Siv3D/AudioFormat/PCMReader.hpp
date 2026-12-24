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
# include <bit>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/IReader.hpp>
# include <Siv3D/Utility.hpp>
# include <Siv3D/Wave.hpp>

namespace s3d::detail
{
	// ヘッダで検証済みのモノラルまたはステレオのサンプル列を読み込む。
	struct PCMReader
	{
		IReader& reader;
		size_t numFrames;
		uint32 sampleRate;
		uint16 channels;

		[[nodiscard]]
		Wave readUnsigned8() const
		{
			return read<uint8, [](uint8 x) { return ((static_cast<float>(x) - 128.0f) / 128.0f); }>();
		}

		template <std::endian Order>
		[[nodiscard]]
		Wave readSigned(const uint16 bits) const
		{
			switch (bits)
			{
			case 8:
				return read<int8, [](int8 x) { return (x / ((x < 0) ? 128.0f : 127.0f)); }>();
			case 16:
				return read<int16, [](int16 x) { return StereoSampleInt16::Int16ToFloat32(Native<Order>(x)); }>();
			case 24:
				return read<std::array<uint8, 3>, [](const std::array<uint8, 3>& b)
				{
					constexpr size_t High = ((Order == std::endian::big) ? 0 : 2);
					const int32 x = ((static_cast<int8>(b[High]) * 65536) + (b[1] * 256) + b[2 - High]);
					return (static_cast<float>(x) / ((x < 0) ? 8388608.0f : 8388607.0f));
				}>();
			case 32:
				return read<int32, [](int32 x) { return (static_cast<float>(Native<Order>(x)) / 2147483648.0f); }>();
			}

			return{};
		}

		template <std::endian Order>
		[[nodiscard]]
		Wave readFloat(const uint16 bits) const
		{
			if (bits == 32)
			{
				if ((Order == std::endian::native) && (channels == 2))
				{
					Wave wave{ numFrames, Arg::sampleRate = sampleRate };
					if (not reader.readFully(wave.data(), static_cast<int64>(numFrames * sizeof(StereoSampleFloat32))))
					{
						LOG_FAIL("Incomplete PCM sample data");
						return{};
					}

					return wave;
				}

				return read<uint32, [](uint32 x) { return std::bit_cast<float>(Native<Order>(x)); }>();
			}

			return read<uint64, [](uint64 x) { return static_cast<float>(std::bit_cast<double>(Native<Order>(x))); }>();
		}

	private:

		template <std::endian Order, class Int>
		[[nodiscard]]
		static constexpr Int Native(const Int value) noexcept
		{
			return ((Order == std::endian::native) ? value : std::byteswap(value));
		}

		template <class Sample, auto Convert>
		[[nodiscard]]
		Wave read() const
		{
			constexpr size_t BufferFrameCount = 4096;
			Wave wave{ numFrames, Arg::sampleRate = sampleRate };
			auto buffer = std::make_unique_for_overwrite<Sample[]>(Min(numFrames, BufferFrameCount) * channels);

			for (size_t offset = 0; offset < numFrames;)
			{
				const size_t frames = Min((numFrames - offset), BufferFrameCount);
				if (not reader.readFully(buffer.get(), static_cast<int64>(frames * channels * sizeof(Sample))))
				{
					LOG_FAIL("Incomplete PCM sample data");
					return{};
				}

				StereoSampleFloat32* const dst = (wave.data() + offset);
				if (channels == 1)
				{
					for (size_t i = 0; i < frames; ++i)
					{
						dst[i].set(Convert(buffer[i]));
					}
				}
				else
				{
					for (size_t i = 0; i < frames; ++i)
					{
						dst[i].set(Convert(buffer[i * 2]), Convert(buffer[i * 2 + 1]));
					}
				}

				offset += frames;
			}

			return wave;
		}
	};
}
