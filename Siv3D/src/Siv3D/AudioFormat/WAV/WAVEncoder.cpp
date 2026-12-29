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

# include <Siv3D/AudioFormat/WAVEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/EngineLog.hpp>
# include <array>
# include <bit>
# include "../ClampSample.hpp"
# include "WAVFormat.hpp"

namespace s3d
{
	namespace
	{
		static_assert(std::endian::native == std::endian::little);
		static_assert(sizeof(StereoSampleFloat32) == 8);

		static constexpr size_t WAVHeaderSize = (sizeof(RIFFHeader) + sizeof(ChunkHeader) * 2 + sizeof(FormatHeader));

		using detail::ClampSample;

		[[nodiscard]]
		static constexpr uint8 Float32ToPCMUint8(const float value) noexcept
		{
			const float scaled = ((ClampSample(value) * 128.0f) + 128.5f);
			return static_cast<uint8>(Min(scaled, 255.0f));
		}

		[[nodiscard]]
		static constexpr int16 Float32ToPCMInt16(const float value) noexcept
		{
			return StereoSampleFloat32::Float32ToInt16(ClampSample(value));
		}

		[[nodiscard]]
		static constexpr PCMInt24 Float32ToPCMInt24(const float value) noexcept
		{
			const float x = ClampSample(value);
			const int32 sample = static_cast<int32>(x * ((x < 0.0f) ? 8388608.0f : 8388607.0f));
			const uint32 u = static_cast<uint32>(sample);
			return{ { static_cast<uint8>(u & 0xFF), static_cast<uint8>((u >> 8) & 0xFF), static_cast<uint8>((u >> 16) & 0xFF) } };
		}

		[[nodiscard]]
		static constexpr int32 Float32ToPCMInt32(const float value) noexcept
		{
			const float x = ClampSample(value);
			if (x < 0.0f)
			{
				return static_cast<int32>(x * 2147483648.0);
			}
			else
			{
				return static_cast<int32>(x * 2147483647.0);
			}
		}

		template <class Convert>
		[[nodiscard]]
		static bool WriteFrames(const Wave& wave, IWriter& writer, Convert convert)
		{
			using Frame = decltype(convert(wave.front()));
			constexpr size_t BufferFrameCount = 4096;
			auto buffer = std::make_unique_for_overwrite<Frame[]>(Min(wave.samples(), BufferFrameCount));

			for (size_t offset = 0; offset < wave.samples();)
			{
				const size_t frames = Min((wave.samples() - offset), BufferFrameCount);
				const StereoSampleFloat32* const src = (wave.data() + offset);
				for (size_t i = 0; i < frames; ++i)
				{
					buffer[i] = convert(src[i]);
				}

				const int64 bytes = static_cast<int64>(frames * sizeof(Frame));
				if (writer.write(buffer.get(), bytes) != bytes)
				{
					return false;
				}

				offset += frames;
			}

			return true;
		}

		template <auto Convert>
		[[nodiscard]]
		static bool WritePCM(const Wave& wave, IWriter& writer, const uint16 channels)
		{
			if (channels == 1)
			{
				return WriteFrames(wave, writer, [](const StereoSampleFloat32& frame) { return Convert(frame.toMono()); });
			}

			return WriteFrames(wave, writer, [](const StereoSampleFloat32& frame)
			{
				return std::array{ Convert(frame.left), Convert(frame.right) };
			});
		}

		[[nodiscard]]
		static constexpr uint32 GetBitsPerSample(const WAVSaveFormat format) noexcept
		{
			switch (format)
			{
			case WAVSaveFormat::PCM8Mono:
			case WAVSaveFormat::PCM8Stereo:
				return 8;

			case WAVSaveFormat::PCM16Mono:
			case WAVSaveFormat::PCM16Stereo:
				return 16;

			case WAVSaveFormat::PCM24Mono:
			case WAVSaveFormat::PCM24Stereo:
				return 24;

			case WAVSaveFormat::PCM32Mono:
			case WAVSaveFormat::PCM32Stereo:
			case WAVSaveFormat::Float32Mono:
			case WAVSaveFormat::Float32Stereo:
				return 32;

			default:
				return 0;
			}
		}

		[[nodiscard]]
		static constexpr uint16 GetChannels(const WAVSaveFormat format) noexcept
		{
			switch (format)
			{
			case WAVSaveFormat::PCM8Mono:
			case WAVSaveFormat::PCM16Mono:
			case WAVSaveFormat::PCM24Mono:
			case WAVSaveFormat::PCM32Mono:
			case WAVSaveFormat::Float32Mono:
				return 1;
			default:
				return 2;
			}
		}

		[[nodiscard]]
		static constexpr uint16 GetBlockAlign(const WAVSaveFormat format) noexcept
		{
			return static_cast<uint16>(GetChannels(format) * (GetBitsPerSample(format) / 8));
		}

		[[nodiscard]]
		static constexpr size_t GetFileSize(const size_t frames, const WAVSaveFormat format) noexcept
		{
			// RIFF のサイズには先頭の 8 バイトを含めず、data チャンクの末尾のパディングを含める。
			constexpr size_t MaxDataSize = ((UINT32_MAX - (WAVHeaderSize - 8)) & ~size_t{ 1 });
			const uint16 blockAlign = GetBlockAlign(format);
			if ((frames == 0) || (blockAlign == 0) || ((MaxDataSize / blockAlign) < frames))
			{
				return 0;
			}

			const size_t dataSize = (frames * blockAlign);
			return (WAVHeaderSize + dataSize + (dataSize & 1u));
		}

