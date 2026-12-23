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

# include <Siv3D/ImageFormat/TIFFDecoder.hpp>
# include <Siv3D/Utility.hpp>
# include <array>
# include <cstdio>
# include <cstring>
# include <memory>
# include "TIFFCommon.hpp"

namespace s3d
{
	namespace
	{
		// TIFF 内のオフセットは Reader の現在位置が起点。情報取得時も Reader を移動しない。
		struct Input
		{
			const IReader* reader = nullptr;
			int64 base = 0;
			toff_t size = 0;
			toff_t pos = 0;
		};

		tmsize_t Read(thandle_t handle, void* dst, tmsize_t count) noexcept
		{
			auto& input = *static_cast<Input*>(handle);
			if ((count < 0) || ((input.size - input.pos) < static_cast<toff_t>(count)))
			{
				return -1;
			}

			try
			{
				if (not input.reader->lookaheadFully(dst, (input.base + static_cast<int64>(input.pos)), count))
				{
					return -1;
				}
			}
			catch (...)
			{
				return -1;
			}

			input.pos += static_cast<toff_t>(count);
			return count;
		}

		toff_t Seek(thandle_t handle, toff_t offset, int origin) noexcept
		{
			auto& input = *static_cast<Input*>(handle);
			switch (origin)
			{
			case SEEK_SET: break;
			case SEEK_CUR: offset += input.pos; break;
			case SEEK_END: offset += input.size; break;
			default: return static_cast<toff_t>(-1);
			}

			if (input.size < offset)
			{
				return static_cast<toff_t>(-1);
			}

			input.pos = offset;
			return offset;
		}

		toff_t SizeOfInput(thandle_t handle) noexcept
		{
			return static_cast<Input*>(handle)->size;
		}

		struct Layout
		{
			int32 origin;
			int32 dx;
			int32 dy;
		};

		// ファイルの (x, y) に対応する出力位置は origin + x * dx + y * dy。
		[[nodiscard]]
		Layout GetLayout(const uint16 orientation, const Size size) noexcept
		{
			const int32 w = size.x;
			const int32 n = size.area<int32>();
			switch (orientation)
			{
			case ORIENTATION_TOPRIGHT: return{ (w - 1), -1, w };
			case ORIENTATION_BOTRIGHT: return{ (n - 1), -1, -w };
			case ORIENTATION_BOTLEFT:  return{ (n - w), 1, -w };
			case ORIENTATION_LEFTTOP:  return{ 0, w, 1 };
			case ORIENTATION_RIGHTTOP: return{ (w - 1), w, -1 };
			case ORIENTATION_RIGHTBOT: return{ (n - 1), -w, -1 };
			case ORIENTATION_LEFTBOT:  return{ (n - w), -w, 1 };
			default:                   return{ 0, 1, w };
			}
		}

		[[nodiscard]]
		constexpr uint8 ToByte(const uint16 value) noexcept
		{
			return static_cast<uint8>((value + 128u) / 257u);
		}

		struct Decoder
		{
			Input input;
			detail::TIFFHandle file{ nullptr, TIFFClose };
			ImageInfo info;
			Layout layout{};
			uint32 width = 0, height = 0;
			uint32 blockWidth = 0, blockHeight = 0;
			size_t rowBytes = 0;
			uint16 bits = 0, samples = 0, planes = 1;
			uint16 photo = 0, alpha = EXTRASAMPLE_UNSPECIFIED;
			const uint16* palette[3]{};
			bool tiled = false;

			[[nodiscard]]
			bool open(const IReader* const reader)
			{
				if ((not reader) || (not *reader) || (not reader->supportsLookahead()))
				{
					return false;
				}

				const int64 base = reader->getPos();
				const int64 size = reader->size();
				if ((base < 0) || (size <= base))
				{
					return false;
				}

				input = { reader, base, static_cast<toff_t>(size - base) };
				file = detail::OpenTIFF("rmB", &input, Read, nullptr, Seek, SizeOfInput);
				TIFF* const tif = file.get();
				if ((not tif)
					|| (not TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &width))
					|| (not TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &height))
					|| (width == 0) || (Image::MaxWidth < width)
					|| (height == 0) || (Image::MaxHeight < height)
					|| (not TIFFGetField(tif, TIFFTAG_PHOTOMETRIC, &photo)))
				{
					return false;
				}

