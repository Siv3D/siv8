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

# include <cstring>
# include <Siv3D/AudioFormat/AIFFDecoder.hpp>
# include "../AudioReaderCursor.hpp"
# include "../PCMReader.hpp"

namespace s3d
{
	namespace
	{
		enum class Encoding
		{
			SignedBE,
			SignedLE,
			FloatBE,
		};

		struct AIFFHeader
		{
			uint16 channels = 0;
			uint16 bits = 0;
			uint32 frames = 0;
			uint32 sampleRate = 0;
			Encoding encoding = Encoding::SignedBE;

			[[nodiscard]]
			AudioInfo info() const noexcept
			{
				return{ AudioFormat::AIFF, channels, sampleRate, frames };
			}
		};

		[[nodiscard]]
		static bool IsID(const uint8* bytes, const char(&id)[5]) noexcept
		{
			return (std::memcmp(bytes, id, 4) == 0);
		}

		[[nodiscard]]
		static bool IsAIFF(const uint8* bytes) noexcept
		{
			return (IsID(bytes, "FORM") && (IsID(bytes + 8, "AIFF") || IsID(bytes + 8, "AIFC")));
		}

		template <class UInt>
		[[nodiscard]]
		static UInt ReadBE(const uint8* bytes) noexcept
		{
			UInt value;
			std::memcpy(&value, bytes, sizeof(value));
			return ((std::endian::native == std::endian::big) ? value : std::byteswap(value));
		}

		[[nodiscard]]
		static uint32 ReadSampleRate(const uint8* bytes) noexcept
		{
			// 80 ビット拡張精度。符号ビットを含めた指数と、仮数部の明示的な整数ビットを検査する。
			const int32 exponent = (ReadBE<uint16>(bytes) - 16383);
			const uint64 significand = ReadBE<uint64>(bytes + 2);
			if ((exponent < 0) || (31 < exponent) || ((significand >> 63) == 0))
			{
				return 0;
			}

			// 小数部を残したまま範囲を検査し、整数 Hz への丸めは最後に一度だけ行う。
			const int32 shift = (63 - exponent);
			const uint64 hz = (significand >> shift);
			const uint64 fraction = (significand - (hz << shift));
			if ((hz < Wave::MinSampleRate) || (Wave::MaxSampleRate < hz) || ((hz == Wave::MaxSampleRate) && fraction))
			{
				return 0;
			}

			return static_cast<uint32>(hz + (fraction >> (shift - 1)));
		}

		[[nodiscard]]
		static bool ReadCommon(detail::AudioReaderCursor& reader, const uint32 size, const bool aifc, AIFFHeader& header)
		{
			uint8 common[22];
			const uint32 required = (aifc ? 22 : 18);
			if ((size < required) || (not reader.readFully(common, required)))
			{
				return false;
			}

			header.channels = ReadBE<uint16>(common);
			header.frames = ReadBE<uint32>(common + 2);
			header.bits = ReadBE<uint16>(common + 6);
			header.sampleRate = ReadSampleRate(common + 8);
			if (((header.channels != 1) && (header.channels != 2)) || (header.sampleRate == 0))
			{
				return false;
			}

			if (aifc)
			{
				// 圧縮名を省略する実装もある。データ形式は 4 バイトの識別子で決まる。
				uint8 length;
				if ((required < size) && ((not reader.readFully(&length, 1)) || ((size - required - 1) < length)))
				{
					return false;
				}

				const uint8* code = (common + 18);
				if (IsID(code, "fl32") || IsID(code, "FL32"))
				{
					header.encoding = Encoding::FloatBE;
					return (header.bits == 32);
				}
				if (IsID(code, "fl64") || IsID(code, "FL64"))
				{
					header.encoding = Encoding::FloatBE;
					return (header.bits == 64);
				}
				if (IsID(code, "sowt"))
				{
					header.encoding = Encoding::SignedLE;
				}
				else if ((not IsID(code, "NONE")) && (not IsID(code, "twos")))
				{
					return false;
				}
			}

			return ((header.bits == 8) || (header.bits == 16) || (header.bits == 24) || (header.bits == 32));
		}

