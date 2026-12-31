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

# include <Siv3D/AudioFormat/OpusDecoder.hpp>
# include "OpusReader.hpp"
# include "../AudioSeekCheckpoints.hpp"
# include "../OggReader.hpp"
# include <opus.h>
# include <cstring>

namespace s3d
{
	namespace
	{
		static constexpr uint8 IdentificationPacketSize = 19;
		static constexpr uint32 SampleRate = 48'000;

		struct OpusHeader
		{
			uint8 channels;
			int32 preSkip;
			int16 gain;
		};

		[[nodiscard]]
		static bool IsOpusHeader(const uint8* data) noexcept
		{
			// 互換バージョンのうち、追加のチャンネルマッピング表を持たない形式を扱う。
			return ((std::memcmp(data, "OpusHead", 8) == 0) && (data[8] <= 15)
				&& ((data[9] == 1) || (data[9] == 2)) && (data[18] == 0));
		}

		[[nodiscard]]
		static Optional<OpusHeader> ReadHeader(detail::OggReader& reader)
		{
			ogg_packet packet{};
			if ((not reader.readIdentification(packet, IdentificationPacketSize)) || (not IsOpusHeader(packet.packet)))
			{
				return none;
			}

			const uint8* const data = packet.packet;
			const int32 preSkip = (data[10] | (data[11] << 8));
			const int16 gain = static_cast<int16>(data[16] | (data[17] << 8));
			return OpusHeader{ data[9], preSkip, gain };
		}

		[[nodiscard]]
		static uint32 ReadLength(const uint8* data) noexcept
		{
			return (static_cast<uint32>(data[0]) | (static_cast<uint32>(data[1]) << 8)
				| (static_cast<uint32>(data[2]) << 16) | (static_cast<uint32>(data[3]) << 24));
		}

		[[nodiscard]]
		static bool ReadTags(detail::OggReader& reader)
		{
			// RFC 7845 §5.2。タグは複数ページにまたがることがあり、音声は次のページから始まる。
			constexpr long MaxTagBytes = (120 * 1024 * 1024);
			ogg_packet packet{};
			if ((not reader.readPacket(packet, MaxTagBytes)) || (not reader.atPageEnd()) || (packet.granulepos != 0)
				|| (packet.bytes < 16) || (std::memcmp(packet.packet, "OpusTags", 8) != 0))
			{
				return false;
			}

			// 文字列をコピーせずに長さを検査する。最後のコメントに続くパディングは読み飛ばす。
			const uint8* const data = packet.packet;
			const size_t size = static_cast<size_t>(packet.bytes);
			const uint32 vendorSize = ReadLength(data + 8);
			if ((size - 16) < vendorSize)
			{
				return false;
			}

			const uint32 count = ReadLength(data + 12 + vendorSize);
			size_t offset = (16 + vendorSize);
			if (((size - offset) / 4) < count)
			{
				return false;
			}

			for (uint32 i = 0; i < count; ++i)
			{
				if ((size - offset) < 4)
				{
					return false;
				}

				const uint32 length = ReadLength(data + offset);
				offset += 4;
				if ((size - offset) < length)
				{
					return false;
				}

				offset += length;
			}
			return true;
		}

		constexpr long MaxPacketBytes = 61'440; // RFC 7845 §6
		constexpr int32 MaxPacketFrames = 5'760; // 48 kHz で 120 ms

		[[nodiscard]]
		static Optional<uint64> ReadFrameCount(detail::OggReader& ogg, const OpusHeader& header)
		{
			int64 frames = 0;
			int64 first = 0;
			bool eos = false;
			if (not ogg.peekFirstPackets([&](const ogg_packet& packet)
			{
				if (packet.bytes <= 0)
				{
					return false;
				}
				const int32 count = opus_packet_get_nb_samples(packet.packet, static_cast<opus_int32>(packet.bytes), SampleRate);
				if (count <= 0)
				{
					return false;
				}
				frames += count;
				first = packet.granulepos;
				eos = (packet.e_o_s != 0);
				return true;
			}, MaxPacketBytes))
			{
				return none;
			}

			// 先頭の音声ページが終端を兼ねる場合だけ、末尾の余白で granule が短くなり得る。
			const auto end = (eos ? Optional<int64>{ first } : ogg.endGranule());
			if ((not end) || (*end < first) || ((not eos) && (first < frames)))
			{
				return none;
			}
			const int64 origin = Max<int64>(0, (first - frames));
			const int64 length = (*end - origin - header.preSkip);
			if (length < 0)
			{
				return none;
			}
			return static_cast<uint64>(length);
		}