				uint16 format = 0, compression = 0, orientation = 0, planar = 0;
				uint32 depth = 0, tileDepth = 0;
				TIFFGetFieldDefaulted(tif, TIFFTAG_SAMPLEFORMAT, &format);
				TIFFGetFieldDefaulted(tif, TIFFTAG_COMPRESSION, &compression);
				TIFFGetFieldDefaulted(tif, TIFFTAG_ORIENTATION, &orientation);
				TIFFGetFieldDefaulted(tif, TIFFTAG_PLANARCONFIG, &planar);
				TIFFGetFieldDefaulted(tif, TIFFTAG_IMAGEDEPTH, &depth);
				TIFFGetFieldDefaulted(tif, TIFFTAG_TILEDEPTH, &tileDepth);
				TIFFGetFieldDefaulted(tif, TIFFTAG_BITSPERSAMPLE, &bits);
				TIFFGetFieldDefaulted(tif, TIFFTAG_SAMPLESPERPIXEL, &samples);
				if ((format != SAMPLEFORMAT_UINT) || (not TIFFIsCODECConfigured(compression))
					|| (depth != 1) || (tileDepth != 1) || (orientation < 1) || (8 < orientation)
					|| ((planar != PLANARCONFIG_CONTIG) && (planar != PLANARCONFIG_SEPARATE))
					|| (not readPixelFormat(tif)))
				{
					return false;
				}

				const Size storedSize{ static_cast<int32>(width), static_cast<int32>(height) };
				info.imageFormat = ImageFormat::TIFF;
				info.size = ((orientation < ORIENTATION_LEFTTOP) ? storedSize : storedSize.yx());
				layout = GetLayout(orientation, info.size);

				// 通常のストリップは走査線ごとに展開する。分離平面では同じ領域の全成分を一度に読む。
				planes = ((planar == PLANARCONFIG_SEPARATE) ? samples : 1);
				tiled = (TIFFIsTiled(tif) != 0);
				if (tiled)
				{
					if ((not TIFFGetField(tif, TIFFTAG_TILEWIDTH, &blockWidth))
						|| (not TIFFGetField(tif, TIFFTAG_TILELENGTH, &blockHeight))
						|| (blockWidth == 0) || (Image::MaxWidth < blockWidth)
						|| (blockHeight == 0) || (Image::MaxHeight < blockHeight))
					{
						return false;
					}
				}
				else
				{
					blockWidth = width;
					blockHeight = 1;
					if (1 < planes)
					{
						TIFFGetFieldDefaulted(tif, TIFFTAG_ROWSPERSTRIP, &blockHeight);
						blockHeight = Min(blockHeight, height);
					}
				}

				rowBytes = ((static_cast<size_t>(blockWidth) * (samples / planes) * bits + 7) / 8);
				constexpr size_t MaxBlockBytes = (256 * 1024 * 1024);
				return ((0 < blockHeight) && ((rowBytes * blockHeight * planes) <= MaxBlockBytes)
					&& (rowBytes == (tiled ? TIFFTileRowSize64(tif) : TIFFScanlineSize64(tif)))
					&& ((not tiled) || (TIFFTileSize64(tif) == (rowBytes * blockHeight))));
			}

			[[nodiscard]]
			bool readPixelFormat(TIFF* const tif)
			{
				const bool packed = ((bits == 1) || (bits == 2) || (bits == 4));
				if ((not packed) && (bits != 8) && (bits != 16))
				{
					return false;
				}

				if (photo == PHOTOMETRIC_PALETTE)
				{
					info.pixelFormat = ImagePixelFormat::R8G8B8;
					return ((samples == 1) && TIFFGetField(tif, TIFFTAG_COLORMAP, &palette[0], &palette[1], &palette[2])
						&& palette[0] && palette[1] && palette[2]);
				}

				const bool rgb = (photo == PHOTOMETRIC_RGB);
				if ((not rgb) && (photo != PHOTOMETRIC_MINISBLACK) && (photo != PHOTOMETRIC_MINISWHITE))
				{
					return false;
				}

				uint16 extras = 0;
				const uint16* types = nullptr;
				TIFFGetFieldDefaulted(tif, TIFFTAG_EXTRASAMPLES, &extras, &types);
				if ((1 < extras) || (samples != ((rgb ? 3 : 1) + extras)) || (packed && (samples != 1)))
				{
					return false;
				}
				if (extras)
				{
					if ((not types) || ((not rgb) && (*types == EXTRASAMPLE_UNSPECIFIED)))
					{
						return false;
					}
					alpha = *types;
				}

				if (rgb)
				{
					info.pixelFormat = (alpha ? ImagePixelFormat::R8G8B8A8
						: (extras ? ImagePixelFormat::R8G8B8X8 : ImagePixelFormat::R8G8B8));
				}
				else if (alpha)
				{
					info.pixelFormat = ((bits == 16) ? ImagePixelFormat::Gray16A16 : ImagePixelFormat::Gray8A8);
				}
				else
				{
					info.pixelFormat = ((bits == 16) ? ImagePixelFormat::Gray16 : ImagePixelFormat::Gray8);
				}
				return true;
			}

