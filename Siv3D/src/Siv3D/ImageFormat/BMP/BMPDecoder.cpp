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

// Special thanks to @Raclamusi for the BMP decoder implementation
// https://github.com/Siv3D/OpenSiv3D/pull/1207

# include <Siv3D/ImageFormat/BMPDecoder.hpp>
# include <Siv3D/IReader.hpp>
# include <Siv3D/EngineLog.hpp>
# include "BMPHeader.hpp"

namespace s3d
{
	namespace
	{
		struct BMPLayout
		{
			Size size;
			uint32 paletteEntries;
			int64 gap;
		};

		[[nodiscard]]
		static Optional<BMPLayout> ParseBMPHeader(const BMPHeader& header) noexcept
		{
			if ((header.bfType != 0x4D42) || (header.biSize != 40)
				|| (header.biPlanes != 1) || (header.biCompression != 0))
			{
				return{};
			}

			const int32 depth = header.biBitCount;
			if ((depth != 1) && (depth != 4) && (depth != 8)
				&& (depth != 16) && (depth != 24) && (depth != 32))
			{
				return{};
			}

			const int32 width = header.biWidth;
			const int64 height = Abs(static_cast<int64>(header.biHeight));
			if (not InRange(width, 1, Image::MaxWidth)
				|| not InRange<int64>(height, 1, Image::MaxHeight))
			{
				return{};
			}

			uint32 paletteEntries = 0;
			if (depth <= 8)
			{
				const uint32 maxEntries = (1u << depth);
				paletteEntries = ((header.biClrUsed == 0) ? maxEntries : header.biClrUsed);
				if (maxEntries < paletteEntries)
				{
					return{};
				}
			}

			const int64 gap = (static_cast<int64>(header.bfOffBits) - static_cast<int64>(sizeof(BMPHeader)) - paletteEntries * 4);
			if (gap < 0)
			{
				return{};
			}

			return BMPLayout{ { width, static_cast<int32>(height) }, paletteEntries, gap };
		}

