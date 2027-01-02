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

# include <Siv3D/ImageFormat/JPEGEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/EngineLog.hpp>
# if SIV3D_PLATFORM(WINDOWS) | SIV3D_PLATFORM(MACOS) | SIV3D_PLATFORM(WEB)
#	include <ThirdParty-prebuilt/libjpeg-turbo/turbojpeg.h>
# else
#	include <turbojpeg.h>
# endif

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView JPEGEncoder::name() const noexcept
	{
		return U"JPEG"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat JPEGEncoder::imageFormat() const noexcept
	{
		return ImageFormat::JPEG;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> JPEGEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 2> Extensions = { U"jpg", U"jpeg" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool JPEGEncoder::save(const ImageView image, const FilePathView path, const IsAlphaPremultiplied) const
	{
		return save(image, path, DefaultQuality);
	}

	bool JPEGEncoder::save(const ImageView image, const FilePathView path, const int32 quality) const
	{
		if (not image)
		{
			LOG_FAIL("❌ JPEGEncoder::save(): image is empty");
			return false;
		}

		BinaryFileWriter writer{ path };

		if (not writer)
		{
			return false;
		}

		const bool encoded = encode(image, writer, quality);
		const bool closed = writer.close();
		return (encoded && closed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool JPEGEncoder::encode(const ImageView image, IWriter& writer, const IsAlphaPremultiplied) const
	{
		return encode(image, writer, DefaultQuality);
	}

	bool JPEGEncoder::encode(const ImageView image, IWriter& writer, const int32 quality) const
	{
		if (not writer.isOpen())
		{
			return false;
		}

		const Blob blob = encode(image, quality);

		return (blob && (writer.write(blob.data(), blob.ssize()) == blob.ssize()));
	}

	Blob JPEGEncoder::encode(const ImageView image, const IsAlphaPremultiplied) const
	{
		return encode(image, DefaultQuality);
	}

	Blob JPEGEncoder::encode(const ImageView image, int32 quality) const
	{
		if (not image)
		{
			return{};
		}

		quality = Clamp(quality, 1, 100);

		const int32 width = image.width();
		const int32 height = image.height();

		const size_t size = ::tjBufSize(width, height, TJSAMP::TJSAMP_420);
		Blob blob{ size };

		unsigned long retJPEGSize = 0;

		tjhandle tj = ::tjInitCompress();

		if (not tj)
		{
			return{};
		}

		const int32 result = ::tjCompress(
			tj,
			reinterpret_cast<uint8*>(const_cast<Color*>(image.data())),
			width,
			static_cast<int32>(image.bytesPerRow()),
			height,
			4,
			reinterpret_cast<uint8*>(blob.data()),
			&retJPEGSize,
			TJ_420,
			quality,
			0
		);

		::tjDestroy(tj);

		if (result != 0)
		{
			return{};
		}

		blob.resize(retJPEGSize);

		return blob;
	}
}
