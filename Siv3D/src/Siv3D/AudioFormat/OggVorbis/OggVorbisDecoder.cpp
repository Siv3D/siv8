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
# include "OggVorbisReader.hpp"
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

		[[nodiscard]]
		static Optional<AudioInfo> ReadIdentification(detail::OggReader& ogg, vorbis_info& info, vorbis_comment& comment)
		{
			ogg_packet packet{};
			if ((not ogg.readIdentification(packet, IdentificationPacketSize))
				|| (vorbis_synthesis_headerin(&info, &comment, &packet) != 0)
				|| ((info.channels != 1) && (info.channels != 2))
				|| (info.rate < static_cast<long>(Wave::MinSampleRate)) || (static_cast<long>(Wave::MaxSampleRate) < info.rate))
			{
				return none;
			}

			return AudioInfo{ AudioFormat::OggVorbis, static_cast<uint32>(info.channels), static_cast<uint32>(info.rate), none };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	OggVorbisReader
	//
	////////////////////////////////////////////////////////////////

	// OggReader と libvorbis が参照するオブジェクトのアドレスを移動後も保つ。
	struct detail::OggVorbisReader::Decoder
	{
		AudioReaderCursor cursor;
		OggReader ogg;
		vorbis_info info{};
		vorbis_dsp_state dsp{};
		vorbis_block block{};
		AudioInfo audioInfo;
		uint64 position = 0;
		AudioReadStatus status = AudioReadStatus::Data;
		bool lastPacket = false;

		explicit Decoder(IReader& reader)
			: cursor{ reader }
			, ogg{ cursor }
		{
			vorbis_info_init(&info);
		}

		~Decoder()
		{
			vorbis_block_clear(&block);
			vorbis_dsp_clear(&dsp);
			vorbis_info_clear(&info);
		}

		[[nodiscard]]
		bool init()
		{
			vorbis_comment comment{};
			vorbis_comment_init(&comment);
			const ScopeExit cleanup{ [&] { vorbis_comment_clear(&comment); } };
			const auto identification = ReadIdentification(ogg, info, comment);
			if (not identification)
			{
				return false;
			}
			audioInfo = *identification;

			// コメントとセットアップは複数ページにまたがることがある。
			ogg_packet packet{};
			for (int32 i = 0; i < 2; ++i)
			{
				if ((not ogg.readPacket(packet)) || (vorbis_synthesis_headerin(&info, &comment, &packet) != 0))
				{
					return false;
				}
			}

			return (ogg.atPageEnd() && (packet.granulepos == 0)
				&& (vorbis_synthesis_init(&dsp, &info) == 0) && (vorbis_block_init(&dsp, &block) == 0));
		}

		// 全復号では Wave を必要な分だけ伸ばし、逐次復号では呼び出し側の領域へ直接書き込む。
		[[nodiscard]]
		AudioReadResult read(const size_t limit, auto getDestination)
		{
			size_t written = 0;
			while ((written < limit) && (status == AudioReadStatus::Data))
			{
				float** pcm = nullptr;
				const int32 available = vorbis_synthesis_pcmout(&dsp, &pcm);
				if (available == 0)
				{
					if (lastPacket)
					{
						status = AudioReadStatus::End;
						break;
					}

					ogg_packet packet{};
					if ((not ogg.readPacket(packet)) || (vorbis_synthesis(&block, &packet) != 0)
						|| (vorbis_synthesis_blockin(&dsp, &block) != 0))
					{
						status = AudioReadStatus::Error;
						return{ 0, status };
					}

					// 最初のパケットではまだ PCM が得られない場合がある。
					lastPacket = (packet.e_o_s != 0);
					continue;
				}

				// 必要な分だけ消費する。残りを読み切るまで次のブロックを投入しない。
				const size_t count = Min(static_cast<size_t>(available), (limit - written));
				const float* const left = pcm[0];
				const float* const right = pcm[audioInfo.channels - 1];
				StereoSampleFloat32* const dst = getDestination(written, count);
				for (size_t i = 0; i < count; ++i)
				{
					dst[i].set(left[i], right[i]);
				}

				if (vorbis_synthesis_read(&dsp, static_cast<int32>(count)) != 0)
				{
					status = AudioReadStatus::Error;
					return{ 0, status };
				}

				written += count;
				if (lastPacket && (count == static_cast<size_t>(available)))
				{
					status = AudioReadStatus::End;
				}
			}

			position += written;
			return{ written, status };
		}
	};

	detail::OggVorbisReader::OggVorbisReader(std::unique_ptr<IReader> reader)
		: m_reader{ std::move(reader) }
		, m_start{ m_reader->getPos() }
		, m_decoder{ std::make_unique<Decoder>(*m_reader) } {}

	detail::OggVorbisReader::OggVorbisReader(OggVorbisReader&&) noexcept = default;
	detail::OggVorbisReader& detail::OggVorbisReader::operator =(OggVorbisReader&&) noexcept = default;
	detail::OggVorbisReader::~OggVorbisReader() = default;

	Optional<detail::OggVorbisReader> detail::OggVorbisReader::Open(std::unique_ptr<IReader> reader)
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return none;
		}

		OggVorbisReader result{ std::move(reader) };
		if (not result.m_decoder->init())
		{
			return none;
		}

		return result;
	}

	AudioInfo detail::OggVorbisReader::info() const noexcept
	{
		return m_decoder->audioInfo;
	}

	uint64 detail::OggVorbisReader::positionFrames() const noexcept
	{
		return m_decoder->position;
	}

	detail::AudioReadResult detail::OggVorbisReader::readFrames(const std::span<StereoSampleFloat32> dst)
	{
		return m_decoder->read(dst.size(), [dst](const size_t offset, size_t) { return (dst.data() + offset); });
	}

	Wave detail::OggVorbisReader::readRemaining()
	{
		Wave wave{ Arg::sampleRate = info().sampleRate };
		const auto result = m_decoder->read(wave.asArray().max_size(), [&](const size_t offset, const size_t count)
		{
			wave.resize(offset + count);
			return (wave.data() + offset);
		});

		if (result.status != AudioReadStatus::End)
		{
			return{};
		}

		return wave;
	}

	bool detail::OggVorbisReader::rewind()
	{
		if (m_decoder->status == AudioReadStatus::Error)
		{
			return false;
		}

		m_decoder->status = AudioReadStatus::Error;
		if (m_reader->setPos(m_start) != m_start)
		{
			return false;
		}

		auto decoder = std::make_unique<Decoder>(*m_reader);
		if (not decoder->init())
		{
			return false;
		}

		m_decoder = std::move(decoder);
		return true;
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
		detail::OggReader ogg{ cursor };
		vorbis_info info{};
		vorbis_comment comment{};
		vorbis_info_init(&info);
		vorbis_comment_init(&comment);
		const ScopeExit cleanup{ [&]
		{
			vorbis_comment_clear(&comment);
			vorbis_info_clear(&info);
		} };
		return ReadIdentification(ogg, info, comment);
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
		auto stream = detail::OggVorbisReader::Open(std::move(reader));
		return (stream ? stream->readRemaining() : Wave{});
	}
}
