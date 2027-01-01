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

# include <Siv3D/Dialog.hpp>
# include <Siv3D/AudioDecoder.hpp>
# include <Siv3D/AudioEncoder.hpp>

namespace s3d
{
	namespace
	{
		static const Array<FileDialogFilter> DefaultOpenImageFileFilters =
		{
			FileDialogFilter::AllImageFiles(),
			FileDialogFilter::PNG(),
			FileDialogFilter::JPEG(),
			FileDialogFilter::BMP(),
			FileDialogFilter::GIF(),
			FileDialogFilter::TGA(),
			FileDialogFilter::SVG(),
			FileDialogFilter::WebP(),
			FileDialogFilter::TIFF(),
			FileDialogFilter::PPM(),
			FileDialogFilter::DDS(),
		};

		[[nodiscard]]
		static Array<FileDialogFilter> AudioFileFilters(const auto& codecs, const bool includeAll)
		{
			Array<FileDialogFilter> filters;
			if (includeAll)
			{
				filters.push_back({ U"All Audio Files", {} });
			}

			for (const auto& codec : codecs)
			{
				const auto extensions = codec->possibleExtensions();
				if (extensions.empty())
				{
					continue;
				}

				FileDialogFilter filter{ String{ codec->name() }, {} };
				for (const auto extension : extensions)
				{
					filter.extensions.emplace_back(extension);
					if (includeAll && (not filters.front().extensions.contains(filter.extensions.back())))
					{
						filters.front().extensions.push_back(filter.extensions.back());
					}
				}

				filters.push_back(std::move(filter));
			}

			return filters;
		}

		static const Array<FileDialogFilter> DefaultSaveImageFileFilters =
		{
			FileDialogFilter::PNG(),
			FileDialogFilter::JPEG(),
			FileDialogFilter::BMP(),
			FileDialogFilter::GIF(),
			FileDialogFilter::TGA(),
			FileDialogFilter::WebP(),
			FileDialogFilter::TIFF(),
			FileDialogFilter::PPM(),
			FileDialogFilter::DDS(),
		};
	}

	namespace Dialog
	{
		////////////////////////////////////////////////////////////////
		//
		//	OpenImage
		//
		////////////////////////////////////////////////////////////////

		Image OpenImage(const OpenFileDialogOptions& options)
		{
			return OpenImage(PremultiplyAlpha::Yes, options);
		}

		Image OpenImage(const PremultiplyAlpha premultiplyAlpha, const OpenFileDialogOptions& options)
		{
			OpenFileDialogOptions optionsOverride = options;
			optionsOverride.filters = DefaultOpenImageFileFilters;

			if (const auto path = OpenFile(optionsOverride))
			{
				return Image{ *path, premultiplyAlpha };
			}

			return{};
		}

		////////////////////////////////////////////////////////////////
		//
		//	OpenTexture
		//
		////////////////////////////////////////////////////////////////

		Texture OpenTexture(const OpenFileDialogOptions& options)
		{
			return OpenTexture(TextureDesc::Default2D, options);
		}

		Texture OpenTexture(const TextureDesc textureDesc, const OpenFileDialogOptions& options)
		{
			OpenFileDialogOptions optionsOverride = options;
			optionsOverride.filters = DefaultOpenImageFileFilters;

			if (const auto path = OpenFile(optionsOverride))
			{
				return Texture{ *path, textureDesc };
			}

			return{};
		}

		////////////////////////////////////////////////////////////////
		//
		//	OpenWave
		//
		////////////////////////////////////////////////////////////////

		Wave OpenWave(const OpenFileDialogOptions& options)
		{
			OpenFileDialogOptions optionsOverride = options;
			if (optionsOverride.filters.empty())
			{
				optionsOverride.filters = AudioFileFilters(AudioDecoder::Enum(), true);
			}
			
			if (const auto path = OpenFile(optionsOverride))
			{
				return Wave{ *path };
			}
			
			return{};
		}

		////////////////////////////////////////////////////////////////
		//
		//	OpenAudio
		//
		////////////////////////////////////////////////////////////////

		////////////////////////////////////////////////////////////////
		//
		//	SaveImage
		//
		////////////////////////////////////////////////////////////////

		Optional<FilePath> SaveImage(const SaveFileDialogOptions& options)
		{
			SaveFileDialogOptions optionsOverride = options;
			optionsOverride.filters = DefaultSaveImageFileFilters;
			return SaveFile(optionsOverride);
		}

		////////////////////////////////////////////////////////////////
		//
		//	SaveWave
		//
		////////////////////////////////////////////////////////////////

		Optional<FilePath> SaveWave(const SaveFileDialogOptions& options)
		{
			SaveFileDialogOptions optionsOverride = options;
			if (optionsOverride.filters.empty())
			{
				optionsOverride.filters = AudioFileFilters(AudioEncoder::Enum(), false);
			}
			return SaveFile(optionsOverride);
		}
	}
}
