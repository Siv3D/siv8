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
# include "Siv3DTest.hpp"
# include <cstring>
# include <string_view>

namespace s3d::Test
{
	// MPEG-1 Layer III, 32 kbit/s at 48 kHz. Each audio packet produces 1,152 PCM frames.
	inline Blob MakeSilentMP3(const size_t packets, const bool withFrameCount, const bool stereo = false)
	{
		constexpr size_t PacketBytes = 96;
		Blob bytes{ (packets + withFrameCount) * PacketBytes };
		const uint8 header[] = { 0xFF, 0xFB, 0x14, static_cast<uint8>(stereo ? 0 : 0xC0) };
		for (size_t i = 0; i < bytes.size(); i += PacketBytes)
		{
			std::memcpy((bytes.data() + i), header, sizeof(header));
		}

		if (withFrameCount)
		{
			// The optional Info packet precedes the counted audio packets.
			const uint8 tag[] = { 'I', 'n', 'f', 'o', 0, 0, 0, 1, static_cast<uint8>(packets >> 24),
				static_cast<uint8>(packets >> 16), static_cast<uint8>(packets >> 8), static_cast<uint8>(packets) };
			std::memcpy((bytes.data() + (stereo ? 36 : 21)), tag, sizeof(tag));
		}

		return bytes;
	}

	// Use a synthetic stereo signal so seeks must restore the synthesis history of both channels.
	inline Blob MakeMP3Signal(const size_t packets, const bool withFrameCount = true)
	{
		Blob bytes = MakeSilentMP3(packets, withFrameCount, true);
		// Two granules per channel, each with 8 data bits, 2 coefficient pairs, global gain 197
		// and Huffman table 1. No scalefactors or bit reservoir.
		constexpr uint8 SideInfo[] = {
			0, 0, 0, 8, 1, 0x62, 0x80, 0x20, 0, 0, 1, 0, 0x2C, 0x50, 4, 0,
			0, 0, 0x20, 5, 0x8A, 0, 0x80, 0, 0, 4, 0, 0xB1, 0x40, 0x10, 0, 0
		};
		uint32 state = 12345;
		for (size_t i = (withFrameCount ? 96 : 0); i < bytes.size(); i += 96)
		{
			std::memcpy((bytes.data() + i + 4), SideInfo, sizeof(SideInfo));
			for (size_t j = 0; j < 4; ++j)
			{
				// Vary the three sign bits in 01s 000ss for the pairs (1, 0) and (1, 1).
				state = (state * 1664525u + 1013904223u);
				bytes.data()[i + 36 + j] = static_cast<Byte>(0x40 | ((state >> 24) & 0x23));
			}
		}
		return bytes;
	}

	// Set the two 12-bit LAME fields in a stereo Info or Xing packet, optionally omitting its frame count.
	inline void SetStereoMP3Trim(Blob& bytes, const bool withFrameCount, const uint32 delay, const uint32 padding)
	{
		Byte* const tag = (bytes.data() + 36);
		tag[7] = Byte{ static_cast<uint8>(withFrameCount) };
		Byte* const lame = (tag + (withFrameCount ? 12 : 8));
		std::memcpy(lame, "LAME3.100", 9);
		lame[21] = static_cast<Byte>(delay >> 4);
		lame[22] = static_cast<Byte>(((delay & 0xF) << 4) | (padding >> 8));
		lame[23] = static_cast<Byte>(padding & 0xFF);
	}

	class LimitedWriter final : public MemoryWriter
	{
	public:

		explicit LimitedWriter(const int64 limit) : m_limit{ limit } {}

		using MemoryWriter::write;

		int64 write(const void* src, const int64 bytes) override
		{
			const int64 accepted = Min(bytes, (m_limit - getPos()));
			shortWrites += (accepted < bytes);
			return MemoryWriter::write(src, accepted);
		}

		int32 shortWrites = 0;

	private:

		int64 m_limit;
	};

	// Preserve the advertised size even when the stream stops early.
	class ChunkedReader final : public MemoryViewReader
	{
	public:

		ChunkedReader(const Blob& blob, const int64 stop)
			: MemoryViewReader{ blob.data(), blob.size() }
			, m_stop{ stop } {}

		explicit ChunkedReader(const std::string_view bytes)
			: MemoryViewReader{ bytes.data(), bytes.size() }
			, m_stop{ static_cast<int64>(bytes.size()) } {}

		using MemoryViewReader::read;
		using MemoryViewReader::lookahead;

		int64 read(void* dst, const int64 bytes) override
		{
			return MemoryViewReader::read(dst, Min<int64>(3, bytes, (m_stop - getPos())));
		}

		int64 read(void* dst, const int64 pos, const int64 bytes) override
		{
			return MemoryViewReader::read(dst, pos, Min<int64>(3, bytes, (m_stop - pos)));
		}

		int64 lookahead(void* dst, const int64 bytes) const override
		{
			return lookahead(dst, getPos(), bytes);
		}

		int64 lookahead(void* dst, const int64 pos, const int64 bytes) const override
		{
			return MemoryViewReader::lookahead(dst, pos, Min<int64>(3, bytes, (m_stop - pos)));
		}

	private:

		int64 m_stop;
	};
}
