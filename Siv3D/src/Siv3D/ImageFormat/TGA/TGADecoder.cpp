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
	namespace
	{
		[[nodiscard]]
		static bool IsSupportedHeader(const TGAHeader& header) noexcept
		{
			return ((header.imageType == 2) && (header.cmapType == 0)
				&& ((header.bpp == 24) || (header.bpp == 32))
				&& ((header.attrib & 0xC0) == 0)
				&& InRange<int32>(header.width, 1, Image::MaxWidth)
				&& InRange<int32>(header.height, 1, Image::MaxHeight));
		}
	}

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
		// TGA has no signature in its first 16 bytes.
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

		if ((not reader.lookaheadFully(&header, sizeof(header))) || (not IsSupportedHeader(header)))
		{
			return{};
		}

		const Size size{ header.width, header.height };
		const auto pixelFormat = ((header.bpp == 24) ? ImagePixelFormat::R8G8B8 : ImagePixelFormat::R8G8B8A8);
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

	Image TGADecoder::decode(std::unique_ptr<IReader> reader, const FilePathView, const PremultiplyAlpha premultiplyAlpha) const
	{
		LOG_SCOPED_DEBUG("TGADecoder::decode()");

		if (not reader)
		{
			return{};
		}

		TGAHeader header;
			
		if ((not reader->readFully(&header, sizeof(header))) || (not IsSupportedHeader(header)))
		{
			LOG_FAIL("❌ TGADecoder::decode(): Invalid or unsupported TGA header");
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

		const int32 width = header.width;
		const int32 height = header.height;
		const int64 rowBytes = (width * (header.bpp / 8));
		if ((reader->size() - reader->getPos()) < (rowBytes * height))
		{
			return{};
		}

		const bool topDown = (header.attrib & 0x20);
		const bool rightToLeft = (header.attrib & 0x10);
		Image image{ width, height };
		Array<uint8> bgrRow((header.bpp == 24) ? rowBytes : 0);

		for (int32 y = 0; y < height; ++y)
		{
			Color* const dst = image[topDown ? y : (height - 1 - y)];

			if (header.bpp == 24)
			{
				if (not reader->readFully(bgrRow.data(), rowBytes))
				{
					return{};
				}

				const uint8* src = bgrRow.data();
				for (int32 x = 0; x < width; ++x)
				{
					dst[x].set(src[2], src[1], src[0]);
					src += 3;
				}
			}
			else if (not reader->readFully(dst, rowBytes))
			{
				return{};
			}

			if (rightToLeft)
			{
				std::reverse(dst, (dst + width));
			}
		}

		if (header.bpp == 32)
		{
			image.bgraToRGBA();

			if (premultiplyAlpha == PremultiplyAlpha::Yes)
			{
				image.premultiplyAlpha();
			}
		}

		LOG_TRACE(fmt::format("Image ({}x{}) decoded", width, height));

		return image;
	}
}
