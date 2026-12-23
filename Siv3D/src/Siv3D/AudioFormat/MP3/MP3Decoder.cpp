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
# include "../AudioReaderCursor.hpp"

#define DR_MP3_NO_STDIO
#define DR_MP3_IMPLEMENTATION
#include <ThirdParty/dr_mp3/dr_mp3.h>

namespace s3d
{
	namespace
	{
		class MP3StreamDecoder
		{
		public:

			explicit MP3StreamDecoder(detail::AudioReaderCursor& cursor, const size_t maxReadBytes = SIZE_MAX)
				: m_cursor{ cursor }
				, m_remaining{ maxReadBytes }
			{
				m_open = (drmp3_init(&m_mp3, OnRead, OnSeek, OnTell, nullptr, this, nullptr) != 0);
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
			Optional<AudioInfo> info()
			{
				if ((not m_open) || m_failed)
				{
					return none;
				}

				AudioInfo result{ AudioFormat::MP3, m_mp3.channels, m_mp3.sampleRate, none };
				// 総数の分からない MP3 でこの関数を呼ぶと全フレームを走査する。
				if (m_mp3.totalPCMFrameCount != DRMP3_UINT64_MAX)
				{
					result.frameCount = drmp3_get_pcm_frame_count(&m_mp3);
				}

				return result;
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
				auto samples = std::make_unique_for_overwrite<float[]>(ChunkFrames * source->channels);
				for (;;)
				{
					const size_t frames = static_cast<size_t>(drmp3_read_pcm_frames_f32(&m_mp3, ChunkFrames, samples.get()));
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
					StereoSampleFloat32* const dst = (wave.data() + offset);
					if (source->channels == 1)
					{
						for (size_t i = 0; i < frames; ++i)
						{
							dst[i].set(samples[i]);
						}
					}
					else
					{
						for (size_t i = 0; i < frames; ++i)
						{
							dst[i].set(samples[i * 2], samples[i * 2 + 1]);
						}
					}
				}

				return wave;
			}

		private:

			detail::AudioReaderCursor& m_cursor;
			size_t m_remaining;
			drmp3 m_mp3{};
			bool m_open = false;
			bool m_failed = false;

			[[nodiscard]]
			static size_t OnRead(void* userData, void* dst, const size_t bytes)
			{
				auto& self = *static_cast<MP3StreamDecoder*>(userData);
				auto& cursor = self.m_cursor;
				const size_t count = Min(bytes, self.m_remaining, static_cast<size_t>(cursor.size() - cursor.pos()));

				// dr_mp3 は要求より少ないバイト数を EOF とみなすため、分割読み込みをまとめる。
				if (self.m_failed || (not cursor.readFully(dst, static_cast<int64>(count))))
				{
					self.m_failed = true;
					return 0;
				}

				self.m_remaining -= count;
				return count;
			}

			[[nodiscard]]
			static drmp3_bool32 OnSeek(void* userData, const int offset, const drmp3_seek_origin origin)
			{
				auto& cursor = static_cast<MP3StreamDecoder*>(userData)->m_cursor;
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

				return ((offset <= (cursor.size() - start)) && cursor.setPos(start + offset));
			}

			[[nodiscard]]
			static drmp3_bool32 OnTell(void* userData, drmp3_int64* pos)
			{
				*pos = static_cast<MP3StreamDecoder*>(userData)->m_cursor.pos();
				return DRMP3_TRUE;
			}
		};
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

		const auto isFrame = [](const uint8* p) noexcept
		{
			// MPEG-1 / 2 / 2.5 Layer III。予約済みの値と自由形式のビットレートは除く。
			const uint8 version = ((p[1] >> 3) & 0x03);
			const uint8 layer = ((p[1] >> 1) & 0x03);
			const uint8 bitrate = (p[2] >> 4);
			const uint8 rate = ((p[2] >> 2) & 0x03);
			const uint8 emphasis = (p[3] & 0x03);
			return ((p[0] == 0xFF) && ((p[1] & 0xE0) == 0xE0)
				&& (version != 1) && (layer == 1) && (bitrate != 0) && (bitrate != 15)
				&& (rate != 3) && (emphasis != 2));
		};

		if ((bytes[0] != 'I') || (bytes[1] != 'D') || (bytes[2] != '3'))
		{
			return isFrame(bytes);
		}

		// ID3v2.3 / v2.4 の未使用フラグと、タグサイズ各バイトの最上位ビットを検査する。
		const uint8 version = bytes[3];
		const uint8 flags = bytes[5];
		if (((version != 3) && (version != 4)) || (bytes[4] == 0xFF)
			|| (flags & ((version == 3) ? 0x1F : 0x0F))
			|| ((bytes[6] | bytes[7] | bytes[8] | bytes[9]) & 0x80))
		{
			return false;
		}

		const size_t tagSize = ((bytes[6] << 21) | (bytes[7] << 14) | (bytes[8] << 7) | bytes[9]);
		const bool hasFooter = ((version == 4) && (flags & 0x10));
		const size_t firstFrame = (10 + tagSize + (hasFooter ? 10 : 0));

		// タグの直後まで先読みできた場合は、音声フレームのヘッダも確認する。
		return ((RequiredHeaderBytes < (firstFrame + 4)) || isFrame(bytes + firstFrame));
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
		return MP3StreamDecoder{ cursor, (128 * 1024) }.info();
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
