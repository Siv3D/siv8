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
# include <cmath>
# include <Siv3D/ImageFilter.hpp>
# include "ImageProcessingCommon.hpp"

namespace s3d::ImageProcessing
{
	namespace
	{
		using detail::ImageProcessing::BorderIndex;
		using detail::ImageProcessing::Overlaps;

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

		// Keep straight RGB weighted by byte alpha (0..65025) until the final division.
		void LoadRow(const Color* src, Float4* row, const int32 width, const int32 radius,
			const ImageBorder border, const IsAlphaPremultiplied premultiplied) noexcept
		{
			if (premultiplied)
			{
				for (int32 x = 0; x < width; ++x)
				{
					const Color p = src[x];
					row[x] = Float4{ p.r, p.g, p.b, p.a };
				}
			}
			else
			{
				for (int32 x = 0; x < width; ++x)
				{
					const Color p = src[x];
					row[x] = Float4{ p.r * p.a, p.g * p.a, p.b * p.a, p.a };
				}
			}

			if (border == ImageBorder::Transparent)
			{
				std::fill_n((row - radius), radius, Float4{});
				std::fill_n((row + width), radius, Float4{});
			}
			else
			{
				for (int32 i = 0; i < radius; ++i)
				{
					row[i - radius] = row[BorderIndex((i - radius), width, border)];
					row[i + width] = row[BorderIndex((i + width), width, border)];
				}
			}
		}

		template <class Float>
		[[nodiscard]]
		Color FilterColor(const Vector4D<Float> sum, const IsAlphaPremultiplied premultiplied) noexcept
		{
			const uint8 a = static_cast<uint8>(sum.w + Float{ 0.5 });
			if (not a)
			{
				return Color{ 0, 0 };
			}

			const Float scale = (premultiplied ? Float{ 1 } : (Float{ 1 } / sum.w));
			return Color{
				static_cast<uint8>(sum.x * scale + Float{ 0.5 }),
				static_cast<uint8>(sum.y * scale + Float{ 0.5 }),
				static_cast<uint8>(sum.z * scale + Float{ 0.5 }), a };
		}

		[[nodiscard]]
		Color SharpenColor(const Color pixel, const Float4 blurred, const double amount,
			const IsAlphaPremultiplied premultiplied) noexcept
		{
			if (not pixel.a)
			{
				return pixel;
			}

			const double limit = (premultiplied ? pixel.a : 255);
			const double scale = ((premultiplied ? pixel.a : 1.0) / blurred.w);
			const auto channel = [=](const double value, const double average)
			{
				return static_cast<uint8>(std::clamp((value + (value - average * scale) * amount), 0.0, limit) + 0.5);
			};
			return Color{ channel(pixel.r, blurred.x), channel(pixel.g, blurred.y), channel(pixel.b, blurred.z), pixel.a };
		}

		// Symmetric weights. The length of the retained kernel identifies its radius.
		[[nodiscard]]
		const float* GaussianWeights(Array<float>& weights, const int32 radius)
		{
			if (weights.size() != static_cast<size_t>(radius + 1))
			{
				weights.resize(radius + 1);
				const double sigma = (0.3 * radius + 0.5);
				const double scale = (-0.5 / (sigma * sigma));
				double sum = 1.0;
				weights[0] = 1.0f;
				for (int32 i = 1; i <= radius; ++i)
				{
					const double value = std::exp(scale * i * i);
					weights[i] = static_cast<float>(value);
					sum += (value * 2.0);
				}
				for (float& w : weights)
				{
					w = static_cast<float>(w / sum);
				}
			}
			return weights.data();
		}
	}

	Float4* BlurWorkspace::prepare(const Size size, const int32 radiusX)
	{
		const size_t count = (static_cast<size_t>(size.x) * size.y);
		if (not m_pixels || (m_capacity < count))
		{
			m_pixels = std::make_unique_for_overwrite<Float4[]>(count);
			m_capacity = count;
		}
		m_row.resize(size.x + radiusX * 2);
		return m_pixels.get();
	}