		struct PacketTiming
		{
			int32 remainingSkip = 0;
			int64 previousGranule = -1;
			int64 pageFrames = 0;
			uint64 decoded = 0;
		};

		// 一括復号と逐次復号でパケットの検証、ゲイン、先頭・末尾の処理を共有する。
		struct PacketDecoder
		{
			std::unique_ptr<::OpusDecoder, decltype(&opus_decoder_destroy)> codec{ nullptr, opus_decoder_destroy };
			std::unique_ptr<float[]> samples;
			PacketTiming time;
			size_t offset = 0;
			size_t available = 0;
			bool last = false;

			[[nodiscard]]
			bool init(const OpusHeader& header)
			{
				codec.reset(opus_decoder_create(SampleRate, header.channels, nullptr));
				if ((not codec) || (opus_decoder_ctl(codec.get(), OPUS_SET_GAIN(header.gain)) != OPUS_OK))
				{
					return false;
				}
				samples = std::make_unique_for_overwrite<float[]>(MaxPacketFrames * header.channels);
				time.remainingSkip = header.preSkip;
				return true;
			}

			[[nodiscard]]
			bool decode(const ogg_packet& packet)
			{
				const int32 frames = opus_decode_float(codec.get(), packet.packet, static_cast<opus_int32>(packet.bytes),
					samples.get(), MaxPacketFrames, 0);
				if (frames <= 0)
				{
					return false;
				}

				const int32 skip = Min(time.remainingSkip, frames);
				time.remainingSkip -= skip;
				offset = static_cast<size_t>(skip);
				available = static_cast<size_t>(frames - skip);
				time.decoded += available;
				time.pageFrames += frames;
				last = (packet.e_o_s != 0);
				if (packet.granulepos < 0)
				{
					return (not last);
				}

				// ページ内の最後に完結したパケットにだけ granule position が付く。
				const int64 granule = packet.granulepos;
				const int64 keep = ((time.previousGranule < 0) ? Min(time.pageFrames, granule) : (granule - time.previousGranule));
				if ((keep < 0) || (time.pageFrames < keep) || ((not last) && (keep != time.pageFrames)))
				{
					return false;
				}
				if (last)
				{
					const uint64 trim = static_cast<uint64>(time.pageFrames - keep);
					if (time.remainingSkip || (time.decoded < trim))
					{
						return false;
					}
					time.decoded -= trim;
				}
				time.previousGranule = granule;
				time.pageFrames = 0;
				return true;
			}

			void copy(StereoSampleFloat32* const dst, const size_t frames, const uint8 channels) const noexcept
			{
				const float* const src = (samples.get() + offset * channels);
				if (channels == 1)
				{
					for (size_t i = 0; i < frames; ++i)
					{
						dst[i].set(src[i]);
					}
				}
				else
				{
					for (size_t i = 0; i < frames; ++i)
					{
						dst[i].set(src[i * 2], src[i * 2 + 1]);
					}
				}
			}
		};

