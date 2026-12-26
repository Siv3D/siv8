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

# include <bit>
# include <cstring>
# include <Siv3D/AudioFormat/AIFFEncoder.hpp>
# include <Siv3D/FileSystem/AtomicFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include "../ClampSample.hpp"

namespace s3d
{
	namespace
	{
		static constexpr size_t HeaderSize = 54;

		struct PCMFormat
		{
			uint16 bits;
			uint16 channels;
		};

		[[nodiscard]]
		static constexpr PCMFormat GetPCMFormat(const AIFFSaveFormat format) noexcept
		{
			switch (format)
			{
			case AIFFSaveFormat::PCM8Mono:
				return{ 8, 1 };
			case AIFFSaveFormat::PCM8Stereo:
				return{ 8, 2 };
			case AIFFSaveFormat::PCM16Mono:
				return{ 16, 1 };
			case AIFFSaveFormat::PCM16Stereo:
				return{ 16, 2 };
			case AIFFSaveFormat::PCM24Mono:
				return{ 24, 1 };
			case AIFFSaveFormat::PCM24Stereo:
				return{ 24, 2 };
			case AIFFSaveFormat::PCM32Mono:
				return{ 32, 1 };
			case AIFFSaveFormat::PCM32Stereo:
				return{ 32, 2 };
			default:
				return{};
			}
		}

		[[nodiscard]]
		static constexpr size_t GetFileSize(const size_t frames, const PCMFormat pcm) noexcept
		{
			// FORM のサイズは先頭の 8 バイトを除き、SSND の末尾のパディングを含む。
			constexpr size_t MaxDataSize = ((UINT32_MAX - (HeaderSize - 8)) & ~size_t{ 1 });
			const size_t stride = (pcm.channels * (pcm.bits / 8));
			if ((frames == 0) || (stride == 0) || ((MaxDataSize / stride) < frames))
			{
				return 0;
			}

			const size_t dataSize = (frames * stride);
			return (HeaderSize + dataSize + (dataSize & 1u));
		}

		static_assert(GetFileSize(UINT32_MAX - 47, { 8, 1 }) == (size_t{ UINT32_MAX } + 7));
		static_assert(GetFileSize(UINT32_MAX - 46, { 8, 1 }) == 0);
		static_assert(GetFileSize(SIZE_MAX, { 32, 2 }) == 0);

		template <class UInt>
		static void WriteBE(uint8* dst, const UInt value) noexcept
		{
			const UInt be = ((std::endian::native == std::endian::big) ? value : std::byteswap(value));
			std::memcpy(dst, &be, sizeof(be));
		}

		static bool WriteHeader(IWriter& writer, const Wave& wave, const PCMFormat pcm, const size_t fileSize, const uint32 dataSize)
		{
			uint8 header[HeaderSize]{};
			std::memcpy(header, "FORM", 4);
			WriteBE(header + 4, static_cast<uint32>(fileSize - 8));
			std::memcpy(header + 8, "AIFFCOMM", 8);
			WriteBE(header + 16, uint32{ 18 });
			WriteBE(header + 20, pcm.channels);
			WriteBE(header + 22, static_cast<uint32>(wave.samples()));
			WriteBE(header + 26, pcm.bits);

			// 80 ビット拡張精度。整数 Hz の最上位ビットを仮数の明示的な整数ビットに合わせる。
			const uint32 rate = wave.sampleRate();
			const int32 exponent = (std::bit_width(rate) - 1);
			WriteBE(header + 28, static_cast<uint16>(16383 + exponent));
			WriteBE(header + 30, (static_cast<uint64>(rate) << (63 - exponent)));

			// SSND のサイズに offset と blockSize の各 4 バイトを含め、パディングは含めない。
			std::memcpy(header + 38, "SSND", 4);
			WriteBE(header + 42, (dataSize + 8u));
			return (writer.write(header, HeaderSize) == HeaderSize);
		}

