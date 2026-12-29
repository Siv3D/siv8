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

# include <cstring>
# include <Siv3D/AudioFormat/FLACDecoder.hpp>
# include <Siv3D/ScopeExit.hpp>
# include "../AudioReaderCursor.hpp"
# define FLAC__NO_DLL
# include <FLAC/stream_decoder.h>

namespace s3d
{
	namespace
	{
		using Header = std::array<uint8, FLAC__STREAM_SYNC_LENGTH + FLAC__STREAM_METADATA_HEADER_LENGTH + FLAC__STREAM_METADATA_STREAMINFO_LENGTH>;

		struct StreamInfo
		{
			uint32 sampleRate;
			uint32 channels;
			uint32 bits;
			uint64 frames;
		};

		[[nodiscard]]
		static bool HasSignature(const uint8* bytes) noexcept
		{
			return (std::memcmp(bytes, "fLaC", 4) == 0);
		}

		// 音声情報の取得は STREAMINFO までで済ませ、後続の大きなカバー画像などを読み込まない。
		[[nodiscard]]
		static Optional<StreamInfo> ReadStreamInfo(detail::AudioReaderCursor& cursor, Header& header)
		{
			if ((not cursor.readFully(header.data(), header.size())) || (not HasSignature(header.data()))
				|| ((header[4] & 0x7F) != FLAC__METADATA_TYPE_STREAMINFO)
				|| header[5] || header[6] || (header[7] != FLAC__STREAM_METADATA_STREAMINFO_LENGTH))
			{
				return none;
			}

			const uint32 minBlock = ((static_cast<uint32>(header[8]) << 8) | header[9]);
			const uint32 maxBlock = ((static_cast<uint32>(header[10]) << 8) | header[11]);
			if ((minBlock < FLAC__MIN_BLOCK_SIZE) || (maxBlock < minBlock))
			{
				return none;
			}

			// STREAMINFO の連続する 20, 3, 5, 36 ビットをビッグエンディアンで読む。
			uint64 packed = 0;
			for (size_t i = 18; i < 26; ++i)
			{
				packed = ((packed << 8) | header[i]);
			}
			const uint32 rate = static_cast<uint32>(packed >> 44);
			const uint32 channels = (static_cast<uint32>((packed >> 41) & 7) + 1);
			const uint32 bits = (static_cast<uint32>((packed >> 36) & 31) + 1);
			if ((not InRange(rate, Wave::MinSampleRate, Wave::MaxSampleRate))
				|| (2 < channels) || (bits < FLAC__MIN_BITS_PER_SAMPLE))
			{
				return none;
			}

			return StreamInfo{ rate, channels, bits, (packed & ((uint64{ 1 } << 36) - 1)) };
		}

		struct FLACInput
		{
			detail::AudioReaderCursor& cursor;
			std::span<const uint8> header;
			StreamInfo info;
			Wave wave;
			bool failed = false;
		};

		static FLAC__StreamDecoderReadStatus Read(const FLAC__StreamDecoder*, FLAC__byte* dst, size_t* bytes, void* data) noexcept
		{
			auto& input = *static_cast<FLACInput*>(data);
			if (input.failed)
			{
				return FLAC__STREAM_DECODER_READ_STATUS_ABORT;
			}

			// 先に検査したヘッダを渡すことで、先読みやシークを必要としない。
			if (not input.header.empty())
			{
				*bytes = Min(*bytes, input.header.size());
				std::memcpy(dst, input.header.data(), *bytes);
				input.header = input.header.subspan(*bytes);
				return FLAC__STREAM_DECODER_READ_STATUS_CONTINUE;
			}

			auto& cursor = input.cursor;
			*bytes = Min(*bytes, static_cast<size_t>(cursor.size() - cursor.pos()));
			if (*bytes == 0)
			{
				return FLAC__STREAM_DECODER_READ_STATUS_END_OF_STREAM;
			}

			try
			{
				if (cursor.readFully(dst, static_cast<int64>(*bytes)))
				{
					return FLAC__STREAM_DECODER_READ_STATUS_CONTINUE;
				}
			}
			catch (...)
			{
				// C のコールバックから例外を送出しない。
			}
			return FLAC__STREAM_DECODER_READ_STATUS_ABORT;
		}