			[[nodiscard]]
			bool readBlock(const uint32 x, const uint32 y, uint8* const buffer, const size_t planeBytes) const
			{
				TIFF* const tif = file.get();
				if ((not tiled) && (planes == 1))
				{
					return (TIFFReadScanline(tif, buffer, y, 0) == 1);
				}

				const auto bytes = static_cast<tmsize_t>(planeBytes);
				for (uint16 p = 0; p < planes; ++p)
				{
					uint8* const dst = (buffer + p * planeBytes);
					const auto count = (tiled
						? TIFFReadEncodedTile(tif, TIFFComputeTile(tif, x, y, 0, p), dst, bytes)
						: TIFFReadEncodedStrip(tif, TIFFComputeStrip(tif, y, p), dst, bytes));
					if (count != bytes)
					{
						return false;
					}
				}
				return true;
			}

			template <class Row>
			[[nodiscard]]
			bool readRows(Row&& writeRow) const
			{
				const auto buffer = std::make_unique_for_overwrite<uint8[]>(rowBytes * blockHeight * planes);
				for (uint32 y = 0; y < height; y += blockHeight)
				{
					const uint32 rows = Min(blockHeight, (height - y));
					const size_t planeBytes = (rowBytes * (tiled ? blockHeight : rows));
					for (uint32 x = 0; x < width; x += blockWidth)
					{
						if (not readBlock(x, y, buffer.get(), planeBytes))
						{
							return false;
						}

						const int32 count = static_cast<int32>(Min(blockWidth, (width - x)));
						int32 dst = (layout.origin + static_cast<int32>(x) * layout.dx + static_cast<int32>(y) * layout.dy);
						for (uint32 i = 0; i < rows; ++i)
						{
							writeRow(dst, (buffer.get() + i * rowBytes), count, planeBytes);
							dst += layout.dy;
						}
					}
				}
				return true;
			}

			void unpackIndices(Color* const dst, const uint8* const src, const int32 count) const
			{
				const uint32 mask = ((1u << bits) - 1u);
				for (int32 x = 0; x < count; ++x)
				{
					const int32 bit = (x * bits);
					const uint32 index = ((bits == 16) ? reinterpret_cast<const uint16*>(src)[x]
						: ((src[bit / 8] >> (8 - bits - (bit % 8))) & mask));
					if (photo == PHOTOMETRIC_PALETTE)
					{
						dst[x * layout.dx] = Color{ ToByte(palette[0][index]), ToByte(palette[1][index]), ToByte(palette[2][index]) };
					}
					else
					{
						const uint32 gray = ((photo == PHOTOMETRIC_MINISWHITE) ? (mask - index) : index);
						dst[x * layout.dx] = Color{ (gray * 255 / mask) };
					}
				}
			}

			template <class Sample>
			void unpack(Color* const dst, const Sample* src, const int32 count, const size_t planeBytes, const bool unpremultiply) const
			{
				const size_t dx = (samples / planes);
				const size_t channel = ((planes == 1) ? 1 : (planeBytes / sizeof(Sample)));
				constexpr uint32 MaxSample = ((sizeof(Sample) == 1) ? 255 : 65535);
				const auto toByte = [](const uint32 value)
				{
					return static_cast<uint8>((sizeof(Sample) == 1) ? value : ((value + 128) / 257));
				};

				for (int32 x = 0; x < count; ++x)
				{
					const uint32 a = (alpha ? src[(samples - 1) * channel] : MaxSample);
					const auto color = [=](const uint32 value)
					{
						// 乗算済み 16 ビットでは、8 ビットに丸める前のアルファ値で除算する。
						if (unpremultiply)
						{
							return static_cast<uint8>((a == 0) ? 0 : Min(((value * 255 + a / 2) / a), 255u));
						}
						return toByte(value);
					};

					if (photo == PHOTOMETRIC_RGB)
					{
						dst[x * layout.dx] = Color{ color(src[0]), color(src[channel]), color(src[2 * channel]), toByte(a) };
					}
					else
					{
						const uint32 white = ((alpha == EXTRASAMPLE_ASSOCALPHA) ? a : MaxSample);
						const uint32 gray = ((photo == PHOTOMETRIC_MINISWHITE) ? (white - Min<uint32>(src[0], white)) : src[0]);
						dst[x * layout.dx] = Color{ color(gray), toByte(a) };
					}

					src += dx;
				}
			}

