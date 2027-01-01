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

# pragma once
# include <functional>
# include <Siv3D/ImageMask.hpp>
# include <Siv3D/ImageBorder.hpp>

namespace s3d::detail::ImageProcessing
{
	[[nodiscard]]
	inline uint8 ReadChannel(const Color c, const ImageChannel channel) noexcept
	{
		switch (channel)
		{
		case ImageChannel::Red: return c.r;
		case ImageChannel::Green: return c.g;
		case ImageChannel::Blue: return c.b;
		case ImageChannel::Grayscale: return c.grayscale8();
		default: return c.a;
		}
	}

	[[nodiscard]]
	constexpr bool ValidRadius(const Size radius) noexcept
	{
		return ((0 <= radius.x) && (radius.x <= Image::MaxWidth)
			&& (0 <= radius.y) && (radius.y <= Image::MaxHeight));
	}

	template <class F>
	[[nodiscard]]
	Image Filtered(const ImageView src, const Size radius, F apply)
	{
		if (not src || not ValidRadius(radius))
		{
			return{};
		}

		Image dst{ src.size() };
		apply(dst);
		return dst;
	}

	// size is a positive image dimension.
	[[nodiscard]]
	inline int32 BorderIndex(const int32 x, const int32 size, const ImageBorder border) noexcept
	{
		if (static_cast<uint32>(x) < static_cast<uint32>(size))
		{
			return x;
		}

		switch (border)
		{
		case ImageBorder::Clamp:
			return ((x < 0) ? 0 : (size - 1));
		case ImageBorder::Repeat:
		case ImageBorder::Mirror:
			{
				const int32 period = ((border == ImageBorder::Repeat) ? size : (size * 2));
				const int32 rem = (x % period);
				const int32 index = ((rem < 0) ? (rem + period) : rem);
				return ((index < size) ? index : (period - 1 - index));
			}
		default:
			return -1;
		}
	}

	[[nodiscard]]
	inline bool Overlaps(ImageView a, ImageView b) noexcept
	{
		if (not a || not b)
		{
			return false;
		}

		const auto less = std::less<const Color*>{};
		if (less(b.data(), a.data()))
		{
			std::swap(a, b);
		}
		if (not less(b.data(), (a[a.height() - 1] + a.width())))
		{
			return false;
		}

		// Only views of the same owner can intersect. Check both possible
		// horizontal alignments to exclude disjoint columns in an atlas.
		const auto stride = (a.bytesPerRow() / sizeof(Color));
		const auto dx = (static_cast<size_t>(b.data() - a.data()) % stride);
		return ((dx < static_cast<size_t>(a.width())) || (stride < (dx + b.width())));
	}

	// A point operation reads each source pixel exactly once. Traverse backwards
	// for a shifted overlap, preserving the original source without a snapshot.
	template <class F>
	inline bool Transform(const ImageView src, const MutableImageView dst, F f)
	{
		if (not src || (src.size() != dst.size()))
		{
			return false;
		}
		const auto apply = [&](const Color input, Color& output)
		{
			if constexpr (std::is_invocable_v<F&, Color, Color>)
			{
				output = f(input, output);
			}
			else
			{
				output = f(input);
			}
		};

		if (std::less<const Color*>{}(src.data(), dst.data()) && Overlaps(src, dst))
		{
			for (int32 y = src.height(); y-- > 0;)
			{
				const Color* in = src[y];
				Color* out = dst[y];
				for (int32 x = src.width(); x-- > 0;)
				{
					apply(in[x], out[x]);
				}
			}
		}
		else
		{
			for (int32 y = 0; y < src.height(); ++y)
			{
				const Color* in = src[y];
				Color* out = dst[y];
				for (int32 x = 0; x < src.width(); ++x)
				{
					apply(in[x], out[x]);
				}
			}
		}
		return true;
	}
}