		[[nodiscard]]
		static Optional<AIFFHeader> ReadHeader(detail::AudioReaderCursor& reader)
		{
			uint8 form[12];
			if ((not reader.readFully(form, sizeof(form))) || (not IsAIFF(form)))
			{
				return none;
			}

			const int64 end = (8 + static_cast<int64>(ReadBE<uint32>(form + 4)));
			if (reader.size() < end)
			{
				return none;
			}

			const bool aifc = IsID(form + 8, "AIFC");
			AIFFHeader header;
			bool hasVersion = false;
			int64 dataPos = 0;
			uint32 dataSize = 0;

			// COMM と SSND はどちらが先でもよい。奇数長のチャンクの末尾には 1 バイトのパディングがある。
			while (reader.pos() < end)
			{
				uint8 chunk[8];
				if (((end - reader.pos()) < 8) || (not reader.readFully(chunk, sizeof(chunk))))
				{
					return none;
				}

				const uint32 size = ReadBE<uint32>(chunk + 4);
				const int64 chunkEnd = (reader.pos() + size);
				if (end < chunkEnd)
				{
					return none;
				}

				if (IsID(chunk, "COMM"))
				{
					if (header.channels || (not ReadCommon(reader, size, aifc, header)))
					{
						return none;
					}
				}
				else if (IsID(chunk, "SSND"))
				{
					uint8 sound[8];
					if (dataPos || (size < 8) || (not reader.readFully(sound, sizeof(sound))))
					{
						return none;
					}

					const uint32 offset = ReadBE<uint32>(sound);
					if ((size - 8) < offset)
					{
						return none;
					}

					dataPos = (reader.pos() + offset);
					dataSize = (size - 8 - offset);
				}
				else if (aifc && IsID(chunk, "FVER"))
				{
					uint8 version[4];
					if (hasVersion || (size != 4) || (not reader.readFully(version, sizeof(version)))
						|| (ReadBE<uint32>(version) != 0xA2805140u))
					{
						return none;
					}

					hasVersion = true;
				}

				// Core Audio は最後のパディングを FORM サイズに含めないことがある。
				const int64 next = (chunkEnd + (size & 1u));
				if (end <= next)
				{
					break;
				}

				if (not reader.setPos(next))
				{
					return none;
				}
			}

			// ブロック境界までの余白はフレーム数に含めない。0 フレームのときは SSND を省略できる。
			const uint64 bytes = (static_cast<uint64>(header.frames) * header.channels * (header.bits / 8));
			if ((header.channels == 0) || (dataSize < bytes) || (bytes && (not reader.setPos(dataPos))))
			{
				return none;
			}

			return header;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView AIFFDecoder::name() const noexcept
	{
		return U"AIFF"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat AIFFDecoder::audioFormat() const noexcept
	{
		return AudioFormat::AIFF;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool AIFFDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		static_assert(12 <= RequiredHeaderBytes);
		return IsAIFF(bytes);
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> AIFFDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 3> Extensions = { U"aif", U"aiff", U"aifc" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioInfo> AIFFDecoder::getAudioInfo(const IReader& reader, FilePathView) const
	{
		if ((not reader) || (not reader.supportsLookahead()))
		{
			return none;
		}

		detail::AudioReaderCursor cursor{ reader };
		if (const auto header = ReadHeader(cursor))
		{
			return header->info();
		}

		return none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	PCMReader::OpenAIFF
	//
	////////////////////////////////////////////////////////////////

	Optional<detail::PCMReader> detail::PCMReader::OpenAIFF(std::unique_ptr<IReader> reader)
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return none;
		}

		detail::AudioReaderCursor cursor{ *reader };
		const auto header = ReadHeader(cursor);
		if (not header)
		{
			LOG_FAIL("AIFFDecoder: Invalid or unsupported AIFF header");
			return none;
		}

		const uint16 bits = header->bits;
		switch (header->encoding)
		{
		case Encoding::SignedBE:
			return PCMReader{ std::move(reader), header->info(), bits, Signed<std::endian::big>(bits) };
		case Encoding::SignedLE:
			return PCMReader{ std::move(reader), header->info(), bits, Signed<std::endian::little>(bits) };
		case Encoding::FloatBE:
			return PCMReader{ std::move(reader), header->info(), bits, Float<std::endian::big>(bits, header->channels) };
		}

		return none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave AIFFDecoder::decode(const FilePathView path) const
	{
		return IAudioDecoder::decode(path);
	}

	Wave AIFFDecoder::decode(std::unique_ptr<IReader> reader, FilePathView) const
	{
		auto pcm = detail::PCMReader::OpenAIFF(std::move(reader));
		return (pcm ? pcm->readRemaining() : Wave{});
	}
}
