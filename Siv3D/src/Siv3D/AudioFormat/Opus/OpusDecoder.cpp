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
# include <Siv3D/ScopeExit.hpp>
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

		static void AppendFrames(Wave& wave, const float* samples, const size_t frames, const uint8 channels)
		{
			const size_t offset = wave.size();
			wave.resize(offset + frames);
			StereoSampleFloat32* const dst = (wave.data() + offset);
			if (channels == 1)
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

		[[nodiscard]]
		static Wave DecodeAudio(detail::OggReader& reader, const OpusHeader& header)
		{
			::OpusDecoder* const decoder = opus_decoder_create(SampleRate, header.channels, nullptr);
			if (not decoder)
			{
				return{};
			}

			const ScopeExit cleanup{ [decoder] { opus_decoder_destroy(decoder); } };
			if (opus_decoder_ctl(decoder, OPUS_SET_GAIN(header.gain)) != OPUS_OK)
			{
				return{};
			}

			constexpr long MaxPacketBytes = 61'440; // RFC 7845 §6
			constexpr int32 MaxPacketFrames = 5'760; // 48 kHz で 120 ms
			auto samples = std::make_unique_for_overwrite<float[]>(MaxPacketFrames * header.channels);
			Wave wave{ Arg::sampleRate = SampleRate };
			int32 remainingSkip = header.preSkip;
			int64 previousGranule = -1;
			int64 pageFrames = 0;
			ogg_packet packet{};
			do
			{
				if ((not reader.readPacket(packet, MaxPacketBytes)) || (packet.bytes <= 0))
				{
					return{};
				}

				const int32 frames = opus_decode_float(decoder, packet.packet, static_cast<opus_int32>(packet.bytes), samples.get(), MaxPacketFrames, 0);
				if (frames <= 0)
				{
					return{};
				}

				const int32 skip = Min(remainingSkip, frames);
				remainingSkip -= skip;
				if (skip < frames)
				{
					AppendFrames(wave, (samples.get() + skip * header.channels), static_cast<size_t>(frames - skip), header.channels);
				}

				// ページ内で最後に完結したパケットにだけ granule position が付く。
				pageFrames += frames;
				if (packet.granulepos >= 0)
				{
					// RFC 7845 §4.4–4.5。開始位置が正の場合も、先頭から pre-skip だけを除く。
					// 最初のページが最終ページを兼ねる場合は、開始位置と末尾の切り詰めを区別する。
					const int64 granule = packet.granulepos;
					const int64 keep = ((previousGranule < 0) ? Min(pageFrames, granule) : (granule - previousGranule));
					if ((keep < 0) || (pageFrames < keep) || ((not packet.e_o_s) && (keep != pageFrames)))
					{
						return{};
					}

					if (packet.e_o_s)
					{
						const size_t trim = static_cast<size_t>(pageFrames - keep);
						if (remainingSkip || (wave.size() < trim))
						{
							return{};
						}

						wave.resize(wave.size() - trim);
					}

					previousGranule = granule;
					pageFrames = 0;
				}
			} while (not packet.e_o_s);

			return wave;
		}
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
