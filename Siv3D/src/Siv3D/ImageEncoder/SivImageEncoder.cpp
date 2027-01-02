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

# include <Siv3D/ImageEncoder.hpp>
# include <Siv3D/Image.hpp>
# include "IImageEncoder.hpp"
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/FileSystem.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static String GetEncoderName(const ImageFormat imageFormat)
		{
			if (imageFormat == ImageFormat::Unspecified)
			{
				return{};
			}

			return Format(imageFormat);
		}
	}

	namespace ImageEncoder
	{		
		////////////////////////////////////////////////////////////////
		//
		//	Save
		//
		////////////////////////////////////////////////////////////////

		bool Save(const ImageView image, ImageFormat format, const FilePathView path, const IsAlphaPremultiplied premultiplied)
		{
			if (not image)
			{
				return false;
			}

			String encoderName;

			if (format == ImageFormat::Unspecified)
			{
				encoderName = SIV3D_ENGINE(ImageEncoder)->getEncoderNameFromExtension(FileSystem::Extension(path));
			}
			else
			{
				encoderName = Format(format);
			}

			return Save(image, encoderName, path, premultiplied);
		}

		bool Save(const ImageView image, const StringView encoderName, const FilePathView path, const IsAlphaPremultiplied premultiplied)
		{
			return SIV3D_ENGINE(ImageEncoder)->save(image, encoderName, path, premultiplied);
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	Encode
		//
		////////////////////////////////////////////////////////////////

		bool Encode(const ImageView image, const ImageFormat format, IWriter& writer, const IsAlphaPremultiplied premultiplied)
		{
			return Encode(image, GetEncoderName(format), writer, premultiplied);
		}

		bool Encode(const ImageView image, const StringView encoderName, IWriter& writer, const IsAlphaPremultiplied premultiplied)
		{
			return SIV3D_ENGINE(ImageEncoder)->encode(image, encoderName, writer, premultiplied);
		}

		Blob Encode(const ImageView image, const ImageFormat format, const IsAlphaPremultiplied premultiplied)
		{
			return Encode(image, GetEncoderName(format), premultiplied);
		}

		Blob Encode(const ImageView image, const StringView encoderName, const IsAlphaPremultiplied premultiplied)
		{
			return SIV3D_ENGINE(ImageEncoder)->encode(image, encoderName, premultiplied);
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	Add
		//
		////////////////////////////////////////////////////////////////

		bool Add(std::unique_ptr<IImageEncoder> Encoder)
		{
			return SIV3D_ENGINE(ImageEncoder)->add(std::move(Encoder));
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	Remove
		//
		////////////////////////////////////////////////////////////////

		void Remove(const StringView encoderName)
		{
			return SIV3D_ENGINE(ImageEncoder)->remove(encoderName);
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	IsRegistered
		//
		////////////////////////////////////////////////////////////////

		bool IsRegistered(const StringView encoderName) noexcept
		{
			for (const auto& encoder : SIV3D_ENGINE(ImageEncoder)->enumEncoder())
			{
				if (encoder->name() == encoderName)
				{
					return true;
				}
			}

			return false;
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	Enum
		//
		////////////////////////////////////////////////////////////////

		const Array<std::unique_ptr<IImageEncoder>>& Enum() noexcept
		{
			return SIV3D_ENGINE(ImageEncoder)->enumEncoder();
		}
	}
}
