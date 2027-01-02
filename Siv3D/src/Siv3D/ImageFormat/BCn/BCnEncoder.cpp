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

# include <Siv3D/ImageFormat/BCnEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/ImageTransform.hpp>
# include <ThirdParty/bc7enc_rdo/rdo_bc_encoder.h>
# include <ThirdParty/bc7f/bc7f.h>
# include <mutex>

namespace s3d
{
	namespace
	{
		constexpr uint32 FourCC_DX10 = PIXEL_FMT_FOURCC('D', 'X', '1', '0');
		constexpr BC7Preset DefaultBC7Preset = BC7Preset::PreferSpeed;

		[[nodiscard]]
		static bool IsValidDDSInput(const ImageView image) noexcept
		{
			return (image && ((image.width() % 4) == 0) && ((image.height() % 4) == 0));
		}

		static bool SaveDDS(const ImageView image, const FilePathView path, const auto& encode)
		{
			// Opening the writer truncates an existing file.
			if (not IsValidDDSInput(image))
			{
				return false;
			}

			BinaryFileWriter writer{ path };
			const bool encoded = (writer && encode(writer));
			const bool closed = writer.close();
			return (encoded && closed);
		}

		static void InitializeRGBCX()
		{
			static std::once_flag initialized;
			std::call_once(initialized, rgbcx::init, rgbcx::bc1_approx_mode::cBC1Ideal);
		}

		static bool WriteDDSHeader(IWriter& writer, const uint32 fourCC, const uint32 width, const uint32 height,
			const uint32 blockBytes, const uint32 mipCount)
		{
			constexpr uint8 FourCC[4] = { 'D', 'D', 'S', ' ' };
			if (not writer.write(FourCC))
			{
				return false;
			}

			DDSURFACEDESC2 desc{};
			desc.dwSize = sizeof(desc);
			desc.dwFlags = (DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_CAPS | DDSD_MIPMAPCOUNT | DDSD_LINEARSIZE);
			desc.dwHeight = height;
			desc.dwWidth = width;
			desc.lPitch = ((width / 4) * (height / 4) * blockBytes);
			desc.dwBackBufferCount = 1;
			desc.dwMipMapCount = mipCount;
			desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
			desc.ddpfPixelFormat.dwFlags = DDPF_FOURCC;
			desc.ddpfPixelFormat.dwFourCC = fourCC;
			desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
			if (1 < mipCount)
			{
				desc.ddsCaps.dwCaps |= (DDSCAPS_COMPLEX | DDSCAPS_MIPMAP);
			}

			if (not writer.write(desc))
			{
				return false;
			}

			if (fourCC != FourCC_DX10)
			{
				return true;
			}

			DDS_HEADER_DXT10 header{};
			header.dxgiFormat = DXGI_FORMAT_BC7_UNORM;
			header.resourceDimension = D3D10_RESOURCE_DIMENSION_TEXTURE2D;
			header.miscFlag = 0;
			header.arraySize = 1;
			header.miscFlags2 = 0;
			return writer.write(header);
		}

		static size_t DDSSize(const ImageView image, const size_t blockBytes, const GenerateMipmaps generateMipmaps, const bool dx10 = false)
		{
			if (not IsValidDDSInput(image))
			{
				return 0;
			}

			size_t bytes = (4 + sizeof(DDSURFACEDESC2) + (dx10 ? sizeof(DDS_HEADER_DXT10) : 0));
			const uint32 levels = (generateMipmaps ? ImageProcessing::CalculateMipmapLevel(image.width(), image.height()) : 1);

			for (uint32 mip = 0; mip < levels; ++mip)
			{
				const Size size = ImageProcessing::CalculateMipmapSize(image.size(), mip);
				bytes += (((size.x + 3) / 4) * ((size.y + 3) / 4) * blockBytes);
			}

			return bytes;
		}

		template <uint32 BlockBytes, class CompressBlock>
		static bool EncodeBlocks(IWriter& writer, const ImageView image, const CompressBlock& compressBlock)
		{
			const uint32 width = image.width();
			const uint32 height = image.height();

			const uint32 paddedWidth = ((width + 3) & ~3);
			const uint32 paddedHeight = ((height + 3) & ~3);

			const uint32 xBlocks = (paddedWidth / 4);
			const uint32 yBlocks = (paddedHeight / 4);

			uint8 pixels[4 * 4 * sizeof(Color)]{};
			std::array<Byte, 4096> buffer;
			static_assert((buffer.size() % BlockBytes) == 0);
			size_t used = 0;

			for (uint32 by = 0; by < yBlocks; ++by)
			{
				for (uint32 bx = 0; bx < xBlocks; ++bx)
				{
					const uint32 dstBaseY = (by * 4);
					const uint32 dstBaseX = (bx * 4);
					uint8* pDst = pixels;

					for (uint32 y = 0; y < 4; ++y)
					{
						if ((height <= (dstBaseY + y)))
						{
							std::memcpy(pDst, (pDst - (4 * sizeof(Color))), (4 * sizeof(Color)));
							pDst += (4 * sizeof(Color));
							continue;
						}

						for (uint32 x = 0; x < 4; ++x)
						{
							if ((width <= (dstBaseX + x)))
							{
								std::memcpy(pDst, (pDst - sizeof(Color)), sizeof(Color));
								pDst += sizeof(Color);
								continue;
							}

							std::memcpy(pDst, &image[dstBaseY + y][dstBaseX + x], sizeof(Color));
							pDst += sizeof(Color);
						}
					}

					compressBlock((buffer.data() + used), pixels);
					used += BlockBytes;

					if (used == buffer.size())
					{
						if (not writer.write(buffer))
						{
							return false;
						}

						used = 0;
					}
				}
			}

			return ((used == 0) || (writer.write(buffer.data(), used) == static_cast<int64>(used)));
		}

