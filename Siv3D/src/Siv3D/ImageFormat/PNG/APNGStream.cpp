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

# include "APNGStream.hpp"
# include <Siv3D/IWriter.hpp>
# include <cstring>
# include <utility>
# if SIV3D_PLATFORM(WINDOWS) | SIV3D_PLATFORM(MACOS) | SIV3D_PLATFORM(WEB)
#	include <ThirdParty-prebuilt/libpng/png.h>
#	include <ThirdParty-prebuilt/zlib/zlib.h>
# else
#	include <png.h>
#	include <zlib.h>
# endif

namespace s3d::detail
{
	namespace
	{
		using ErrorCode = AnimatedImageEncodeError;

		// 借用した出力先からの例外を libpng のコールバックに持ち込まない。
		[[nodiscard]]
		bool Write(IWriter& writer, const uint8* data, const uint32 length) noexcept
		{
			try
			{
				return (writer.write(data, length) == length);
			}
			catch (...)
			{
				return false;
			}
		}

		[[nodiscard]]
		int64 GetPos(const IWriter& writer) noexcept
		{
			try
			{
				return writer.getPos();
			}
			catch (...)
			{
				return -1;
			}
		}

		[[nodiscard]]
		bool SetPos(IWriter& writer, const int64 pos) noexcept
		{
			try
			{
				return writer.setPos(pos);
			}
			catch (...)
			{
				return false;
			}
		}

		[[nodiscard]]
		bool WriteChunk(IWriter& writer, const char (&type)[5], const uint8* data, const uint32 length,
			const uint32* sequence = nullptr) noexcept
		{
			// fcTL と fdAT の連番はチャンクデータの先頭に含める。圧縮データ自体はコピーしない。
			uint8 header[12];
			const uint32 headerSize = (sequence ? 12 : 8);
			::png_save_uint_32(header, (length + (headerSize - 8)));
			std::memcpy((header + 4), type, 4);
			if (sequence)
			{
				::png_save_uint_32((header + 8), *sequence);
			}

			auto crc = ::crc32(0, (header + 4), (headerSize - 4));
			if (length)
			{
				crc = ::crc32(crc, data, length);
			}
			uint8 trailer[4];
			::png_save_uint_32(trailer, static_cast<uint32>(crc));

			return (Write(writer, header, headerSize)
				&& ((length == 0) || Write(writer, data, length))
				&& Write(writer, trailer, sizeof(trailer)));
		}

		[[nodiscard]]
		bool WriteAnimationControl(IWriter& writer, const uint32 frameCount, const uint32 playCount) noexcept
		{
			uint8 data[8];
			::png_save_uint_32(data, frameCount);
			::png_save_uint_32((data + 4), ((frameCount == 1) ? 1 : playCount));
			return WriteChunk(writer, "acTL", data, sizeof(data));
		}
	}

	AnimatedImageEncodeError APNGStream::open(IWriter& writer, const Size size, const PNGFilter filter,
		const int32 compressionLevel, const uint32 playCount, const uint32 frameCount) noexcept
	{
		m_writer = nullptr;
		if (not writer.isOpen())
		{
			return ErrorCode::OpenFailed;
		}
		// PNG の 4 バイト整数は上限が 2^31 - 1。2 枚目以降は 1 枚に最低 2 つの連番を使う。
		if (((PNG_UINT_31_MAX / 2) + 1) < frameCount)
		{
			return ErrorCode::OutputTooLarge;
		}

		if (frameCount == 0)
		{
			const int64 start = GetPos(writer);
			if ((start < 0) || (not SetPos(writer, start)))
			{
				return ErrorCode::SeekFailed;
			}
		}

		static constexpr uint8 Signature[] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
		uint8 header[13] = {};
		::png_save_uint_32(header, static_cast<uint32>(size.x));
		::png_save_uint_32((header + 4), static_cast<uint32>(size.y));
		header[8] = 8;
		header[9] = PNG_COLOR_TYPE_RGB_ALPHA;
		if ((not Write(writer, Signature, sizeof(Signature))) || (not WriteChunk(writer, "IHDR", header, sizeof(header))))
		{
			return ErrorCode::WriteFailed;
		}

		if (frameCount == 0)
		{
			m_controlPos = GetPos(writer);
			if (m_controlPos < 0)
			{
				return ErrorCode::SeekFailed;
			}
		}
		if (not WriteAnimationControl(writer, frameCount, playCount))
		{
			return ErrorCode::WriteFailed;
		}

		m_writer = &writer;
		m_size = size;
		m_filter = filter;
		m_compressionLevel = compressionLevel;
		m_playCount = playCount;
		m_declaredFrames = frameCount;
		m_frames = 0;
		m_sequence = 0;
		return ErrorCode::None_;
	}

