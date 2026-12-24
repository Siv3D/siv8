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

# include <Siv3D/AudioFormat/FLACEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/ScopeExit.hpp>
# include "../ClampSample.hpp"
# define FLAC__NO_DLL
# include <FLAC/stream_encoder.h>

namespace s3d
{
	namespace
	{
		struct PCMFormat
		{
			uint32 bits;
			uint32 channels;
		};

		[[nodiscard]]
		static constexpr PCMFormat GetPCMFormat(const FLACSaveFormat format) noexcept
		{
			switch (format)
			{
			case FLACSaveFormat::PCM16Mono:
				return{ 16, 1 };
			case FLACSaveFormat::PCM16Stereo:
				return{ 16, 2 };
			case FLACSaveFormat::PCM24Mono:
				return{ 24, 1 };
			case FLACSaveFormat::PCM24Stereo:
				return{ 24, 2 };
			default:
				return{};
			}
		}

		[[nodiscard]]
		static bool IsValidInput(const Wave& wave, const FLACSaveFormat format) noexcept
		{
			return (wave && (wave.samples() < (uint64{ 1 } << 36)) && (GetPCMFormat(format).bits != 0));
		}

		struct FLACOutput
		{
			IWriter& writer;
			int64 base;
			int64 pos = 0;
			int64 end = 0;
		};

		static FLAC__StreamEncoderWriteStatus Write(const FLAC__StreamEncoder*, const FLAC__byte* src, const size_t bytes,
			uint32, uint32, void* data) noexcept
		{
			auto& output = *static_cast<FLACOutput*>(data);
			const int64 count = static_cast<int64>(bytes);
			try
			{
				if ((count <= (INT64_MAX - output.base - output.pos)) && (output.writer.write(src, count) == count))
				{
					output.pos += count;
					output.end = Max(output.pos, output.end);
					return FLAC__STREAM_ENCODER_WRITE_STATUS_OK;
				}
			}
			catch (...)
			{
				// C のコールバックから例外を送出しない。
			}
			return FLAC__STREAM_ENCODER_WRITE_STATUS_FATAL_ERROR;
		}

		static FLAC__StreamEncoderSeekStatus Seek(const FLAC__StreamEncoder*, const FLAC__uint64 pos, void* data) noexcept
		{
			auto& output = *static_cast<FLACOutput*>(data);
			try
			{
				if ((pos <= static_cast<uint64>(output.end)) && output.writer.setPos(output.base + static_cast<int64>(pos)))
				{
					output.pos = static_cast<int64>(pos);
					return FLAC__STREAM_ENCODER_SEEK_STATUS_OK;
				}
			}
			catch (...)
			{
				// C のコールバックから例外を送出しない。
			}
			return FLAC__STREAM_ENCODER_SEEK_STATUS_ERROR;
		}

		static FLAC__StreamEncoderTellStatus Tell(const FLAC__StreamEncoder*, FLAC__uint64* pos, void* data) noexcept
		{
			*pos = static_cast<FLAC__uint64>(static_cast<FLACOutput*>(data)->pos);
			return FLAC__STREAM_ENCODER_TELL_STATUS_OK;
		}

		template <uint32 Bits>
		[[nodiscard]]
		static constexpr FLAC__int32 ToPCM(const float sample) noexcept
		{
			const float x = detail::ClampSample(sample);
			if constexpr (Bits == 16)
			{
				return StereoSampleInt16::Float32ToInt16(x);
			}
			else
			{
				// 24 ビットの整数値を往復できるよう、丸める前の積を double で計算する。
				return static_cast<int32>((x < 0.0f) ? (x * 8388608.0 - 0.5) : (x * 8388607.0 + 0.5));
			}
		}

