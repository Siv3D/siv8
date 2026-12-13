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

# include <Siv3D/ImageFormat/TGADecoder.hpp>
# include <Siv3D/IReader.hpp>
# include <Siv3D/EngineLog.hpp>
# include "TGAHeader.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView TGADecoder::name() const noexcept
	{
		return U"TGA"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat TGADecoder::imageFormat() const noexcept
	{
		return ImageFormat::TGA;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool TGADecoder::isHeader(const uint8(&)[RequiredHeaderBytes]) const noexcept
	{
		// [Siv3D ToDo]
		return false;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> TGADecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"tga" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getImageInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<ImageInfo> TGADecoder::getImageInfo(const FilePathView path) const
	{
		return IImageDecoder::getImageInfo(path);
	}

	Optional<ImageInfo> TGADecoder::getImageInfo(const IReader& reader, const FilePathView) const
	{
		TGAHeader header;

		if (not reader.lookaheadFully(&header, sizeof(header)))
		{
			LOG_FAIL("❌ TGADecoder::getImageInfo(): Failed to load the header");
			return{};
		}

		const Size size{ header.width, header.height };
		
		ImagePixelFormat pixelFormat = ImagePixelFormat::Unknown;

		if (header.imageType == 2)
		{
			if (header.bpp == 24)
			{
				pixelFormat = ImagePixelFormat::R8G8B8X8;
			}
			else if (header.bpp == 32)
			{
				pixelFormat = ImagePixelFormat::R8G8B8A8;
			}
		}

		return ImageInfo{ size, ImageFormat::TGA, pixelFormat, false };
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Image TGADecoder::decode(const FilePathView path, const PremultiplyAlpha premultiplyAlpha) const
	{
		return IImageDecoder::decode(path, premultiplyAlpha);
	}

	Image TGADecoder::decode(std::unique_ptr<IReader> reader, const FilePathView, const PremultiplyAlpha) const
	{
		LOG_SCOPED_DEBUG("TGADecoder::decode()");

		if (not reader)
		{
			return{};
		}

		TGAHeader header;
			
		if (not reader->readFully(&header, sizeof(header)))
		{
			return{};
		}

		if ((header.imageType != 2) || header.cmapType
			|| ((header.bpp != 24) && (header.bpp != 32))
			|| not InRange<int32>(header.width, 1, Image::MaxWidth)
			|| not InRange<int32>(header.height, 1, Image::MaxHeight))
		{
			return{};
		}

		if (header.descLen)
		{
			const int64 pos = reader->getPos();

			if ((reader->skip(header.descLen) - pos) != header.descLen)
			{
				return{};
			}
		}

		const int32 width		= header.width;
		const int32 height		= header.height;
		const int32 pixelSize	= (header.bpp / 8);
		const int64 dataBytes	= (static_cast<int64>(width) * height * pixelSize);
		const bool reversed		= !(header.attrib & 0x20);

		std::unique_ptr<uint8[]> readPixels;
		try
		{
			readPixels = std::make_unique_for_overwrite<uint8[]>(dataBytes);
		}
		catch (const std::bad_alloc&)
		{
			return{};
		}

		if (not reader->readFully(readPixels.get(), dataBytes))
		{
			LOG_FAIL("TGADecoder::decode(): Failed to read pixel data");
			return{};
		}

		Image image{ Size{ width, height }, Color{ 255 } };

		switch (header.bpp)
		{
		case 24:
			{
				const uint8* pSrc = &readPixels[0];

				for (int32 y = 0; y < height; ++y)
				{
					Color* pDst = image[reversed ? (height - 1 - y) : y];

					for (int32 x = 0; x < width; ++x)
					{
						pDst->set(pSrc[2], pSrc[1], pSrc[0]);
						pSrc += 3;
						++pDst;
					}
				}

				break;
			}
		case 32:
			{
				const uint8* pSrc = &readPixels[0];

				for (int32 y = 0; y < height; ++y)
				{
					Color* pDst = image[reversed ? (height - 1 - y) : y];

					for (int32 x = 0; x < width; ++x)
					{
						pDst->set(pSrc[2], pSrc[1], pSrc[0], pSrc[3]);
						pSrc += 4;
						++pDst;
					}
				}

				break;
			}
		}

		LOG_TRACE(fmt::format("Image ({}x{}) decoded", width, height));

		return image;
	}
}
