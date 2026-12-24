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

# include "ColorQuantization.hpp"
# include "../Image/ImageAlpha.hpp"
# include <algorithm>
# include <array>
# include <cstdlib>

namespace s3d::detail::ImageProcessing
{
	namespace
	{
		constexpr size_t CellCount = (32 * 32 * 32);
		constexpr int32 MaxDistanceSq = (3 * 255 * 255);

		[[nodiscard]]
		static constexpr size_t CellIndex(const Color c) noexcept
		{
			return (((c.r >> 3) << 10) | ((c.g >> 3) << 5) | (c.b >> 3));
		}

		[[nodiscard]]
		static constexpr int32 DistanceSq(const Color a, const Color b) noexcept
		{
			const int32 r = (a.r - b.r), g = (a.g - b.g), blue = (a.b - b.b);
			return (r * r + g * g + blue * blue);
		}

		// GIF では透明色を 1 色確保する。画像処理では透明画素を集計から除き、元のアルファ値を保持する。
		template <bool Premultiplied>
		struct IndexedOutput
		{
			static constexpr bool Indexed = true;
			uint8 alphaThreshold;
			std::span<uint8> indices;

			[[nodiscard]] uint8 weight(const Color c) const noexcept { return (alphaThreshold <= c.a); }
			[[nodiscard]] Color straight(const Color c) const noexcept
			{
				return ((Premultiplied && (c.a != 255)) ? ImageAlpha::Unpremultiply(c) : c);
			}
			[[nodiscard]] uint8* row(const int32 y, const int32 width) const noexcept { return (indices.data() + y * width); }
		};

		struct ImageOutput
		{
			static constexpr bool Indexed = false;
			IsAlphaPremultiplied premultiplied;
			MutableImageView dst;

			[[nodiscard]] uint8 weight(const Color c) const noexcept { return c.a; }
			[[nodiscard]] Color straight(const Color c) const noexcept
			{
				return ((premultiplied && (c.a != 255)) ? ImageAlpha::Unpremultiply(c) : c);
			}
			[[nodiscard]] Color* row(const int32 y, int32) const noexcept { return dst[y]; }
		};

		// 元の 24-bit RGB を使う。透明と不透明の黒も区別する。
		template <class Output>
		[[nodiscard]]
		static bool ExactPalette(const std::span<const ImageView> images, const size_t maxColors,
			const Output& output, std::vector<Color>& colors, const bool reserveTransparent)
		{
			std::array<uint16, 512> slots{};
			colors.reserve(maxColors);
			uint8* dst = nullptr;
			if constexpr (Output::Indexed)
			{
				dst = output.indices.data();
				if (reserveTransparent)
				{
					colors.emplace_back(0, 0);
					slots[0] = 1; // RGBA = 0 のハッシュ位置
				}
			}

			for (const auto image : images)
			{
				for (int32 y = 0; y < image.height(); ++y)
				{
					for (const Color pixel : image.row(y))
					{
						Color c;
						if (output.weight(pixel))
						{
							c = output.straight(pixel).withA(255);
						}
						else if constexpr (Output::Indexed)
						{
							c = Color{ 0, 0 };
						}
						else
						{
							continue;
						}

						size_t slot = ((c.asUint32() * 0x9E3779B9u) >> 23);
						while (slots[slot] && (colors[slots[slot] - 1] != c))
						{
							slot = ((slot + 1) & 511);
						}

						if (not slots[slot])
						{
							if (colors.size() == maxColors)
							{
								return false;
							}

							colors.push_back(c);
							slots[slot] = static_cast<uint16>(colors.size());
						}

						if (dst)
						{
							*dst++ = static_cast<uint8>(slots[slot] - 1);
						}
					}
				}
			}

			return true;
		}

		struct Sample
		{
			Color color;
			uint64 weight;
		};

		struct Sums
		{
			uint64 weight = 0;
			uint64 r = 0, g = 0, b = 0;

			void add(const Color c, const uint64 n) noexcept
			{
				weight += n;
				r += (c.r * n);
				g += (c.g * n);
				b += (c.b * n);
			}