	void BlurWorkspace::gaussian(const ImageView src, const MutableImageView dst, const Size radius,
		const ImageBorder border, const IsAlphaPremultiplied premultiplied, const double sharpenAmount)
	{
		if (radius == Size{ 0, 0 })
		{
			src.overwrite(dst);
			return;
		}

		const int32 width = src.width(), height = src.height();
		Float4* const temp = prepare(src.size(), radius.x);
		Float4* const row = (m_row.data() + radius.x);
		const float* const wx = GaussianWeights(m_weightsX, radius.x);
		const float* const wy = ((radius.y == radius.x) ? wx : GaussianWeights(m_weightsY, radius.y));

		for (int32 y = 0; y < height; ++y)
		{
			Float4* const out = (temp + y * width);
			if (not radius.x)
			{
				LoadRow(src[y], out, width, 0, border, premultiplied);
				continue;
			}

			LoadRow(src[y], row, width, radius.x, border, premultiplied);
			for (int32 x = 0; x < width; ++x)
			{
				Float4 sum = (row[x] * wx[0]);
				for (int32 i = 1; i <= radius.x; ++i)
				{
					sum += ((row[x - i] + row[x + i]) * wx[i]);
				}
				out[x] = sum;
			}
		}

		// Accumulate contiguous rows instead of scanning a column per pixel.
		for (int32 y = 0; y < height; ++y)
		{
			const Float4* const center = (temp + y * width);
			for (int32 x = 0; x < width; ++x)
			{
				row[x] = (center[x] * wy[0]);
			}

			for (int32 i = 1; i <= radius.y; ++i)
			{
				const int32 a = BorderIndex((y - i), height, border);
				const int32 b = BorderIndex((y + i), height, border);
				if ((a >= 0) && (b >= 0))
				{
					const Float4* top = (temp + a * width);
					const Float4* bottom = (temp + b * width);
					for (int32 x = 0; x < width; ++x)
					{
						row[x] += ((top[x] + bottom[x]) * wy[i]);
					}
				}
				else if ((a >= 0) || (b >= 0))
				{
					const Float4* edge = (temp + std::max(a, b) * width);
					for (int32 x = 0; x < width; ++x)
					{
						row[x] += (edge[x] * wy[i]);
					}
				}
				else
				{
					break;
				}
			}

			Color* const out = dst[y];
			if (sharpenAmount > 0.0)
			{
				const Color* const original = src[y];
				for (int32 x = 0; x < width; ++x)
				{
					out[x] = SharpenColor(original[x], row[x], sharpenAmount, premultiplied);
				}
			}
			else
			{
				for (int32 x = 0; x < width; ++x)
				{
					out[x] = FilterColor(row[x], premultiplied);
				}
			}
		}
	}

	bool GaussianBlur(const ImageView src, const MutableImageView dst, const Size radius,
		const ImageBorder border, const IsAlphaPremultiplied premultiplied, BlurWorkspace* workspace)
	{
		if (not src || (src.size() != dst.size()) || not ValidRadius(radius))
		{
			return false;
		}

		BlurWorkspace local;
		(workspace ? *workspace : local).gaussian(src, dst, radius, border, premultiplied, 0.0);
		return true;
	}

	bool GaussianBlur(const ImageView src, const MutableImageView dst, const int32 radius,
		const ImageBorder border, const IsAlphaPremultiplied premultiplied, BlurWorkspace* workspace)
	{
		return GaussianBlur(src, dst, Size{ radius, radius }, border, premultiplied, workspace);
	}

	Image GaussianBlur(const ImageView src, const Size radius, const ImageBorder border, const IsAlphaPremultiplied premultiplied)
	{
		return Filtered(src, radius, [&](MutableImageView dst) { GaussianBlur(src, dst, radius, border, premultiplied); });
	}

	Image GaussianBlur(const ImageView src, const int32 radius, const ImageBorder border, const IsAlphaPremultiplied premultiplied)
	{
		return GaussianBlur(src, Size{ radius, radius }, border, premultiplied);
	}

	bool Sharpen(const ImageView src, const MutableImageView dst, const int32 radius, const double amount,
		const ImageBorder border, const IsAlphaPremultiplied premultiplied, BlurWorkspace* workspace)
	{
		const Size radii{ radius, radius };
		if (not src || (src.size() != dst.size()) || not ValidRadius(radii) || (amount < 0.0))
		{
			return false;
		}
		if ((not radius) || (amount == 0.0))
		{
			src.overwrite(dst);
			return true;
		}

		BlurWorkspace local;
		BlurWorkspace& work = (workspace ? *workspace : local);
		if ((src.data() != dst.data()) && Overlaps(src, dst))
		{
			const Image copy = src.cloned();
			work.gaussian(copy, dst, radii, border, premultiplied, amount);
		}
		else
		{
			work.gaussian(src, dst, radii, border, premultiplied, amount);
		}
		return true;
	}