		[[nodiscard]]
		static constexpr uint32 Expand5Bits(const uint32 value) noexcept
		{
			return ((value * 255 + 15) / 31);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView BMPDecoder::name() const noexcept
	{
		return U"BMP"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat BMPDecoder::imageFormat() const noexcept
	{
		return ImageFormat::BMP;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool BMPDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		static constexpr uint8 signature[] = { 0x42, 0x4d };

		return (std::memcmp(bytes, signature, sizeof(signature)) == 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> BMPDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"bmp" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getImageInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<ImageInfo> BMPDecoder::getImageInfo(const FilePathView path) const
	{
		return IImageDecoder::getImageInfo(path);
	}

	Optional<ImageInfo> BMPDecoder::getImageInfo(const IReader& reader, const FilePathView) const
	{
		BMPHeader header;

		if (not reader.lookaheadFully(&header, sizeof(header)))
		{
			return{};
		}

		const auto layout = ParseBMPHeader(header);
		if (not layout)
		{
			return{};
		}

		const auto pixelFormat = ((header.biBitCount == 32) ? ImagePixelFormat::R8G8B8X8 : ImagePixelFormat::R8G8B8);
		return ImageInfo{ layout->size, ImageFormat::BMP, pixelFormat, false };
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Image BMPDecoder::decode(const FilePathView path, const PremultiplyAlpha premultiplyAlpha) const
	{
		return IImageDecoder::decode(path, premultiplyAlpha);
	}

	Image BMPDecoder::decode(std::unique_ptr<IReader> reader, const FilePathView, const PremultiplyAlpha) const
	{
		LOG_SCOPED_DEBUG("BMPDecoder::decode()");

		if (not reader)
		{
			return{};
		}

		BMPHeader header;

		if (not reader->readFully(&header, sizeof(header)))
		{
			LOG_FAIL("❌ BMPDecoder::decode(): Failed to read header");
			return{};
		}

		const auto layout = ParseBMPHeader(header);
		if (not layout)
		{
			LOG_FAIL("❌ BMPDecoder::decode(): Invalid or unsupported BMP header");
			return{};
		}

		const uint32 paletteEntries = layout->paletteEntries;
		const size_t paletteBytes = (static_cast<size_t>(paletteEntries) * 4);
		Array<uint8> paletteOwner(paletteBytes);
		const uint8* const palette = paletteOwner.data();

		if (paletteBytes)
		{
			if (not reader->readFully(paletteOwner.data(), paletteBytes))
			{
				LOG_FAIL("❌ BMPDecoder::decode(): Failed to read palette");
				return{};
			}
		}

		if (layout->gap)
		{
			const int64 pos = reader->getPos();

			if ((reader->skip(layout->gap) - pos) != layout->gap)
			{
				LOG_FAIL("❌ BMPDecoder::decode(): Failed to seek to pixel data");
				return{};
			}
		}

		const int32 depth = header.biBitCount;
		const int32 width = layout->size.x;
		const int32 height = layout->size.y;
		const bool reverse = (0 < header.biHeight);
		const int32 rowSize = (((width * depth + 31) / 32) * 4);
		if ((reader->size() - reader->getPos()) < (static_cast<int64>(rowSize) * height))
		{
			return{};
		}

		Image image{ width, height };
		Array<uint8> bufferOwner(rowSize);
		uint8* const buffer = bufferOwner.data();

		LOG_TRACE(fmt::format("BMPHeader::biBitCount: {}", depth));

		const auto setPaletteColor = [&](Color& dst, const size_t index) -> bool
		{
			if (paletteEntries <= index)
			{
				LOG_FAIL("❌ BMPDecoder::decode(): Palette index is out of range");
				return false;
			}

			const uint8* const src = (palette + (index * 4));
			dst.set(src[2], src[1], src[0]);
			return true;
		};

		switch (depth)
		{
		case 1:
			{
				for (int32 y = 0; y < height; ++y)
				{
					if (not reader->readFully(buffer, rowSize))
					{
						LOG_FAIL("❌ BMPDecoder::decode(): Failed to read pixel data");
						return{};
					}

					const uint8* tmp = buffer;
					Color* pDst = image[reverse ? (height - 1 - y) : y];

					for (int32 x = 0; x < width; x += 8)
					{
						const int32 n = Min(8, (width - x));

						for (int32 i = 0; i < n; ++i)
						{
							const size_t index = ((*tmp >> (7 - i)) & 1);

							if (not setPaletteColor(*pDst, index))
							{
								return{};
							}

							++pDst;
						}

						++tmp;
					}
				}

				break;
			}
		case 4:
			{
				for (int32 y = 0; y < height; ++y)
				{
					if (not reader->readFully(buffer, rowSize))
					{
						LOG_FAIL("❌ BMPDecoder::decode(): Failed to read pixel data");
						return{};
					}

					const uint8* tmp = buffer;
					Color* pDst = image[reverse ? (height - 1 - y) : y];
					const int32 w = (width - 1);

					for (int32 x = 0; x < w; x += 2)
					{
						const size_t index1 = ((*tmp >> 4) & 0x0f);
						const size_t index2 = (*tmp & 0x0f);

						if (not setPaletteColor(*pDst, index1))
						{
							return{};
						}

						++pDst;

						if (not setPaletteColor(*pDst, index2))
						{
							return{};
						}

						++pDst;
						++tmp;
					}

					if (width & 1)
					{
						const size_t index = ((*tmp >> 4) & 0x0f);

						if (not setPaletteColor(*pDst, index))
						{
							return{};
						}

						++pDst;
					}
				}

				break;
			}
		case 8:
			{
				for (int32 y = 0; y < height; ++y)
				{
					if (not reader->readFully(buffer, rowSize))
					{
						LOG_FAIL("❌ BMPDecoder::decode(): Failed to read pixel data");
						return{};
					}

					const uint8* tmp = buffer;
					Color* const pDstLine = image[reverse ? (height - 1 - y) : y];
					const Color* const pDstEnd = (pDstLine + width);

					for (Color* pDst = pDstLine; pDst != pDstEnd; ++pDst)
					{
						const size_t index = static_cast<size_t>(*tmp++);

						if (not setPaletteColor(*pDst, index))
						{
							return{};
						}
					}
				}

				break;
			}
		case 16:
			{
				for (int32 y = 0; y < height; ++y)
				{
					if (not reader->readFully(buffer, rowSize))
					{
						LOG_FAIL("❌ BMPDecoder::decode(): Failed to read pixel data");
						return{};
					}

					const uint8* pSrc = buffer;
					Color* const pDstLine = image[reverse ? (height - 1 - y) : y];
					const Color* const pDstEnd = (pDstLine + width);

					for (Color* pDst = pDstLine; pDst != pDstEnd; ++pDst)
					{
						const uint16 pixel = static_cast<uint16>(pSrc[0] | (pSrc[1] << 8));

						// BI_RGB uses RGB555. The high bit is unused.
						pDst->set(Expand5Bits((pixel >> 10) & 31), Expand5Bits((pixel >> 5) & 31), Expand5Bits(pixel & 31));

						pSrc += 2;
					}
				}

				break;
			}
		case 24:
		case 32:
			{
				const size_t depthBytes = (depth / 8);

				for (int32 y = 0; y < height; ++y)
				{
					if (not reader->readFully(buffer, rowSize))
					{
						LOG_FAIL("❌ BMPDecoder::decode(): Failed to read pixel data");
						return{};
					}

					const uint8* pSrc = buffer;
					Color* const pDstLine = image[reverse ? (height - 1 - y) : y];
					const Color* const pDstEnd = (pDstLine + width);

					for (Color* pDst = pDstLine; pDst != pDstEnd; ++pDst)
					{
						pDst->set(pSrc[2], pSrc[1], pSrc[0]);

						pSrc += depthBytes;
					}
				}

				break;
			}
		default:
			{
				LOG_FAIL("❌ BMPDecoder::decode(): BMPHeader::biBitCount is invalid");
				return{};
			}
		}

		LOG_TRACE(fmt::format("Image ({}x{}) decoded", width, height));

		return image;
	}
}