	AnimatedImageEncodeError APNGStream::writeFrame(const Rect rect, const Color* pixels, const size_t strideBytes,
		const uint16 numerator, const uint16 denominator) noexcept
	{
		if (not m_writer)
		{
			return ErrorCode::NotOpen;
		}
		if (((m_frames == 0) && (rect != Rect{ m_size })) || (m_declaredFrames && (m_frames == m_declaredFrames)))
		{
			return ErrorCode::InvalidFrame;
		}
		if (PNG_UINT_31_MAX <= m_sequence)
		{
			return ErrorCode::OutputTooLarge;
		}

		// dispose_op = NONE, blend_op = SOURCE。半透明や透明への変化も含め矩形内を置き換える。
		uint8 control[22] = {};
		::png_save_uint_32(control, static_cast<uint32>(rect.w));
		::png_save_uint_32((control + 4), static_cast<uint32>(rect.h));
		::png_save_uint_32((control + 8), static_cast<uint32>(rect.x));
		::png_save_uint_32((control + 12), static_cast<uint32>(rect.y));
		::png_save_uint_16((control + 16), numerator);
		::png_save_uint_16((control + 18), denominator);
		if (not WriteChunk(*m_writer, "fcTL", control, sizeof(control), &m_sequence))
		{
			return ErrorCode::WriteFailed;
		}
		++m_sequence;

		const auto result = compressFrame(rect.size, pixels, strideBytes);
		if (result == ErrorCode::None_)
		{
			++m_frames;
		}
		return result;
	}

	AnimatedImageEncodeError APNGStream::writeImageData(const uint8* data, const size_t length) noexcept
	{
		const bool first = (m_frames == 0);
		if ((length > (PNG_UINT_31_MAX - 4)) || (PNG_UINT_31_MAX < m_sequence))
		{
			return ErrorCode::OutputTooLarge;
		}
		if (not WriteChunk(*m_writer, (first ? "IDAT" : "fdAT"), data, static_cast<uint32>(length),
			(first ? nullptr : &m_sequence)))
		{
			return ErrorCode::WriteFailed;
		}
		if (not first)
		{
			++m_sequence;
		}
		return ErrorCode::None_;
	}

	AnimatedImageEncodeError APNGStream::close() noexcept
	{
		IWriter* writer = std::exchange(m_writer, nullptr);
		if (not writer)
		{
			return ErrorCode::NotOpen;
		}
		if (m_frames == 0)
		{
			return ErrorCode::NoFrames;
		}
		if (m_declaredFrames && (m_declaredFrames != m_frames))
		{
			return ErrorCode::InvalidFrame;
		}
		if (not WriteChunk(*writer, "IEND", nullptr, 0))
		{
			return ErrorCode::WriteFailed;
		}
		if (m_declaredFrames == 0)
		{
			const int64 end = GetPos(*writer);
			if ((end < 0) || (not SetPos(*writer, m_controlPos)))
			{
				return ErrorCode::SeekFailed;
			}
			const bool written = WriteAnimationControl(*writer, m_frames, m_playCount);
			const bool restored = SetPos(*writer, end);
			if (not written)
			{
				return ErrorCode::WriteFailed;
			}
			if (not restored)
			{
				return ErrorCode::SeekFailed;
			}
		}
		return ErrorCode::None_;
	}
}
