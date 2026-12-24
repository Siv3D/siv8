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
# include <Siv3D/Optional.hpp>
# include "../../ImageProcessing/ColorQuantization.hpp"
# include "GIFWriter.hpp"
# include <array>
# include <memory>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static Optional<detail::ImageProcessing::DitherMethod> ToDitherMethod(const GIFDither dither) noexcept
		{
			using detail::ImageProcessing::DitherMethod;

			switch (dither)
			{
			case GIFDither::None_:          return DitherMethod::Nearest;
			case GIFDither::Ordered:        return DitherMethod::Ordered;
			case GIFDither::FloydSteinberg: return DitherMethod::FloydSteinberg;
			default:                        return none;
			}
		}

		[[nodiscard]]
		static bool WriteImage(const Image& image, IWriter& writer, const uint8 alphaThreshold,
			const detail::ImageProcessing::DitherMethod dither)
		{
			const auto data = std::make_unique_for_overwrite<uint8[]>(image.pixelCount());
			const std::span<uint8> indices{ data.get(), image.pixelCount() };
			const auto palette = detail::ImageProcessing::Quantize(image, indices, 256, alphaThreshold, dither);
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
		const auto dither = ToDitherMethod(options.dither);
		if (not image || not dither)
		{
			return false;
		}

		BinaryFileWriter writer{ path };
		const bool encoded = (writer && WriteImage(image, writer, options.alphaThreshold, *dither));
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
		const auto dither = ToDitherMethod(options.dither);
		return (image && dither && writer.isOpen() && WriteImage(image, writer, options.alphaThreshold, *dither));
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
