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

# include "AnimatedWebPStream.hpp"
# include "../AnimatedImageOutput.hpp"
# include <cstring>
# include <span>
# include <utility>

namespace s3d::detail
{
	namespace
	{
		using ErrorCode = AnimatedImageEncodeError;
		constexpr uint32 HeaderSize = (12 + 18 + 14); // RIFF, VP8X, ANIM
		constexpr uint32 MaxFileSize = 0xFFFF'FFFE; // RFC 9649。先頭の 8 バイトを含む。

		void Store24(uint8* dst, const uint32 value) noexcept
		{
			dst[0] = static_cast<uint8>(value);
			dst[1] = static_cast<uint8>(value >> 8);
			dst[2] = static_cast<uint8>(value >> 16);
		}

		void Store32(uint8* dst, const uint32 value) noexcept
		{
			Store24(dst, value);
			dst[3] = static_cast<uint8>(value >> 24);
		}

		[[nodiscard]]
		bool WriteHeader(IWriter& writer, const uint32 fileSize, const Size size, const bool hasAlpha, const uint32 playCount) noexcept
		{
			uint8 header[HeaderSize] = {};
			std::memcpy(header, "RIFF", 4);
			Store32((header + 4), (fileSize - 8));
			std::memcpy((header + 8), "WEBPVP8X", 8);
			header[16] = 10;
			header[20] = (hasAlpha ? 0x12 : 0x02); // Alpha, Animation
			Store24((header + 24), static_cast<uint32>(size.x - 1));
			Store24((header + 27), static_cast<uint32>(size.y - 1));

			std::memcpy((header + 30), "ANIM", 4);
			header[34] = 6;
			// 背景は透明な黒。先頭のフレームでキャンバス全体を置き換える。
			header[42] = static_cast<uint8>(playCount);
			header[43] = static_cast<uint8>(playCount >> 8);
			return Animation::Write(writer, header, HeaderSize);
		}

		// チャンク長にはヘッダと奇数長のパディングを含まない。
		bool ConsumeChunk(std::span<const uint8>& chunks, const char (&type)[5], const uint32 minSize) noexcept
		{
			if ((chunks.size() < 8) || (std::memcmp(chunks.data(), type, 4) != 0))
			{
				return false;
			}
			const uint32 length = (static_cast<uint32>(chunks[4]) | (static_cast<uint32>(chunks[5]) << 8)
				| (static_cast<uint32>(chunks[6]) << 16) | (static_cast<uint32>(chunks[7]) << 24));
			const uint64 bytes = (8ull + length + (length & 1));
			if ((length < minSize) || (chunks.size() < bytes))
			{
				return false;
			}
			chunks = chunks.subspan(static_cast<size_t>(bytes));
			return true;
		}

		// 直前に libwebp が生成した静止画から ANMF に入るチャンク列をパディングごと借用する。
		[[nodiscard]]
		std::span<const uint8> ImageChunks(const WebPMemoryWriter& frame, bool& hasAlpha) noexcept
		{
			if ((frame.size < 12) || (std::memcmp(frame.mem, "RIFF", 4) != 0)
				|| (std::memcmp((frame.mem + 8), "WEBP", 4) != 0))
			{
				return{};
			}
			std::span<const uint8> chunks{ (frame.mem + 12), (frame.size - 12) };
			ConsumeChunk(chunks, "VP8X", 10);
			const auto image = chunks;
			const bool alpha = ConsumeChunk(chunks, "ALPH", 1);
			if (ConsumeChunk(chunks, "VP8 ", 10))
			{
				hasAlpha = alpha;
			}
			else if ((not alpha) && ConsumeChunk(chunks, "VP8L", 5))
			{
				// libwebp は圧縮前に透明画素を検査し、VP8L ヘッダの alpha_is_used に記録する。
				hasAlpha = ((image[8 + 4] & 0x10) != 0);
			}
			else
			{
				return{};
			}
			return (chunks.empty() ? image : std::span<const uint8>{});
		}
	}

