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

# include <Siv3D/ImageFormat/TIFFEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include "../../Image/ImageAlpha.hpp"
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/Utility.hpp>
# include <algorithm>
# include <array>
# include <cstdio>
# include <cstring>
# include <memory>
# include <type_traits>
# include "TIFFCommon.hpp"

namespace s3d
{
	namespace
	{
		// 空のファイルまたはメモリに 1 ページだけ書く。既存のディレクトリの読み戻しは発生しない。
		struct TIFFOutput
		{
			IWriter& writer;
			int64 position = 0;
			int64 length = 0;
			bool failed = false;

			[[nodiscard]]
			bool write(const void* data, const int64 bytes)
			{
				const int64 target = Min(position, length);
				if ((writer.getPos() != target) && (not writer.setPos(target)))
				{
					return false;
				}

				// libtiff はディレクトリ本体を飛ばして可変長のタグ値を先に書く。
				// BinaryFileWriter はファイルの末尾より先へシークできないので、隙間を埋める。
				static constexpr uint8 Zeros[256]{};
				while (length < position)
				{
					const int64 count = Min<int64>((position - length), sizeof(Zeros));
					if (writer.write(Zeros, count) != count)
					{
						return false;
					}
					length += count;
				}

				if (writer.write(data, bytes) != bytes)
				{
					return false;
				}

				position += bytes;
				length = Max(length, position);
				return true;
			}
		};

		static tmsize_t Write(thandle_t handle, void* data, const tmsize_t bytes) noexcept
		{
			auto& output = *static_cast<TIFFOutput*>(handle);
			try
			{
				if ((not output.failed) && output.write(data, bytes))
				{
					return bytes;
				}
			}
			catch (...)
			{
				// C のコールバックから例外を送出しない。
			}
			output.failed = true;
			return -1;
		}

		static toff_t Seek(thandle_t handle, const toff_t offset, const int origin) noexcept
		{
			auto& output = *static_cast<TIFFOutput*>(handle);
			if ((origin == SEEK_SET) && (offset <= UINT32_MAX))
			{
				output.position = static_cast<int64>(offset);
			}
			else if ((origin == SEEK_END) && (offset == 0))
			{
				output.position = output.length;
			}
			else
			{
				output.failed = true;
				return static_cast<toff_t>(-1);
			}
			return static_cast<toff_t>(output.position);
		}

		static toff_t FileSize(thandle_t handle) noexcept
		{
			return static_cast<toff_t>(static_cast<TIFFOutput*>(handle)->length);
		}

		[[nodiscard]]
		static uint16 CompressionTag(const TIFFCompression compression) noexcept
		{
			switch (compression)
			{
			case TIFFCompression::Uncompressed: return COMPRESSION_NONE;
			case TIFFCompression::LZW: return COMPRESSION_LZW;
			case TIFFCompression::Deflate: return COMPRESSION_ADOBE_DEFLATE;
			case TIFFCompression::PackBits: return COMPRESSION_PACKBITS;
			default: return 0;
			}
		}

		[[nodiscard]]
		static bool IsValidInput(const auto& image, const uint16 compression) noexcept
		{
			return ((0 < image.width()) && (image.width() <= Image::MaxWidth)
				&& (0 < image.height()) && (image.height() <= Image::MaxHeight)
				&& (compression != 0));
		}

		[[nodiscard]]
		static uint16 SamplesPerPixel(const ImageView image) noexcept
		{
			for (int32 y = 0; y < image.height(); ++y)
			{
				if (not std::ranges::all_of(image.row(y), [](const Color c) { return (c.a == 255); }))
				{
					return 4;
				}
			}
			return 3;
		}

		[[nodiscard]]
		static uint16 SamplesPerPixel(const Grid<uint16>&) noexcept
		{
			return 1;
		}

