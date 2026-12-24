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

# include <Siv3D/AudioFormat/OggVorbisDecoder.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include "../AudioReaderCursor.hpp"
# include <ogg/ogg.h>
# include <vorbis/codec.h>
# include <cstring>

namespace s3d
{
	namespace
	{
		// Vorbis の先頭ページには 30 バイトの識別パケットだけが入る。
		static constexpr long IdentificationPageSize = (27 + 1 + 30);

		[[nodiscard]]
		static bool IsVorbisHeader(const uint8* bytes) noexcept
		{
			static_assert(35 <= IAudioDecoder::RequiredHeaderBytes);
			return ((std::memcmp(bytes, "OggS", 4) == 0) && (bytes[4] == 0) && (bytes[5] == 2)
				&& (bytes[26] == 1) && (bytes[27] == 30)
				&& (bytes[28] == 1) && (std::memcmp((bytes + 29), "vorbis", 6) == 0));
		}

		class VorbisStreamDecoder
		{
		public:

			explicit VorbisStreamDecoder(detail::AudioReaderCursor& cursor)
				: m_cursor{ cursor }
			{
				ogg_sync_init(&m_sync);
				vorbis_info_init(&m_info);
				vorbis_comment_init(&m_comment);
			}

			~VorbisStreamDecoder()
			{
				vorbis_comment_clear(&m_comment);
				vorbis_info_clear(&m_info);
				ogg_stream_clear(&m_stream);
				ogg_sync_clear(&m_sync);
			}

			VorbisStreamDecoder(const VorbisStreamDecoder&) = delete;
			VorbisStreamDecoder& operator =(const VorbisStreamDecoder&) = delete;

			[[nodiscard]]
			Optional<AudioInfo> readInfo()
			{
				ogg_page page{};
				ogg_packet packet{};
				if ((not fill(IdentificationPageSize)) || (ogg_sync_pageout(&m_sync, &page) != 1)
					|| (page.header_len != 28) || (page.body_len != 30) || (not IsVorbisHeader(page.header))
					|| (ogg_page_granulepos(&page) != 0) || (ogg_stream_init(&m_stream, ogg_page_serialno(&page)) != 0)
					|| (ogg_stream_pagein(&m_stream, &page) != 0) || (ogg_stream_packetout(&m_stream, &packet) != 1)
					|| (vorbis_synthesis_headerin(&m_info, &m_comment, &packet) != 0))
				{
					return none;
				}

				if (((m_info.channels != 1) && (m_info.channels != 2))
					|| (m_info.rate < static_cast<long>(Wave::MinSampleRate)) || (static_cast<long>(Wave::MaxSampleRate) < m_info.rate))
				{
					return none;
				}

				return AudioInfo{ AudioFormat::OggVorbis, static_cast<uint32>(m_info.channels), static_cast<uint32>(m_info.rate), none };
			}

			[[nodiscard]]
			Wave readAll()
			{
				const auto info = readInfo();
				if (not info)
				{
					return{};
				}

				// コメントとセットアップは複数ページにまたがることがある。
				ogg_packet packet{};
				for (int i = 0; i < 2; ++i)
				{
					if ((not readPacket(packet)) || (vorbis_synthesis_headerin(&m_info, &m_comment, &packet) != 0))
					{
						return{};
					}
				}

				vorbis_dsp_state dsp{};
				vorbis_block block{};
				const ScopeExit cleanup{ [&]
				{
					vorbis_block_clear(&block);
					vorbis_dsp_clear(&dsp);
				} };
				if ((packet.granulepos != 0) || (vorbis_synthesis_init(&dsp, &m_info) != 0) || (vorbis_block_init(&dsp, &block) != 0))
				{
					return{};
				}

				Wave wave{ Arg::sampleRate = info->sampleRate };
				do
				{
					if ((not readPacket(packet)) || (vorbis_synthesis(&block, &packet) != 0) || (vorbis_synthesis_blockin(&dsp, &block) != 0))
					{
						return{};
					}

					float** pcm = nullptr;
					const int frames = vorbis_synthesis_pcmout(&dsp, &pcm);
					if (frames > 0)
					{
						const float* const left = pcm[0];
						const float* const right = pcm[info->channels - 1];
						const size_t offset = wave.size();
						wave.resize(offset + static_cast<size_t>(frames));
						StereoSampleFloat32* const dst = (wave.data() + offset);
						for (int i = 0; i < frames; ++i)
						{
							dst[i].set(left[i], right[i]);
						}

						if (vorbis_synthesis_read(&dsp, frames) != 0)
						{
							return{};
						}
					}
				} while (not packet.e_o_s);

				return wave;
			}

		private:

			detail::AudioReaderCursor& m_cursor;
			ogg_sync_state m_sync{};
			ogg_stream_state m_stream{};
			vorbis_info m_info{};
			vorbis_comment m_comment{};
			int64 m_pageEnd = IdentificationPageSize;
			bool m_continued = false;

			[[nodiscard]]
			bool fill(const long bytes)
			{
				char* const buffer = ogg_sync_buffer(&m_sync, bytes);
				return (buffer && m_cursor.readFully(buffer, bytes) && (ogg_sync_wrote(&m_sync, bytes) == 0));
			}

			[[nodiscard]]
			bool readPage()
			{
				ogg_page page{};
				int result;
				while ((result = ogg_sync_pageout(&m_sync, &page)) == 0)
				{
					const auto bytes = static_cast<long>(Min<int64>(16 * 1024, (m_cursor.size() - m_cursor.pos())));
					if ((bytes == 0) || (not fill(bytes)))
					{
						return false;
					}
				}

				if ((result < 0) || ogg_page_bos(&page) || (static_cast<bool>(ogg_page_continued(&page)) != m_continued))
				{
					return false;
				}

				// 最後の区切り値が 255 のパケットは次のページに続く。EOS 後の連結ストリームも受け付けない。
				m_continued = (page.header[page.header_len - 1] == 255);
				m_pageEnd += (page.header_len + page.body_len);
				if (ogg_page_eos(&page) && (m_continued || (ogg_page_granulepos(&page) < 0) || (m_pageEnd != m_cursor.size())))
				{
					return false;
				}

				return (ogg_stream_pagein(&m_stream, &page) == 0);
			}

			[[nodiscard]]
			bool readPacket(ogg_packet& packet)
			{
				int result;
				while ((result = ogg_stream_packetout(&m_stream, &packet)) == 0)
				{
					if (ogg_stream_eos(&m_stream) || (not readPage()))
					{
						return false;
					}
				}

				return (result == 1);
			}
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView OggVorbisDecoder::name() const noexcept
	{
		return U"OggVorbis"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat OggVorbisDecoder::audioFormat() const noexcept
	{
		return AudioFormat::OggVorbis;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool OggVorbisDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		return IsVorbisHeader(bytes);
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> OggVorbisDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"ogg" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioInfo> OggVorbisDecoder::getAudioInfo(const IReader& reader, FilePathView) const
	{
		if ((not reader) || (not reader.supportsLookahead()))
		{
			return none;
		}

		detail::AudioReaderCursor cursor{ reader };
		return VorbisStreamDecoder{ cursor }.readInfo();
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave OggVorbisDecoder::decode(const FilePathView path) const
	{
		return IAudioDecoder::decode(path);
	}

	Wave OggVorbisDecoder::decode(std::unique_ptr<IReader> reader, FilePathView) const
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return{};
		}

		detail::AudioReaderCursor cursor{ *reader };
		return VorbisStreamDecoder{ cursor }.readAll();
	}
}