	Image Sharpen(const ImageView src, const int32 radius, const double amount, const ImageBorder border,
		const IsAlphaPremultiplied premultiplied)
	{
		if (amount < 0.0)
		{
			return{};
		}
		return Filtered(src, Size{ radius, radius }, [&](MutableImageView dst)
			{
				Sharpen(src, dst, radius, amount, border, premultiplied);
			});
	}

	bool BoxBlur(const ImageView src, const MutableImageView dst, const Size radius,
		const ImageBorder border, const IsAlphaPremultiplied premultiplied, BlurWorkspace* workspace)
	{
		if (not src || (src.size() != dst.size()) || not ValidRadius(radius))
		{
			return false;
		}
		if (radius == Size{ 0, 0 })
		{
			src.overwrite(dst);
			return true;
		}

		BlurWorkspace local;
		BlurWorkspace& work = (workspace ? *workspace : local);
		const int32 width = src.width(), height = src.height();
		Float4* const temp = work.prepare(src.size(), radius.x);
		Float4* const row = (work.m_row.data() + radius.x);
		work.m_sums.resize(width);
		Vec4* const sums = work.m_sums.data();

		// Accumulate both sliding windows in double to avoid drift along long rows.
		for (int32 y = 0; y < height; ++y)
		{
			LoadRow(src[y], row, width, radius.x, border, premultiplied);
			Vec4 sum{};
			for (int32 i = -radius.x; i <= radius.x; ++i)
			{
				sum += row[i];
			}

			Float4* const out = (temp + y * width);
			out[0] = sum;
			for (int32 x = 1; x < width; ++x)
			{
				sum += (row[x + radius.x] - row[x - radius.x - 1]);
				out[x] = sum;
			}
		}

		std::fill_n(sums, width, Vec4{});
		const auto addRow = [&](const int32 index, const double weight)
		{
			const int32 y = BorderIndex(index, height, border);
			if (y >= 0)
			{
				const Float4* const in = (temp + y * width);
				for (int32 x = 0; x < width; ++x)
				{
					sums[x] += (Vec4{ in[x] } * weight);
				}
			}
		};

		for (int32 i = -radius.y; i < radius.y; ++i)
		{
			addRow(i, 1.0);
		}

		const double norm = (1.0 / ((2 * radius.x + 1) * (2 * radius.y + 1)));
		for (int32 y = 0; y < height; ++y)
		{
			addRow((y + radius.y), 1.0);
			Color* const out = dst[y];
			for (int32 x = 0; x < width; ++x)
			{
				out[x] = FilterColor((sums[x] * norm), premultiplied);
			}
			addRow((y - radius.y), -1.0);
		}
		return true;
	}

	bool BoxBlur(const ImageView src, const MutableImageView dst, const int32 radius,
		const ImageBorder border, const IsAlphaPremultiplied premultiplied, BlurWorkspace* workspace)
	{
		return BoxBlur(src, dst, Size{ radius, radius }, border, premultiplied, workspace);
	}

	Image BoxBlur(const ImageView src, const Size radius, const ImageBorder border, const IsAlphaPremultiplied premultiplied)
	{
		return Filtered(src, radius, [&](MutableImageView dst) { BoxBlur(src, dst, radius, border, premultiplied); });
	}

	Image BoxBlur(const ImageView src, const int32 radius, const ImageBorder border, const IsAlphaPremultiplied premultiplied)
	{
		return BoxBlur(src, Size{ radius, radius }, border, premultiplied);
	}

	namespace
	{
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

