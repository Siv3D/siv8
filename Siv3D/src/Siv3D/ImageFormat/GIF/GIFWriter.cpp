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
# include <ThirdParty/cgif/cgif_raw.h>
# include <array>
# include <bit>

namespace s3d::detail
{
	namespace
	{
		struct GIFOutput
		{
			IWriter& writer;
			bool failed = false;
		};

		static int WriteGIFChunk(void* context, const uint8* data, const size_t size) noexcept
		{
			auto& output = *static_cast<GIFOutput*>(context);
			// cgif は失敗後も後続のブロックや終端の書き込みを試みる。
			if (output.failed)
			{
				return -1;
			}

			try
			{
				const int64 bytes = static_cast<int64>(size);
				if (output.writer.write(data, bytes) == bytes)
				{
					return 0;
				}
			}
			catch (...)
			{
				// C のコールバックから例外を送出しない。
			}

			output.failed = true;
			return -1;
		}
	}

	bool WriteGIF(IWriter& writer, const Size size, const std::span<const Color> palette, const std::span<uint8> indices)
	{
		// cgif の LZW バッファサイズ計算には 32 ビットの中間値がある。
		static_assert((Image::MaxWidth <= 16384) && (Image::MaxHeight <= 16384));
		if ((size.x <= 0) || (Image::MaxWidth < size.x) || (size.y <= 0) || (Image::MaxHeight < size.y)
			|| (indices.size() != static_cast<size_t>(size.x * size.y)) || palette.empty() || (256 < palette.size()))
		{
			return false;
		}

		CGIFRaw_FrameConfig frame{};
		std::array<uint8, 256 * 3> rgb{};
		for (size_t i = 0; i < palette.size(); ++i)
		{
			const Color color = palette[i];
			rgb[i * 3] = color.r;
			rgb[i * 3 + 1] = color.g;
			rgb[i * 3 + 2] = color.b;
			if (color.a == 0)
			{
				frame.attrFlags = CGIF_RAW_FRAME_ATTR_HAS_TRANS;
				frame.transIndex = static_cast<uint8>(i);
			}
		}

		GIFOutput output{ writer };
		CGIFRaw_Config config{};
		config.pWriteFn = WriteGIFChunk;
		config.pContext = &output;
		config.width = static_cast<uint16>(size.x);
		config.height = static_cast<uint16>(size.y);
		config.pGCT = rgb.data();
		// パディングをまとめて渡し、cgif からの 1 バイトごとの書き込みを避ける。
		config.sizeGCT = static_cast<uint16>(std::bit_ceil(Max<size_t>(2, palette.size())));
		CGIFRaw* const gif = ::cgif_raw_newgif(&config);
		if (not gif)
		{
			return false;
		}

		frame.width = config.width;
		frame.height = config.height;
		frame.pImageData = indices.data();
		const bool added = (::cgif_raw_addframe(gif, &frame) == CGIF_OK);
		const bool closed = (::cgif_raw_close(gif) == CGIF_OK);
		return (added && closed);
	}
}