		[[nodiscard]]
		static bool SetFields(TIFF* tif, const uint32 width, const uint32 height, const uint16 samples,
			const uint16 compression, const uint32 rowsPerStrip)
		{
			uint16 alpha = EXTRASAMPLE_UNASSALPHA;
			const bool predict = ((compression == COMPRESSION_LZW) || (compression == COMPRESSION_ADOBE_DEFLATE));
			return (::TIFFSetField(tif, TIFFTAG_IMAGEWIDTH, width)
				&& ::TIFFSetField(tif, TIFFTAG_IMAGELENGTH, height)
				&& ::TIFFSetField(tif, TIFFTAG_SAMPLESPERPIXEL, samples)
				&& ::TIFFSetField(tif, TIFFTAG_BITSPERSAMPLE, ((samples == 1) ? 16 : 8))
				&& ::TIFFSetField(tif, TIFFTAG_PHOTOMETRIC, ((samples == 1) ? PHOTOMETRIC_MINISBLACK : PHOTOMETRIC_RGB))
				&& ::TIFFSetField(tif, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG)
				&& ::TIFFSetField(tif, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT)
				&& ::TIFFSetField(tif, TIFFTAG_ROWSPERSTRIP, rowsPerStrip)
				&& ::TIFFSetField(tif, TIFFTAG_COMPRESSION, compression)
				&& ((samples != 4) || ::TIFFSetField(tif, TIFFTAG_EXTRASAMPLES, 1, &alpha))
				&& ((not predict) || ::TIFFSetField(tif, TIFFTAG_PREDICTOR, PREDICTOR_HORIZONTAL)));
		}

		template <class Pixel>
		static void PackRow(uint8* dst, const Pixel* src, const uint32 count, const uint16 samples, const IsAlphaPremultiplied premultiplied) noexcept
		{
			if constexpr (std::is_same_v<Pixel, Color>)
			{
				if (samples == 3)
				{
					for (uint32 i = 0; i < count; ++i)
					{
						*dst++ = src[i].r;
						*dst++ = src[i].g;
						*dst++ = src[i].b;
					}
					return;
				}
				if (premultiplied)
				{
					for (uint32 i = 0; i < count; ++i)
					{
						const Color c = detail::ImageAlpha::Unpremultiply(src[i]);
						std::memcpy((dst + i * sizeof(Color)), &c, sizeof(Color));
					}
					return;
				}
			}
			std::memcpy(dst, src, (count * sizeof(Pixel)));
		}

		template <class Writer>
		[[nodiscard]]
		static bool WriteTIFF(const auto& image, Writer& writer, const uint16 compression, const IsAlphaPremultiplied premultiplied)
		{
			const uint32 width = static_cast<uint32>(image.width());
			const uint32 height = static_cast<uint32>(image.height());
			const uint16 samples = SamplesPerPixel(image);
			const uint32 rowBytes = (width * ((samples == 1) ? 2u : samples));
			const uint32 rowsPerStrip = Min(height, Max(1u, ((64u * 1024) / rowBytes)));

			if constexpr (std::is_same_v<Writer, MemoryWriter>)
			{
				if (compression == COMPRESSION_NONE)
				{
					// 非圧縮では画素とストリップのオフセット・長さを合わせて予約し、再確保を避ける。
					const uint32 strips = ((height + rowsPerStrip - 1) / rowsPerStrip);
					writer.reserve((rowBytes * height) + (8 * strips) + 256);
				}
			}

			TIFFOutput output{ writer };
			auto tif = detail::OpenTIFF("wl", &output, nullptr, Write, Seek, FileSize);
			if ((not tif) || (not SetFields(tif.get(), width, height, samples, compression, rowsPerStrip)))
			{
				return false;
			}

			// libtiff はエンコード時に入力バッファを変更できる。ストリップ単位で作業領域を再利用する。
			const auto buffer = std::make_unique_for_overwrite<uint8[]>(rowsPerStrip * rowBytes);
			for (uint32 y = 0, strip = 0; y < height; y += rowsPerStrip, ++strip)
			{
				const uint32 rows = Min(rowsPerStrip, (height - y));
				const uint32 bytes = (rowBytes * rows);
				for (uint32 row = 0; row < rows; ++row)
				{
					PackRow((buffer.get() + row * rowBytes), image[y + row], width, samples, premultiplied);
				}
				if (::TIFFWriteEncodedStrip(tif.get(), strip, buffer.get(), bytes) != bytes)
				{
					return false;
				}
			}

			// TIFFClose() は結果を返さないため、ここでディレクトリの書き込みまで確認する。
			const bool written = (::TIFFWriteDirectory(tif.get()) == 1);
			tif.reset();
			return (written && (not output.failed));
		}

