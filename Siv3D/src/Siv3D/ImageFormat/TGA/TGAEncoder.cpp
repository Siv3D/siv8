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

# include <Siv3D/ImageFormat/TGAEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/EngineLog.hpp>
# include "TGAHeader.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView TGAEncoder::name() const noexcept
	{
		return U"TGA"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat TGAEncoder::imageFormat() const noexcept
	{
		return ImageFormat::TGA;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> TGAEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"tga" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool TGAEncoder::save(const Image& image, const FilePathView path) const
	{
		if (not image)
		{
			LOG_FAIL("❌ TGAEncoder::save(): image is empty");
			return false;
		}

		BinaryFileWriter writer{ path };

		if (not writer)
		{
			return false;
		}

		const bool encoded = encode(image, writer);
		const bool closed = writer.close();
		return (encoded && closed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool TGAEncoder::encode(const Image& image, IWriter& writer) const
	{
		if ((not image) || (not writer.isOpen()))
		{
			return false;
		}

		const int32 width			= image.width();
		const int32 height			= image.height();
		const size_t stride_bytes	= image.bytesPerRow();
		const TGAHeader header		= TGAHeader::Make(width, height);

		std::unique_ptr<uint8[]> line;
		try
		{
			line = std::make_unique<uint8[]>(stride_bytes);
		}
		catch (const std::bad_alloc&)
		{
			return false;
		}

		if (not writer.write(header))
		{
			return false;
		}

		const Color* pSrc = image[0];

		for (int32 y = 0; y < height; ++y)
		{
			std::memcpy(line.get(), pSrc, stride_bytes);

			size_t index = 0;

			for (int32 x = 0; x < width; ++x)
			{
				std::ranges::swap(line[index], line[index + 2]);
				index += 4;
			}

			if (writer.write(line.get(), stride_bytes) != static_cast<int64>(stride_bytes))
			{
				return false;
			}

			pSrc += width;
		}

		return true;
	}

	Blob TGAEncoder::encode(const Image& image) const
	{
		const size_t rowBytes = image.bytesPerRow();
		MemoryWriter writer{ Arg::reserve = (sizeof(TGAHeader) + rowBytes * image.height()) };

		if (not encode(image, writer))
		{
			return{};
		}

		return writer.extractBlob();
	}
}
