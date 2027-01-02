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
# include <Siv3D/Image.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/EngineLog.hpp>
# include "TGAHeader.hpp"
# include <algorithm>
# include <cstring>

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

	bool TGAEncoder::save(const ImageView image, const FilePathView path, const IsAlphaPremultiplied premultiplied) const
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

		const bool encoded = encode(image, writer, premultiplied);
		const bool closed = writer.close();
		return (encoded && closed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool TGAEncoder::encode(const ImageView image, IWriter& writer, const IsAlphaPremultiplied premultiplied) const
	{
		if ((not image) || (not writer.isOpen()))
		{
			return false;
		}

		const int32 width			= image.width();
		const int32 height			= image.height();
		const size_t rowBytes		= (width * sizeof(Color));
		const TGAHeader header		= TGAHeader::Make(width, height);

		Image line;
		try
		{
			line.resize(width, 1);
		}
		catch (const std::bad_alloc&)
		{
			return false;
		}

		if (not writer.write(header))
		{
			return false;
		}

		for (int32 y = 0; y < height; ++y)
		{
			std::memcpy(line.data(), image[y], rowBytes);
			if (premultiplied)
			{
				const auto first = std::ranges::find_if(line, [](const Color c) { return (c.a != 255); });
				if (first != line.end())
				{
					const int32 x = static_cast<int32>(first - line.begin());
					line(x, 0, (width - x), 1).unpremultiplyAlpha();
				}
			}

			// R と B の交換は RGBA → BGRA でも同じ。
			line.bgraToRGBA();
			if (writer.write(line.data(), rowBytes) != static_cast<int64>(rowBytes))
			{
				return false;
			}
		}

		return true;
	}

	Blob TGAEncoder::encode(const ImageView image, const IsAlphaPremultiplied premultiplied) const
	{
		const size_t rowBytes = (image.width() * sizeof(Color));
		MemoryWriter writer{ Arg::reserve = (sizeof(TGAHeader) + rowBytes * image.height()) };

		if (not encode(image, writer, premultiplied))
		{
			return{};
		}

		return writer.extractBlob();
	}
}
