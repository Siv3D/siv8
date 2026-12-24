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

# include <algorithm>
# include <bit>
# include <cstring>
# include <Siv3D/AudioFormat/AACDecoder.hpp>
# include "../MPEGHeader.hpp"
# include "AACReader.hpp"

namespace s3d
{
	namespace
	{
		constexpr uint32 SampleRates[] = {
			96000, 88200, 64000, 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000, 7350
		};

		[[nodiscard]]
		static constexpr uint32 FrequencyIndex(const uint8* p) noexcept
		{
			return ((p[2] >> 2) & 0x0F);
		}

		[[nodiscard]]
		static constexpr uint32 Channels(const uint8* p) noexcept
		{
			return (((p[2] & 1u) << 2) | (p[3] >> 6));
		}

		[[nodiscard]]
		static constexpr int64 FrameLength(const uint8* p) noexcept
		{
			return (((p[3] & 3u) << 11) | (p[4] << 3) | (p[5] >> 5));
		}

		template <class UInt>
		[[nodiscard]]
		static UInt ReadBE(const uint8* bytes) noexcept
		{
			UInt value;
			std::memcpy(&value, bytes, sizeof(value));
			return ((std::endian::native == std::endian::big) ? value : std::byteswap(value));
		}
	}

	namespace detail
	{
		bool IsADTS(const uint8* p, const int64 available) noexcept
		{
			// MPEG-2 / MPEG-4 AAC-LC。1 フレームに 1 つの raw_data_block を格納する。
			if ((available < 7) || (p[0] != 0xFF) || ((p[1] & 0xF6) != 0xF0)
				|| ((p[2] >> 6) != 1) || (std::size(SampleRates) <= FrequencyIndex(p))
				|| ((Channels(p) != 1) && (Channels(p) != 2)) || (p[6] & 3))
			{
				return false;
			}

			const int64 headerSize = ((p[1] & 1) ? 7 : 9);
			return ((headerSize < FrameLength(p)) && (FrameLength(p) <= available));
		}

		bool IsM4A(const uint8* bytes, const int64 available) noexcept
		{
			// ftyp は候補の絞り込みにだけ使い、実際の音声形式は OS のデコーダに問い合わせる。
			return ((16 <= available) && (std::memcmp(bytes + 4, "ftyp", 4) == 0)
				&& ((std::memcmp(bytes + 8, "M4A ", 4) == 0)
					|| (std::memcmp(bytes + 8, "isom", 4) == 0)
					|| (std::memcmp(bytes + 8, "mp41", 4) == 0)
					|| (std::memcmp(bytes + 8, "mp42", 4) == 0)));
		}

		bool AACInput::readAt(const int64 pos, void* dst, const int64 bytes) noexcept
		{
			try
			{
				if ((not m_failed) && (0 <= pos) && (0 <= bytes) && (bytes <= (size() - pos))
					&& m_cursor.setPos(m_offset + pos) && m_cursor.readFully(dst, bytes))
				{
					return true;
				}
			}
			catch (...)
			{
				// Reader の例外を OS のコールバックの外へ伝播させない。
			}

			m_failed = true;
			return false;
		}
	}

	namespace
	{
		// OS が末尾の不完全なフレームを無視する場合もある。フレームごとのシークを避けてまとめて検査する。
		[[nodiscard]]
		static size_t CountADTSPackets(detail::AACInput& input, const AudioInfo& info)
		{
			uint8 buffer[16384];
			size_t packets = 0;
			for (int64 pos = 0; pos < input.size();)
			{
				const int64 count = std::min<int64>(sizeof(buffer), (input.size() - pos));
				if ((count < 7) || (not input.readAt(pos, buffer, count)))
				{
					return 0;
				}

				int64 offset = 0;
				while ((offset + 7) <= count)
				{
					const uint8* p = (buffer + offset);
					if ((not detail::IsADTS(p, (input.size() - pos - offset))) || (Channels(p) != info.channels)
						|| (SampleRates[FrequencyIndex(p)] != info.sampleRate))
					{
						return 0;
					}

					++packets;
					offset += FrameLength(p);
				}

				pos += offset;
			}

			return packets;
		}

