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

# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/ImageTransform.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include "ImageProcessingCommon.hpp"

# define STB_IMAGE_RESIZE_IMPLEMENTATION
# include <ThirdParty/stb/stb_image_resize2.h>

namespace s3d::ImageProcessing
{
	namespace
	{
		enum class ResizeMode
		{
			Premultiplied,
			Straight,
			Independent,
		};

		// Cubic filters have negative lobes. An opaque black-to-white edge
		// beside transparency can otherwise produce RGB > alpha. Clamp each
		// output span as it is written, without another pass over the image.
		void WritePremultiplied(const void* data, const int count, const int x, const int y, void* context) noexcept
		{
			const auto* in = static_cast<const uint8*>(data);
			Color* out = ((*static_cast<const MutableImageView*>(context))[y] + x);
			for (int32 i = 0; i < count; ++i, in += 4)
			{
				const uint8 a = in[3];
				out[i] = Color{ Min(in[0], a), Min(in[1], a), Min(in[2], a), a };
			}
		}

		// The output callback keeps a reference to the current destination view.
		void InitResize(STBIR_RESIZE& resize, const ImageView src, MutableImageView& dst, const ResizeMode mode)
		{
			stbir_resize_init(&resize, src.data(), src.width(), src.height(), src.bytesPerRow(),
				dst.data(), dst.width(), dst.height(), dst.bytesPerRow(),
				((mode == ResizeMode::Straight) ? STBIR_RGBA : STBIR_RGBA_PM), STBIR_TYPE_UINT8);

			if (mode == ResizeMode::Premultiplied)
			{
				stbir_set_user_data(&resize, &dst);
				stbir_set_pixel_callbacks(&resize, nullptr, WritePremultiplied);
			}
		}

		bool ResizeImpl(ImageView src, MutableImageView dst, const ResizeMode mode)
		{
			if (not src || not dst)
			{
				return false;
			}
			if (src.size() == dst.size())
			{
				src.overwrite(dst);
				return true;
			}

			Image snapshot;
			if (detail::ImageProcessing::Overlaps(src, dst))
			{
				src.copyTo(snapshot);
				src = snapshot;
			}

			STBIR_RESIZE resize;
			InitResize(resize, src, dst, mode);
			return (stbir_resize_extended(&resize) != 0);
		}

		[[nodiscard]]
		Image ResizeImpl(const ImageView src, const Size size, const ResizeMode mode)
		{
			if (not src)
			{
				return {};
			}

			Image dst{ size };
			if (not ResizeImpl(src, dst, mode))
			{
				return {};
			}
			return dst;
		}
	}

	Image Resize(const Image& src, const Size size, const IsAlphaPremultiplied premultiplied)
	{
		return Resize(ImageView{ src }, size, premultiplied);
	}

	Image Resize(const ImageView src, const Size size, const IsAlphaPremultiplied premultiplied)
	{
		return ResizeImpl(src, size, (premultiplied ? ResizeMode::Premultiplied : ResizeMode::Straight));
	}

	bool Resize(const ImageView src, const MutableImageView dst, const IsAlphaPremultiplied premultiplied)
	{
		return ResizeImpl(src, dst, (premultiplied ? ResizeMode::Premultiplied : ResizeMode::Straight));
	}

	Image ResizeChannels(const ImageView src, const Size size)
	{
		return ResizeImpl(src, size, ResizeMode::Independent);
	}

	bool ResizeChannels(const ImageView src, const MutableImageView dst)
	{
		return ResizeImpl(src, dst, ResizeMode::Independent);
	}

	Array<Image> GenerateMipmaps(ImageView src, const uint32 maxLevels)
	{
		Array<Image> result;
		const uint32 levels = CalculateMipmapLevel(src.width(), src.height());
		if (levels <= 1)
		{
			return result;
		}

		const uint32 count = Min(maxLevels, (levels - 1));
		result.reserve(count);
		for (uint32 i = 0; i < count; ++i)
		{
			Image& next = result.emplace_back(CalculateMipmapSize(src.size(), 1));
			if (not Resize(src, next))
			{
				return {};
			}
			src = next;
		}
		return result;
	}

	Image ResizeSpriteSheet(const ImageView src, const SpriteSheetLayout& srcLayout, const SpriteSheetLayout& dstLayout)
	{
		const Size size = dstLayout.size();
		if (not src || (src.size() != srcLayout.size()) || size.isZero()
			|| ((srcLayout.columns * srcLayout.rows) != (dstLayout.columns * dstLayout.rows)))
		{
			return {};
		}

		Image dst{ size, Color{ 0, 0 } };
		const int32 cells = (srcLayout.columns * srcLayout.rows);
		if (srcLayout.cellSize == dstLayout.cellSize)
		{
			for (int32 i = 0; i < cells; ++i)
			{
				src.subview(srcLayout.region(i)).overwrite(dst(dstLayout.region(i)));
			}
			return dst;
		}

		// All cells have the same scale. Reuse the filter weights and scratch storage.
		MutableImageView out = dst(dstLayout.region(0));
		STBIR_RESIZE resize;
		InitResize(resize, src.subview(srcLayout.region(0)), out, ResizeMode::Premultiplied);
		const ScopeExit release{ [&] { stbir_free_samplers(&resize); } };
		if (not stbir_build_samplers(&resize) || not stbir_resize_extended(&resize))
		{
			return {};
		}

		for (int32 i = 1; i < cells; ++i)
		{
			const ImageView in = src.subview(srcLayout.region(i));
			out = dst(dstLayout.region(i));
			stbir_set_buffer_ptrs(&resize, in.data(), in.bytesPerRow(), out.data(), out.bytesPerRow());
			if (not stbir_resize_extended(&resize))
			{
				return {};
			}
		}
		return dst;
	}

	Array<Image> GenerateMipmaps(ImageView src, SpriteSheetLayout layout, const uint32 maxLevels)
	{
		Array<Image> result;
		if (not src || (src.size() != layout.size()))
		{
			return result;
		}

		while ((result.size() < maxLevels) && (2 <= layout.padding)
			&& (((layout.cellSize.x | layout.cellSize.y | layout.padding) & 1) == 0))
		{
			const SpriteSheetLayout half{ (layout.cellSize / 2), layout.columns, layout.rows, (layout.padding / 2) };
			Image next = ResizeSpriteSheet(src, layout, half);
			if (not next)
			{
				return {};
			}
			src = result.emplace_back(std::move(next));
			layout = half;
		}
		return result;
	}
}
