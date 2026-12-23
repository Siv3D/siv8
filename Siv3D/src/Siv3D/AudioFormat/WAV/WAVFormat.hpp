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

# pragma once
# include <Siv3D/Types.hpp>

namespace s3d
{
	struct RIFFHeader
	{
		uint8 riff[4];
		uint32 fileSize;
		uint8 type[4];

		static constexpr uint8 RIFFSignature[] = { 'R', 'I', 'F', 'F' };
		static constexpr uint8 WAVEFormat[] = { 'W', 'A', 'V', 'E' };
	};
	static_assert(sizeof(RIFFHeader) == 12);

	struct ChunkHeader
	{
		uint8 chunkID[4];
		uint32 chunkSize;

		static constexpr uint8 fmtChunkID[] = { 'f', 'm', 't', ' ' };
		static constexpr uint8 dataChunkID[] = { 'd', 'a', 't', 'a' };
	};
	static_assert(sizeof(ChunkHeader) == 8);

	struct FormatHeader
	{
		uint16 formatID;
		uint16 channels;
		uint32 sampleRate;
		uint32 bytePerSec;
		uint16 blockAlign;
		uint16 bitsPerSample;
	};
	static_assert(sizeof(FormatHeader) == 16);

	struct PCMInt24
	{
		uint8 b[3];
	};
	static_assert(sizeof(PCMInt24) == 3);

	inline constexpr uint16 WAVE_FORMAT_PCM = 0x0001;
	inline constexpr uint16 WAVE_FORMAT_IEEE_FLOAT = 0x0003;

	template <size_t Size>
	[[nodiscard]]
	bool MemEqual(const uint8(&lhs)[Size], const uint8(&rhs)[Size]) noexcept
	{
		return (std::memcmp(lhs, rhs, Size) == 0);
	}
}