	AnimatedImageEncodeError AnimatedWebPStream::open(IWriter& writer, const Size size,
		const Optional<int32> lossyQuality, const uint32 playCount) noexcept
	{
		m_writer = nullptr;
		if (not writer.isOpen())
		{
			return ErrorCode::OpenFailed;
		}
		m_start = Animation::GetPos(writer);
		if ((m_start < 0) || (not Animation::SetPos(writer, m_start)))
		{
			return ErrorCode::SeekFailed;
		}
		if (not WriteHeader(writer, HeaderSize, size, false, playCount))
		{
			return ErrorCode::WriteFailed;
		}
		m_writer = &writer;
		m_size = size;
		m_lossyQuality = lossyQuality;
		m_playCount = playCount;
		m_frames = 0;
		m_fileSize = HeaderSize;
		m_hasAlpha = false;
		return ErrorCode::None_;
	}

	AnimatedImageEncodeError AnimatedWebPStream::writeFrame(const Rect rect, const Color* pixels,
		const size_t strideBytes, const uint32 milliseconds) noexcept
	{
		if (not m_writer)
		{
			return ErrorCode::NotOpen;
		}
		if (((rect.x | rect.y) & 1) || (((m_frames == 0) || m_lossyQuality) && (rect != Rect{ m_size })))
		{
			return ErrorCode::InvalidFrame;
		}
		if (const auto result = compressFrame(rect.size, pixels, strideBytes); result != ErrorCode::None_)
		{
			return result;
		}

		bool hasAlpha = false;
		const auto chunks = ImageChunks(m_frame, hasAlpha);
		if (chunks.empty())
		{
			return ErrorCode::EncodeFailed;
		}

		uint8 header[8 + 16] = { 'A', 'N', 'M', 'F' };
		if ((MaxFileSize - m_fileSize) < (sizeof(header) + chunks.size()))
		{
			return ErrorCode::OutputTooLarge;
		}
		const auto length = static_cast<uint32>(chunks.size());
		Store32((header + 4), (16 + length));
		Store24((header + 8), static_cast<uint32>(rect.x / 2));
		Store24((header + 11), static_cast<uint32>(rect.y / 2));
		Store24((header + 14), static_cast<uint32>(rect.w - 1));
		Store24((header + 17), static_cast<uint32>(rect.h - 1));
		Store24((header + 20), milliseconds);
		header[23] = 0x02; // No blend, no dispose
		if ((not Animation::Write(*m_writer, header, sizeof(header))) || (not Animation::Write(*m_writer, chunks.data(), length)))
		{
			return ErrorCode::WriteFailed;
		}
		m_fileSize += (static_cast<uint32>(sizeof(header)) + length);
		m_hasAlpha |= hasAlpha;
		++m_frames;
		return ErrorCode::None_;
	}

	AnimatedImageEncodeError AnimatedWebPStream::close() noexcept
	{
		IWriter* writer = std::exchange(m_writer, nullptr);
		if (not writer)
		{
			return ErrorCode::NotOpen;
		}
		::WebPMemoryWriterClear(&m_frame);
		if (m_frames == 0)
		{
			return ErrorCode::NoFrames;
		}
		const int64 end = Animation::GetPos(*writer);
		if ((end < m_start) || ((end - m_start) != m_fileSize) || (not Animation::SetPos(*writer, m_start)))
		{
			return ErrorCode::SeekFailed;
		}
		const bool written = WriteHeader(*writer, m_fileSize, m_size, m_hasAlpha, ((m_frames == 1) ? 1 : m_playCount));
		const bool restored = Animation::SetPos(*writer, end);
		if (not written)
		{
			return ErrorCode::WriteFailed;
		}
		return (restored ? ErrorCode::None_ : ErrorCode::SeekFailed);
	}
}
