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

# include <Siv3D/ImageQuantization.hpp>
# include "ColorQuantization.hpp"
# include "ImageProcessingCommon.hpp"

namespace s3d
{
	namespace
	{
		using detail::ImageProcessing::ColorMapper;
		using detail::ImageProcessing::IsValidDither;

		[[nodiscard]]
		constexpr bool ValidColorCount(const int32 maxColors) noexcept
		{
			return ((2 <= maxColors) && (maxColors <= 256));
		}

		// 蛇行走査でも処理前の値を読めるよう、ずれた重なりだけ先に出力先へ移す。
		void MapColors(ColorMapper& mapper, ImageView src, const MutableImageView dst,
			const ImageDither dither, const IsAlphaPremultiplied premultiplied)
		{
			if ((src.data() != dst.data()) && detail::ImageProcessing::Overlaps(src, dst))
			{
				src.overwrite(dst);
				src = dst;
			}

			mapper.map(src, dst, premultiplied, dither);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	PaletteMapper
	//
	////////////////////////////////////////////////////////////////

	class PaletteMapper::Impl final : public ColorMapper
	{
	public:

		explicit Impl(const std::span<const Color> palette)
			: ColorMapper{ palette, Alpha::Ignore } {}
	};

	PaletteMapper::PaletteMapper() noexcept = default;

	PaletteMapper::PaletteMapper(const std::span<const Color> palette)
	{
		if ((not palette.empty()) && (palette.size() <= 256))
		{
			pImpl = std::make_unique<Impl>(palette);
		}
	}

	PaletteMapper::PaletteMapper(PaletteMapper&&) noexcept = default;

	PaletteMapper::~PaletteMapper() = default;

	PaletteMapper& PaletteMapper::operator =(PaletteMapper&&) noexcept = default;

	bool PaletteMapper::isEmpty() const noexcept
	{
		return (not pImpl);
	}

	Image PaletteMapper::apply(const ImageView src, const ImageDither dither, const IsAlphaPremultiplied premultiplied)
	{
		if (isEmpty() || not src || not IsValidDither(dither))
		{
			return{};
		}

		Image dst{ src.size() };
		apply(src, dst, dither, premultiplied);
		return dst;
	}

	bool PaletteMapper::apply(const ImageView src, const MutableImageView dst,
		const ImageDither dither, const IsAlphaPremultiplied premultiplied)
	{
		if (isEmpty() || not src || (src.size() != dst.size()) || not IsValidDither(dither))
		{
			return false;
		}

		MapColors(*pImpl, src, dst, dither, premultiplied);
		return true;
	}

	namespace ImageProcessing
	{
		////////////////////////////////////////////////////////////////
		//
		//	QuantizeColors
		//
		////////////////////////////////////////////////////////////////

		Image QuantizeColors(const ImageView src, const int32 maxColors,
			const ImageDither dither, const IsAlphaPremultiplied premultiplied)
		{
			if (not src || not ValidColorCount(maxColors) || not IsValidDither(dither))
			{
				return{};
			}

			Image dst{ src.size() };
			QuantizeColors(src, dst, maxColors, dither, premultiplied);
			return dst;
		}

		bool QuantizeColors(const ImageView src, const MutableImageView dst, const int32 maxColors,
			const ImageDither dither, const IsAlphaPremultiplied premultiplied)
		{
			if (not src || (src.size() != dst.size()) || not ValidColorCount(maxColors) || not IsValidDither(dither))
			{
				return false;
			}

			const auto palette = detail::ImageProcessing::GeneratePalette({ &src, 1 }, maxColors, premultiplied);
			if (palette.exact)
			{
				if (src.data() != dst.data())
				{
					src.overwrite(dst);
				}
				return true;
			}

			ColorMapper mapper{ palette.colors };
			MapColors(mapper, src, dst, dither, premultiplied);
			return true;
		}

		////////////////////////////////////////////////////////////////
		//
		//	BuildPalette
		//
		////////////////////////////////////////////////////////////////

		Array<Color> BuildPalette(const ImageView src, const int32 maxColors, const IsAlphaPremultiplied premultiplied)
		{
			return BuildPalette({ &src, 1 }, maxColors, premultiplied);
		}

		Array<Color> BuildPalette(const std::span<const ImageView> images, const int32 maxColors,
			const IsAlphaPremultiplied premultiplied)
		{
			if (images.empty() || not ValidColorCount(maxColors))
			{
				return{};
			}

			return detail::ImageProcessing::GeneratePalette(images, maxColors, premultiplied).colors;
		}

		////////////////////////////////////////////////////////////////
		//
		//	ApplyPalette
		//
		////////////////////////////////////////////////////////////////

		Image ApplyPalette(const ImageView src, const std::span<const Color> palette,
			const ImageDither dither, const IsAlphaPremultiplied premultiplied)
		{
			return PaletteMapper{ palette }.apply(src, dither, premultiplied);
		}

		bool ApplyPalette(const ImageView src, const MutableImageView dst, const std::span<const Color> palette,
			const ImageDither dither, const IsAlphaPremultiplied premultiplied)
		{
			return PaletteMapper{ palette }.apply(src, dst, dither, premultiplied);
		}
	}
}