			[[nodiscard]]
			Color mean() const noexcept
			{
				const uint64 half = (weight / 2);
				return Color{ ((r + half) / weight), ((g + half) / weight), ((b + half) / weight) };
			}

			[[nodiscard]]
			double score() const noexcept
			{
				const double red = static_cast<double>(r);
				const double green = static_cast<double>(g);
				const double blue = static_cast<double>(b);
				return ((red * red + green * green + blue * blue) / static_cast<double>(weight));
			}
		};

		// 少数の色や狭い階調は 8 bit のまま集計し、多色の場合だけ各軸 5 bit のビンへ移す。
		// 画像やフレームを増やしても作業領域の上限は変わらない。
		template <class Output>
		[[nodiscard]]
		static std::vector<Sample> Histogram(const std::span<const ImageView> images,
			const Output& output, bool& transparent)
		{
			std::vector<Sample> samples;
			std::vector<uint16> slots(CellCount);
			std::vector<Sums> bins;
			bool opaque = true;
			for (const auto image : images)
			{
				for (int32 y = 0; y < image.height(); ++y)
				{
					for (const Color pixel : image.row(y))
					{
						const uint8 weight = output.weight(pixel);
						if (not weight)
						{
							transparent = Output::Indexed;
							continue;
						}

						opaque &= (pixel.a == 255);
						const Color c = output.straight(pixel).withA(255);
						if (not bins.empty())
						{
							bins[CellIndex(c)].add(c, weight);
							continue;
						}

						size_t slot = ((c.asUint32() * 0x9E3779B9u) >> 17);
						while (slots[slot] && (samples[slots[slot] - 1].color != c))
						{
							slot = ((slot + 1) & (CellCount - 1));
						}

						if (slots[slot])
						{
							samples[slots[slot] - 1].weight += weight;
							continue;
						}

						samples.push_back({ c, weight });
						slots[slot] = static_cast<uint16>(samples.size());
						if (samples.size() == (CellCount / 2))
						{
							bins.resize(CellCount);
							for (const Sample& sample : samples)
							{
								bins[CellIndex(sample.color)].add(sample.color, sample.weight);
							}
							samples.clear();
						}
					}
				}
			}

			for (const Sums& bin : bins)
			{
				if (bin.weight)
				{
					samples.push_back({ bin.mean(), bin.weight });
				}
			}

			// 不透明な色だけなら GIF と同じ頻度で計算し、分割時の浮動小数点の丸めも揃える。
			if ((not Output::Indexed) && opaque)
			{
				for (auto& sample : samples)
				{
					sample.weight /= 255;
				}
			}
			return samples;
		}

		using Channel = uint8 Color::*;

		struct Box
		{
			std::span<Sample> samples;
			Color mean;
			Channel channel = &Color::r;
			int32 cut = 0;
			double gain = 0;
		};

		// Wu 法の分散最小化。二乗和は分割前後で相殺されるので、重みと一次モーメントで比較できる。
		[[nodiscard]]
		static Box FindSplit(const std::span<Sample> samples)
		{
			Sums total;
			for (const Sample& s : samples)
			{
				total.add(s.color, s.weight);
			}

			Box result{ samples, total.mean() };
			if (samples.size() == 1)
			{
				return result;
			}

			const double original = total.score();
			for (const Channel channel : { &Color::r, &Color::g, &Color::b })
			{
				std::array<Sums, 256> bins{};
				for (const Sample& s : samples)
				{
					bins[s.color.*channel].add(s.color, s.weight);
				}

				Sums left;
				for (int32 i = 0; i < 255; ++i)
				{
					const Sums& bin = bins[i];
					if (not bin.weight)
					{
						continue;
					}

					left.weight += bin.weight;
					left.r += bin.r;
					left.g += bin.g;
					left.b += bin.b;
					if (left.weight == total.weight)
					{
						break;
					}

					const Sums right{ (total.weight - left.weight), (total.r - left.r),
						(total.g - left.g), (total.b - left.b) };
					const double gain = (left.score() + right.score() - original);
					if (result.gain < gain)
					{
						result.gain = gain;
						result.channel = channel;
						result.cut = i;
					}
				}
			}

			return result;
		}