		[[nodiscard]]
		static bool SaveTIFF(const auto& image, const FilePathView path, const TIFFCompression compression,
			const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
		{
			const uint16 tag = CompressionTag(compression);
			if (not IsValidInput(image, tag))
			{
				return false;
			}

			BinaryFileWriter writer{ path };
			const bool encoded = (writer && WriteTIFF(image, writer, tag, premultiplied));
			const bool closed = writer.close();
			return (encoded && closed);
		}

		[[nodiscard]]
		static Blob EncodeTIFF(const auto& image, const TIFFCompression compression,
			const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
		{
			const uint16 tag = CompressionTag(compression);
			MemoryWriter writer;
			if ((not IsValidInput(image, tag)) || (not WriteTIFF(image, writer, tag, premultiplied)))
			{
				return{};
			}
			return writer.extractBlob();
		}

		[[nodiscard]]
		static bool EncodeTIFF(const auto& image, IWriter& writer, const TIFFCompression compression,
			const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
		{
			if (not writer.isOpen())
			{
				return false;
			}

			const Blob blob = EncodeTIFF(image, compression, premultiplied);
			return (blob && (writer.write(blob.data(), blob.ssize()) == blob.ssize()));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView TIFFEncoder::name() const noexcept
	{
		return U"TIFF"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat TIFFEncoder::imageFormat() const noexcept
	{
		return ImageFormat::TIFF;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> TIFFEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 2> Extensions = { U"tiff", U"tif" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool TIFFEncoder::save(const ImageView image, const FilePathView path, const IsAlphaPremultiplied premultiplied) const
	{
		return save(image, path, DefaultCompression, premultiplied);
	}

	bool TIFFEncoder::save(const ImageView image, const FilePathView path, const TIFFCompression compression, const IsAlphaPremultiplied premultiplied) const
	{
		return SaveTIFF(image, path, compression, premultiplied);
	}

	bool TIFFEncoder::save(const Grid<uint16>& image, const FilePathView path, const TIFFCompression compression) const
	{
		return SaveTIFF(image, path, compression);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool TIFFEncoder::encode(const ImageView image, IWriter& writer, const IsAlphaPremultiplied premultiplied) const
	{
		return encode(image, writer, DefaultCompression, premultiplied);
	}

	bool TIFFEncoder::encode(const ImageView image, IWriter& writer, const TIFFCompression compression, const IsAlphaPremultiplied premultiplied) const
	{
		return EncodeTIFF(image, writer, compression, premultiplied);
	}

	bool TIFFEncoder::encode(const Grid<uint16>& image, IWriter& writer, const TIFFCompression compression) const
	{
		return EncodeTIFF(image, writer, compression);
	}

	Blob TIFFEncoder::encode(const ImageView image, const IsAlphaPremultiplied premultiplied) const
	{
		return encode(image, DefaultCompression, premultiplied);
	}

	Blob TIFFEncoder::encode(const ImageView image, const TIFFCompression compression, const IsAlphaPremultiplied premultiplied) const
	{
		return EncodeTIFF(image, compression, premultiplied);
	}

	Blob TIFFEncoder::encode(const Grid<uint16>& image, const TIFFCompression compression) const
	{
		return EncodeTIFF(image, compression);
	}
}
