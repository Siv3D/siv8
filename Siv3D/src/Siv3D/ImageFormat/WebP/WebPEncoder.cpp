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

# include <Siv3D/ImageFormat/WebPEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include "../../Image/ImageAlpha.hpp"
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include "AnimatedWebPStream.hpp"
# include <array>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static bool IsValidInput(const ImageView image) noexcept
		{
			return (image && (image.width() <= WEBP_MAX_DIMENSION) && (image.height() <= WEBP_MAX_DIMENSION));
		}

		static int WriteWebPChunk(const uint8* data, const size_t size, const WebPPicture* picture) noexcept
		{
			try
			{
				auto& writer = *static_cast<IWriter*>(picture->custom_ptr);
				const int64 bytes = static_cast<int64>(size);
				return (writer.write(data, bytes) == bytes);
			}
			catch (...)
			{
				// C のコールバックから例外を送出しない。
				return 0;
			}
		}

		[[nodiscard]]
		static WebPEncodingError EncodePixels(const Size size, const Color* pixels, const size_t strideBytes,
			const Optional<int32> lossyQuality, WebPWriterFunction write, void* context, const IsAlphaPremultiplied premultiplied) noexcept
		{
			WebPConfig config;
			WebPPicture picture;
			if ((not ::WebPConfigInit(&config)) || (not ::WebPPictureInit(&picture)))
			{
				return VP8_ENC_ERROR_INVALID_CONFIGURATION;
			}
			const ScopeExit cleanup{ [&] { ::WebPPictureFree(&picture); } };

			if (lossyQuality)
			{
				config.quality = static_cast<float>(Clamp(*lossyQuality, 0, 100));
				config.alpha_quality = 100;
			}
			else
			{
				// YUV 変換と完全透明な画素の RGB の置き換えを避ける。
				picture.use_argb = 1;
				config.lossless = 1;
				config.exact = 1;
			}

			picture.width = size.x;
			picture.height = size.y;
			picture.writer = write;
			picture.custom_ptr = context;
			if (premultiplied)
			{
				// libwebp の入力領域に直接変換し、未乗算画像を別に確保しない。
				picture.use_argb = 1;
				if (not ::WebPPictureAlloc(&picture))
				{
					return VP8_ENC_ERROR_OUT_OF_MEMORY;
				}
				for (int32 y = 0; y < size.y; ++y)
				{
					const Color* src = (pixels + y * (strideBytes / sizeof(Color)));
					uint32* dst = (picture.argb + y * picture.argb_stride);
					for (int32 x = 0; x < size.x; ++x)
					{
						const Color c = ((src[x].a == 255) ? src[x] : detail::ImageAlpha::Unpremultiply(src[x]));
						dst[x] = ((static_cast<uint32>(c.a) << 24) | (c.r << 16) | (c.g << 8) | c.b);
					}
				}
			}
			else if (not ::WebPPictureImportRGBA(&picture, reinterpret_cast<const uint8*>(pixels), static_cast<int32>(strideBytes)))
			{
				return VP8_ENC_ERROR_OUT_OF_MEMORY;
			}
			return (::WebPEncode(&config, &picture) ? VP8_ENC_OK : picture.error_code);
		}

		[[nodiscard]]
		static bool WriteWebP(const ImageView image, IWriter& writer, const Optional<int32> lossyQuality, const IsAlphaPremultiplied premultiplied) noexcept
		{
			return (EncodePixels(image.size(), image.data(), image.bytesPerRow(),
				lossyQuality, WriteWebPChunk, &writer, premultiplied) == VP8_ENC_OK);
		}

		[[nodiscard]]
		static bool SaveWebP(const ImageView image, const FilePathView path, const Optional<int32> lossyQuality, const IsAlphaPremultiplied premultiplied)
		{
			if (not IsValidInput(image))
			{
				return false;
			}

			BinaryFileWriter writer{ path };
			const bool encoded = (writer && WriteWebP(image, writer, lossyQuality, premultiplied));
			const bool closed = writer.close();
			return (encoded && closed);
		}

		[[nodiscard]]
		static bool EncodeWebP(const ImageView image, IWriter& writer, const Optional<int32> lossyQuality, const IsAlphaPremultiplied premultiplied)
		{
			return (IsValidInput(image) && writer.isOpen() && WriteWebP(image, writer, lossyQuality, premultiplied));
		}

		[[nodiscard]]
		static Blob EncodeWebP(const ImageView image, const Optional<int32> lossyQuality, const IsAlphaPremultiplied premultiplied)
		{
			MemoryWriter writer;
			if (not EncodeWebP(image, writer, lossyQuality, premultiplied))
			{
				return{};
			}

			return writer.extractBlob();
		}
	}

	AnimatedImageEncodeError detail::AnimatedWebPStream::compressFrame(const Size size,
		const Color* pixels, const size_t strideBytes) noexcept
	{
		// 直前の出力の容量を再利用する。libwebp のメモリ出力が失敗するのはバッファを拡張できない場合。
		m_frame.size = 0;
		switch (EncodePixels(size, pixels, strideBytes, m_lossyQuality, ::WebPMemoryWrite, &m_frame, IsAlphaPremultiplied::No))
		{
		case VP8_ENC_OK:
			return AnimatedImageEncodeError::None_;
		case VP8_ENC_ERROR_BAD_WRITE:
		case VP8_ENC_ERROR_OUT_OF_MEMORY:
		case VP8_ENC_ERROR_BITSTREAM_OUT_OF_MEMORY:
			return AnimatedImageEncodeError::OutOfMemory;
		case VP8_ENC_ERROR_PARTITION0_OVERFLOW:
		case VP8_ENC_ERROR_PARTITION_OVERFLOW:
		case VP8_ENC_ERROR_FILE_TOO_BIG:
			return AnimatedImageEncodeError::OutputTooLarge;
		default:
			return AnimatedImageEncodeError::EncodeFailed;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView WebPEncoder::name() const noexcept
	{
		return U"WebP"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat WebPEncoder::imageFormat() const noexcept
	{
		return ImageFormat::WebP;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> WebPEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"webp" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool WebPEncoder::save(const ImageView image, const FilePathView path, const IsAlphaPremultiplied premultiplied) const
	{
		return SaveWebP(image, path, none, premultiplied);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveLossy
	//
	////////////////////////////////////////////////////////////////

	bool WebPEncoder::saveLossy(const ImageView image, const FilePathView path, const int32 quality, const IsAlphaPremultiplied premultiplied) const
	{
		return SaveWebP(image, path, quality, premultiplied);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool WebPEncoder::encode(const ImageView image, IWriter& writer, const IsAlphaPremultiplied premultiplied) const
	{
		return EncodeWebP(image, writer, none, premultiplied);
	}

	Blob WebPEncoder::encode(const ImageView image, const IsAlphaPremultiplied premultiplied) const
	{
		return EncodeWebP(image, none, premultiplied);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeLossy
	//
	////////////////////////////////////////////////////////////////

	bool WebPEncoder::encodeLossy(const ImageView image, IWriter& writer, const int32 quality, const IsAlphaPremultiplied premultiplied) const
	{
		return EncodeWebP(image, writer, quality, premultiplied);
	}

	Blob WebPEncoder::encodeLossy(const ImageView image, const int32 quality, const IsAlphaPremultiplied premultiplied) const
	{
		return EncodeWebP(image, quality, premultiplied);
	}
}