		template <uint16 Bits>
		static constexpr void WriteSample(uint8* dst, const float sample) noexcept
		{
			// 正負それぞれの最大振幅に合わせる。24 / 32 ビットでも丸める前の積を保持する。
			constexpr double Scale = (uint32{ 1 } << (Bits - 1));
			const double x = detail::ClampSample(sample);
			const int32 pcm = static_cast<int32>((x < 0) ? (x * Scale - 0.5) : (x * (Scale - 1) + 0.5));
			for (size_t i = 0; i < (Bits / 8); ++i)
			{
				dst[i] = static_cast<uint8>(static_cast<uint32>(pcm) >> (Bits - (i + 1) * 8));
			}
		}

		template <uint16 Bits>
		[[nodiscard]]
		static bool WriteFrames(const Wave& wave, IWriter& writer, const uint16 channels)
		{
			constexpr size_t SampleBytes = (Bits / 8);
			constexpr size_t BufferFrameCount = 4096;
			const size_t stride = (channels * SampleBytes);
			auto buffer = std::make_unique_for_overwrite<uint8[]>(Min(wave.samples(), BufferFrameCount) * stride);

			for (size_t offset = 0; offset < wave.samples();)
			{
				const size_t count = Min((wave.samples() - offset), BufferFrameCount);
				const StereoSampleFloat32* const src = (wave.data() + offset);
				if (channels == 1)
				{
					for (size_t i = 0; i < count; ++i)
					{
						WriteSample<Bits>((buffer.get() + i * SampleBytes), src[i].toMono());
					}
				}
				else
				{
					for (size_t i = 0; i < count; ++i)
					{
						uint8* const dst = (buffer.get() + i * 2 * SampleBytes);
						WriteSample<Bits>(dst, src[i].left);
						WriteSample<Bits>((dst + SampleBytes), src[i].right);
					}
				}

				const int64 bytes = static_cast<int64>(count * stride);
				if (writer.write(buffer.get(), bytes) != bytes)
				{
					return false;
				}

				offset += count;
			}

			return true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView AIFFEncoder::name() const noexcept
	{
		return U"AIFF"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat AIFFEncoder::audioFormat() const noexcept
	{
		return AudioFormat::AIFF;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> AIFFEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 2> Extensions = { U"aif", U"aiff" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool AIFFEncoder::save(const Wave& wave, const FilePathView path) const
	{
		return save(wave, path, AIFFSaveFormat::Default);
	}

	bool AIFFEncoder::save(const Wave& wave, const FilePathView path, const AIFFSaveFormat format) const
	{
		if (GetFileSize(wave.samples(), GetPCMFormat(format)) == 0)
		{
			return false;
		}

		detail::AtomicFileWriter writer;
		return (writer.open(path, true) && encode(wave, writer, format) && writer.commit());
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool AIFFEncoder::encode(const Wave& wave, IWriter& writer) const
	{
		return encode(wave, writer, AIFFSaveFormat::Default);
	}

	bool AIFFEncoder::encode(const Wave& wave, IWriter& writer, const AIFFSaveFormat format) const
	{
		const PCMFormat pcm = GetPCMFormat(format);
		const size_t fileSize = GetFileSize(wave.samples(), pcm);
		if ((fileSize == 0) || (not writer.isOpen()))
		{
			return false;
		}

		const uint32 dataSize = static_cast<uint32>(wave.samples() * pcm.channels * (pcm.bits / 8));
		if (not WriteHeader(writer, wave, pcm, fileSize, dataSize))
		{
			return false;
		}

		bool written = false;
		switch (pcm.bits)
		{
		case 8:
			written = WriteFrames<8>(wave, writer, pcm.channels);
			break;
		case 16:
			written = WriteFrames<16>(wave, writer, pcm.channels);
			break;
		case 24:
			written = WriteFrames<24>(wave, writer, pcm.channels);
			break;
		case 32:
			written = WriteFrames<32>(wave, writer, pcm.channels);
			break;
		}

		return (written && (((dataSize & 1u) == 0) || writer.write(uint8{ 0 })));
	}

	Blob AIFFEncoder::encode(const Wave& wave) const
	{
		return encode(wave, AIFFSaveFormat::Default);
	}

	Blob AIFFEncoder::encode(const Wave& wave, const AIFFSaveFormat format) const
	{
		const size_t fileSize = GetFileSize(wave.samples(), GetPCMFormat(format));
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
