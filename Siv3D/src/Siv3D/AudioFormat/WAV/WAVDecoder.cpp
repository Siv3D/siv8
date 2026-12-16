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
# include <Siv3D/IReader.hpp>
# include <Siv3D/EngineLog.hpp>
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

		[[nodiscard]]
		static bool SkipBytes(IReader& reader, const int64 bytes)
		{
			if (bytes == 0)
			{
				return true;
			}

			const int64 start = reader.getPos();
			return ((reader.skip(bytes) - start) == bytes);
		}

		[[nodiscard]]
		static bool FindChunk(IReader& reader, const uint8(&id)[4], ChunkHeader& header)
		{
			while (reader.readFully(&header, sizeof(header)))
			{
				if (MemEqual(header.chunkID, id))
				{
					return true;
				}

				if (not SkipBytes(reader, GetPaddedChunkSize(header.chunkSize)))
				{
					return false;
				}
			}

			return false;
		}

		[[nodiscard]]
		static constexpr float PCMUint8ToFloat32(const uint8 value) noexcept
		{
			return ((static_cast<float>(value) - 128.0f) / 128.0f);
		}

		[[nodiscard]]
		static constexpr float PCMInt16ToFloat32(const int16 value) noexcept
		{
			return ((value < 0) ? (static_cast<float>(value) / 32768.0f) : (static_cast<float>(value) / 32767.0f));
		}

		[[nodiscard]]
		static constexpr int32 PCMInt24ToInt32(const PCMInt24& value) noexcept
		{
			const uint32 u = (static_cast<uint32>(value.b[0]))
				| (static_cast<uint32>(value.b[1]) << 8)
				| (static_cast<uint32>(value.b[2]) << 16);

			return ((u & 0x00800000u)
				? static_cast<int32>(u | 0xFF000000u)
				: static_cast<int32>(u));
		}

		[[nodiscard]]
		static constexpr float PCMInt24ToFloat32(const PCMInt24& value) noexcept
		{
			const int32 s = PCMInt24ToInt32(value);
			return ((s < 0) ? (static_cast<float>(s) / 8388608.0f) : (static_cast<float>(s) / 8388607.0f));
		}

		[[nodiscard]]
		static constexpr float PCMInt32ToFloat32(const int32 value) noexcept
		{
			return ((value < 0) ? (static_cast<float>(value) / 2147483648.0f) : (static_cast<float>(value) / 2147483647.0f));
		}

		template <class Sample, auto Convert>
		[[nodiscard]]
		static Wave ReadFrames(IReader& reader, const FormatHeader& format, const size_t numFrames)
		{
			constexpr size_t BufferFrameCount = 4096;
			const size_t channels = format.channels;
			Wave wave{ numFrames, Arg::sampleRate = format.sampleRate };
			auto buffer = std::make_unique_for_overwrite<Sample[]>(Min(numFrames, BufferFrameCount) * channels);

			for (size_t offset = 0; offset < numFrames;)
			{
				const size_t frames = Min((numFrames - offset), BufferFrameCount);
				if (not reader.readFully(buffer.get(), (frames * channels * sizeof(Sample))))
				{
					LOG_FAIL("WAVDecoder: Incomplete sample data");
					return{};
				}

				StereoSampleFloat32* const dst = (wave.data() + offset);
				if (channels == 1)
				{
					for (size_t i = 0; i < frames; ++i)
					{
						dst[i].set(Convert(buffer[i]));
					}
				}
				else
				{
					for (size_t i = 0; i < frames; ++i)
					{
						dst[i].set(Convert(buffer[i * 2]), Convert(buffer[i * 2 + 1]));
					}
				}

				offset += frames;
			}

			return wave;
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
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave WAVDecoder::decode(const FilePathView path) const
	{
		return IAudioDecoder::decode(path);
	}

	Wave WAVDecoder::decode(std::unique_ptr<IReader> reader, [[maybe_unused]] const FilePathView pathHint) const
	{
		if ((not reader) || (not reader->isOpen()))
		{
			return{};
		}

		RIFFHeader riffHeader{};
		if ((not reader->readFully(&riffHeader, sizeof(riffHeader)))
			|| (not MemEqual(riffHeader.riff, RIFFHeader::RIFFSignature))
			|| (not MemEqual(riffHeader.type, RIFFHeader::WAVEFormat)))
		{
			return{};
		}

		ChunkHeader chunk{};
		if ((not FindChunk(*reader, ChunkHeader::fmtChunkID, chunk)) || (chunk.chunkSize < sizeof(FormatHeader)))
		{
			LOG_FAIL("Invalid WAV: missing or incomplete fmt chunk");
			return{};
		}

		FormatHeader format{};
		if (not reader->readFully(&format, sizeof(format)))
		{
			return{};
		}

		int64 remaining = (GetPaddedChunkSize(chunk.chunkSize) - static_cast<int64>(sizeof(format)));
		if (format.formatID == 0xFFFE) // WAVE_FORMAT_EXTENSIBLE
		{
			uint8 extension[24];
			if ((chunk.chunkSize < (sizeof(format) + sizeof(extension)))
				|| (not reader->readFully(extension, sizeof(extension))))
			{
				return{};
			}

			uint16 cbSize;
			std::memcpy(&cbSize, extension, sizeof(cbSize));
			if (cbSize < 22)
			{
				return{};
			}

			// SubFormat GUID の先頭 2 バイトが実際の formatID
			std::memcpy(&format.formatID, (extension + 8), sizeof(format.formatID));
			remaining -= sizeof(extension);
		}

		if ((not SkipBytes(*reader, remaining)) || (not FindChunk(*reader, ChunkHeader::dataChunkID, chunk)))
		{
			return{};
		}

		if (((format.channels != 1) && (format.channels != 2))
			|| (format.bitsPerSample == 0) || ((format.bitsPerSample % 8) != 0))
		{
			LOG_FAIL("Invalid WAV: unsupported channel count or sample size");
			return{};
		}

		const uint32 frameSize = (format.channels * (format.bitsPerSample / 8));
		if (((chunk.chunkSize % frameSize) != 0) || ((reader->size() - reader->getPos()) < chunk.chunkSize))
		{
			LOG_FAIL("Invalid WAV: incomplete frame or data chunk");
			return{};
		}

		const size_t numFrames = (chunk.chunkSize / frameSize);
		if (format.formatID == WAVE_FORMAT_PCM)
		{
			switch (format.bitsPerSample)
			{
			case 8:
				return ReadFrames<uint8, PCMUint8ToFloat32>(*reader, format, numFrames);
			case 16:
				return ReadFrames<int16, PCMInt16ToFloat32>(*reader, format, numFrames);
			case 24:
				return ReadFrames<PCMInt24, PCMInt24ToFloat32>(*reader, format, numFrames);
			case 32:
				return ReadFrames<int32, PCMInt32ToFloat32>(*reader, format, numFrames);
			}
		}
		else if (format.formatID == WAVE_FORMAT_IEEE_FLOAT)
		{
			constexpr auto ToFloat = [](const auto x) { return static_cast<float>(x); };
			if (format.bitsPerSample == 32)
			{
				if (format.channels == 2)
				{
					Wave wave{ numFrames, Arg::sampleRate = format.sampleRate };
					if (not reader->readFully(wave.data(), chunk.chunkSize))
					{
						LOG_FAIL("WAVDecoder: Incomplete sample data");
						return{};
					}

					return wave;
				}

				return ReadFrames<float, ToFloat>(*reader, format, numFrames);
			}
			else if (format.bitsPerSample == 64)
			{
				return ReadFrames<double, ToFloat>(*reader, format, numFrames);
			}
		}

		LOG_FAIL(fmt::format("Unsupported WAV format: formatID = {0}, channels = {1}, bitsPerSample = {2}",
			format.formatID, format.channels, format.bitsPerSample));
		return{};
	}
}
