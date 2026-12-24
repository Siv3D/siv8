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

# include <Siv3D/ImageFormat/WebPDecoder.hpp>
# include "AnimatedWebPDecoder.hpp"
# include <Siv3D/AnimatedImageReader.hpp>
# include <ThirdParty-prebuilt/libwebp/webp/decode.h>
# include <array>
# include <cstring>
# include <memory>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static bool IsWebPHeader(const uint8* bytes) noexcept
		{
			return ((std::memcmp(bytes, "RIFF", 4) == 0)
				&& (std::memcmp((bytes + 8), "WEBPVP8", 7) == 0)
				&& ((bytes[15] == ' ') || (bytes[15] == 'L') || (bytes[15] == 'X')));
		}

		// RIFF ヘッダと先頭チャンクの 5～10 バイトで、画像本体を展開せずにサイズを取得できる。
		[[nodiscard]]
		static int64 ReadHeader(const IReader& reader, WebPBitstreamFeatures& features)
		{
			if (not reader)
			{
				return 0;
			}

			const int64 start = reader.getPos();
			const int64 end = reader.size();
			uint8 header[30];
			if ((start < 0) || (end < start) || ((end - start) < 20)
				|| (not reader.lookaheadFully(header, start, 20)) || (not IsWebPHeader(header)))
			{
				return 0;
			}

			// RIFF のサイズは先頭 8 バイトを含まない。後続データはデコーダに渡さない。
			uint32 riffSize, chunkSize;
			std::memcpy(&riffSize, (header + 4), sizeof(riffSize));
			std::memcpy(&chunkSize, (header + 16), sizeof(chunkSize));
			const int64 fileSize = (static_cast<int64>(riffSize) + 8);
			const int64 required = ((header[15] == 'L') ? 5 : 10);
			// VP8X の 30 バイトに続く画像チャンクには最低 14 バイト（ヘッダ 8 + VP8L 5 + パディング 1）が必要。
			if ((fileSize > (end - start)) || (riffSize % 2 != 0) || (chunkSize > (fileSize - 20))
				|| (chunkSize < required) || ((header[15] == 'X') && (fileSize < 44))
				|| (not reader.lookaheadFully((header + 20), (start + 20), required)))
			{
				return 0;
			}

			if ((::WebPGetFeatures(header, static_cast<size_t>(20 + required), &features) != VP8_STATUS_OK)
				|| (Image::MaxWidth < features.width) || (Image::MaxHeight < features.height))
			{
				return 0;
			}

			return fileSize;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView WebPDecoder::name() const noexcept
	{
		return U"WebP"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat WebPDecoder::imageFormat() const noexcept
	{
		return ImageFormat::WebP;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool WebPDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		return IsWebPHeader(bytes);
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> WebPDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"webp" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getImageInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<ImageInfo> WebPDecoder::getImageInfo(const FilePathView path) const
	{
		return IImageDecoder::getImageInfo(path);
	}

	Optional<ImageInfo> WebPDecoder::getImageInfo(const IReader& reader, const FilePathView) const
	{
		WebPBitstreamFeatures features;
		if (not ReadHeader(reader, features))
		{
			return none;
		}

		if (features.has_animation)
		{
			return detail::GetAnimatedWebPImageInfo(reader);
		}

		return ImageInfo{
			Size{ features.width, features.height },
			ImageFormat::WebP,
			(features.has_alpha ? ImagePixelFormat::R8G8B8A8 : ImagePixelFormat::R8G8B8),
			false
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Image WebPDecoder::decode(const FilePathView path, const PremultiplyAlpha premultiplyAlpha) const
	{
		return IImageDecoder::decode(path, premultiplyAlpha);
	}

	Image WebPDecoder::decode(std::unique_ptr<IReader> reader, const FilePathView, const PremultiplyAlpha premultiplyAlpha) const
	{
		if (not reader)
		{
			return{};
		}

		WebPBitstreamFeatures features;
		const int64 fileSize = ReadHeader(*reader, features);
		if (not fileSize)
		{
			return{};
		}

		if (features.has_animation)
		{
			AnimatedImageReader animation{ std::move(reader), { .premultiplyAlpha = premultiplyAlpha } };
			AnimatedImageFrame frame;
			if (animation && (animation.readFrame(frame) == AnimatedImageReadStatus::Frame))
			{
				return std::move(frame.image);
			}
			return{};
		}

		const size_t dataSize = static_cast<size_t>(fileSize);
		const auto data = std::make_unique_for_overwrite<uint8[]>(dataSize);
		if (not reader->readFully(data.get(), fileSize))
		{
			return{};
		}

		// VP8X の場合は、キャンバスと画像本体のサイズの一致を確保前に確認する。
		if ((features.format == 0)
			&& ((::WebPGetFeatures(data.get(), dataSize, &features) != VP8_STATUS_OK) || (features.format == 0)))
		{
			return{};
		}

		Image image{ features.width, features.height };
		if (not ::WebPDecodeRGBAInto(data.get(), dataSize, image.dataAsUint8(),
			image.size_bytes(), static_cast<int32>(image.bytesPerRow())))
		{
			return{};
		}

		// VP8L のアルファ有無はヒントであり、復号した画素のアルファ値を優先する。
		if (premultiplyAlpha && (features.has_alpha || (features.format == 2)))
		{
			image.premultiplyAlpha();
		}

		return image;
	}
}