		[[nodiscard]]
		static Wave DecodeAudio(detail::OggReader& reader, const OpusHeader& header)
		{
			PacketDecoder decoder;
			if (not decoder.init(header))
			{
				return{};
			}

			// 一括復号は末尾へのシークを必要としない。最終ページの余白は復号後にまとめて除く。
			Wave wave{ Arg::sampleRate = SampleRate };
			ogg_packet packet{};
			do
			{
				if ((not reader.readPacket(packet, MaxPacketBytes)) || (packet.bytes <= 0) || (not decoder.decode(packet)))
				{
					return{};
				}
				if (decoder.available)
				{
					const size_t offset = wave.size();
					wave.resize(offset + decoder.available);
					decoder.copy(wave.data() + offset, decoder.available, header.channels);
				}
			} while (not decoder.last);
			wave.resize(static_cast<size_t>(decoder.time.decoded));
			return wave;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	OpusReader
	//
	////////////////////////////////////////////////////////////////

	struct detail::OpusReader::Decoder
	{
		struct Checkpoint
		{
			OggReader::PacketPosition packet;
			PacketTiming time;
			std::unique_ptr<uint8[]> state;

			[[nodiscard]]
			uint64 frame() const noexcept
			{
				return time.decoded;
			}
		};

		std::unique_ptr<IReader> reader;
		AudioReaderCursor cursor;
		OggReader ogg;
		OpusHeader header{};
		PacketDecoder decoder;
		OggReader::PacketPosition firstPacket{};
		uint64 length = 0;
		uint64 position = 0;
		AudioSeekCheckpoints<Checkpoint> checkpoints;
		bool failed = false;

		explicit Decoder(std::unique_ptr<IReader> source)
			: reader{ std::move(source) }
			, cursor{ *reader }
			, ogg{ cursor } {}

		[[nodiscard]]
		bool init()
		{
			const auto id = ReadHeader(ogg);
			if ((not id) || (not ReadTags(ogg)))
			{
				return false;
			}

			header = *id;
			firstPacket = ogg.nextPacket();
			const auto frames = ReadFrameCount(ogg, header);
			if (not frames)
			{
				return false;
			}
			length = *frames;
			return decoder.init(header);
		}

		[[nodiscard]]
		bool readPacket(const uint64 seekPoint = 0)
		{
			// 入力途中の例外でも、進んだ読み取り位置を再利用しない。
			failed = true;
			const auto start = ogg.nextPacket();
			ogg_packet packet{};
			if ((not ogg.readPacket(packet, MaxPacketBytes)) || (packet.bytes <= 0))
			{
				return false;
			}

			// 目的の位置を含み得るパケットだけ、復号前に pre-skip を除いた長さを調べる。
			const auto& time = decoder.time;
			checkpoints.capture(seekPoint, time.decoded, [&](const uint64 point)
			{
				if ((point < time.decoded) || (MaxPacketFrames <= (point - time.decoded)))
				{
					return false;
				}
				const int32 frames = opus_packet_get_nb_samples(packet.packet, static_cast<opus_int32>(packet.bytes), SampleRate);
				return ((time.remainingSkip < frames) && ((point - time.decoded) < static_cast<uint64>(frames - time.remainingSkip)));
			}, [&](Checkpoint& saved)
			{
				const size_t size = static_cast<size_t>(opus_decoder_get_size(header.channels));
				if (not saved.state)
				{
					saved.state = std::make_unique_for_overwrite<uint8[]>(size);
				}
				saved.packet = start;
				saved.time = time;
				std::memcpy(saved.state.get(), decoder.codec.get(), size);
			});

			if ((not decoder.decode(packet)) || (decoder.last && (time.decoded != length))
				|| ((0 <= packet.granulepos) && (length < time.decoded)))
			{
				return false;
			}
			failed = false;
			return true;
		}

		[[nodiscard]]
		bool restore(const uint64 target)
		{
			failed = true;
			if (const auto* const checkpoint = checkpoints.before(target))
			{
				if (not ogg.seekPacket(checkpoint->packet))
				{
					return false;
				}
				std::memcpy(decoder.codec.get(), checkpoint->state.get(), static_cast<size_t>(opus_decoder_get_size(header.channels)));
				decoder.time = checkpoint->time;
			}
			else
			{
				if ((not ogg.seekPacket(firstPacket)) || (opus_decoder_ctl(decoder.codec.get(), OPUS_RESET_STATE) != OPUS_OK)
					|| (opus_decoder_ctl(decoder.codec.get(), OPUS_SET_GAIN(header.gain)) != OPUS_OK))
				{
					return false;
				}
				decoder.time = { header.preSkip };
			}
			decoder.available = 0;
			decoder.last = false;
			position = decoder.time.decoded;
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
			const size_t count = Min(limit, static_cast<size_t>(length - position));
			for (size_t written = 0; written < count;)
			{
				if (not decoder.available)
				{
					if (decoder.last || (not readPacket(seekPoint)))
					{
						return{ 0, AudioReadStatus::Error };
					}
					continue;
				}
				const size_t frames = Min((count - written), decoder.available);
				if (dst)
				{
					decoder.copy(dst + written, frames, header.channels);
				}
				decoder.offset += frames;
				decoder.available -= frames;
				written += frames;
			}

			// 余白が複数パケットに及ぶ場合も、公開する PCM を全長で制限し、残りを EOS まで検証する。
			const bool end = ((position + count) == length);
			if (end)
			{
				while (not decoder.last)
				{
					if (not readPacket())
					{
						return{ 0, AudioReadStatus::Error };
					}
				}
			}
			position += count;
			return{ count, (end ? AudioReadStatus::End : AudioReadStatus::Data) };
		}
	};

	detail::OpusReader::OpusReader(std::unique_ptr<Decoder> decoder) noexcept
		: m_decoder{ std::move(decoder) } {}

	detail::OpusReader::OpusReader(OpusReader&&) noexcept = default;
	detail::OpusReader& detail::OpusReader::operator =(OpusReader&&) noexcept = default;
	detail::OpusReader::~OpusReader() = default;

	Optional<detail::OpusReader> detail::OpusReader::Open(std::unique_ptr<IReader> reader)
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
		return OpusReader{ std::move(decoder) };
	}

