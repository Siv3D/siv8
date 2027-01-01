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

# include "GIFWriter.hpp"
# include <Siv3D/IWriter.hpp>
# include <algorithm>
# include <bit>

namespace s3d::detail
{
	int GIFStream::WriteChunk(void* context, const uint8* data, const size_t size) noexcept
	{
		auto& stream = *static_cast<GIFStream*>(context);
		// cgif は失敗後も後続のブロックや終端の書き込みを試みる。
		if (not stream.m_writer)
		{
			return -1;
		}

		try
		{
			const int64 bytes = static_cast<int64>(size);
			if (stream.m_writer->write(data, bytes) == bytes)
			{
				return 0;
			}
		}
		catch (...)
		{
			// C のコールバックから例外を送出しない。
		}

		stream.m_writer = nullptr;
		stream.m_error = AnimatedGIFEncodeError::WriteFailed;
		return -1;
	}

	uint16 GIFStream::packPalette(const std::span<const Color> palette, int32& transparent) noexcept
	{
		transparent = -1;
		for (size_t i = 0; i < palette.size(); ++i)
		{
			const Color color = palette[i];
			m_rgb[i * 3] = color.r;
			m_rgb[i * 3 + 1] = color.g;
			m_rgb[i * 3 + 2] = color.b;
			if (color.a == 0)
			{
				transparent = static_cast<int32>(i);
			}
		}

		// パディングをまとめて渡し、cgif からの 1 バイトごとの書き込みを避ける。
		const size_t count = std::bit_ceil(Max<size_t>(2, palette.size()));
		std::fill((m_rgb.data() + palette.size() * 3), (m_rgb.data() + count * 3), uint8{ 0 });
		return static_cast<uint16>(count);
	}

	bool GIFStream::openImpl(IWriter& writer, const Size size, const std::span<const Color> globalPalette,
		const uint32 playCount, const bool animated) noexcept
	{
		cancel();
		m_error = AnimatedGIFEncodeError::None_;
		m_globalTransparent = -1;

		// cgif の LZW バッファサイズ計算には 32 ビットの中間値がある。
		static_assert((Image::MaxWidth <= 16384) && (Image::MaxHeight <= 16384));
		if ((size.x <= 0) || (Image::MaxWidth < size.x) || (size.y <= 0) || (Image::MaxHeight < size.y))
		{
			return fail(AnimatedGIFEncodeError::InvalidSize);
		}
		if ((256 < globalPalette.size()) || (65'536 < playCount))
		{
			return fail(AnimatedGIFEncodeError::InvalidOptions);
		}

		CGIFRaw_Config config{};
		config.pWriteFn = WriteChunk;
		config.pContext = this;
		config.width = static_cast<uint16>(size.x);
		config.height = static_cast<uint16>(size.y);
		if (animated)
		{
			// GIF のループ拡張は初回を含まない繰り返し数。1 回だけ再生するときは拡張を省く。
			config.attrFlags = CGIF_RAW_ATTR_IS_ANIMATED;
			if (playCount == 1)
			{
				config.attrFlags |= CGIF_RAW_ATTR_NO_LOOP;
			}
			else if (playCount != 0)
			{
				config.numLoops = static_cast<uint16>(playCount - 1);
			}
		}
		if (not globalPalette.empty())
		{
			config.pGCT = m_rgb.data();
			config.sizeGCT = packPalette(globalPalette, m_globalTransparent);
		}

		m_writer = &writer;
		m_gif = ::cgif_raw_newgif(&config);
		if (not m_gif)
		{
			// 書き込みの失敗はコールバックで記録済み。設定の検査後に残る失敗要因はメモリ確保。
			return fail(AnimatedGIFEncodeError::OutOfMemory);
		}
		return true;
	}

	bool GIFStream::writeFrame(const Rect rect, const std::span<uint8> indices, const std::span<const Color> localPalette,
		const uint16 delay, const bool restoreBackground) noexcept
	{
		if (not m_gif)
		{
			return fail(AnimatedGIFEncodeError::NotOpen);
		}

		const auto& config = m_gif->config;
		if ((rect.x < 0) || (rect.y < 0) || (rect.w <= 0) || (rect.h <= 0)
			|| ((config.width - rect.x) < rect.w) || ((config.height - rect.y) < rect.h)
			|| (indices.size() != (static_cast<size_t>(rect.w) * rect.h)) || (256 < localPalette.size())
			|| (localPalette.empty() && (config.sizeGCT == 0)))
		{
			return fail(AnimatedGIFEncodeError::InvalidFrame);
		}

		CGIFRaw_FrameConfig frame{};
		frame.left = static_cast<uint16>(rect.x);
		frame.top = static_cast<uint16>(rect.y);
		frame.width = static_cast<uint16>(rect.w);
		frame.height = static_cast<uint16>(rect.h);
		frame.pImageData = indices.data();
		frame.delay = delay;
		if (config.attrFlags & CGIF_RAW_ATTR_IS_ANIMATED)
		{
			frame.disposalMethod = static_cast<uint8>(restoreBackground ? DISPOSAL_METHOD_BACKGROUND : DISPOSAL_METHOD_LEAVE);
		}

		int32 transparent = m_globalTransparent;
		if (not localPalette.empty())
		{
			// 共通パレットは open 時に出力済みなので同じ領域を再利用できる。
			frame.pLCT = m_rgb.data();
			frame.sizeLCT = packPalette(localPalette, transparent);
		}
		if (0 <= transparent)
		{
			frame.attrFlags = CGIF_RAW_FRAME_ATTR_HAS_TRANS;
			frame.transIndex = static_cast<uint8>(transparent);
		}

		const auto result = ::cgif_raw_addframe(m_gif, &frame);
		if (result != CGIF_OK)
		{
			return fail((result == CGIF_EALLOC) ? AnimatedGIFEncodeError::OutOfMemory : AnimatedGIFEncodeError::EncodeFailed);
		}
		return true;
	}

	bool GIFStream::close() noexcept
	{
		if (not m_gif)
		{
			return (m_error == AnimatedGIFEncodeError::None_);
		}
		if (m_gif->curResult == CGIF_PENDING)
		{
			return fail(AnimatedGIFEncodeError::NoFrames);
		}

		const auto result = ::cgif_raw_close(m_gif);
		m_gif = nullptr;
		m_writer = nullptr;
		if (result != CGIF_OK)
		{
			return fail(AnimatedGIFEncodeError::WriteFailed);
		}
		return true;
	}

	void GIFStream::cancel() noexcept
	{
		// cgif_raw_close は解放時に必ず終端を書こうとするため、先に出力先を切り離す。
		m_writer = nullptr;
		if (m_gif)
		{
			::cgif_raw_close(m_gif);
			m_gif = nullptr;
		}
	}

	bool GIFStream::fail(const AnimatedGIFEncodeError error) noexcept
	{
		if (m_error == AnimatedGIFEncodeError::None_)
		{
			m_error = error;
		}
		cancel();
		return false;
	}

	bool WriteGIF(IWriter& writer, const Size size, const std::span<const Color> palette, const std::span<uint8> indices)
	{
		if (palette.empty() || (indices.size() != (static_cast<size_t>(size.x) * static_cast<size_t>(size.y))))
		{
			return false;
		}

		GIFStream stream;
		return (stream.openImpl(writer, size, palette, 1, false)
			&& stream.writeFrame(Rect{ size }, indices, {}, 0, false)
			&& stream.close());
	}
}