		// mdat の末尾が欠けていても、先頭の moov だけでファイルを開けることがある。
		[[nodiscard]]
		static bool CheckM4A(detail::AACInput& input)
		{
			bool hasMovie = false;
			bool hasData = false;
			for (int64 pos = 0; pos < input.size();)
			{
				const int64 remaining = (input.size() - pos);
				uint8 box[8];
				if ((remaining < 8) || (not input.readAt(pos, box, 8)))
				{
					return false;
				}

				const bool movie = (std::memcmp(box + 4, "moov", 4) == 0);
				const bool data = (std::memcmp(box + 4, "mdat", 4) == 0);
				uint64 size = ReadBE<uint32>(box);
				if (size == 1)
				{
					if ((remaining < 16) || (not input.readAt(pos + 8, box, 8)))
					{
						return false;
					}

					size = ReadBE<uint64>(box);
					if (size < 16)
					{
						return false;
					}
				}
				else if (size == 0)
				{
					size = static_cast<uint64>(remaining);
				}

				if ((size < 8) || (static_cast<uint64>(remaining) < size))
				{
					return false;
				}

				hasMovie |= movie;
				hasData |= data;
				pos += static_cast<int64>(size);
			}

			return (hasMovie && hasData);
		}

		[[nodiscard]]
		static Optional<AudioInfo> ReadAAC(detail::AudioReaderCursor& cursor, Wave* dst)
		{
			uint8 header[12]{};
			if ((not cursor.readFully(header, 7))
				|| ((header[0] != 0xFF) && (not cursor.readFully((header + 7), 5))))
			{
				return none;
			}

			const auto offset = detail::ID3v2Size(header);
			if ((not offset) || ((cursor.size() - *offset) < 7)
				|| (*offset && ((not cursor.setPos(*offset)) || (not cursor.readFully(header, 7)))))
			{
				return none;
			}

			const bool adts = detail::IsADTS(header, (cursor.size() - *offset));
			detail::AACInput input{ cursor, *offset, adts };
			if (adts)
			{
				const AudioInfo info{ AudioFormat::AAC, Channels(header), SampleRates[FrequencyIndex(header)], none };
				if (not dst)
				{
					return info;
				}

				const size_t packets = CountADTSPackets(input, info);
				if (not packets)
				{
					return none;
				}

				// 実際に検査したパケット数から容量を見積もる。出力長の決定はデコーダに任せる。
				dst->reserve(detail::AACReserveSize(packets * 1024));
			}
			else if (*offset || (not detail::IsM4A(header, cursor.size())) || (not CheckM4A(input)))
			{
				return none;
			}

			const auto result = detail::ReadNativeAAC(input, dst);
			if ((not result) || input.failed() || (dst && dst->isEmpty())
				|| (adts && ((result->channels != Channels(header)) || (result->sampleRate != SampleRates[FrequencyIndex(header)]))))
			{
				return none;
			}

			return result;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView AACDecoder::name() const noexcept
	{
		return U"AAC"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat AACDecoder::audioFormat() const noexcept
	{
		return AudioFormat::AAC;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool AACDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		const auto offset = detail::ID3v2Size(bytes);
		// 固定長の先頭データだけでは入力全体の長さは不明。13 ビットのフレーム長フィールドの最大値を使う。
		constexpr int64 MaxFrameLength = 0x1FFF;
		return (offset && ((*offset + 7) <= static_cast<int64>(RequiredHeaderBytes))
			&& detail::IsADTS((bytes + *offset), MaxFrameLength));
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> AACDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 2> Extensions = { U"aac", U"m4a" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioInfo> AACDecoder::getAudioInfo(const IReader& reader, FilePathView) const
	{
		if ((not reader) || (not reader.supportsLookahead()))
		{
			return none;
		}

		detail::AudioReaderCursor cursor{ reader };
		return ReadAAC(cursor, nullptr);
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave AACDecoder::decode(const FilePathView path) const
	{
		return IAudioDecoder::decode(path);
	}

	Wave AACDecoder::decode(std::unique_ptr<IReader> reader, FilePathView) const
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return{};
		}

		detail::AudioReaderCursor cursor{ *reader };
		Wave wave;
		if (not ReadAAC(cursor, &wave))
		{
			return{};
		}

		return wave;
	}
}
