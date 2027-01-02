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

# include <Siv3D/ImageFormat/PNGEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include "../../Image/ImageAlpha.hpp"
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/ScopeExit.hpp>
# include "APNGStream.hpp"
# include <algorithm>
# include <setjmp.h>
# if SIV3D_PLATFORM(WINDOWS) | SIV3D_PLATFORM(MACOS) | SIV3D_PLATFORM(WEB)
#	include <ThirdParty-prebuilt/libpng/png.h>
# else
#	include <png.h>
# endif

namespace s3d
{
	namespace
	{
		[[noreturn]] static void PngErrorCallback(png_structp png_ptr, png_const_charp) noexcept
		{
			::png_longjmp(png_ptr, 1);
		}

		static void PngWarningCallback(png_structp, png_const_charp) noexcept
		{
		}

		static void SetPNGErrorCallbacks(png_structp png_ptr) noexcept
		{
			::png_set_error_fn(png_ptr, nullptr, PngErrorCallback, PngWarningCallback);
		}

		static void PngWriteCallbackIWriter(png_structp png_ptr, png_bytep src, png_size_t length)
		{
			IWriter* pWriter = static_cast<IWriter*>(::png_get_io_ptr(png_ptr));
			const int64 writeSize = pWriter->write(src, length);

			if (writeSize != static_cast<int64>(length))
			{
				::png_error(png_ptr, "PNG write failed");
			}
		}

		[[nodiscard]]
		static bool IsValidInput(const auto& image, const int32 compressionLevel) noexcept
		{
			return ((0 < image.width()) && (image.width() <= Image::MaxWidth)
				&& (0 < image.height()) && (image.height() <= Image::MaxHeight)
				&& (0 <= compressionLevel) && (compressionLevel <= 9));
		}

		struct PNGRows
		{
			Size size;
			const void* data;
			size_t strideBytes;
			bool gray16;
			Color* straightRow = nullptr;
		};

		// Keep the libpng jump target separate from the objects that own the output.
		[[nodiscard]]
		static bool WritePNG(png_structp png_ptr, png_infop info_ptr, const PNGRows& image,
			void* context, png_rw_ptr write, const PNGFilter filter, const int32 compressionLevel)
		{
			SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4611)

			if (setjmp(png_jmpbuf(png_ptr)))
			{
				return false;
			}

			SIV3D_DISABLE_MSVC_WARNINGS_POP()

			SetPNGErrorCallbacks(png_ptr);
			::png_set_write_fn(png_ptr, context, write, nullptr);

			const auto width = static_cast<png_uint_32>(image.size.x);
			const auto height = static_cast<png_uint_32>(image.size.y);
			::png_set_IHDR(png_ptr, info_ptr, width, height,
				(image.gray16 ? 16 : 8), (image.gray16 ? PNG_COLOR_TYPE_GRAY : PNG_COLOR_TYPE_RGB_ALPHA),
				PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
			::png_set_filter(png_ptr, 0, FromEnum(filter));
			::png_set_compression_level(png_ptr, compressionLevel);
			::png_write_info(png_ptr, info_ptr);

			if (image.gray16)
			{
				// libpng が IHDR から 16 ビット深度を読み取った後にバイト順の変換を指定する。
				::png_set_swap(png_ptr);
			}

			const auto* data = static_cast<const uint8*>(image.data);
			for (png_uint_32 y = 0; y < height; ++y)
			{
				auto* row = (data + y * image.strideBytes);
				if (image.straightRow)
				{
					const Color* src = reinterpret_cast<const Color*>(row);
					if (not std::all_of(src, (src + width), [](const Color c) { return (c.a == 255); }))
					{
						std::transform(src, (src + width), image.straightRow, detail::ImageAlpha::Unpremultiply);
						row = reinterpret_cast<const uint8*>(image.straightRow);
					}
				}
				::png_write_row(png_ptr, row);
			}

			::png_write_end(png_ptr, info_ptr);
			return true;
		}

		[[nodiscard]]
		static AnimatedImageEncodeError EncodeRows(const PNGRows& image, void* context,
			png_rw_ptr write, const PNGFilter filter, const int32 compressionLevel)
		{
			png_structp png_ptr = ::png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
			if (not png_ptr)
			{
				return AnimatedImageEncodeError::OutOfMemory;
			}

			png_infop info_ptr = ::png_create_info_struct(png_ptr);
			const ScopeExit cleanup{ [&] { ::png_destroy_write_struct(&png_ptr, &info_ptr); } };
			if (not info_ptr)
			{
				return AnimatedImageEncodeError::OutOfMemory;
			}
			return (WritePNG(png_ptr, info_ptr, image, context, write, filter, compressionLevel)
				? AnimatedImageEncodeError::None_ : AnimatedImageEncodeError::EncodeFailed);
		}

