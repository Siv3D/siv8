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
# include <cmath>
# include <Siv3D/ImageColor.hpp>
# include "ImageProcessingCommon.hpp"
# include "../Image/ImageAlpha.hpp"

namespace s3d::ImageProcessing
{
	namespace
	{
		using detail::ImageAlpha::Unpremultiply;
		using detail::ImageProcessing::Overlaps;
		using detail::ImageProcessing::Transform;

		[[nodiscard]]
		uint8 RoundByte(const double value) noexcept
		{
			return static_cast<uint8>(Clamp((value + 0.5), 0.0, 255.0));
		}

		[[nodiscard]]
		Color Straight(const Color c, const IsAlphaPremultiplied premultiplied) noexcept
		{
			return ((premultiplied && (c.a != 255)) ? Unpremultiply(c) : c);
		}

		template <class F>
		bool ApplyCurve(const ImageView src, const MutableImageView dst, const IsAlphaPremultiplied premultiplied, F curve)
		{
			if (not src || (src.size() != dst.size()))
			{
				return false;
			}

			std::array<uint8, 256> lut;
			for (int32 i = 0; i < 256; ++i)
			{
				lut[i] = curve(i);
			}
			return ApplyLUT(src, dst, lut, premultiplied);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Grayscale, Negate
	//
	////////////////////////////////////////////////////////////////

	Image Grayscale(const ImageView src)
	{
		Image dst{ src.size() };
		Grayscale(src, dst);
		return dst;
	}

	bool Grayscale(const ImageView src, const MutableImageView dst)
	{
		return Transform(src, dst, [](const Color c) { return Color{ c.grayscale8(), c.a }; });
	}

	Image Negate(const ImageView src, const IsAlphaPremultiplied premultiplied)
	{
		Image dst{ src.size() };
		Negate(src, dst, premultiplied);
		return dst;
	}

	bool Negate(const ImageView src, const MutableImageView dst, const IsAlphaPremultiplied premultiplied)
	{
		return Transform(src, dst, [premultiplied](const Color c)
		{
			const int32 white = (premultiplied ? c.a : 255);
			return Color{ (white - c.r), (white - c.g), (white - c.b), c.a };
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	ApplyLUT, Brighten, GammaCorrect, Posterize
	//
	////////////////////////////////////////////////////////////////

	Image ApplyLUT(const ImageView src, const std::array<uint8, 256>& lut, const IsAlphaPremultiplied premultiplied)
	{
		Image dst{ src.size() };
		ApplyLUT(src, dst, lut, premultiplied);
		return dst;
	}

	bool ApplyLUT(const ImageView src, const MutableImageView dst, const std::array<uint8, 256>& lut, const IsAlphaPremultiplied premultiplied)
	{
		const auto lookup = [&lut](const Color c) { return Color{ lut[c.r], lut[c.g], lut[c.b], c.a }; };
		if (not premultiplied)
		{
			return Transform(src, dst, lookup);
		}

		return Transform(src, dst, [lookup](const Color c)
		{
			return ((c.a == 255) ? lookup(c) : lookup(Unpremultiply(c)).premultiplied());
		});
	}

	Image Brighten(const ImageView src, const int32 delta, const IsAlphaPremultiplied premultiplied)
	{
		Image dst{ src.size() };
		Brighten(src, dst, delta, premultiplied);
		return dst;
	}

	bool Brighten(const ImageView src, const MutableImageView dst, const int32 delta, const IsAlphaPremultiplied premultiplied)
	{
		return ApplyCurve(src, dst, premultiplied, [offset = Clamp(delta, -255, 255)](const int32 i)
		{
			return static_cast<uint8>(Clamp((i + offset), 0, 255));
		});
	}

	Image GammaCorrect(const ImageView src, const double gamma, const IsAlphaPremultiplied premultiplied)
	{
		if (not (0.0 < gamma))
		{
			return{};
		}

		Image dst{ src.size() };
		GammaCorrect(src, dst, gamma, premultiplied);
		return dst;
	}

	bool GammaCorrect(const ImageView src, const MutableImageView dst, const double gamma, const IsAlphaPremultiplied premultiplied)
	{
		if (not (0.0 < gamma))
		{
			return false;
		}

		return ApplyCurve(src, dst, premultiplied, [exponent = (1.0 / gamma)](const int32 i)
		{
			return RoundByte(255.0 * std::pow((i / 255.0), exponent));
		});
	}

	Image Posterize(const ImageView src, const int32 levels, const IsAlphaPremultiplied premultiplied)
	{
		if ((levels < 2) || (256 < levels))
		{
			return{};
		}

		Image dst{ src.size() };
		Posterize(src, dst, levels, premultiplied);
		return dst;
	}

	bool Posterize(const ImageView src, const MutableImageView dst, const int32 levels, const IsAlphaPremultiplied premultiplied)
	{
		if ((levels < 2) || (256 < levels))
		{
			return false;
		}

		return ApplyCurve(src, dst, premultiplied, [steps = (levels - 1)](const int32 i)
		{
			const int32 level = ((i * steps + 127) / 255);
			return static_cast<uint8>((level * 255 + (steps / 2)) / steps);
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	AdjustContrast, AdjustSaturation, Sepia
	//
	////////////////////////////////////////////////////////////////

	Image AdjustContrast(const ImageView src, const double factor, const IsAlphaPremultiplied premultiplied)
	{
		if (not (0.0 <= factor))
		{
			return{};
		}

		Image dst{ src.size() };
		AdjustContrast(src, dst, factor, premultiplied);
		return dst;
	}

	bool AdjustContrast(const ImageView src, const MutableImageView dst, const double factor, const IsAlphaPremultiplied premultiplied)
	{
		if (not (0.0 <= factor))
		{
			return false;
		}

		return ApplyCurve(src, dst, premultiplied, [factor](const int32 i)
		{
			return RoundByte(127.5 + (i - 127.5) * factor);
		});
	}

	Image AdjustSaturation(const ImageView src, const double factor, const IsAlphaPremultiplied premultiplied)
	{
		if (not (0.0 <= factor))
		{
			return{};
		}

		Image dst{ src.size() };
		AdjustSaturation(src, dst, factor, premultiplied);
		return dst;
	}

	bool AdjustSaturation(const ImageView src, const MutableImageView dst, const double factor, const IsAlphaPremultiplied premultiplied)
	{
		if (not (0.0 <= factor))
		{
			return false;
		}

		return Transform(src, dst, [factor, premultiplied](const Color c)
		{
			const double gray = c.grayscale8();
			const double white = (premultiplied ? c.a : 255);
			const auto adjust = [=](const uint8 v)
			{
				return static_cast<uint8>(Clamp((gray + (v - gray) * factor + 0.5), 0.0, white));
			};
			return Color{ adjust(c.r), adjust(c.g), adjust(c.b), c.a };
		});
	}

	Image Sepia(const ImageView src, const IsAlphaPremultiplied premultiplied)
	{
		Image dst{ src.size() };
		Sepia(src, dst, premultiplied);
		return dst;
	}

	bool Sepia(const ImageView src, const MutableImageView dst, const IsAlphaPremultiplied premultiplied)
	{
		return Transform(src, dst, [premultiplied](const Color c)
		{
			const int32 white = (premultiplied ? c.a : 255);
			const int32 r = ((393 * c.r + 769 * c.g + 189 * c.b + 500) / 1000);
			const int32 g = ((349 * c.r + 686 * c.g + 168 * c.b + 500) / 1000);
			const int32 b = ((272 * c.r + 534 * c.g + 131 * c.b + 500) / 1000);
			return Color{ Min(r, white), Min(g, white), Min(b, white), c.a };
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	GrayscaleHistogram, OtsuThreshold, Threshold
	//
	////////////////////////////////////////////////////////////////

	std::array<uint32, 256> GrayscaleHistogram(const ImageView src, const IsAlphaPremultiplied premultiplied) noexcept
	{
		std::array<uint32, 256> histogram{};
		for (int32 y = 0; y < src.height(); ++y)
		{
			for (const Color c : src.row(y))
			{
				if (c.a)
				{
					++histogram[Straight(c, premultiplied).grayscale8()];
				}
			}
		}
		return histogram;
	}

	uint8 OtsuThreshold(const ImageView src, const IsAlphaPremultiplied premultiplied) noexcept
	{
		const auto histogram = GrayscaleHistogram(src, premultiplied);
		uint64 total = 0, sum = 0;
		for (uint32 i = 0; i < 256; ++i)
		{
			total += histogram[i];
			sum += (static_cast<uint64>(i) * histogram[i]);
		}

		double best = 0.0;
		uint8 threshold = 0;
		uint64 low = 0, lowSum = 0;
		for (uint32 i = 0; i < 255; ++i)
		{
			if (not histogram[i])
			{
				continue;
			}

			low += histogram[i];
			if (low == total)
			{
				break;
			}

			lowSum += (static_cast<uint64>(i) * histogram[i]);
			const uint64 high = (total - low);
			const double difference = ((static_cast<double>(sum - lowSum) / high) - (static_cast<double>(lowSum) / low));
			const double score = (static_cast<double>(low * high) * difference * difference);
			if (best < score)
			{
				best = score;
				threshold = static_cast<uint8>(i);
			}
		}
		return threshold;
	}

	Image Threshold(const ImageView src, const uint8 threshold, const IsAlphaPremultiplied premultiplied)
	{
		Image dst{ src.size() };
		Threshold(src, dst, threshold, premultiplied);
		return dst;
	}

	bool Threshold(const ImageView src, const MutableImageView dst, const uint8 threshold, const IsAlphaPremultiplied premultiplied)
	{
		return Transform(src, dst, [threshold, premultiplied](const Color c)
		{
			const int32 white = (premultiplied ? c.a : 255);
			return Color{ ((threshold < Straight(c, premultiplied).grayscale8()) ? white : 0), c.a };
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	AdaptiveThreshold
	//
	////////////////////////////////////////////////////////////////

	Image AdaptiveThreshold(const ImageView src, const int32 radius, const int32 bias, const IsAlphaPremultiplied premultiplied)
	{
		if (radius < 0)
		{
			return{};
		}

		Image dst{ src.size() };
		AdaptiveThreshold(src, dst, radius, bias, premultiplied);
		return dst;
	}

	bool AdaptiveThreshold(const ImageView src, const MutableImageView dst, const int32 radius, const int32 bias, const IsAlphaPremultiplied premultiplied)
	{
		if (not src || (src.size() != dst.size()) || (radius < 0))
		{
			return false;
		}

		// Update the vertical spans once per row. The horizontal window sums
		// over these spans, so the total work does not grow with the radius.
		struct Column
		{
			int32 sum = 0;
			int32 count = 0;
		};
		const int32 w = src.width(), h = src.height();
		const int32 r = Min(radius, Max(w, h));
		Array<Column> columns(w);

		// Store center gray in R and its contribution to the mean in G and B.
		// Transparent pixels can have hidden RGB but do not enter the mean.
		Transform(src, dst, [premultiplied](const Color c)
		{
			const uint8 gray = Straight(c, premultiplied).grayscale8();
			return Color{ gray, (c.a ? gray : 0), (c.a ? 1 : 0), c.a };
		});
		const auto updateRow = [&](const int32 y, const int32 sign)
		{
			const Color* row = dst[y];
			for (int32 x = 0; x < w; ++x)
			{
				columns[x].sum += (sign * row[x].g);
				columns[x].count += (sign * row[x].b);
			}
		};

		for (int32 i = 0; i < Min(r, h); ++i)
		{
			updateRow(i, 1);
		}

		for (int32 y = 0; y < h; ++y)
		{
			if (r < y)
			{
				updateRow((y - r - 1), -1);
			}
			if ((y + r) < h)
			{
				updateRow((y + r), 1);
			}

			int64 sum = 0, count = 0;
			for (int32 i = 0; i < Min(r, w); ++i)
			{
				sum += columns[i].sum;
				count += columns[i].count;
			}

			Color* out = dst[y];
			for (int32 x = 0; x < w; ++x)
			{
				if (r < x)
				{
					sum -= columns[x - r - 1].sum;
					count -= columns[x - r - 1].count;
				}
				if ((x + r) < w)
				{
					sum += columns[x + r].sum;
					count += columns[x + r].count;
				}

				const int64 value = (out[x].r + static_cast<int64>(bias));
				const uint8 white = (premultiplied ? out[x].a : 255);
				out[x].r = ((sum < (value * count)) ? white : 0);
			}
		}

		// The sliding window no longer needs the original gray values.
		for (int32 y = 0; y < h; ++y)
		{
			for (Color& c : dst.row(y))
			{
				c = Color{ c.r, c.a };
			}
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Mosaic
	//
	////////////////////////////////////////////////////////////////

	namespace
	{
		template <bool Premultiplied>
		Color BlockAverage(const ImageView src, const int32 x0, const int32 y0, const int32 w, const int32 h) noexcept
		{
			if ((w == 1) && (h == 1))
			{
				return src[y0, x0];
			}

			uint64 r = 0, g = 0, b = 0, a = 0;
			for (int32 y = y0; y < (y0 + h); ++y)
			{
				const Color* in = (src[y] + x0);
				for (int32 x = 0; x < w; ++x)
				{
					const uint32 weight = (Premultiplied ? 1 : in[x].a);
					r += (in[x].r * weight);
					g += (in[x].g * weight);
					b += (in[x].b * weight);
					a += in[x].a;
				}
			}

			const uint64 area = (w * h);
			const uint64 weight = (Premultiplied ? area : a);
			if (not weight)
			{
				return Color{ 0, 0 };
			}

			const uint64 half = (weight / 2);
			return Color{ ((r + half) / weight), ((g + half) / weight), ((b + half) / weight), ((a + (area / 2)) / area) };
		}
	}

	Image Mosaic(const ImageView src, const Size blockSize, const IsAlphaPremultiplied premultiplied)
	{
		if ((blockSize.x <= 0) || (blockSize.y <= 0))
		{
			return{};
		}

		Image dst{ src.size() };
		Mosaic(src, dst, blockSize, premultiplied);
		return dst;
	}

	bool Mosaic(ImageView src, const MutableImageView dst, Size blockSize, const IsAlphaPremultiplied premultiplied)
	{
		if (not src || (src.size() != dst.size()) || (blockSize.x <= 0) || (blockSize.y <= 0))
		{
			return false;
		}

		blockSize.x = Min(blockSize.x, src.width());
		blockSize.y = Min(blockSize.y, src.height());
		if (blockSize == Size{ 1, 1 })
		{
			src.overwrite(dst);
			return true;
		}

		if ((src.data() != dst.data()) && Overlaps(src, dst))
		{
			src.overwrite(dst);
			src = dst;
		}

		for (int32 y = 0; y < src.height(); y += blockSize.y)
		{
			const int32 h = Min(blockSize.y, (src.height() - y));
			for (int32 x = 0; x < src.width(); x += blockSize.x)
			{
				const int32 w = Min(blockSize.x, (src.width() - x));
				const Color color = (premultiplied
					? BlockAverage<true>(src, x, y, w, h)
					: BlockAverage<false>(src, x, y, w, h));

				for (int32 i = y; i < (y + h); ++i)
				{
					std::fill_n((dst[i] + x), w, color);
				}
			}
		}
		return true;
	}

	Image Mosaic(const ImageView src, const int32 blockSize, const IsAlphaPremultiplied premultiplied)
	{
		return Mosaic(src, Size{ blockSize, blockSize }, premultiplied);
	}

	bool Mosaic(const ImageView src, const MutableImageView dst, const int32 blockSize, const IsAlphaPremultiplied premultiplied)
	{
		return Mosaic(src, dst, Size{ blockSize, blockSize }, premultiplied);
	}

	////////////////////////////////////////////////////////////////
	//
	//	ReplaceColor, FloodFill
	//
	////////////////////////////////////////////////////////////////

	Image ReplaceColor(const ImageView src, const Color from, const Color to)
	{
		Image dst{ src.size() };
		ReplaceColor(src, dst, from, to);
		return dst;
	}

	bool ReplaceColor(const ImageView src, const MutableImageView dst, const Color from, const Color to)
	{
		return Transform(src, dst, [from, to](const Color c) { return ((c == from) ? to : c); });
	}

	namespace
	{
		bool InBounds(const ImageView src, const Point p) noexcept
		{
			return ((0 <= p.x) && (p.x < src.width()) && (0 <= p.y) && (p.y < src.height()));
		}

		template <class Matches>
		void FillConnected(const MutableImageView dst, const Point seed, const Color replacement, Matches matches)
		{
			struct Run
			{
				int32 left;
				int32 right;
				int32 y;
			};

			// Usually the new color marks the visited pixels. Only allocate
			// separate marks when that color itself is within tolerance.
			const int32 w = dst.width();
			Array<uint8> visited;
			if (matches(replacement))
			{
				visited.resize(dst.pixelCount(), 0);
			}

			const auto eligible = [&](const int32 x, const int32 y)
			{
				return ((visited.empty() || not visited[y * w + x]) && matches(dst[y, x]));
			};

			Array<Run> pending;
			const auto fillRun = [&](const int32 x, const int32 y)
			{
				int32 left = x;
				while ((0 < left) && eligible((left - 1), y))
				{
					--left;
				}
				int32 right = (x + 1);
				while ((right < w) && eligible(right, y))
				{
					++right;
				}

				pending.push_back(Run{ left, right, y });
				std::fill_n((dst[y] + left), (right - left), replacement);
				if (not visited.empty())
				{
					std::fill_n((visited.data() + y * w + left), (right - left), uint8{ 1 });
				}
				return right;
			};

			fillRun(seed.x, seed.y);
			while (not pending.empty())
			{
				const Run run = pending.back();
				pending.pop_back();
				for (const int32 y : { (run.y - 1), (run.y + 1) })
				{
					if ((y < 0) || (dst.height() <= y))
					{
						continue;
					}

					int32 x = run.left;
					while (x < run.right)
					{
						x = (eligible(x, y) ? fillRun(x, y) : (x + 1));
					}
				}
			}
		}
	}

	Image FloodFill(const ImageView src, const Point seed, const Color replacement, const uint8 tolerance)
	{
		if (not InBounds(src, seed))
		{
			return{};
		}

		Image dst{ src.size() };
		FloodFill(src, dst, seed, replacement, tolerance);
		return dst;
	}

	bool FloodFill(const ImageView src, const MutableImageView dst, const Point seed, const Color replacement, const uint8 tolerance)
	{
		if ((src.size() != dst.size()) || not InBounds(src, seed))
		{
			return false;
		}

		if (tolerance == 255)
		{
			dst.fill(replacement);
			return true;
		}

		const Color target = src[seed];
		src.overwrite(dst);
		if (not tolerance)
		{
			if (target != replacement)
			{
				FillConnected(dst, seed, replacement, [target](const Color c) { return (c == target); });
			}
		}
		else
		{
			FillConnected(dst, seed, replacement, [target, tolerance](const Color c)
			{
				return ((std::abs(c.r - target.r) <= tolerance)
					&& (std::abs(c.g - target.g) <= tolerance)
					&& (std::abs(c.b - target.b) <= tolerance)
					&& (std::abs(c.a - target.a) <= tolerance));
			});
		}
		return true;
	}
}