		[[nodiscard]]
		static std::vector<Color> Reduce(std::vector<Sample>& samples, const size_t maxColors, const bool transparent)
		{
			if (samples.empty())
			{
				return{};
			}

			const size_t limit = (maxColors - transparent);
			std::vector<Box> boxes;
			boxes.reserve(limit);
			boxes.push_back(FindSplit(samples));
			while (boxes.size() < limit)
			{
				Box& box = *std::ranges::max_element(boxes, {}, &Box::gain);
				if (box.gain <= 0)
				{
					break;
				}

				const auto group = box.samples;
				const auto split = std::partition(group.begin(), group.end(), [&](const Sample& s)
				{
					return ((s.color.*box.channel) <= box.cut);
				});
				box = FindSplit({ group.begin(), split });
				boxes.push_back(FindSplit({ split, group.end() }));
			}

			std::vector<Color> palette;
			palette.reserve(maxColors);
			for (const Box& box : boxes)
			{
				palette.push_back(box.mean);
			}

			// 箱の境界付近を実際の最近傍色に割り当て直し、出現頻度で重心を補正する。
			for (int32 pass = 0; pass < 2; ++pass)
			{
				std::array<Sums, 256> sums{};
				for (const Sample& s : samples)
				{
					int32 best = (MaxDistanceSq + 1);
					size_t index = 0;
					for (size_t i = 0; i < palette.size(); ++i)
					{
						const int32 d = DistanceSq(s.color, palette[i]);
						if (d < best)
						{
							best = d;
							index = i;
						}
					}
					sums[index].add(s.color, s.weight);
				}
				for (size_t i = 0; i < palette.size(); ++i)
				{
					if (sums[i].weight)
					{
						palette[i] = sums[i].mean();
					}
				}
			}

			if (transparent)
			{
				palette.emplace_back(0, 0);
			}

			return palette;
		}

		template <class Output>
		[[nodiscard]]
		static GeneratedPalette MakePalette(const std::span<const ImageView> images, const size_t maxColors,
			const Output& output, const bool reserveTransparent = false)
		{
			std::vector<Color> colors;
			if (ExactPalette(images, maxColors, output, colors, reserveTransparent))
			{
				return{ std::move(colors), true };
			}

			bool transparent = reserveTransparent;
			auto samples = Histogram(images, output, transparent);
			auto reduced = Reduce(samples, maxColors, transparent);
			if (reserveTransparent && not reduced.empty())
			{
				std::rotate(reduced.begin(), (reduced.end() - 1), reduced.end());
			}
			return{ std::move(reduced), false };
		}

		[[nodiscard]]
		static GeneratedPalette MakeIndexedPalette(const std::span<const ImageView> images, const size_t maxColors,
			const uint8 alphaThreshold, const std::span<uint8> indices, const IsAlphaPremultiplied premultiplied,
			const bool reserveTransparent = false)
		{
			return (premultiplied
				? MakePalette(images, maxColors, IndexedOutput<true>{ alphaThreshold, indices }, reserveTransparent)
				: MakePalette(images, maxColors, IndexedOutput<false>{ alphaThreshold, indices }, reserveTransparent));
		}
	}

	GeneratedPalette GeneratePalette(const std::span<const ImageView> images, const size_t maxColors,
		const IsAlphaPremultiplied premultiplied)
	{
		return MakePalette(images, maxColors, ImageOutput{ premultiplied, {} });
	}

	std::vector<Color> BuildPalette(const std::span<const ImageView> images, const size_t maxColors,
		const uint8 alphaThreshold, const IsAlphaPremultiplied premultiplied)
	{
		if (images.empty() || (maxColors < 2) || (256 < maxColors))
		{
			return{};
		}

		return MakeIndexedPalette(images, maxColors, alphaThreshold, {}, premultiplied).colors;
	}