		static_assert(GetFileSize(UINT32_MAX - 37, WAVSaveFormat::PCM8Mono) == (size_t{ UINT32_MAX } + 7));
		static_assert(GetFileSize(UINT32_MAX - 36, WAVSaveFormat::PCM8Mono) == 0);
		static_assert(GetFileSize(SIZE_MAX, WAVSaveFormat::Float32Stereo) == 0);

		[[nodiscard]]
		static constexpr uint16 GetFormatID(const WAVSaveFormat format) noexcept
		{
			return (((format == WAVSaveFormat::Float32Mono) || (format == WAVSaveFormat::Float32Stereo))
				? WAVE_FORMAT_IEEE_FLOAT : WAVE_FORMAT_PCM);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView WAVEncoder::name() const noexcept
	{
		return U"WAV"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat WAVEncoder::audioFormat() const noexcept
	{
		return AudioFormat::WAV;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> WAVEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"wav" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool WAVEncoder::save(const Wave& wave, const FilePathView path) const
	{
		return save(wave, path, WAVSaveFormat::Default);
	}

	bool WAVEncoder::save(const Wave& wave, const FilePathView path, const WAVSaveFormat format) const
	{
		if (GetFileSize(wave.samples(), format) == 0)
		{
			LOG_FAIL("❌ WAVEncoder::save(): Invalid WAV size or format");
			return false;
		}

		BinaryFileWriter writer{ path };
		if (not writer)
		{
			LOG_FAIL(fmt::format("❌ WAVEncoder::save(): Failed to open the file: {}", path.toUTF8()));
			return false;
		}

		const bool encoded = encode(wave, writer, format);
		const bool closed = writer.close();
		return (encoded && closed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool WAVEncoder::encode(const Wave& wave, IWriter& writer) const
	{
		return encode(wave, writer, WAVSaveFormat::Default);
	}

	bool WAVEncoder::encode(const Wave& wave, IWriter& writer, const WAVSaveFormat format) const
	{
		const size_t fileSize = GetFileSize(wave.samples(), format);
		if ((fileSize == 0) || (not writer.isOpen()))
		{
			return false;
		}

		const uint16 channels = GetChannels(format);
		const uint16 bitsPerSample = static_cast<uint16>(GetBitsPerSample(format));
		const uint16 blockAlign = GetBlockAlign(format);
		const uint32 bytePerSec = (wave.sampleRate() * blockAlign);
		const uint32 dataChunkSize = static_cast<uint32>(wave.samples() * blockAlign);
		const uint32 riffFileSize = static_cast<uint32>(fileSize - 8);

		const RIFFHeader riffHeader
		{
			.riff = { 'R', 'I', 'F', 'F' },
			.fileSize = riffFileSize,
			.type = { 'W', 'A', 'V', 'E' },
		};

		const ChunkHeader fmtChunkHeader
		{
			.chunkID = { 'f', 'm', 't', ' ' },
			.chunkSize = sizeof(FormatHeader),
		};

		const FormatHeader formatHeader
		{
			.formatID = GetFormatID(format),
			.channels = channels,
			.sampleRate = wave.sampleRate(),
			.bytePerSec = bytePerSec,
			.blockAlign = blockAlign,
			.bitsPerSample = bitsPerSample,
		};

		const ChunkHeader dataChunkHeader
		{
			.chunkID = { 'd', 'a', 't', 'a' },
			.chunkSize = dataChunkSize,
		};

		if ((not writer.write(riffHeader))
			|| (not writer.write(fmtChunkHeader))
			|| (not writer.write(formatHeader))
			|| (not writer.write(dataChunkHeader)))
		{
			return false;
		}

		bool written = false;
		switch (format)
		{
		case WAVSaveFormat::PCM8Mono:
		case WAVSaveFormat::PCM8Stereo:
			written = WritePCM<Float32ToPCMUint8>(wave, writer, channels);
			break;
		case WAVSaveFormat::PCM16Mono:
		case WAVSaveFormat::PCM16Stereo:
			written = WritePCM<Float32ToPCMInt16>(wave, writer, channels);
			break;
		case WAVSaveFormat::PCM24Mono:
		case WAVSaveFormat::PCM24Stereo:
			written = WritePCM<Float32ToPCMInt24>(wave, writer, channels);
			break;
		case WAVSaveFormat::PCM32Mono:
		case WAVSaveFormat::PCM32Stereo:
			written = WritePCM<Float32ToPCMInt32>(wave, writer, channels);
			break;
		case WAVSaveFormat::Float32Mono:
			// 左右の和が float の範囲を超えても平均を保持する。
			return WriteFrames(wave, writer, [](const StereoSampleFloat32& frame)
			{
				return static_cast<float>((static_cast<double>(frame.left) + frame.right) * 0.5);
			});
		case WAVSaveFormat::Float32Stereo:
			return (writer.write(wave.data(), dataChunkSize) == dataChunkSize);
		default:
			return false;
		}

		return (written && (((dataChunkSize & 1u) == 0) || writer.write(uint8{ 0 })));
	}

	Blob WAVEncoder::encode(const Wave& wave) const
	{
		return encode(wave, WAVSaveFormat::Default);
	}

	Blob WAVEncoder::encode(const Wave& wave, const WAVSaveFormat format) const
	{
		const size_t fileSize = GetFileSize(wave.samples(), format);
		if (fileSize == 0)
		{
			return{};
		}

		MemoryWriter writer{ Arg::reserve = fileSize };
		if (not encode(wave, writer, format))
		{
			return{};
		}

		return writer.extractBlob();
	}
}