		template <uint32 Bits>
		[[nodiscard]]
		static bool WriteFrames(FLAC__StreamEncoder* encoder, const Wave& wave, const uint32 channels)
		{
			constexpr size_t BufferFrameCount = 4096;
			auto buffer = std::make_unique_for_overwrite<FLAC__int32[]>(Min(wave.samples(), BufferFrameCount) * channels);
			for (size_t offset = 0; offset < wave.samples();)
			{
				const size_t count = Min((wave.samples() - offset), BufferFrameCount);
				const StereoSampleFloat32* const src = (wave.data() + offset);
				if (channels == 1)
				{
					for (size_t i = 0; i < count; ++i)
					{
						buffer[i] = ToPCM<Bits>(src[i].toMono());
					}
				}
				else
				{
					for (size_t i = 0; i < count; ++i)
					{
						buffer[i * 2] = ToPCM<Bits>(src[i].left);
						buffer[i * 2 + 1] = ToPCM<Bits>(src[i].right);
					}
				}

				if (not ::FLAC__stream_encoder_process_interleaved(encoder, buffer.get(), static_cast<uint32>(count)))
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

	StringView FLACEncoder::name() const noexcept
	{
		return U"FLAC"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat FLACEncoder::audioFormat() const noexcept
	{
		return AudioFormat::FLAC;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> FLACEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"flac" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool FLACEncoder::save(const Wave& wave, const FilePathView path) const
	{
		return save(wave, path, FLACSaveFormat::Default);
	}

	bool FLACEncoder::save(const Wave& wave, const FilePathView path, const FLACSaveFormat format) const
	{
		if (not IsValidInput(wave, format))
		{
			return false;
		}

		BinaryFileWriter writer{ path };
		const bool encoded = encode(wave, writer, format);
		const bool closed = writer.close();
		return (encoded && closed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool FLACEncoder::encode(const Wave& wave, IWriter& writer) const
	{
		return encode(wave, writer, FLACSaveFormat::Default);
	}

	bool FLACEncoder::encode(const Wave& wave, IWriter& writer, const FLACSaveFormat format) const
	{
		if ((not IsValidInput(wave, format)) || (not writer.isOpen()))
		{
			return false;
		}

		const PCMFormat pcm = GetPCMFormat(format);
		const int64 base = writer.getPos();
		const bool seekable = ((0 <= base) && writer.setPos(base));
		FLACOutput output{ writer, Max<int64>(0, base) };
		auto* encoder = ::FLAC__stream_encoder_new();
		if (not encoder)
		{
			return false;
		}
		const ScopeExit cleanup{ [&] { ::FLAC__stream_encoder_delete(encoder); } };

		if ((not ::FLAC__stream_encoder_set_channels(encoder, pcm.channels))
			|| (not ::FLAC__stream_encoder_set_bits_per_sample(encoder, pcm.bits))
			|| (not ::FLAC__stream_encoder_set_sample_rate(encoder, wave.sampleRate()))
			|| (not ::FLAC__stream_encoder_set_streamable_subset(encoder, ::FLAC__format_sample_rate_is_subset(wave.sampleRate())))
			|| (not ::FLAC__stream_encoder_set_total_samples_estimate(encoder, wave.samples()))
			|| (::FLAC__stream_encoder_init_stream(encoder, Write, (seekable ? Seek : nullptr), (seekable ? Tell : nullptr), nullptr, &output)
				!= FLAC__STREAM_ENCODER_INIT_STATUS_OK))
		{
			return false;
		}

		const bool written = ((pcm.bits == 16) ? WriteFrames<16>(encoder, wave, pcm.channels) : WriteFrames<24>(encoder, wave, pcm.channels));
		if ((not written) || (not ::FLAC__stream_encoder_finish(encoder)))
		{
			return false;
		}

		// STREAMINFO の更新で戻った書き込み位置を、今回書き出したデータの末尾に進める。
		return ((output.pos == output.end) || writer.setPos(base + output.end));
	}

	Blob FLACEncoder::encode(const Wave& wave) const
	{
		return encode(wave, FLACSaveFormat::Default);
	}

	Blob FLACEncoder::encode(const Wave& wave, const FLACSaveFormat format) const
	{
		MemoryWriter writer;
		if (not encode(wave, writer, format))
		{
			return{};
		}
		return writer.extractBlob();
	}
}
