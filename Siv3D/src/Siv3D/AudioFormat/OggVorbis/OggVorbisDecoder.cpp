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
# include "../OggReader.hpp"
# include <vorbis/codec.h>
# include <cstring>

namespace s3d
{
	namespace
	{
		// Vorbis の先頭ページには 30 バイトの識別パケットだけが入る。
		static constexpr uint8 IdentificationPacketSize = 30;

		[[nodiscard]]
		static bool IsVorbisHeader(const uint8* bytes) noexcept
		{
			static_assert((detail::OggReader::IdentificationOffset + 7) <= IAudioDecoder::RequiredHeaderBytes);
			const uint8* const packet = (bytes + detail::OggReader::IdentificationOffset);
			return (detail::OggReader::IsIdentificationPage(bytes, IdentificationPacketSize)
				&& (packet[0] == 1) && (std::memcmp((packet + 1), "vorbis", 6) == 0));
		}

		class VorbisStreamDecoder
		{
		public:

			explicit VorbisStreamDecoder(detail::AudioReaderCursor& cursor)
				: m_reader{ cursor }
			{
				vorbis_info_init(&m_info);
				vorbis_comment_init(&m_comment);
			}

			~VorbisStreamDecoder()
			{
				vorbis_comment_clear(&m_comment);
				vorbis_info_clear(&m_info);
			}

			VorbisStreamDecoder(const VorbisStreamDecoder&) = delete;
			VorbisStreamDecoder& operator =(const VorbisStreamDecoder&) = delete;

			[[nodiscard]]
			Optional<AudioInfo> readInfo()
			{
				ogg_packet packet{};
				if ((not m_reader.readIdentification(packet, IdentificationPacketSize))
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
				for (int32 i = 0; i < 2; ++i)
				{
					if ((not m_reader.readPacket(packet)) || (vorbis_synthesis_headerin(&m_info, &m_comment, &packet) != 0))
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
				if ((not m_reader.atPageEnd()) || (packet.granulepos != 0)
					|| (vorbis_synthesis_init(&dsp, &m_info) != 0) || (vorbis_block_init(&dsp, &block) != 0))
				{
					return{};
				}

				Wave wave{ Arg::sampleRate = info->sampleRate };
				do
				{
					if ((not m_reader.readPacket(packet)) || (vorbis_synthesis(&block, &packet) != 0) || (vorbis_synthesis_blockin(&dsp, &block) != 0))
					{
						return{};
					}

					float** pcm = nullptr;
					const int32 frames = vorbis_synthesis_pcmout(&dsp, &pcm);
					if (frames > 0)
					{
						const float* const left = pcm[0];
						const float* const right = pcm[info->channels - 1];
						const size_t offset = wave.size();
						wave.resize(offset + static_cast<size_t>(frames));
						StereoSampleFloat32* const dst = (wave.data() + offset);
						for (int32 i = 0; i < frames; ++i)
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

			detail::OggReader m_reader;
			vorbis_info m_info{};
			vorbis_comment m_comment{};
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