	AudioInfo detail::OpusReader::info() const noexcept
	{
		return{ AudioFormat::Opus, m_decoder->header.channels, SampleRate, m_decoder->length };
	}

	uint64 detail::OpusReader::positionFrames() const noexcept
	{
		return m_decoder->position;
	}

	detail::AudioReadResult detail::OpusReader::readFrames(const std::span<StereoSampleFloat32> dst)
	{
		return m_decoder->read(dst.data(), dst.size());
	}

	bool detail::OpusReader::seekFrame(const uint64 frame)
	{
		return seekTowards(frame, frame);
	}

	bool detail::OpusReader::seekTowards(const uint64 frame, const uint64 maxFrames)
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
		const uint64 point = decoder.checkpoints.SeekPoint(frame, SampleRate);
		return (decoder.read(nullptr, count, point).status != AudioReadStatus::Error);
	}

	bool detail::OpusReader::setLoopStart(const uint64 frame) noexcept
	{
		m_decoder->checkpoints.setLoopStart(frame);
		return ((frame == 0) || (m_decoder->decoder.time.decoded <= frame));
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView OpusDecoder::name() const noexcept
	{
		return U"Opus"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat OpusDecoder::audioFormat() const noexcept
	{
		return AudioFormat::Opus;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool OpusDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		static_assert((detail::OggReader::IdentificationOffset + IdentificationPacketSize) <= RequiredHeaderBytes);
		return (detail::OggReader::IsIdentificationPage(bytes, IdentificationPacketSize)
			&& IsOpusHeader(bytes + detail::OggReader::IdentificationOffset));
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> OpusDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"opus" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioInfo> OpusDecoder::getAudioInfo(const IReader& reader, FilePathView) const
	{
		if ((not reader) || (not reader.supportsLookahead()))
		{
			return none;
		}

		detail::AudioReaderCursor cursor{ reader };
		detail::OggReader ogg{ cursor };
		const auto header = ReadHeader(ogg);
		if (not header)
		{
			return none;
		}

		return AudioInfo{ AudioFormat::Opus, header->channels, SampleRate, none };
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave OpusDecoder::decode(const FilePathView path) const
	{
		return IAudioDecoder::decode(path);
	}

	Wave OpusDecoder::decode(std::unique_ptr<IReader> reader, FilePathView) const
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return{};
		}

		detail::AudioReaderCursor cursor{ *reader };
		detail::OggReader ogg{ cursor };
		const auto header = ReadHeader(ogg);
		if ((not header) || (not ReadTags(ogg)))
		{
			return{};
		}

		return DecodeAudio(ogg, *header);
	}
}