		template <class Source>
		[[nodiscard]]
		static bool EncodePNG(const Source& image, IWriter& writer, const PNGFilter filter, const int32 compressionLevel,
			const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
		{
			if ((not writer.isOpen()) || (not IsValidInput(image, compressionLevel)))
			{
				return false;
			}

			const auto row = (premultiplied ? std::make_unique_for_overwrite<Color[]>(image.width()) : nullptr);
			const PNGRows rows{ image.size(), image.data(), image.bytesPerRow(), std::is_same_v<Source, Grid<uint16>>, row.get() };
			return (EncodeRows(rows, &writer, PngWriteCallbackIWriter, filter, compressionLevel) == AnimatedImageEncodeError::None_);
		}

		[[nodiscard]]
		static Blob EncodePNG(const auto& image, const PNGFilter filter, const int32 compressionLevel,
			const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
		{
			MemoryWriter writer;
			if (not EncodePNG(image, writer, filter, compressionLevel, premultiplied))
			{
				return{};
			}

			return writer.extractBlob();
		}

		[[nodiscard]]
		static bool SavePNG(const auto& image, const FilePathView path, const PNGFilter filter, const int32 compressionLevel,
			const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
		{
			// Validate before opening the destination, which may be an existing file.
			if (not IsValidInput(image, compressionLevel))
			{
				LOG_FAIL("❌ PNGEncoder::save(): invalid image size or compression level");
				return false;
			}

			BinaryFileWriter writer{ path };
			if (not writer)
			{
				return false;
			}

			const bool encoded = EncodePNG(image, writer, filter, compressionLevel, premultiplied);
			const bool closed = writer.close();
			return (encoded && closed);
		}
	}

	AnimatedImageEncodeError detail::APNGStream::compressFrame(const Size size,
		const Color* pixels, const size_t strideBytes) noexcept
	{
		struct Output
		{
			APNGStream& stream;
			AnimatedImageEncodeError error = AnimatedImageEncodeError::None_;
		} output{ *this };

		// IDAT の圧縮データだけを転送する。コールバックの区切りごとに出力チャンクを作れる。
		const auto write = [](png_structp png_ptr, png_bytep src, png_size_t length) noexcept
		{
			constexpr png_uint_32 IDAT = 0x49444154;
			if ((::png_get_io_state(png_ptr) & PNG_IO_CHUNK_DATA) && (::png_get_io_chunk_type(png_ptr) == IDAT))
			{
				auto& dst = *static_cast<Output*>(::png_get_io_ptr(png_ptr));
				dst.error = dst.stream.writeImageData(src, length);
				if (dst.error != AnimatedImageEncodeError::None_)
				{
					::png_error(png_ptr, "APNG write failed");
				}
			}
		};

		const PNGRows rows{ size, pixels, strideBytes, false };
		const auto result = EncodeRows(rows, &output, write, m_filter, m_compressionLevel);
		return ((output.error == AnimatedImageEncodeError::None_) ? result : output.error);
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView PNGEncoder::name() const noexcept
	{
		return U"PNG"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat PNGEncoder::imageFormat() const noexcept
	{
		return ImageFormat::PNG;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> PNGEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"png" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool PNGEncoder::save(const ImageView image, const FilePathView path, const IsAlphaPremultiplied premultiplied) const
	{
		return save(image, path, PNGFilter::Default, DefaultCompressionLevel, premultiplied);
	}

	bool PNGEncoder::save(const ImageView image, const FilePathView path, const PNGFilter filter, const int32 compressionLevel, const IsAlphaPremultiplied premultiplied) const
	{
		return SavePNG(image, path, filter, compressionLevel, premultiplied);
	}

	bool PNGEncoder::save(const Grid<uint16>& image, const FilePathView path, const PNGFilter filter, const int32 compressionLevel) const
	{
		return SavePNG(image, path, filter, compressionLevel);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool PNGEncoder::encode(const ImageView image, IWriter& writer, const IsAlphaPremultiplied premultiplied) const
	{
		return encode(image, writer, PNGFilter::Default, DefaultCompressionLevel, premultiplied);
	}

	bool PNGEncoder::encode(const ImageView image, IWriter& writer, const PNGFilter filter, const int32 compressionLevel, const IsAlphaPremultiplied premultiplied) const
	{
		return EncodePNG(image, writer, filter, compressionLevel, premultiplied);
	}

	bool PNGEncoder::encode(const Grid<uint16>& image, IWriter& writer, const PNGFilter filter, const int32 compressionLevel) const
	{
		return EncodePNG(image, writer, filter, compressionLevel);
	}

	Blob PNGEncoder::encode(const ImageView image, const IsAlphaPremultiplied premultiplied) const
	{
		return encode(image, PNGFilter::Default, DefaultCompressionLevel, premultiplied);
	}

	Blob PNGEncoder::encode(const ImageView image, const PNGFilter filter, const int32 compressionLevel, const IsAlphaPremultiplied premultiplied) const
	{
		return EncodePNG(image, filter, compressionLevel, premultiplied);
	}

	Blob PNGEncoder::encode(const Grid<uint16>& image, const PNGFilter filter, const int32 compressionLevel) const
	{
		return EncodePNG(image, filter, compressionLevel);
	}
}
