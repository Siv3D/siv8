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

# include <Siv3D/ImageFormat/JPEGDecoder.hpp>
# include <Siv3D/IReader.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <utility>
# include <Siv3D/EngineLog.hpp>
# if SIV3D_PLATFORM(WINDOWS) | SIV3D_PLATFORM(MACOS) | SIV3D_PLATFORM(WEB)
#	include <ThirdParty-prebuilt/libjpeg-turbo/turbojpeg.h>
# else
#	include <turbojpeg.h>
# endif

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView JPEGDecoder::name() const noexcept
	{
		return U"JPEG"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat JPEGDecoder::imageFormat() const noexcept
	{
		return ImageFormat::JPEG;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool JPEGDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		static constexpr uint8 JFIF_SIGN0[] = { 0xFF, 0xD8, 0xFF, 0xE0 };
		static constexpr uint8 JFIF_SIGN1[] = { 'J', 'F', 'I', 'F' };
		static constexpr uint8 EXIF_SIGN0[] = { 0xFF, 0xD8, 0xFF, 0xE1 };
		static constexpr uint8 EXIF_SIGN1[] = { 'E', 'x', 'i', 'f' };

		return (((std::memcmp(bytes, JFIF_SIGN0, sizeof(JFIF_SIGN0)) == 0) && (std::memcmp((bytes + 6), JFIF_SIGN1, sizeof(JFIF_SIGN1)) == 0))
			|| ((std::memcmp(bytes, EXIF_SIGN0, sizeof(EXIF_SIGN0)) == 0) && (std::memcmp((bytes + 6), EXIF_SIGN1, sizeof(EXIF_SIGN1)) == 0)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> JPEGDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 2> Extensions = { U"jpg", U"jpeg" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getImageInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<ImageInfo> JPEGDecoder::getImageInfo(const FilePathView path) const
	{
		return IImageDecoder::getImageInfo(path);
	}

	Optional<ImageInfo> JPEGDecoder::getImageInfo(const IReader& reader, const FilePathView) const
	{
		uint8 signature[2];

		if ((not reader.lookaheadFully(signature, sizeof(signature)))
			|| (signature[0] != 0xFF) || (signature[1] != 0xD8))
		{
			return none;
		}

		int64 pos = (reader.getPos() + sizeof(signature));
		const int64 end = reader.size();

		// Walk length-prefixed segments up to the first Start Of Frame marker.
		uint8 segment[9];
		while (static_cast<int64>(sizeof(segment)) <= (end - pos))
		{
			if ((not reader.lookaheadFully(segment, pos, sizeof(segment))) || (segment[0] != 0xFF))
			{
				return none;
			}

			const uint8 marker = segment[1];
			if (marker == 0xFF) // Fill byte before a marker
			{
				++pos;
				continue;
			}

			const int32 length = ((segment[2] << 8) + segment[3]);

			if ((marker == 0xD9) || (marker == 0xDA)
				|| (length < 2) || ((end - pos) < (2 + length)))
			{
				return none;
			}

			if (InRange<uint8>(marker, 0xC0, 0xCF)
				&& (marker != 0xC4) && (marker != 0xC8) && (marker != 0xCC))
			{
				const int32 width	= ((segment[7] << 8) + segment[8]);
				const int32 height	= ((segment[5] << 8) + segment[6]);

				if ((length < 8) || (width == 0) || (height == 0))
				{
					return none;
				}

				return ImageInfo{ Size{ width, height }, ImageFormat::JPEG, ImagePixelFormat::R8G8B8, false };
			}

			pos += (2 + length);
		}

		return none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Image JPEGDecoder::decode(const FilePathView path, const PremultiplyAlpha premultiplyAlpha) const
	{
		return IImageDecoder::decode(path, premultiplyAlpha);
	}

	Image JPEGDecoder::decode(std::unique_ptr<IReader> reader, const FilePathView, const PremultiplyAlpha) const
	{
		LOG_SCOPED_DEBUG("JPEGDecoder::decode()");

		if ((not reader) || (not reader->isOpen()))
		{
			return{};
		}

		const int64 remaining = (reader->size() - reader->getPos());

		if ((remaining <= 0) || (not std::in_range<unsigned long>(remaining)))
		{
			return{};
		}

		const auto size = static_cast<unsigned long>(remaining);
		const auto buffer = std::make_unique_for_overwrite<uint8[]>(size);

		if (not reader->readFully(buffer.get(), remaining))
		{
			LOG_FAIL("JPEGDecoder::decode(): Failed to read JPEG data");
			return{};
		}

		const tjhandle tj = ::tjInitDecompress();

		if (not tj)
		{
			return{};
		}

		ScopeExit cleanup = [&]() { ::tjDestroy(tj); };

		int width, height;

		if ((::tjDecompressHeader(tj, buffer.get(), size, &width, &height) != 0)
			|| not InRange(width, 1, Image::MaxWidth)
			|| not InRange(height, 1, Image::MaxHeight))
		{
			LOG_FAIL("JPEGDecoder::decode(): Invalid or unsupported JPEG header");
			return{};
		}

		Image image{ width, height };

		if (::tjDecompress2(tj, buffer.get(), size, image.dataAsUint8(), width,
			static_cast<int32>(image.bytesPerRow()), height, TJPF_RGBA, 0) != 0)
		{
			LOG_FAIL("JPEGDecoder::decode(): Failed to decompress pixel data");
			return{};
		}

		LOG_TRACE(fmt::format("Image ({}x{}) decoded", width, height));

		return image;
	}
}