	ColorMapper::ColorMapper(const std::span<const Color> palette, const Alpha alpha)
	{
		if (palette.empty() || (256 < palette.size()))
		{
			return;
		}

		m_palette.reserve(palette.size());
		for (Color c : palette)
		{
			if (alpha == Alpha::Ignore)
			{
				c.a = 255;
			}
			else if (c.a == 0)
			{
				if (m_transparent != -1)
				{
					m_palette.clear();
					return;
				}
				m_transparent = static_cast<int32>(m_palette.size());
			}
			m_palette.push_back(c);
		}

		m_cells.resize(CellCount);
	}

	void ColorMapper::prepareCell(Cell& cell, const Color color)
	{
		// セルの中心に最も近い色と比較。距離の二乗の差は入力色の一次式なので、
		// セル全体で必ず負ける色を除外できる。下位 3 bit も最近傍の判定に使う。
		const Color center{ (color.r & 248) + 4, (color.g & 248) + 4, (color.b & 248) + 4 };
		int32 best = (MaxDistanceSq + 1);
		Color closest{ 0 };
		for (const Color c : m_palette)
		{
			const int32 d = DistanceSq(center, c);
			if (c.a && (d < best))
			{
				best = d;
				closest = c;
			}
		}

		cell.offset = static_cast<uint32>(m_candidates.size());
		for (size_t i = 0; i < m_palette.size(); ++i)
		{
			const Color c = m_palette[i];
			const int32 margin = (8 * (std::abs(c.r - closest.r) + std::abs(c.g - closest.g) + std::abs(c.b - closest.b)));
			if (c.a && (DistanceSq(center, c) <= (best + margin)))
			{
				m_candidates.push_back(static_cast<uint8>(i));
				++cell.count;
			}
		}
	}

	SIV3D_ALWAYS_INLINE
	inline uint8 ColorMapper::nearest(const Color color)
	{
		Cell& cell = m_cells[CellIndex(color)];
		if (not cell.count)
		{
			prepareCell(cell, color);
		}

		const uint8* candidates = (m_candidates.data() + cell.offset);
		uint8 index = candidates[0];
		int32 best = DistanceSq(color, m_palette[index]);
		for (uint32 i = 1; i < cell.count; ++i)
		{
			const int32 d = DistanceSq(color, m_palette[candidates[i]]);
			if (d < best)
			{
				best = d;
				index = candidates[i];
			}
		}

		return index;
	}

	uint8 ColorMapper::ordered(const Color color, const int32 x, const int32 y)
	{
		static constexpr uint8 Bayer[4][4] = {
			{ 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 }
		};

		// 最近傍色と、その誤差を反対側から補う色の線分上で混合比を求める。
		const uint8 first = nearest(color);
		const Color a = m_palette[first];
		if ((color.r == a.r) && (color.g == a.g) && (color.b == a.b))
		{
			return first;
		}

		const uint8 second = nearest(Color{ Clamp((2 * color.r - a.r), 0, 255),
			Clamp((2 * color.g - a.g), 0, 255), Clamp((2 * color.b - a.b), 0, 255) });
		if (first == second)
		{
			return first;
		}

		const Color b = m_palette[second];
		const int32 projection = ((color.r - a.r) * (b.r - a.r)
			+ (color.g - a.g) * (b.g - a.g) + (color.b - a.b) * (b.b - a.b));
		const int32 rank = Bayer[y & 3][x & 3];
		const int32 threshold = ((a.asUint32() < b.asUint32()) ? rank : (15 - rank));
		return ((projection * 32 > (2 * threshold + 1) * DistanceSq(a, b)) ? second : first);
	}

	bool ColorMapper::map(const ImageView image, const std::span<uint8> indices,
		const uint8 alphaThreshold, const ImageDither dither, const IsAlphaPremultiplied premultiplied)
	{
		if (not image || (image.pixelCount() != indices.size()) || m_palette.empty())
		{
			return false;
		}

		return (premultiplied
			? mapImpl(image, IndexedOutput<true>{ alphaThreshold, indices }, dither)
			: mapImpl(image, IndexedOutput<false>{ alphaThreshold, indices }, dither));
	}

	void ColorMapper::map(const ImageView src, const MutableImageView dst,
		const IsAlphaPremultiplied premultiplied, const ImageDither dither)
	{
		mapImpl(src, ImageOutput{ premultiplied, dst }, dither);
	}

