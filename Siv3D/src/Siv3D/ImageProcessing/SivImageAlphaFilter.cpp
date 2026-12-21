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

# include <algorithm>
# include <array>
# include <Siv3D/ImageFilter.hpp>
# include "ImageProcessingCommon.hpp"

namespace s3d::ImageProcessing
{
	namespace
	{
		using detail::ImageProcessing::Filtered;
		using detail::ImageProcessing::Overlaps;
		using detail::ImageProcessing::ValidRadius;

		enum class AlphaOp
		{
			Dilate,
			Erode,
			Outline,
		};

		// Fixed, short windows can reduce contiguous rows without a queue.
		template <AlphaOp Op, int32 Radius>
		void SmallAlphaFilter(const ImageView src, const MutableImageView dst)
		{
			constexpr int32 Diameter = (2 * Radius + 1);
			const auto combine = [](const uint8 a, const uint8 b)
			{
				return ((Op == AlphaOp::Erode) ? std::min(a, b) : std::max(a, b));
			};

			// Overlapping views share a stride. Walk away from unread input and
			// retain whole alpha rows, including the original center for outlines.
			const bool reverse = (std::less<const Color*>{}(src.data(), dst.data()) && Overlaps(src, dst));
			const int32 width = src.width(), height = src.height();
			const auto index = [=](const int32 y) { return (reverse ? (height - 1 - y) : y); };
			const auto storage = std::make_unique_for_overwrite<uint8[]>(width * (Diameter + 1) + 2 * Radius);
			std::array<uint8*, Diameter> rows;
			for (int32 i = 0; i < Diameter; ++i)
			{
				rows[i] = (storage.get() + i * width);
			}
			uint8* const vertical = (storage.get() + Diameter * width + Radius);
			std::fill_n((vertical - Radius), Radius, uint8{ 0 });
			std::fill_n((vertical + width), Radius, uint8{ 0 });

			for (int32 y = -2 * Radius; y < height; ++y)
			{
				std::rotate(rows.begin(), (rows.begin() + 1), rows.end());
				uint8* const next = rows.back();
				const int32 input = (y + Radius);
				if ((input < 0) || (height <= input))
				{
					std::fill_n(next, width, uint8{ 0 });
				}
				else
				{
					const Color* const in = src[index(input)];
					for (int32 x = 0; x < width; ++x)
					{
						next[x] = in[x].a;
					}
				}
				if (y < 0)
				{
					continue;
				}

				for (int32 x = 0; x < width; ++x)
				{
					uint8 value = rows[0][x];
					for (int32 i = 1; i < Diameter; ++i)
					{
						value = combine(value, rows[i][x]);
					}
					vertical[x] = value;
				}

				Color* const out = dst[index(y)];
				for (int32 x = 0; x < width; ++x)
				{
					uint8 value = vertical[x];
					for (int32 i = 1; i <= Radius; ++i)
					{
						value = combine(value, combine(vertical[x - i], vertical[x + i]));
					}
					if constexpr (Op == AlphaOp::Outline)
					{
						value -= rows[Radius][x];
					}
					out[x] = Color{ value, value };
				}
			}
		}

		// Each group of 2r+1 windows shares a pivot. Store suffix extrema up
		// to the pivot, then extend a running extremum to its right. The next
		// group reads from pivot+1, so both halves can reuse the input storage.
		// A step is one pixel in the X pass and an entire row in the Y pass.
		template <bool Erode>
		void Extremum(uint8* const data, const int32 length, const int32 lanes, const int32 radius, auto write)
		{
			const auto combine = [](const uint8 a, const uint8 b)
			{
				return (Erode ? std::min(a, b) : std::max(a, b));
			};
			const int32 diameter = (2 * radius + 1);
			for (int32 start = 0; start < length; start += diameter)
			{
				const int32 pivot = std::min((start + radius), (length - 1));
				const int32 first = std::max((start - radius), 0);
				for (int32 i = (pivot - 1); first <= i; --i)
				{
					uint8* const row = (data + i * lanes);
					for (int32 j = 0; j < lanes; ++j)
					{
						row[j] = combine(row[j], row[j + lanes]);
					}
				}

				uint8* const right = (data + pivot * lanes);
				const int32 end = std::min((start + diameter), length);
				for (int32 i = start; i < end; ++i)
				{
					const uint8* const left = (data + std::max((i - radius), 0) * lanes);
					const uint8* const next = (data + std::min((i + radius), (length - 1)) * lanes);
					// Clipping leaves a maximum unchanged. For a minimum any
					// missing sample makes the whole window transparent.
					const bool outside = ((i < radius) || (length <= (i + radius)));
					for (int32 j = 0; j < lanes; ++j)
					{
						right[j] = combine(right[j], next[j]);
						write(i, j, ((Erode && outside) ? uint8{ 0 } : combine(left[j], right[j])));
					}
				}
			}
		}