		static FLAC__StreamDecoderWriteStatus Write(const FLAC__StreamDecoder*, const FLAC__Frame* frame,
			const FLAC__int32* const samples[], void* data) noexcept
		{
			auto& input = *static_cast<FLACInput*>(data);
			const auto& info = input.info;
			const auto& header = frame->header;
			const size_t offset = input.wave.size();
			const size_t count = header.blocksize;
			if (input.failed || (header.channels != info.channels) || (header.sample_rate != info.sampleRate)
				|| (header.bits_per_sample != info.bits) || (header.number.sample_number != offset)
				|| (info.frames && (info.frames < (offset + count))))
			{
				return FLAC__STREAM_DECODER_WRITE_STATUS_ABORT;
			}

			try
			{
				input.wave.resize(offset + count);
			}
			catch (...)
			{
				return FLAC__STREAM_DECODER_WRITE_STATUS_ABORT;
			}

			// WAV と同様に負の最小値と正の最大値をそれぞれ -1, +1 に対応させる。
			const uint32 scale = (uint32{ 1 } << (info.bits - 1));
			const auto convert = [scale](const int32 x) noexcept
			{
				return (static_cast<float>(x) / static_cast<float>((x < 0) ? scale : (scale - 1)));
			};

			StereoSampleFloat32* const dst = (input.wave.data() + offset);
			if (info.channels == 1)
			{
				for (size_t i = 0; i < count; ++i)
				{
					dst[i].set(convert(samples[0][i]));
				}
			}
			else
			{
				for (size_t i = 0; i < count; ++i)
				{
					dst[i].set(convert(samples[0][i]), convert(samples[1][i]));
				}
			}

			return FLAC__STREAM_DECODER_WRITE_STATUS_CONTINUE;
		}

		static void OnError(const FLAC__StreamDecoder*, FLAC__StreamDecoderErrorStatus, void* data) noexcept
		{
			static_cast<FLACInput*>(data)->failed = true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView FLACDecoder::name() const noexcept
	{
		return U"FLAC"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat FLACDecoder::audioFormat() const noexcept
	{
		return AudioFormat::FLAC;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool FLACDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		return HasSignature(bytes);
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> FLACDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"flac" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioInfo> FLACDecoder::getAudioInfo(const IReader& reader, FilePathView) const
	{
		if ((not reader) || (not reader.supportsLookahead()))
		{
			return none;
		}

		detail::AudioReaderCursor cursor{ reader };
		Header header;
		const auto info = ReadStreamInfo(cursor, header);
		if (not info)
		{
			return none;
		}

		AudioInfo result{ AudioFormat::FLAC, info->channels, info->sampleRate, none };
		if (info->frames)
		{
			result.frameCount = info->frames;
		}
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave FLACDecoder::decode(const FilePathView path) const
	{
		return IAudioDecoder::decode(path);
	}

	Wave FLACDecoder::decode(std::unique_ptr<IReader> reader, FilePathView) const
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return{};
		}

		detail::AudioReaderCursor cursor{ *reader };
		Header header;
		const auto info = ReadStreamInfo(cursor, header);
		if (not info)
		{
			return{};
		}

		FLACInput input{ cursor, header, *info, Wave{ Arg::sampleRate = info->sampleRate } };
		auto* decoder = ::FLAC__stream_decoder_new();
		if (not decoder)
		{
			return{};
		}
		const ScopeExit cleanup{ [&] { ::FLAC__stream_decoder_delete(decoder); } };

		if ((not ::FLAC__stream_decoder_set_md5_checking(decoder, true))
			|| (::FLAC__stream_decoder_init_stream(decoder, Read, nullptr, nullptr, nullptr, nullptr, Write, nullptr, OnError, &input)
				!= FLAC__STREAM_DECODER_INIT_STATUS_OK))
		{
			return{};
		}

		// 総フレーム数は最大 36 ビット。ヘッダの申告だけで巨大な領域を確保しない。
		constexpr uint64 MaxReserveFrames = (8 * 1024 * 1024);
		input.wave.reserve(Min(info->frames, static_cast<uint64>(cursor.size()), MaxReserveFrames));
		const bool decoded = (::FLAC__stream_decoder_process_until_end_of_stream(decoder)
			&& (::FLAC__stream_decoder_get_state(decoder) == FLAC__STREAM_DECODER_END_OF_STREAM));
		const bool verified = ::FLAC__stream_decoder_finish(decoder);
		if ((not decoded) || input.failed || (not verified) || (info->frames && (input.wave.size() != info->frames)))
		{
			return{};
		}

		return std::move(input.wave);
	}
}
