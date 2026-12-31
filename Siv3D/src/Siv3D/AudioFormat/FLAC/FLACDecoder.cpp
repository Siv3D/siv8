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

# include "FLACReader.hpp"
# include <algorithm>
# include <cstring>
# include <Siv3D/AudioFormat/FLACDecoder.hpp>
# include "../AudioLoopTags.hpp"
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
			detail::AudioReaderCursor cursor;
			std::span<const uint8> header;
			StreamInfo info;
			Wave wave;
			uint64 firstFrame = 0;
			bool failed = false;
			std::unique_ptr<FLAC__StreamDecoder, decltype(&::FLAC__stream_decoder_delete)> decoder{
				::FLAC__stream_decoder_new(), ::FLAC__stream_decoder_delete };

			[[nodiscard]]
			bool readToEnd()
			{
				return (::FLAC__stream_decoder_process_until_end_of_stream(decoder.get())
					&& (::FLAC__stream_decoder_get_state(decoder.get()) == FLAC__STREAM_DECODER_END_OF_STREAM)
					&& (not failed) && ((not info.frames) || ((firstFrame + wave.size()) == info.frames)));
			}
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
			input.failed = true;
			return FLAC__STREAM_DECODER_READ_STATUS_ABORT;
		}

		static FLAC__StreamDecoderSeekStatus Seek(const FLAC__StreamDecoder*, const FLAC__uint64 offset, void* data) noexcept
		{
			auto& input = *static_cast<FLACInput*>(data);
			try
			{
				if ((offset <= static_cast<uint64>(input.cursor.size())) && input.cursor.setPos(static_cast<int64>(offset)))
				{
					return FLAC__STREAM_DECODER_SEEK_STATUS_OK;
				}
			}
			catch (...)
			{
				// 失敗後は入力位置を保証できない。
			}
			input.failed = true;
			return FLAC__STREAM_DECODER_SEEK_STATUS_ERROR;
		}

		static FLAC__StreamDecoderTellStatus Tell(const FLAC__StreamDecoder*, FLAC__uint64* offset, void* data) noexcept
		{
			*offset = static_cast<FLACInput*>(data)->cursor.pos();
			return FLAC__STREAM_DECODER_TELL_STATUS_OK;
		}

		static FLAC__StreamDecoderLengthStatus Length(const FLAC__StreamDecoder*, FLAC__uint64* size, void* data) noexcept
		{
			*size = static_cast<FLACInput*>(data)->cursor.size();
			return FLAC__STREAM_DECODER_LENGTH_STATUS_OK;
		}

		static FLAC__bool AtEnd(const FLAC__StreamDecoder*, void* data) noexcept
		{
			const auto& cursor = static_cast<FLACInput*>(data)->cursor;
			return (cursor.pos() == cursor.size());
		}

		static FLAC__StreamDecoderWriteStatus Write(const FLAC__StreamDecoder*, const FLAC__Frame* frame,
			const FLAC__int32* const samples[], void* data) noexcept
		{
			auto& input = *static_cast<FLACInput*>(data);
			const auto& info = input.info;
			const auto& header = frame->header;
			const size_t offset = input.wave.size();
			const uint64 position = (input.firstFrame + offset);
			const size_t count = header.blocksize;
			if (input.failed || (header.channels != info.channels) || (header.sample_rate != info.sampleRate)
				|| (header.bits_per_sample != info.bits) || (header.number.sample_number != position)
				|| (info.frames && (info.frames < (position + count))))
			{
				input.failed = true;
				return FLAC__STREAM_DECODER_WRITE_STATUS_ABORT;
			}

			try
			{
				input.wave.resize(offset + count);
			}
			catch (...)
			{
				input.failed = true;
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
			// libFLAC が破損箇所を飛ばして再同期しても原音位置を保証できないため、エラーを記録しておく。
			static_cast<FLACInput*>(data)->failed = true;
		}
	}

	// libFLAC に渡すコールバックの参照先をリーダーのムーブ後も維持する。
	struct detail::FLACReader::Decoder
	{
		std::unique_ptr<IReader> reader;
		FLACInput input;
		uint64 position = 0;

		Decoder(std::unique_ptr<IReader> source, const AudioReaderCursor& cursor, const StreamInfo& info)
			: reader{ std::move(source) }
			, input{ cursor, {}, info, Wave{ Arg::sampleRate = info.sampleRate } } {}

		// 一括復号と同じ書き込み先を 1 ブロック分ずつ使い回す。
		[[nodiscard]]
		bool readBlock(const uint64 first)
		{
			input.wave.clear();
			input.firstFrame = first;
			do
			{
				// 先頭では音声より先にメタデータのブロックを処理する。
				if ((not ::FLAC__stream_decoder_process_single(input.decoder.get())) || input.failed
					|| (::FLAC__stream_decoder_get_state(input.decoder.get()) == FLAC__STREAM_DECODER_END_OF_STREAM))
				{
					return false;
				}
			} while (input.wave.isEmpty());
			return true;
		}
	};

	detail::FLACReader::FLACReader(std::unique_ptr<Decoder> decoder) noexcept
		: m_decoder{ std::move(decoder) } {}

	detail::FLACReader::FLACReader(FLACReader&&) noexcept = default;
	detail::FLACReader& detail::FLACReader::operator =(FLACReader&&) noexcept = default;
	detail::FLACReader::~FLACReader() = default;

	Optional<detail::FLACReader> detail::FLACReader::Open(std::unique_ptr<IReader> reader)
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return none;
		}

		AudioReaderCursor cursor{ *reader };
		Header header;
		const auto info = ReadStreamInfo(cursor, header);
		if ((not info) || (not info->frames) || (not cursor.setPos(0)))
		{
			return none;
		}

		auto decoder = std::make_unique<Decoder>(std::move(reader), cursor, *info);
		auto& input = decoder->input;
		if ((not input.decoder)
			|| (::FLAC__stream_decoder_init_stream(input.decoder.get(), Read, Seek, Tell, Length, AtEnd, Write, nullptr, OnError, &input)
				!= FLAC__STREAM_DECODER_INIT_STATUS_OK))
		{
			return none;
		}
		return FLACReader{ std::move(decoder) };
	}

	AudioInfo detail::FLACReader::info() const noexcept
	{
		const auto& info = m_decoder->input.info;
		return{ AudioFormat::FLAC, info.channels, info.sampleRate, info.frames };
	}

	uint64 detail::FLACReader::positionFrames() const noexcept
	{
		return m_decoder->position;
	}

	bool detail::FLACReader::seekFrame(const uint64 frame)
	{
		auto& input = m_decoder->input;
		if (input.failed || (input.info.frames < frame))
		{
			return false;
		}

		// 末尾の次や保持中のブロックへの移動は入力を読み直さずに済む。
		if ((frame != input.info.frames) && ((frame < input.firstFrame) || ((input.firstFrame + input.wave.size()) < frame)))
		{
			// seek_absolute の中で指定位置からの部分ブロックが届くことがある。
			input.wave.clear();
			input.firstFrame = frame;
			if ((not ::FLAC__stream_decoder_seek_absolute(input.decoder.get(), frame)) || input.failed)
			{
				input.failed = true;
				return false;
			}
		}

		m_decoder->position = frame;
		return true;
	}

	detail::AudioReadResult detail::FLACReader::readFrames(const std::span<StereoSampleFloat32> dst)
	{
		auto& input = m_decoder->input;
		if (input.failed)
		{
			return{ 0, AudioReadStatus::Error };
		}

		uint64 position = m_decoder->position;
		const size_t count = Min(dst.size(), static_cast<size_t>(input.info.frames - position));
		for (size_t written = 0; written < count;)
		{
			if ((position == (input.firstFrame + input.wave.size())) && (not m_decoder->readBlock(position)))
			{
				input.failed = true;
				return{ 0, AudioReadStatus::Error };
			}

			const size_t offset = static_cast<size_t>(position - input.firstFrame);
			const size_t frames = Min((count - written), (input.wave.size() - offset));
			std::copy_n(input.wave.data() + offset, frames, dst.data() + written);
			written += frames;
			position += frames;
		}

		// 宣言された末尾がブロック境界に一致する場合も、余分な音声や破損を見逃さない。
		const bool end = (position == input.info.frames);
		if (end && count && (not input.readToEnd()))
		{
			input.failed = true;
			return{ 0, AudioReadStatus::Error };
		}
		m_decoder->position = position;
		return{ count, (end ? AudioReadStatus::End : AudioReadStatus::Data) };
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
	//	getLoopInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioLoopInfo> FLACDecoder::getLoopInfo(const IReader& reader, FilePathView) const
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

		// 画像などは本体を読まずに飛ばす。コメントブロックは 1 個だけ許可する。
		Optional<AudioLoopInfo> loop;
		bool last = (header[4] & 0x80);
		while (not last)
		{
			uint8 block[FLAC__STREAM_METADATA_HEADER_LENGTH];
			if (not cursor.readFully(block, sizeof(block)))
			{
				return none;
			}
			last = (block[0] & 0x80);
			const uint8 type = (block[0] & 0x7F);
			const uint32 size = ((uint32{ block[1] } << 16) | (uint32{ block[2] } << 8) | block[3]);
			if ((type == FLAC__METADATA_TYPE_STREAMINFO) || (type == 127) || ((cursor.size() - cursor.pos()) < size))
			{
				return none;
			}
			if (type != FLAC__METADATA_TYPE_VORBIS_COMMENT)
			{
				if (not cursor.setPos(cursor.pos() + size))
				{
					return none;
				}
				continue;
			}

			if (loop || (size < 8))
			{
				return none;
			}
			const auto data = std::make_unique_for_overwrite<uint8[]>(size);
			std::span<const uint8> bytes{ data.get(), size };
			detail::AudioLoopTags tags;
			if ((not cursor.readFully(data.get(), size)) || (not detail::ReadVorbisComments(bytes, &tags)) || (not bytes.empty()))
			{
				return none;
			}

			loop = tags.loop();
			if ((not loop) || (info->frames && (info->frames < loop->end)))
			{
				return none;
			}
		}
		return loop;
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
		auto* const decoder = input.decoder.get();
		// MD5 の検証には全フレームを先頭から順に復号する必要があるため、一括復号でのみ有効にする。
		if ((not decoder) || (not ::FLAC__stream_decoder_set_md5_checking(decoder, true))
			|| (::FLAC__stream_decoder_init_stream(decoder, Read, nullptr, nullptr, nullptr, nullptr, Write, nullptr, OnError, &input)
				!= FLAC__STREAM_DECODER_INIT_STATUS_OK))
		{
			return{};
		}

		// 総フレーム数は最大 36 ビット。ヘッダの申告だけで巨大な領域を確保しない。
		constexpr uint64 MaxReserveFrames = (8 * 1024 * 1024);
		input.wave.reserve(Min(info->frames, static_cast<uint64>(cursor.size()), MaxReserveFrames));
		const bool decoded = input.readToEnd();
		const bool verified = ::FLAC__stream_decoder_finish(decoder);
		if ((not decoded) || (not verified))
		{
			return{};
		}

		return std::move(input.wave);
	}
}