			void writeColorRow(Color* const dst, const uint8* src, const int32 count, const size_t planeBytes, const bool unpremultiply) const
			{
				if ((photo == PHOTOMETRIC_PALETTE) || (bits < 8))
				{
					unpackIndices(dst, src, count);
				}
				else if (bits == 16)
				{
					unpack(dst, reinterpret_cast<const uint16*>(src), count, planeBytes, unpremultiply);
				}
				else if ((layout.dx == 1) && (planes == 1) && (samples == 4) && alpha && (not unpremultiply))
				{
					std::memcpy(dst, src, (static_cast<size_t>(count) * sizeof(Color)));
				}
				else
				{
					unpack(dst, src, count, planeBytes, unpremultiply);
				}
			}
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView TIFFDecoder::name() const noexcept
	{
		return U"TIFF"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat TIFFDecoder::imageFormat() const noexcept
	{
		return ImageFormat::TIFF;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool TIFFDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		return ((std::memcmp(bytes, "II*\0", 4) == 0) || (std::memcmp(bytes, "MM\0*", 4) == 0)
			|| (std::memcmp(bytes, "II+\0\x08\0\0\0", 8) == 0) || (std::memcmp(bytes, "MM\0+\0\x08\0\0", 8) == 0));
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> TIFFDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 2> Extensions = { U"tiff", U"tif" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getImageInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<ImageInfo> TIFFDecoder::getImageInfo(const FilePathView path) const
	{
		return IImageDecoder::getImageInfo(path);
	}

	Optional<ImageInfo> TIFFDecoder::getImageInfo(const IReader& reader, const FilePathView) const
	{
		Decoder decoder;
		if (not decoder.open(&reader))
		{
			return none;
		}

		return decoder.info;
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Image TIFFDecoder::decode(const FilePathView path, const PremultiplyAlpha premultiplyAlpha) const
	{
		return IImageDecoder::decode(path, premultiplyAlpha);
	}

	Image TIFFDecoder::decode(std::unique_ptr<IReader> reader, const FilePathView, const PremultiplyAlpha premultiplyAlpha) const
	{
		Decoder decoder;
		if (not decoder.open(reader.get()))
		{
			return{};
		}

		Image image{ decoder.info.size };
		const bool unpremultiply = ((decoder.alpha == EXTRASAMPLE_ASSOCALPHA) && (not premultiplyAlpha));
		if (not decoder.readRows([&](int32 dst, const uint8* src, int32 count, size_t planeBytes)
			{
				decoder.writeColorRow((image.data() + dst), src, count, planeBytes, unpremultiply);
			}))
		{
			return{};
		}

		if ((decoder.alpha == EXTRASAMPLE_UNASSALPHA) && premultiplyAlpha)
		{
			image.premultiplyAlpha();
		}

		return image;
	}

	////////////////////////////////////////////////////////////////
	//
	//	decodeGray16
	//
	////////////////////////////////////////////////////////////////

	Grid<uint16> TIFFDecoder::decodeGray16(const FilePathView path) const
	{
		return IImageDecoder::decodeGray16(path);
	}

	Grid<uint16> TIFFDecoder::decodeGray16(std::unique_ptr<IReader> reader, const FilePathView) const
	{
		Decoder decoder;
		if ((not decoder.open(reader.get())) || (decoder.info.pixelFormat != ImagePixelFormat::Gray16))
		{
			return{};
		}

		Grid<uint16> image{ decoder.info.size };
		const uint16 flip = ((decoder.photo == PHOTOMETRIC_MINISWHITE) ? 0xFFFF : 0);
		if (not decoder.readRows([&](int32 dst, const uint8* row, int32 count, size_t)
			{
				const uint16* const src = reinterpret_cast<const uint16*>(row);
				for (int32 x = 0; x < count; ++x)
				{
					image.data()[dst] = (src[x] ^ flip);
					dst += decoder.layout.dx;
				}
			}))
		{
			return{};
		}

		return image;
	}
}
