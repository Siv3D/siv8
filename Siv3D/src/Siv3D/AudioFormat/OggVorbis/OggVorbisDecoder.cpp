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
# include "../AudioLoopTags.hpp"
# include "../OggReader.hpp"
# include <vorbis/codec.h>
# include <cstring>
# include <type_traits>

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

		[[nodiscard]]
		static Optional<AudioInfo> ReadIdentification(detail::OggReader& ogg)
		{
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
	}

	////////////////////////////////////////////////////////////////
	//
	//	OggVorbisReader
	//
	////////////////////////////////////////////////////////////////

	// OggReader と libvorbis が参照するオブジェクトのアドレスを移動後も保つ。
	struct detail::OggVorbisReader::Decoder
	{
		struct Checkpoint
		{
			OggReader::PacketPosition packet;
			int64 granule;
			uint64 nextFrame;
		};

		AudioReaderCursor cursor;
		OggReader ogg;
		vorbis_info info{};
		vorbis_dsp_state dsp{};
		vorbis_block block{};
		AudioInfo audioInfo;
		uint64 position = 0;
		uint64 loopStart = 0;
		Optional<Checkpoint> loopCheckpoint;
		Optional<Checkpoint> seekCheckpoint;
		// libogg の領域を次のパケット取得まで借用する。読み飛ばしの最後の 1 つだけを再合成する。
		ogg_packet skipped{};
		size_t quarterBlock[2]{};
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

			if ((not ogg.atPageEnd()) || (packet.granulepos != 0)
				|| (vorbis_synthesis_init(&dsp, &info) != 0) || (vorbis_block_init(&dsp, &block) != 0))
			{
				return false;
			}
			quarterBlock[0] = static_cast<size_t>(vorbis_info_blocksize(&info, 0) / 4);
			quarterBlock[1] = static_cast<size_t>(vorbis_info_blocksize(&info, 1) / 4);
			return true;
		}

		[[nodiscard]]
		Optional<uint64> readFrameCount()
		{
			// 最初に granule が確定するまでの重なりを PCM 合成なしで数える。
			// 最初の 1 パケットは次のパケットに重ねるだけで、単独では出力しない。
			int64 previous = 0;
			int64 frames = 0;
			int64 first = 0;
			bool eos = false;
			if (not ogg.peekFirstPackets([&](ogg_packet& packet)
			{
				const long size = vorbis_packet_blocksize(&info, &packet);
				if ((size <= 0) || ((0 <= packet.granulepos) && (packet.granulepos < frames)))
				{
					return false;
				}
				if (previous)
				{
					frames += ((previous + size) / 4);
				}
				previous = size;
				first = packet.granulepos;
				eos = (packet.e_o_s != 0);
				return true;
			}))
			{
				return none;
			}

			// 正の起点だけを引く。先頭の切り詰めや 1 ページの音源の末尾調整は granule に反映済み。
			const int64 origin = Max<int64>(0, (first - frames));
			const auto end = (eos ? Optional<int64>{ first } : ogg.endGranule());
			if ((not end) || (*end < first))
			{
				return none;
			}
			return static_cast<uint64>(*end - origin);
		}

		// 直前のパケットを 1 つ復号して重なりを復元する。終端のトリミングに必要な
		// granule は先頭から復号したときの値を使う。原音のフレーム位置とは限らない。
		[[nodiscard]]
		bool prime(ogg_packet packet, const int64 granule)
		{
			packet.granulepos = granule;
			return ((vorbis_synthesis_restart(&dsp) == 0) && (vorbis_synthesis(&block, &packet) == 0)
				&& (vorbis_synthesis_blockin(&dsp, &block) == 0));
		}

		[[nodiscard]]
		const Checkpoint* checkpointBefore(const uint64 frame) const noexcept
		{
			const Checkpoint* const loop = ((loopCheckpoint && (loopCheckpoint->nextFrame <= frame)) ? &*loopCheckpoint : nullptr);
			if (seekCheckpoint && (seekCheckpoint->nextFrame <= frame) && ((not loop) || (loop->nextFrame < seekCheckpoint->nextFrame)))
			{
				return &*seekCheckpoint;
			}
			return loop;
		}

		[[nodiscard]]
		bool restore(const Checkpoint& checkpoint)
		{
			status = AudioReadStatus::Error;
			skipped = {};
			ogg_packet packet{};
			if ((not ogg.seekPacket(checkpoint.packet)) || (not ogg.readPacket(packet))
				|| packet.e_o_s || (not prime(packet, checkpoint.granule)))
			{
				return false;
			}
			position = checkpoint.nextFrame;
			lastPacket = false;
			status = AudioReadStatus::Data;
			return true;
		}

		// 読み飛ばしたパケットだけは PCM が発生しないため、ここで原音フレーム数に加算する。
		[[nodiscard]]
		bool readBlock(const bool canSkip, size_t& written)
		{
			// 入力が例外で中断された場合も、途中まで進んだ状態を再利用しない。
			status = AudioReadStatus::Error;
			if (skipped.packet)
			{
				if ((not canSkip) && (not prime(skipped, dsp.granulepos)))
				{
					return false;
				}
				skipped = {};
			}

			const auto packetStart = ogg.nextPacket();
			ogg_packet packet{};
			if (not ogg.readPacket(packet))
			{
				return false;
			}

			// EOS は最後の余白を除いた実際の長さが必要。canSkip なら出力はすべて読み捨てる。
			lastPacket = (packet.e_o_s != 0);
			const bool skip = (canSkip && (not lastPacket));
			const auto synthesize = (skip ? vorbis_synthesis_trackonly : vorbis_synthesis);
			if ((synthesize(&block, &packet) != 0) || (vorbis_synthesis_blockin(&dsp, &block) != 0))
			{
				return false;
			}
			status = AudioReadStatus::Data;
			if (skip)
			{
				// 先頭と末尾のトリミングがない区間では、前後のブロック長の 1/4 ずつ進む。
				written += (quarterBlock[dsp.lW] + quarterBlock[dsp.W]);
				skipped = packet;
				seekCheckpoint = Checkpoint{ packetStart, dsp.granulepos, (position + written) };
			}
			if (loopStart && (position + written <= loopStart) && (not lastPacket) && (0 <= dsp.granulepos))
			{
				const uint64 next = (position + written + static_cast<uint64>(vorbis_synthesis_pcmout(&dsp, nullptr)));
				if (next <= loopStart)
				{
					loopCheckpoint = Checkpoint{ packetStart, dsp.granulepos, next };
				}
			}
			return true;
		}

		// 全復号では Wave を伸ばし、逐次復号では呼び出し側の領域に書き込む。位置合わせではコピーしない。
		[[nodiscard]]
		AudioReadResult read(const size_t limit, auto getDestination, const bool moreToSkip = false)
		{
			constexpr bool Seeking = std::is_same_v<decltype(getDestination), std::nullptr_t>;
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

					// 最初の granule が確定するまでは先頭のトリミングも libvorbis に任せる。
					// 以後、長ブロック 2 つの重なりでも目標を越えない区間は PCM の生成を省く。
					const bool canSkip = (Seeking && (0 <= dsp.granulepos) && ((2 * quarterBlock[1]) <= (limit - written)));
					if (moreToSkip && written && skipped.packet && (not canSkip))
					{
						// ワーカーの次の巡回で読み飛ばしを続ける。巡回ごとの再合成を避ける。
						break;
					}

					if (not readBlock(canSkip, written))
					{
						return{ 0, status };
					}
					continue;
				}

				// 必要な分だけ消費する。残りを読み切るまで次のブロックを投入しない。
				const size_t count = Min(static_cast<size_t>(available), (limit - written));
				if constexpr (not Seeking)
				{
					const float* const left = pcm[0];
					const float* const right = pcm[audioInfo.channels - 1];
					StereoSampleFloat32* const dst = getDestination(written, count);
					for (size_t i = 0; i < count; ++i)
					{
						dst[i].set(left[i], right[i]);
					}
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

			// 全長取得で飛ばした区間も通常の復号で検証し、宣言と実際の出力長の不一致を検出する。
			const uint64 next = (position + written);
			if (const auto length = audioInfo.frameCount; length && ((*length < next) || ((status == AudioReadStatus::End) && (*length != next))))
			{
				status = AudioReadStatus::Error;
				return{ 0, status };
			}
			position = next;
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

	Optional<detail::OggVorbisReader> detail::OggVorbisReader::OpenForStreaming(std::unique_ptr<IReader> reader)
	{
		auto result = Open(std::move(reader));
		if (not result)
		{
			return none;
		}

		auto& decoder = *result->m_decoder;
		decoder.audioInfo.frameCount = decoder.readFrameCount();
		if (not decoder.audioInfo.frameCount)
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

	bool detail::OggVorbisReader::setLoopStart(const uint64 frame) noexcept
	{
		m_decoder->loopStart = frame;
		m_decoder->loopCheckpoint.reset();
		// 始点直前のパケットを保存するため、未消費の PCM と次の 1 ブロックを考慮する。
		if ((frame == 0) || (m_decoder->position == 0))
		{
			return true;
		}
		const auto buffered = static_cast<uint64>(vorbis_synthesis_pcmout(&m_decoder->dsp, nullptr));
		return ((m_decoder->position + buffered + 2 * m_decoder->quarterBlock[1]) <= frame);
	}

	bool detail::OggVorbisReader::seekFrame(const uint64 frame)
	{
		return seekTowards(frame, frame);
	}

	bool detail::OggVorbisReader::seekTowards(const uint64 frame, const uint64 maxFrames)
	{
		if (m_decoder->status == AudioReadStatus::Error)
		{
			return false;
		}

		if (frame < m_decoder->position)
		{
			// ループ始点と直近の読み飛ばし位置のうち、目標を越えない近い方から再開する。
			const auto* checkpoint = m_decoder->checkpointBefore(frame);
			if (not (checkpoint ? m_decoder->restore(*checkpoint) : rewind()))
			{
				return false;
			}
		}

		const uint64 remaining = (frame - m_decoder->position);
		const auto result = m_decoder->read(static_cast<size_t>(Min(remaining, maxFrames)), nullptr, (maxFrames < remaining));
		return ((result.status != AudioReadStatus::Error)
			&& ((result.status != AudioReadStatus::End) || (m_decoder->position == frame)));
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

		decoder->audioInfo.frameCount = m_decoder->audioInfo.frameCount;
		decoder->loopStart = m_decoder->loopStart;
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
		return ReadIdentification(ogg);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLoopInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioLoopInfo> OggVorbisDecoder::getLoopInfo(const IReader& reader, FilePathView) const
	{
		if ((not reader) || (not reader.supportsLookahead()))
		{
			return none;
		}

		detail::AudioReaderCursor cursor{ reader };
		detail::OggReader ogg{ cursor };
		ogg_packet packet{};
		if ((not ReadIdentification(ogg)) || (not ogg.readPacket(packet, detail::MaxOggCommentBytes)) || (packet.bytes < 16)
			|| (packet.packet[0] != 3) || (std::memcmp((packet.packet + 1), "vorbis", 6) != 0))
		{
			return none;
		}

		std::span<const uint8> bytes{ (packet.packet + 7), static_cast<size_t>(packet.bytes - 7) };
		detail::AudioLoopTags tags;
		// コメントの末尾に framing bit が必要。後続のセットアップパケットには進まない。
		if ((not detail::ReadVorbisComments(bytes, &tags)) || bytes.empty() || (not (bytes.front() & 1)))
		{
			return none;
		}

		return tags.loop();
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