		template <uint32 BlockBytes, class CompressBlock>
		static bool EncodeDDS(const ImageView image, IWriter& writer, const GenerateMipmaps generateMipmaps,
			const IsAlphaPremultiplied premultiplied, const uint32 fourCC, const CompressBlock& compressBlock)
		{
			if ((not IsValidDDSInput(image)) || (not writer.isOpen()))
			{
				return false;
			}

			const uint32 width = image.width();
			const uint32 height = image.height();
			const uint32 mipCount = (generateMipmaps ? ImageProcessing::CalculateMipmapLevel(width, height) : 1);
			if (not WriteDDSHeader(writer, fourCC, width, height, BlockBytes, mipCount))
			{
				return false;
			}

			if (not EncodeBlocks<BlockBytes>(writer, image, compressBlock))
			{
				return false;
			}

			Image mipImage;
			for (uint32 mip = 1; mip < mipCount; ++mip)
			{
				const Size size = ImageProcessing::CalculateMipmapSize(image.size(), mip);
				const ImageView src = ((mip == 1) ? image : ImageView{ mipImage });
				mipImage = (premultiplied ? ImageProcessing::Resize(src, size) : ImageProcessing::ResizeChannels(src, size));

				if (not mipImage || not EncodeBlocks<BlockBytes>(writer, mipImage, compressBlock))
				{
					return false;
				}
			}

			return true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	BCnEncoder::BCnEncoder()
	{
		// Keep the existing constructor symbol. Each codec initializes its tables on first use.
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView BCnEncoder::name() const noexcept
	{
		return U"BCn"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat BCnEncoder::imageFormat() const noexcept
	{
		return ImageFormat::BCn;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> BCnEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"dds" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool BCnEncoder::save(const ImageView image, const FilePathView path, const IsAlphaPremultiplied premultiplied) const
	{
		return saveBC7(image, path, GenerateMipmaps::Yes, premultiplied);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool BCnEncoder::encode(const ImageView image, IWriter& writer, const IsAlphaPremultiplied premultiplied) const
	{
		return encodeBC7(image, writer, GenerateMipmaps::Yes, premultiplied);
	}

	Blob BCnEncoder::encode(const ImageView image, const IsAlphaPremultiplied premultiplied) const
	{
		return encodeBC7(image, GenerateMipmaps::Yes, premultiplied);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveBC1, encodeBC1
	//
	////////////////////////////////////////////////////////////////

	bool BCnEncoder::saveBC1(const ImageView image, const FilePathView path, const GenerateMipmaps generateMipmaps) const
	{
		return SaveDDS(image, path, [&](IWriter& writer) { return encodeBC1(image, writer, generateMipmaps); });
	}

	bool BCnEncoder::encodeBC1(const ImageView image, IWriter& writer, const GenerateMipmaps generateMipmaps) const
	{
		InitializeRGBCX();
		return EncodeDDS<8>(image, writer, generateMipmaps, IsAlphaPremultiplied::No, PIXEL_FMT_DXT1, [](Byte* block, const uint8* pixels)
		{
			rgbcx::encode_bc1(rgbcx::MAX_LEVEL, block, pixels, true, false);
		});
	}

	Blob BCnEncoder::encodeBC1(const ImageView image, const GenerateMipmaps generateMipmaps) const
	{
		MemoryWriter writer{ Arg::reserve = DDSSize(image, 8, generateMipmaps) };
	
		if (not encodeBC1(image, writer, generateMipmaps))
		{
			return{};
		}
		
		return writer.extractBlob();
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveBC3, encodeBC3
	//
	////////////////////////////////////////////////////////////////

	bool BCnEncoder::saveBC3(const ImageView image, const FilePathView path, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		return SaveDDS(image, path, [&](IWriter& writer) { return encodeBC3(image, writer, generateMipmaps, premultiplied); });
	}

	bool BCnEncoder::encodeBC3(const ImageView image, IWriter& writer, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		InitializeRGBCX();
		return EncodeDDS<16>(image, writer, generateMipmaps, premultiplied, PIXEL_FMT_DXT5, [](Byte* block, const uint8* pixels)
		{
			rgbcx::encode_bc3_hq(rgbcx::MAX_LEVEL, block, pixels);
		});
	}

	Blob BCnEncoder::encodeBC3(const ImageView image, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		MemoryWriter writer{ Arg::reserve = DDSSize(image, 16, generateMipmaps) };

		if (not encodeBC3(image, writer, generateMipmaps, premultiplied))
		{
			return{};
		}

		return writer.extractBlob();
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveBC4, encodeBC4
	//
	////////////////////////////////////////////////////////////////

	bool BCnEncoder::saveBC4(const ImageView image, const FilePathView path, const GenerateMipmaps generateMipmaps) const
	{
		return SaveDDS(image, path, [&](IWriter& writer) { return encodeBC4(image, writer, generateMipmaps); });
	}

	bool BCnEncoder::encodeBC4(const ImageView image, IWriter& writer, const GenerateMipmaps generateMipmaps) const
	{
		InitializeRGBCX();
		return EncodeDDS<8>(image, writer, generateMipmaps, IsAlphaPremultiplied::No, PIXEL_FMT_FOURCC('B', 'C', '4', 'U'), [](Byte* block, const uint8* pixels)
		{
			rgbcx::encode_bc4_hq(block, pixels);
		});
	}

	Blob BCnEncoder::encodeBC4(const ImageView image, const GenerateMipmaps generateMipmaps) const
	{
		MemoryWriter writer{ Arg::reserve = DDSSize(image, 8, generateMipmaps) };

		if (not encodeBC4(image, writer, generateMipmaps))
		{
			return{};
		}

		return writer.extractBlob();
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveBC5, encodeBC5
	//
	////////////////////////////////////////////////////////////////

	bool BCnEncoder::saveBC5(const ImageView image, const FilePathView path, const GenerateMipmaps generateMipmaps) const
	{
		return SaveDDS(image, path, [&](IWriter& writer) { return encodeBC5(image, writer, generateMipmaps); });
	}

	bool BCnEncoder::encodeBC5(const ImageView image, IWriter& writer, const GenerateMipmaps generateMipmaps) const
	{
		InitializeRGBCX();
		return EncodeDDS<16>(image, writer, generateMipmaps, IsAlphaPremultiplied::No, PIXEL_FMT_FOURCC('B', 'C', '5', 'U'), [](Byte* block, const uint8* pixels)
		{
			rgbcx::encode_bc5_hq(block, pixels);
		});
	}

	Blob BCnEncoder::encodeBC5(const ImageView image, const GenerateMipmaps generateMipmaps) const
	{
		MemoryWriter writer{ Arg::reserve = DDSSize(image, 16, generateMipmaps) };
		
		if (not encodeBC5(image, writer, generateMipmaps))
		{
			return{};
		}
		
		return writer.extractBlob();
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveBC7, encodeBC7
	//
	////////////////////////////////////////////////////////////////

	bool BCnEncoder::saveBC7(const ImageView image, const FilePathView path, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		return saveBC7(image, path, DefaultBC7Preset, generateMipmaps, premultiplied);
	}

	bool BCnEncoder::saveBC7(const ImageView image, const FilePathView path, const BC7Preset preset, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		if ((preset != BC7Preset::PreferSpeed) && (preset != BC7Preset::PreferQuality))
		{
			return false;
		}

		return SaveDDS(image, path, [&](IWriter& writer) { return encodeBC7(image, writer, preset, generateMipmaps, premultiplied); });
	}

	bool BCnEncoder::encodeBC7(const ImageView image, IWriter& writer, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		return encodeBC7(image, writer, DefaultBC7Preset, generateMipmaps, premultiplied);
	}

	bool BCnEncoder::encodeBC7(const ImageView image, IWriter& writer, const BC7Preset preset, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		switch (preset)
		{
		case BC7Preset::PreferSpeed:
			siv3d_bc7f::initialize();
			return EncodeDDS<16>(image, writer, generateMipmaps, premultiplied, FourCC_DX10, siv3d_bc7f::compress_block);

		case BC7Preset::PreferQuality:
			{
				static std::once_flag initialized;
				std::call_once(initialized, bc7enc_compress_block_init);

				bc7enc_compress_block_params params{};
				bc7enc_compress_block_params_init(&params);

				return EncodeDDS<16>(image, writer, generateMipmaps, premultiplied, FourCC_DX10, [&params](Byte* block, const uint8* pixels)
				{
					bc7enc_compress_block(block, pixels, &params);
				});
			}
		}

		return false;
	}

	Blob BCnEncoder::encodeBC7(const ImageView image, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		return encodeBC7(image, DefaultBC7Preset, generateMipmaps, premultiplied);
	}

	Blob BCnEncoder::encodeBC7(const ImageView image, const BC7Preset preset, const GenerateMipmaps generateMipmaps, const IsAlphaPremultiplied premultiplied) const
	{
		MemoryWriter writer{ Arg::reserve = DDSSize(image, 16, generateMipmaps, true) };

		if (not encodeBC7(image, writer, preset, generateMipmaps, premultiplied))
		{
			return{};
		}

		return writer.extractBlob();
	}
}
