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

# include <Siv3D/ImageFormat/GIFEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include "../../ImageProcessing/ColorQuantization.hpp"
# include "GIFWriter.hpp"
# include <array>
# include <memory>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static bool IsValid(const GIFEncodeOptions& options) noexcept
		{
			return ((2 <= options.maxColors) && (options.maxColors <= 256)
				&& detail::ImageProcessing::IsValidDither(options.dither));
		}

		[[nodiscard]]
		static bool WriteImage(const Image& image, IWriter& writer, const GIFEncodeOptions& options)
		{
			const auto data = std::make_unique_for_overwrite<uint8[]>(image.pixelCount());
			const std::span<uint8> indices{ data.get(), image.pixelCount() };
			const auto palette = detail::ImageProcessing::Quantize(image, indices, static_cast<size_t>(options.maxColors),
				options.alphaThreshold, options.dither);
			return (not palette.empty() && detail::WriteGIF(writer, image.size(), palette, indices));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView GIFEncoder::name() const noexcept
	{
		return U"GIF"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat GIFEncoder::imageFormat() const noexcept
	{
		return ImageFormat::GIF;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> GIFEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"gif" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool GIFEncoder::save(const Image& image, const FilePathView path) const
	{
		return save(image, path, GIFEncodeOptions{});
	}

	bool GIFEncoder::save(const Image& image, const FilePathView path, const GIFEncodeOptions& options) const
	{
		if (not image || not IsValid(options))
		{
			return false;
		}

		BinaryFileWriter writer{ path };
		const bool encoded = (writer && WriteImage(image, writer, options));
		const bool closed = writer.close();
		return (encoded && closed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool GIFEncoder::encode(const Image& image, IWriter& writer) const
	{
		return encode(image, writer, GIFEncodeOptions{});
	}

	bool GIFEncoder::encode(const Image& image, IWriter& writer, const GIFEncodeOptions& options) const
	{
		return (image && IsValid(options) && writer.isOpen() && WriteImage(image, writer, options));
	}

	Blob GIFEncoder::encode(const Image& image) const
	{
		return encode(image, GIFEncodeOptions{});
	}

	Blob GIFEncoder::encode(const Image& image, const GIFEncodeOptions& options) const
	{
		MemoryWriter writer;
		if (not encode(image, writer, options))
		{
			return{};
		}

		return writer.extractBlob();
	}
}