		// Monotone queue. Each real sample enters once and leaves at most once.
		template <bool Erode, class Read, class Write>
		void Extremum(const int32 length, const int32 radius, int32* queue, Read read, Write write)
		{
			int32 first = 0, end = 0, next = 0;
			for (int32 i = 0; i < length; ++i)
			{
				if ((first < end) && (queue[first] < (i - radius)))
				{
					++first;
				}

				for (; (next < length) && (next <= (i + radius)); ++next)
				{
					const uint8 value = read(next);
					while (first < end)
					{
						const uint8 back = read(queue[end - 1]);
						if (Erode ? (back < value) : (value < back))
						{
							break;
						}
						--end;
					}
					queue[end++] = next;
				}

				const bool outside = ((i < radius) || (length <= (i + radius)));
				write(i, ((Erode && outside) ? uint8{ 0 } : read(queue[first])));
			}
		}

		template <AlphaOp Op>
		bool AlphaFilter(const ImageView src, const MutableImageView dst, const int32 radius)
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
			if (radius == 1)
			{
				SmallAlphaFilter<Op, 1>(src, dst);
				return true;
			}
			if (radius == 2)
			{
				SmallAlphaFilter<Op, 2>(src, dst);
				return true;
			}
			if constexpr (Op == AlphaOp::Outline)
			{
				if ((src.data() != dst.data()) && Overlaps(src, dst))
				{
					const Image copy = src.cloned();
					return AlphaFilter<Op>(copy, dst, radius);
				}
			}

			const int32 width = src.width(), height = src.height();
			const auto temp = std::make_unique_for_overwrite<uint8[]>(src.pixelCount());
			Array<int32> queue(std::max(width, height));
			for (int32 y = 0; y < height; ++y)
			{
				const Color* const row = src[y];
				uint8* const out = (temp.get() + y * width);
				Extremum<Op == AlphaOp::Erode>(width, radius, queue.data(),
					[&](int32 x) { return row[x].a; },
					[&](int32 x, uint8 value) { out[x] = value; });
			}

			for (int32 x = 0; x < width; ++x)
			{
				Extremum<Op == AlphaOp::Erode>(height, radius, queue.data(),
					[&](int32 y) { return temp[y * width + x]; },
					[&](int32 y, uint8 value)
					{
						if constexpr (Op == AlphaOp::Outline)
						{
							value -= src[y][x].a;
						}
						dst[y][x] = Color{ value, value };
					});
			}
			return true;
		}

		struct DistanceSample
		{
			bool inside;
			int32 horizontal;
		};

		struct DistanceSite
		{
			int32 y;
			int32 squared;
			double start;
		};

