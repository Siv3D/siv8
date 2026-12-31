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

# include <Siv3D/AudioFormat/MP3Decoder.hpp>
# include <Siv3D/Utility.hpp>
# include "MP3Reader.hpp"
# include "../AudioReaderCursor.hpp"
# include "../AudioSeekCheckpoints.hpp"
# include "../MPEGHeader.hpp"
# include <algorithm>
# include <cstring>

#define DR_MP3_NO_STDIO
#define DR_MP3_IMPLEMENTATION
#include <ThirdParty/dr_mp3/dr_mp3.h>

namespace s3d
{
	namespace
	{
		static constexpr size_t InspectionLimit = (128 * 1024);

		// dr_mp3 は残り 16 KiB 未満で補充する。最終パケットとゼロ埋めが同じバッファに収まり、
		// 逐次復号でも終端の検査に長時間かからない範囲だけを許容する。
		static constexpr size_t MaxTrailingZeros = (8 * 1024);
		static_assert((1'441 + MaxTrailingZeros) < DRMP3_MIN_DATA_CHUNK_SIZE);

		[[nodiscard]]
		static size_t PacketBytes(const uint8* const p) noexcept
		{
			return static_cast<size_t>(drmp3_hdr_frame_bytes(p, 0) + drmp3_hdr_padding(p));
		}

		[[nodiscard]]
		static bool IsZeroPadding(const std::span<const uint8> bytes) noexcept
		{
			return std::ranges::all_of(bytes, [](const uint8 b) { return (b == 0); });
		}

		struct MP3Header
		{
			AudioInfo info;
			int64 start;
			int64 end;
			uint64 total;
			uint32 delay;
			uint32 padding;
		};

		// dr_mp3 は個別に引けない余白を無視するため、両端を合わせて音声が残ることを確認する。
		[[nodiscard]]
		static bool SetTrimmedFrameCount(AudioInfo& info, const uint64 total, const uint32 delay, const uint32 padding) noexcept
		{
			const uint64 trim = (static_cast<uint64>(delay) + padding);
			if (total <= trim)
			{
				return false;
			}
			info.frameCount = (total - trim);
			return true;
		}

		// drmp3_read_pcm_frames_f32() と同じ符号付き 16 ビットの正規化を使う。
		static void CopySamples(StereoSampleFloat32* const dst, const drmp3_int16* const src, const size_t frames, const uint32 channels) noexcept
		{
			constexpr float Scale = (1.0f / 32'768);
			if (channels == 1)
			{
				for (size_t i = 0; i < frames; ++i)
				{
					dst[i].set(src[i] * Scale);
				}
			}
			else
			{
				for (size_t i = 0; i < frames; ++i)
				{
					dst[i].set((src[i * 2] * Scale), (src[i * 2 + 1] * Scale));
				}
			}
		}

		class MP3StreamDecoder
		{
		public:

			explicit MP3StreamDecoder(detail::AudioReaderCursor& cursor, const size_t maxReadBytes = SIZE_MAX)
				: m_cursor{ cursor }
				, m_remaining{ maxReadBytes }
			{
				m_open = (drmp3_init(&m_mp3, OnRead, OnSeek, OnTell, nullptr, this, nullptr) != 0);
				// Xing / Info の読み取りで dr_mp3 が音声先頭へ戻した値を、先読み済みの位置に合わせる。
				// 末尾に ID3v1 などがあるときも、タグの手前で読み取りを止める。
				m_mp3.streamCursor = static_cast<uint64>(cursor.pos());
			}

			~MP3StreamDecoder()
			{
				if (m_open)
				{
					drmp3_uninit(&m_mp3);
				}
			}

			MP3StreamDecoder(const MP3StreamDecoder&) = delete;
			MP3StreamDecoder& operator =(const MP3StreamDecoder&) = delete;

			[[nodiscard]]
			Optional<AudioInfo> info() const
			{
				if ((not m_open) || m_failed)
				{
					return none;
				}

				AudioInfo result{ AudioFormat::MP3, m_mp3.channels, m_mp3.sampleRate, none };
				// 総数の記録がなければ、情報取得では全フレームを走査しない。
				if ((m_mp3.totalPCMFrameCount != DRMP3_UINT64_MAX)
					&& (not SetTrimmedFrameCount(result, m_mp3.totalPCMFrameCount, m_mp3.delayInPCMFrames, m_mp3.paddingInPCMFrames)))
				{
					return none;
				}

				return result;
			}

			[[nodiscard]]
			Optional<MP3Header> streamHeader() const
			{
				const auto source = info();
				if ((not source) || (m_mp3.streamLength > static_cast<uint64>(m_cursor.size()))
					|| (m_mp3.streamLength <= m_mp3.streamStartOffset))
				{
					return none;
				}

				// streamLength は末尾の ID3v1 / APEv2 を除いた音声の終端。APEv2 のサイズはフッターを含み、任意のヘッダーを除く。
				// この境界と Xing / Info のフレーム数の 64 ビット乗算は、同梱の dr_mp3 への修正に依存する。
				return MP3Header{ *source, static_cast<int64>(m_mp3.streamStartOffset), static_cast<int64>(m_mp3.streamLength),
					m_mp3.totalPCMFrameCount, m_mp3.delayInPCMFrames, m_mp3.paddingInPCMFrames };
			}

			[[nodiscard]]
			Wave readAll()
			{
				const auto source = info();
				if (not source)
				{
					return{};
				}

				Wave wave{ Arg::sampleRate = source->sampleRate };
				// 小さなファイルの不正な Xing ヘッダによる巨大な先行確保を避ける。
				constexpr uint64 MaxReserveFramesPerByte = 16;
				if (source->frameCount && ((*source->frameCount / MaxReserveFramesPerByte) <= static_cast<uint64>(m_cursor.size())))
				{
					wave.reserve(static_cast<size_t>(*source->frameCount));
				}

				constexpr size_t ChunkFrames = 4096;
				auto samples = std::make_unique_for_overwrite<drmp3_int16[]>(ChunkFrames * source->channels);
				for (;;)
				{
					const size_t frames = static_cast<size_t>(drmp3_read_pcm_frames_s16(&m_mp3, ChunkFrames, samples.get()));
					if (m_failed)
					{
						return{};
					}

					if (frames == 0)
					{
						break;
					}

					const size_t offset = wave.size();
					wave.resize(offset + frames);
					CopySamples((wave.data() + offset), samples.get(), frames, source->channels);
				}

				// 総数がない場合、dr_mp3 は先頭の遅延だけを取り除く。
				if ((not source->frameCount) && m_mp3.paddingInPCMFrames)
				{
					if (wave.size() < m_mp3.paddingInPCMFrames)
					{
						return{};
					}
					wave.resize(wave.size() - m_mp3.paddingInPCMFrames);
				}

				return wave;
			}

		private:

			detail::AudioReaderCursor& m_cursor;
			size_t m_remaining;
			drmp3 m_mp3{};
			bool m_open = false;
			bool m_failed = false;

			// dr_mp3 は最終パケットの後ろにデータが残ると次のヘッダを探し、正常な最終パケットも
			// 破棄する。初期化時の短い音源も含め、最後の補充時に完全なパケットの境界を確かめる。
			[[nodiscard]]
			size_t finishRead(const size_t count) noexcept
			{
				if ((not m_mp3.pData) || (static_cast<uint64>(m_cursor.pos()) != m_mp3.streamLength))
				{
					return count;
				}

				// 補充前に dr_mp3 が未使用分を先頭へ移動している。パケット内の 0 は切り詰めない。
				const size_t size = (m_mp3.dataSize + count);
				const auto* const data = m_mp3.pData;
				if ((not size) || data[size - 1])
				{
					return count;
				}
				size_t pos = 0;
				while (((size - pos) >= 4) && detail::IsMP3Frame(data + pos))
				{
					const size_t bytes = PacketBytes(data + pos);
					if ((size - pos) < bytes)
					{
						return count;
					}
					pos += bytes;
				}
				const size_t trailing = (size - pos);
				if ((not pos) || (not trailing) || (MaxTrailingZeros < trailing) || (not IsZeroPadding({ data + pos, trailing })))
				{
					return count;
				}

				// 前回分にまたがるゼロ埋めも除く。dr_mp3 が戻り値だけ進める読み取り位置に、
				// 読み飛ばしたバイト数を足して末尾タグの手前で止める。
				const size_t skipped = Min(count, trailing);
				m_mp3.dataSize -= (trailing - skipped);
				m_mp3.streamCursor += skipped;
				return (count - skipped);
			}

			[[nodiscard]]
			static size_t OnRead(void* userData, void* dst, const size_t bytes) noexcept
			{
				auto& self = *static_cast<MP3StreamDecoder*>(userData);
				auto& cursor = self.m_cursor;
				const size_t count = Min(bytes, self.m_remaining, static_cast<size_t>(cursor.size() - cursor.pos()));

				// dr_mp3 は要求より少ないバイト数を EOF とみなすため、分割読み込みをまとめる。
				try
				{
					if ((not self.m_failed) && cursor.readFully(dst, static_cast<int64>(count)))
					{
						self.m_remaining -= count;
						return self.finishRead(count);
					}
				}
				catch (...)
				{
					// drmp3_init() が確保済みのバッファを解放できるよう、例外も読み取り失敗として返す。
				}

				self.m_failed = true;
				return 0;
			}

			[[nodiscard]]
			static drmp3_bool32 OnSeek(void* userData, const int offset, const drmp3_seek_origin origin) noexcept
			{
				auto& self = *static_cast<MP3StreamDecoder*>(userData);
				auto& cursor = self.m_cursor;
				int64 start = 0;
				switch (origin)
				{
				case DRMP3_SEEK_SET:
					break;
				case DRMP3_SEEK_CUR:
					start = cursor.pos();
					break;
				case DRMP3_SEEK_END:
					start = cursor.size();
					break;
				default:
					return DRMP3_FALSE;
				}

				try
				{
					return ((not self.m_failed) && (offset <= (cursor.size() - start)) && cursor.setPos(start + offset));
				}
				catch (...)
				{
					// 末尾タグの確認など、シークに失敗しても dr_mp3 が処理を続ける場合がある。
					self.m_failed = true;
					return DRMP3_FALSE;
				}
			}

			[[nodiscard]]
			static drmp3_bool32 OnTell(void* userData, drmp3_int64* pos) noexcept
			{
				*pos = static_cast<MP3StreamDecoder*>(userData)->m_cursor.pos();
				return DRMP3_TRUE;
			}
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	MP3Reader
	//
	////////////////////////////////////////////////////////////////

	struct detail::MP3Reader::Decoder
	{
		struct Checkpoint
		{
			int64 byteOffset;
			uint64 rawFrame;
			std::unique_ptr<drmp3dec> state;

			[[nodiscard]]
			uint64 frame() const noexcept
			{
				return rawFrame;
			}
		};

		std::unique_ptr<IReader> reader;
		AudioReaderCursor cursor;
		MP3Header header{};
		uint64 length = 0;
		uint64 position = 0;
		AudioSeekCheckpoints<Checkpoint> checkpoints;
		bool failed = false;

		// 圧縮データの先読み位置と、次のパケットの先頭を分けて管理する。
		uint8 buffer[16 * 1024];
		size_t begin = 0;
		size_t end = 0;
		drmp3dec codec{};
		drmp3_int16 samples[DRMP3_MAX_SAMPLES_PER_FRAME];
		uint64 rawFrame = 0;
		size_t offset = 0;
		size_t available = 0;

		explicit Decoder(std::unique_ptr<IReader> source)
			: reader{ std::move(source) }
			, cursor{ *reader } {}

		[[nodiscard]]
		int64 byteOffset() const noexcept
		{
			return (cursor.pos() - static_cast<int64>(end - begin));
		}

		[[nodiscard]]
		bool fill(const size_t required)
		{
			const size_t left = (end - begin);
			if (required <= left)
			{
				return true;
			}

			std::memmove(buffer, (buffer + begin), left);
			begin = 0;
			end = left;
			const size_t count = Min((sizeof(buffer) - left), static_cast<size_t>(header.end - cursor.pos()));
			if (((left + count) < required) || (not cursor.readFully((buffer + left), static_cast<int64>(count))))
			{
				return false;
			}
			end += count;
			return true;
		}

		// フリー形式を除く Layer III。VBR と 1 バイトのパディングに対応し、途中の形式変更や欠落は許さない。
		[[nodiscard]]
		std::span<const uint8> readPacket()
		{
			if (not fill(4))
			{
				return{};
			}
			const auto* const p = (buffer + begin);
			if ((not IsMP3Frame(p)) || (drmp3_hdr_sample_rate_hz(p) != header.info.sampleRate)
				|| ((DRMP3_HDR_IS_MONO(p) ? 1u : 2u) != header.info.channels))
			{
				return{};
			}
			const size_t bytes = PacketBytes(p);
			if (not fill(bytes))
			{
				return{};
			}
			const auto* const packet = (buffer + begin);
			begin += bytes;
			return{ packet, bytes };
		}

		// タグの手前までがすべてゼロのときだけ、最後の完全なパケットの終端を記憶する。
		[[nodiscard]]
		bool atAudioEnd()
		{
			const int64 pos = byteOffset();
			const size_t left = static_cast<size_t>(header.end - pos);
			if (not left)
			{
				return true;
			}
			if ((MaxTrailingZeros < left) || (not fill(left)) || (not IsZeroPadding({ buffer + begin, left })))
			{
				return false;
			}
			header.end = pos;
			return true;
		}

		[[nodiscard]]
		bool init()
		{
			const auto parsed = MP3StreamDecoder{ cursor, InspectionLimit }.streamHeader();
			if ((not parsed) || (not cursor.setPos(parsed->start)))
			{
				return false;
			}

			header = *parsed;
			if (header.total == DRMP3_UINT64_MAX)
			{
				// Xing / Info に総数がないときだけ、PCM を合成せずに各フレームの長さを調べる。
				header.total = 0;
				while (byteOffset() < header.end)
				{
					const auto packet = readPacket();
					if (packet.empty())
					{
						if (atAudioEnd())
						{
							break;
						}
						return false;
					}
					header.total += drmp3_hdr_frame_samples(packet.data());
				}
				if ((not SetTrimmedFrameCount(header.info, header.total, header.delay, header.padding))
					|| (not cursor.setPos(header.start)))
				{
					return false;
				}
				begin = end = 0;
			}

			// 8 kbps・24 kHz で 24 バイトから 576 フレーム。明らかに過大な総数は再生前に除く。
			constexpr uint64 MaxFramesPerByte = 24;
			if ((header.total / MaxFramesPerByte) > static_cast<uint64>(header.end - header.start))
			{
				return false;
			}
			length = *header.info.frameCount;
			drmp3dec_init(&codec);
			return true;
		}

		[[nodiscard]]
		bool decodePacket(const uint64 seekPoint = 0)
		{
			const int64 start = byteOffset();
			const auto packet = readPacket();
			if (packet.empty())
			{
				return false;
			}

			const uint32 frames = drmp3_hdr_frame_samples(packet.data());
			// 直前のパケットに格納された音声データと合成フィルタの履歴を含めて保存する。
			checkpoints.capture(seekPoint, rawFrame, [&](const uint64 point)
			{
				const uint64 raw = (header.delay + point);
				return ((rawFrame <= raw) && (raw < (rawFrame + frames)));
			}, [&](Checkpoint& saved)
			{
				if (not saved.state)
				{
					saved.state = std::make_unique_for_overwrite<drmp3dec>();
				}
				saved.byteOffset = start;
				saved.rawFrame = rawFrame;
				*saved.state = codec;
			});

			drmp3dec_frame_info info{};
			const int count = drmp3dec_decode_frame(&codec, packet.data(), static_cast<int>(packet.size()), samples, &info);
			if ((count != static_cast<int>(frames)) || (info.frame_bytes != static_cast<int>(packet.size())))
			{
				return false;
			}

			offset = ((rawFrame < header.delay) ? Min<uint64>(frames, (header.delay - rawFrame)) : 0);
			available = (frames - offset);
			rawFrame += frames;
			return (rawFrame <= header.total);
		}

		[[nodiscard]]
		bool restore(const uint64 frame)
		{
			failed = true;
			const auto* const checkpoint = checkpoints.before(frame + header.delay);
			if (not cursor.setPos(checkpoint ? checkpoint->byteOffset : header.start))
			{
				return false;
			}
			begin = end = 0;
			available = 0;
			if (checkpoint)
			{
				codec = *checkpoint->state;
				rawFrame = checkpoint->rawFrame;
			}
			else
			{
				drmp3dec_init(&codec);
				rawFrame = 0;
			}
			position = ((header.delay < rawFrame) ? (rawFrame - header.delay) : 0);
			failed = false;
			return true;
		}

		[[nodiscard]]
		AudioReadResult read(StereoSampleFloat32* const dst, const size_t limit, const uint64 seekPoint = 0)
		{
			if (failed)
			{
				return{ 0, AudioReadStatus::Error };
			}
			failed = true;
			const size_t count = Min(limit, static_cast<size_t>(length - position));
			for (size_t written = 0; written < count;)
			{
				if (not available)
				{
					if (not decodePacket(seekPoint))
					{
						return{ 0, AudioReadStatus::Error };
					}
					continue;
				}

				const size_t frames = Min((count - written), available);
				if (dst)
				{
					CopySamples((dst + written), (samples + offset * header.info.channels), frames, header.info.channels);
				}
				offset += frames;
				available -= frames;
				written += frames;
			}

			// 末尾の余白がパケットをまたいでも、記録された総数と実際の音声終端を照合する。
			const bool atEnd = ((position + count) == length);
			if (atEnd)
			{
				while (rawFrame < header.total)
				{
					if (not decodePacket())
					{
						return{ 0, AudioReadStatus::Error };
					}
				}
				if (not atAudioEnd())
				{
					return{ 0, AudioReadStatus::Error };
				}
			}
			position += count;
			failed = false;
			return{ count, (atEnd ? AudioReadStatus::End : AudioReadStatus::Data) };
		}
	};

	detail::MP3Reader::MP3Reader(std::unique_ptr<Decoder> decoder) noexcept
		: m_decoder{ std::move(decoder) } {}

	detail::MP3Reader::MP3Reader(MP3Reader&&) noexcept = default;
	detail::MP3Reader& detail::MP3Reader::operator =(MP3Reader&&) noexcept = default;
	detail::MP3Reader::~MP3Reader() = default;

	Optional<detail::MP3Reader> detail::MP3Reader::Open(std::unique_ptr<IReader> reader)
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return none;
		}
		auto decoder = std::make_unique<Decoder>(std::move(reader));
		if (not decoder->init())
		{
			return none;
		}
		return MP3Reader{ std::move(decoder) };
	}

	AudioInfo detail::MP3Reader::info() const noexcept
	{
		return m_decoder->header.info;
	}

	uint64 detail::MP3Reader::positionFrames() const noexcept
	{
		return m_decoder->position;
	}

	detail::AudioReadResult detail::MP3Reader::readFrames(const std::span<StereoSampleFloat32> dst)
	{
		return m_decoder->read(dst.data(), dst.size());
	}

	bool detail::MP3Reader::seekFrame(const uint64 frame)
	{
		return seekTowards(frame, frame);
	}

	bool detail::MP3Reader::seekTowards(const uint64 frame, const uint64 maxFrames)
	{
		auto& decoder = *m_decoder;
		if (decoder.failed || (decoder.length < frame))
		{
			return false;
		}
		if ((frame < decoder.position) && (not decoder.restore(frame)))
		{
			return false;
		}
		const auto count = static_cast<size_t>(Min(maxFrames, (frame - decoder.position)));
		const uint64 point = decoder.checkpoints.SeekPoint(frame, decoder.header.info.sampleRate);
		return (decoder.read(nullptr, count, point).status != AudioReadStatus::Error);
	}

	bool detail::MP3Reader::setLoopStart(const uint64 frame) noexcept
	{
		m_decoder->checkpoints.setLoopStart(frame);
		return ((frame == 0) || (m_decoder->rawFrame <= (m_decoder->header.delay + frame)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView MP3Decoder::name() const noexcept
	{
		return U"MP3"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat MP3Decoder::audioFormat() const noexcept
	{
		return AudioFormat::MP3;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool MP3Decoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		static_assert(10 <= RequiredHeaderBytes);

		// ID3v2 タグだけでは AAC と区別できない。長いタグの直後は CAudioDecoder が先読みする。
		const auto offset = detail::ID3v2Size(bytes);
		return (offset && ((*offset + 4) <= static_cast<int64>(RequiredHeaderBytes)) && detail::IsMP3Frame(bytes + *offset));
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> MP3Decoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"mp3" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioInfo> MP3Decoder::getAudioInfo(const IReader& reader, FilePathView) const
	{
		if (not reader)
		{
			return none;
		}

		// 不正な入力でも先頭の音声フレームの探索で全体を読み込まない。
		detail::AudioReaderCursor cursor{ reader };
		return MP3StreamDecoder{ cursor, InspectionLimit }.info();
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave MP3Decoder::decode(const FilePathView path) const
	{
		return IAudioDecoder::decode(path);
	}

	Wave MP3Decoder::decode(std::unique_ptr<IReader> reader, [[maybe_unused]] const FilePathView pathHint) const
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return{};
		}

		detail::AudioReaderCursor cursor{ *reader };
		return MP3StreamDecoder{ cursor }.readAll();
	}
}