	template <class Output>
	bool ColorMapper::mapImpl(const ImageView image, const Output& output, const ImageDither dither)
	{
		const bool diffuse = (dither == ImageDither::FloydSteinberg);
		const bool onlyTransparent = ((m_transparent == 0) && (m_palette.size() == 1));
		const int32 width = image.width();
		const int32 stride = (width + 2);
		ErrorRGB* current = nullptr;
		ErrorRGB* next = nullptr;
		if (diffuse)
		{
			m_errors.assign((2 * stride), ErrorRGB{});
			current = (m_errors.data() + 1);
			next = (current + stride);
		}

		for (int32 y = 0; y < image.height(); ++y)
		{
			ErrorRGB carry{};
			const Color* src = image[y];
			auto* dst = output.row(y, width);
			const int32 step = ((diffuse && (y & 1)) ? -1 : 1);
			for (int32 x = ((step == 1) ? 0 : (width - 1)); (0 <= x) && (x < width); x += step)
			{
				const Color input = src[x];
				if (not output.weight(input))
				{
					carry = {};
					if constexpr (Output::Indexed)
					{
						if (m_transparent < 0)
						{
							return false;
						}
						dst[x] = static_cast<uint8>(m_transparent);
					}
					else
					{
						dst[x] = input;
					}
					continue;
				}

				if (Output::Indexed && onlyTransparent)
				{
					return false;
				}

				const Color pixel = output.straight(input);
				uint8 index;
				if (not diffuse)
				{
					index = ((dither == ImageDither::Ordered) ? ordered(pixel, x, y) : nearest(pixel));
				}
				else
				{
					// 蛇行走査。同じ行の誤差は直接次の画素へ渡し、次の行だけバッファに足す。
					// 画像では誤差をアルファ値で重み付けし、受け取る画素の未乗算 RGB に換算する。
					const int32 opacity = (Output::Indexed ? 1 : input.a);
					const auto adjust = [&](const int32 value, const int32 error)
					{
						if constexpr (Output::Indexed)
						{
							return Clamp((value + ((error + 8) >> 4)), 0, 255);
						}
						else
						{
							const int32 scale = (16 * opacity);
							return Clamp(((value * scale + error + scale / 2) / scale), 0, 255);
						}
					};
					const Color corrected{ adjust(pixel.r, (current[x].r + carry.r)),
						adjust(pixel.g, (current[x].g + carry.g)), adjust(pixel.b, (current[x].b + carry.b)) };
					index = nearest(corrected);
					const Color c = m_palette[index];
					const auto distribute = [&](ErrorRGB& e, const int32 weight)
					{
						e.r += ((corrected.r - c.r) * opacity * weight);
						e.g += ((corrected.g - c.g) * opacity * weight);
						e.b += ((corrected.b - c.b) * opacity * weight);
					};
					carry = {};
					distribute(carry, 7);
					distribute(next[x - step], 3);
					distribute(next[x], 5);
					distribute(next[x + step], 1);
				}

				if constexpr (Output::Indexed)
				{
					dst[x] = index;
				}
				else
				{
					const Color color = m_palette[index].withA(input.a);
					dst[x] = ((output.premultiplied && (input.a != 255)) ? color.premultiplied() : color);
				}
			}

			if (diffuse)
			{
				std::swap(current, next);
				std::fill_n((next - 1), stride, ErrorRGB{});
			}
		}

		return true;
	}

	std::vector<Color> Quantize(const ImageView image, const std::span<uint8> indices,
		const size_t maxColors, const uint8 alphaThreshold, const ImageDither dither,
		const IsAlphaPremultiplied premultiplied, const bool reserveTransparent)
	{
		if (not image || (indices.size() != image.pixelCount()) || (maxColors < 2) || (256 < maxColors))
		{
			return{};
		}

		auto palette = MakeIndexedPalette({ &image, 1 }, maxColors, alphaThreshold, indices, premultiplied, reserveTransparent);
		if (not palette.exact && not ColorMapper{ palette.colors }.map(image, indices, alphaThreshold, dither, premultiplied))
		{
			return{};
		}

		return std::move(palette.colors);
	}
}
