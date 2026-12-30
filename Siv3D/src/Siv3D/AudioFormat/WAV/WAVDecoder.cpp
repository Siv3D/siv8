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

# include <Siv3D/AudioFormat/WAVDecoder.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Utility.hpp>
# include "../AudioReaderCursor.hpp"
# include "../PCMReader.hpp"
# include "WAVFormat.hpp"

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static constexpr int64 GetPaddedChunkSize(const uint32 chunkSize) noexcept
		{
			return (static_cast<int64>(chunkSize) + (chunkSize & 1u));
		}

		struct WAVHeader
		{
			FormatHeader format;
			uint32 dataSize;

			[[nodiscard]]
			uint32 frameCount() const noexcept
			{
				return (dataSize / format.blockAlign);
			}

			[[nodiscard]]
			AudioInfo info() const noexcept
			{
				return{ AudioFormat::WAV, format.channels, format.sampleRate, frameCount() };
			}
		};

		[[nodiscard]]
		static bool FindChunk(detail::AudioReaderCursor& reader, const int64 end, const uint8(&id)[4], ChunkHeader& chunk)
		{
			while ((static_cast<int64>(sizeof(chunk)) <= (end - reader.pos())) && reader.readFully(&chunk, sizeof(chunk)))
			{
				if ((end - reader.pos()) < chunk.chunkSize)
				{
					return false;
				}

				if (MemEqual(chunk.chunkID, id))
				{
					return true;
				}

				if (not reader.setPos(reader.pos() + GetPaddedChunkSize(chunk.chunkSize)))
				{
					return false;
				}
			}

			return false;
		}

		[[nodiscard]]
		static Optional<WAVHeader> ReadHeader(detail::AudioReaderCursor& reader)
		{
			RIFFHeader riff{};
			if ((not reader.readFully(&riff, sizeof(riff)))
				|| (not MemEqual(riff.riff, RIFFHeader::RIFFSignature))
				|| (not MemEqual(riff.type, RIFFHeader::WAVEFormat)))
			{
				return none;
			}

			const int64 end = (8 + static_cast<int64>(riff.fileSize));
			ChunkHeader chunk{};
			FormatHeader format{};
			if ((reader.size() < end) || (not FindChunk(reader, end, ChunkHeader::fmtChunkID, chunk))
				|| (chunk.chunkSize < sizeof(format)))
			{
				return none;
			}

			const int64 nextChunk = (reader.pos() + GetPaddedChunkSize(chunk.chunkSize));
			if (not reader.readFully(&format, sizeof(format)))
			{
				return none;
			}

			if (format.formatID == 0xFFFE) // WAVE_FORMAT_EXTENSIBLE
			{
				uint8 extension[24];
				if ((chunk.chunkSize < (sizeof(format) + sizeof(extension)))
					|| (not reader.readFully(extension, sizeof(extension))))
				{
					return none;
				}

				uint16 cbSize;
				std::memcpy(&cbSize, extension, sizeof(cbSize));
				constexpr uint8 SubFormatTail[] = { 0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xAA, 0, 0x38, 0x9B, 0x71 };
				if ((cbSize < 22) || (chunk.chunkSize < (sizeof(format) + sizeof(cbSize) + cbSize))
					|| (std::memcmp((extension + 10), SubFormatTail, sizeof(SubFormatTail)) != 0))
				{
					return none;
				}

				std::memcpy(&format.formatID, (extension + 8), sizeof(format.formatID));
			}

			const uint16 bits = format.bitsPerSample;
			const bool pcm = ((format.formatID == WAVE_FORMAT_PCM) && ((bits == 8) || (bits == 16) || (bits == 24) || (bits == 32)));
			const bool floating = ((format.formatID == WAVE_FORMAT_IEEE_FLOAT) && ((bits == 32) || (bits == 64)));
			if ((not (pcm || floating)) || ((format.channels != 1) && (format.channels != 2))
				|| (not InRange(format.sampleRate, Wave::MinSampleRate, Wave::MaxSampleRate))
				|| (format.blockAlign != (format.channels * (bits / 8)))
				|| (format.bytePerSec != (format.sampleRate * format.blockAlign)))
			{
				return none;
			}

			if ((not reader.setPos(nextChunk)) || (not FindChunk(reader, end, ChunkHeader::dataChunkID, chunk))
				|| ((chunk.chunkSize % format.blockAlign) != 0))
			{
				return none;
			}

			return WAVHeader{ format, chunk.chunkSize };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView WAVDecoder::name() const noexcept
	{
		return U"WAV"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat WAVDecoder::audioFormat() const noexcept
	{
		return AudioFormat::WAV;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool WAVDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		static_assert(12 <= RequiredHeaderBytes);
		return (std::memcmp(bytes, RIFFHeader::RIFFSignature, sizeof(RIFFHeader::RIFFSignature)) == 0)
			&& (std::memcmp((bytes + 8), RIFFHeader::WAVEFormat, sizeof(RIFFHeader::WAVEFormat)) == 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> WAVDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"wav" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioInfo> WAVDecoder::getAudioInfo(const IReader& reader, FilePathView) const
	{
		if (not reader)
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
	//	PCMReader::OpenWAV
	//
	////////////////////////////////////////////////////////////////

	Optional<detail::PCMReader> detail::PCMReader::OpenWAV(std::unique_ptr<IReader> reader)
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return none;
		}

		detail::AudioReaderCursor cursor{ *reader };
		const auto header = ReadHeader(cursor);
		if (not header)
		{
			LOG_FAIL("WAVDecoder: Invalid or unsupported WAV header");
			return none;
		}

		const auto& format = header->format;
		const uint16 bits = format.bitsPerSample;
		const auto read = ((format.formatID == WAVE_FORMAT_IEEE_FLOAT)
			? Float<std::endian::little>(bits, format.channels)
			: ((bits == 8) ? Unsigned8() : Signed<std::endian::little>(bits)));

		return PCMReader{ std::move(reader), header->info(), bits, read };
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave WAVDecoder::decode(const FilePathView path) const
	{
		return IAudioDecoder::decode(path);
	}

	Wave WAVDecoder::decode(std::unique_ptr<IReader> reader, FilePathView) const
	{
		auto pcm = detail::PCMReader::OpenWAV(std::move(reader));
		return (pcm ? pcm->readRemaining() : Wave{});
	}
}