		template <AlphaOp Op>
		bool AlphaFilter(ImageView src, const MutableImageView dst, const int32 radius)
		{
			if (not src || (src.size() != dst.size()) || not ValidRadius(Size{ radius, radius }))
			{
				return false;
			}

			if (not radius)
			{
				return detail::ImageProcessing::Transform(src, dst, [](Color c)
					{
						return ((Op == AlphaOp::Outline) ? Color{ 0, 0 } : Color{ c.a, c.a });
					});
			}
			switch (radius)
			{
			case 1: SmallAlphaFilter<Op, 1>(src, dst); return true;
			case 2: SmallAlphaFilter<Op, 2>(src, dst); return true;
			case 3: SmallAlphaFilter<Op, 3>(src, dst); return true;
			case 4: SmallAlphaFilter<Op, 4>(src, dst); return true;
			}

			const int32 width = src.width(), height = src.height();
			const auto temp = std::make_unique_for_overwrite<uint8[]>(src.pixelCount() + width);
			uint8* const row = (temp.get() + src.pixelCount());
			for (int32 y = 0; y < height; ++y)
			{
				const Color* const in = src[y];
				for (int32 x = 0; x < width; ++x)
				{
					row[x] = in[x].a;
				}
				uint8* const out = (temp.get() + y * width);
				Extremum<Op == AlphaOp::Erode>(row, width, 1, radius,
					[&](const int32 x, int32, const uint8 value) { out[x] = value; });
			}

			if constexpr (Op == AlphaOp::Outline)
			{
				// Only outlines still need the original center alpha. Move a
				// shifted overlap into place before reading it pointwise.
				if ((src.data() != dst.data()) && Overlaps(src, dst))
				{
					src.overwrite(dst);
					src = dst;
				}
			}

			Extremum<Op == AlphaOp::Erode>(temp.get(), height, width, radius,
				[&](const int32 y, const int32 x, uint8 value)
				{
					if constexpr (Op == AlphaOp::Outline)
					{
						value -= src[y][x].a;
					}
					dst[y][x] = Color{ value, value };
				});
			return true;
		}
	}

	bool DilateAlpha(const ImageView src, const MutableImageView dst, const int32 radius)
	{
		return AlphaFilter<AlphaOp::Dilate>(src, dst, radius);
	}

	Image DilateAlpha(const ImageView src, const int32 radius)
	{
		return Filtered(src, Size{ radius, radius }, [&](MutableImageView dst) { DilateAlpha(src, dst, radius); });
	}

	bool ErodeAlpha(const ImageView src, const MutableImageView dst, const int32 radius)
	{
		return AlphaFilter<AlphaOp::Erode>(src, dst, radius);
	}

	Image ErodeAlpha(const ImageView src, const int32 radius)
	{
		return Filtered(src, Size{ radius, radius }, [&](MutableImageView dst) { ErodeAlpha(src, dst, radius); });
	}

	bool OutlineAlpha(const ImageView src, const MutableImageView dst, const int32 radius)
	{
		return AlphaFilter<AlphaOp::Outline>(src, dst, radius);
	}

	Image OutlineAlpha(const ImageView src, const int32 radius)
	{
		return Filtered(src, Size{ radius, radius }, [&](MutableImageView dst) { OutlineAlpha(src, dst, radius); });
	}
}