		// The horizontal distance in row i contributes d[i]^2 + (y - i)^2.
		// Keep the lower envelope of these parabolas, in increasing row order.
		void DistanceColumn(const DistanceSample* samples, DistanceSite* sites, const bool targetInside,
			Grid<float>& dst, const int32 x)
		{
			const int32 height = dst.height();
			int32 count = 0;

			for (int32 y = 0; y < height; ++y)
			{
				const int32 distance = ((samples[y].inside == targetInside) ? 0 : samples[y].horizontal);
				if (distance > dst.width())
				{
					continue;
				}
				const int32 squared = (distance * distance);
				double start = 0;
				while (count > 0)
				{
					const auto& prev = sites[count - 1];
					start = ((squared + y * y - prev.squared - prev.y * prev.y) / (2.0 * (y - prev.y)));
					if (start > prev.start)
					{
						break;
					}
					--count;
				}
				sites[count] = { y, squared, (count ? start : 0.0) };
				++count;
			}

			int32 site = 0;
			for (int32 y = 0; y < height; ++y)
			{
				if (samples[y].inside == targetInside)
				{
					continue;
				}
				while (((site + 1) < count) && (sites[site + 1].start <= y))
				{
					++site;
				}
				const int32 dy = (y - sites[site].y);
				int32 squared = (sites[site].squared + dy * dy);
				if (not targetInside)
				{
					// The first rows above and below the image are also outside.
					const int32 border = std::min((y + 1), (height - y));
					squared = std::min(squared, (border * border));
				}
				const float distance = (std::sqrt(static_cast<float>(squared)) - 0.5f);
				dst[y][x] = (targetInside ? -distance : distance);
			}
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

	bool Sobel(const ImageView src, const MutableImageView dst, const ImageChannel channel, const ImageBorder border)
	{
		if (not src || (src.size() != dst.size()))
		{
			return false;
		}

		// Retain the entire channel only when overwriting still-needed rows.
		const bool overlap = Overlaps(src, dst);
		const int32 width = src.width(), height = src.height(), stride = (width + 2);
		const auto rows = std::make_unique_for_overwrite<uint8[]>(stride * (overlap ? (height + 2) : 3));
		const auto row = [&](int32 i)
		{
			return (rows.get() + (overlap ? i : (i % 3)) * stride + 1);
		};
		const int32 left = BorderIndex(-1, width, border);
		const int32 right = BorderIndex(width, width, border);
		const auto load = [&](int32 i)
		{
			uint8* const line = row(i);
			const int32 y = BorderIndex((i - 1), height, border);
			if (y < 0)
			{
				std::fill_n((line - 1), stride, uint8{ 0 });
				return;
			}

			const Color* const in = src[y];
			for (int32 x = 0; x < width; ++x)
			{
				line[x] = detail::ImageProcessing::ReadChannel(in[x], channel);
			}
			line[-1] = ((left < 0) ? 0 : line[left]);
			line[width] = ((right < 0) ? 0 : line[right]);
		};
		for (int32 i = 0; i < (overlap ? (height + 2) : 2); ++i)
		{
			load(i);
		}
		for (int32 y = 0; y < height; ++y)
		{
			if (not overlap)
			{
				load(y + 2);
			}
			const uint8* const top = row(y);
			const uint8* const mid = row(y + 1);
			const uint8* const bottom = row(y + 2);
			Color* const out = dst[y];
			for (int32 x = 0; x < width; ++x)
			{
				const int32 a = (bottom[x + 1] - top[x - 1]);
				const int32 b = (top[x + 1] - bottom[x - 1]);
				const int32 dx = (a + b + 2 * (mid[x + 1] - mid[x - 1]));
				const int32 dy = (a - b + 2 * (bottom[x] - top[x]));
				const float magnitude = (std::sqrt(static_cast<float>(dx * dx + dy * dy)) * 0.25f);
				const uint8 alpha = static_cast<uint8>(std::min(255.0f, (magnitude + 0.5f)));
				out[x] = Color{ alpha, alpha };
			}
		}
		return true;
	}

	Image Sobel(const ImageView src, const ImageChannel channel, const ImageBorder border)
	{
		Image dst{ src.size() };
		Sobel(src, dst, channel, border);
		return dst;
	}

	bool SignedDistanceField(const ImageView src, Grid<float>& dst, const uint8 threshold)
	{
		if (not src)
		{
			return false;
		}

		const int32 width = src.width(), height = src.height();
		if (dst.size() != src.size())
		{
			dst.clear();
			dst.resize(src.size());
		}

		// Reuse the output for horizontal distances. A row without any inside
		// pixel contributes no site to the transform targeting inside pixels.
		bool hasInside = false;
		for (int32 y = 0; y < height; ++y)
		{
			const Color* const row = src[y];
			float* const distances = dst[y];
			int32 lastInside = -(width + 1), lastOutside = -1;
			for (int32 x = 0; x < width; ++x)
			{
				const bool inside = (threshold <= row[x].a);
				hasInside |= inside;
				(inside ? lastInside : lastOutside) = x;
				distances[x] = static_cast<float>(x - (inside ? lastOutside : lastInside));
			}

			lastInside = (width * 2 + 1);
			lastOutside = width;
			for (int32 x = width; x-- > 0;)
			{
				const bool inside = (threshold <= row[x].a);
				(inside ? lastInside : lastOutside) = x;
				const int32 distance = ((inside ? lastOutside : lastInside) - x);
				distances[x] = std::min(distances[x], static_cast<float>(distance));
			}
		}
		if (not hasInside)
		{
			dst.fill(-std::sqrt(static_cast<float>(width * width + height * height)));
			return true;
		}

		Array<DistanceSample> samples(height);
		Array<DistanceSite> sites(height);
		for (int32 x = 0; x < width; ++x)
		{
			for (int32 y = 0; y < height; ++y)
			{
				samples[y] = { (threshold <= src[y][x].a), static_cast<int32>(dst[y][x]) };
			}
			DistanceColumn(samples.data(), sites.data(), true, dst, x);
			DistanceColumn(samples.data(), sites.data(), false, dst, x);
		}
		return true;
	}

	Grid<float> SignedDistanceField(const ImageView src, const uint8 threshold)
	{
		Grid<float> dst;
		SignedDistanceField(src, dst, threshold);
		return dst;
	}
}
