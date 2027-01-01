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
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/PerlinNoise.hpp>
# include <Siv3D/Random.hpp>
# include <Siv3D/Utility.hpp>
# include "ProceduralField.hpp"

namespace s3d::ProceduralImage::inline v1::Field
{
	namespace
	{
		// 16, 32, 64, 128 px など、格子を等分できる場合は重みの参照を省く。
		template <class Sum, class Pixel, class Write>
		bool Reduce(const Pixel* src, const Size size, Write write)
		{
			if ((Resolution % size.x) || (Resolution % size.y))
			{
				return false;
			}

			const int32 w = (Resolution / size.x), h = (Resolution / size.y);
			const float scale = (1.0f / (w * h));
			for (int32 y = 0; y < size.y; ++y)
			{
				for (int32 x = 0; x < size.x; ++x)
				{
					Sum sum{};
					for (int32 j = 0; j < h; ++j)
					{
						const Pixel* row = (src + (y * h + j) * Resolution + x * w);
						for (int32 i = 0; i < w; ++i)
						{
							sum += row[i];
						}
					}
					write(x, y, sum * scale);
				}
			}
			return true;
		}

		[[nodiscard]]
		Color ToColor(const Float4 c) noexcept
		{
			return Color{ Color::ToUint8(c.x), Color::ToUint8(c.y), Color::ToUint8(c.z), Color::ToUint8(c.w) };
		}
	}

	std::mt19937 MakeRNG(const uint64 seed)
	{
		const uint32 low = static_cast<uint32>(seed);
		const uint32 high = static_cast<uint32>(seed >> 32);
		if (high == 0)
		{
			return std::mt19937{ low };
		}

		std::seed_seq sequence{ low, high };
		return std::mt19937{ sequence };
	}

	Resampler::Span Resampler::GetSpan(const double start, const double length) noexcept
	{
		if (length < 1.0)
		{
			// 拡大では画素中心を挟む 2 点を線形補間する。
			const double center = Clamp((start + length * 0.5 - 0.5), -1.0, static_cast<double>(Resolution));
			const int32 i = static_cast<int32>(std::floor(center));
			const float f = static_cast<float>(center - i);
			if (i < 0)
			{
				return{ 0, 0, f, 0, 0 };
			}
			if ((Resolution - 1) <= i)
			{
				return{ Resolution - 1, Resolution - 1, ((i == Resolution) ? 0.0f : (1.0f - f)), 0, 0 };
			}
			return{ i, (i + 1), (1.0f - f), f, 0 };
		}

		// 縮小では投影された区間と各格子の共通部分を積分する。両端以外は同じ重み。
		const double left = Max(start, 0.0);
		const double right = Min((start + length), static_cast<double>(Resolution));
		if (right <= left)
		{
			return{ 0, 0, 0, 0, 0 };
		}

		const int32 first = static_cast<int32>(left);
		const int32 last = (static_cast<int32>(std::ceil(right)) - 1);
		const double scale = (1.0 / length);
		return{ first, last, static_cast<float>((Min(first + 1.0, right) - left) * scale),
			static_cast<float>((right - last) * scale), static_cast<float>(scale) };
	}

	void Resampler::resize(const Size dstSize)
	{
		const auto prepare = [](Array<Span>& spans, const int32 count)
		{
			if (spans.size() == static_cast<size_t>(count))
			{
				return;
			}
			spans.resize(count);
			const double length = (static_cast<double>(Resolution) / count);
			for (int32 i = 0; i < count; ++i)
			{
				spans[i] = GetSpan((i * length), length);
			}
		};
		prepare(m_x, dstSize.x);
		prepare(m_y, dstSize.y);
	}

	void Resampler::smoke(const uint16* const src, float* const dst) const
	{
		const size_t width = m_x.size();
		const Size size{ static_cast<int32>(width), static_cast<int32>(m_y.size()) };
		if (Reduce<uint32>(src, size, [&](int32 x, int32 y, float value) { dst[y * width + x] = (value / 65535.0f); }))
		{
			return;
		}
		for (size_t y = 0; y < m_y.size(); ++y)
		{
			for (size_t x = 0; x < width; ++x)
			{
				const float sum = Filter<float>(m_y[y], [&](const int32 j)
				{
					const uint16* row = (src + j * Resolution);
					return Filter<float>(m_x[x], [row](const int32 i) { return static_cast<float>(row[i]); });
				});
				dst[y * width + x] = (sum / 65535.0f);
			}
		}
	}

	void Resampler::flame(const Float4* const src, const MutableImageView dst, const double width, const double bend)
	{
		const bool transform = ((width != 0.55) || (bend != 0.0));
		if ((not transform) && Reduce<Float4>(src, dst.size(), [&](int32 x, int32 y, Float4 value) { dst[y][x] = ToColor(value); }))
		{
			return;
		}
		resize(dst.size());
		m_row.resize(dst.width());
		// 幅がごく小さい場合も被覆率が 8 ビットで 0 になる範囲で逆倍率を抑える。
		const double length = (Resolution * 0.55 / Max((dst.width() * width), 0.0001));
		for (int32 y = 0; y < dst.height(); ++y)
		{
			const Span& rows = m_y[y];
			for (int32 j = rows.first; j <= rows.last; ++j)
			{
				const Float4* row = (src + j * Resolution);
				const double h = ((0.96 - (j + 0.5) / Resolution) / 0.93);
				const double center = ((0.5 + 0.30 * bend * h * h) * dst.width());
				const float weight = ((j == rows.first) ? rows.left : ((j == rows.last) ? rows.right : rows.step));
				for (int32 x = 0; x < dst.width(); ++x)
				{
					const Span span = (transform ? GetSpan((Resolution * 0.5 + (x - center) * length), length) : m_x[x]);
					const auto value = (Filter<Float4>(span, [row](const int32 i) { return row[i]; }) * weight);
					m_row[x] = ((j == rows.first) ? value : (m_row[x] + value));
				}
			}

			Color* out = dst[y];
			for (int32 x = 0; x < dst.width(); ++x)
			{
				out[x] = ToColor(m_row[x]);
			}
		}
	}
}

namespace s3d::ProceduralImage::inline v1
{
	namespace
	{
		constexpr Color Clear{ 0, 0 };

		[[nodiscard]]
		Vec2 Orbit(const double phase)
		{
			const double angle = (Math::TwoPi * (phase - std::floor(phase)));
			return{ std::cos(angle), std::sin(angle) };
		}

		[[nodiscard]]
		Color Shade(const ColorGradient& gradient, const double intensity, const double opacity)
		{
			if (opacity <= 0.0)
			{
				return Clear;
			}
			ColorF color = gradient(intensity);
			color.a *= opacity;
			return color.premultiplied().toColor();
		}

		// 細い筋は画素の幅まで広げ、その分だけ濃度を下げて縮小時のちらつきを抑える。
		void AddWispStroke(Array<double>& row, const double center, const double radius, const double blurSq, const double opacity)
		{
			const double extent = std::sqrt(radius * radius + blurSq);
			const double invExtent = (1.0 / extent);
			const double peak = (opacity * radius * invExtent);
			const int32 first = Max(0, static_cast<int32>(std::ceil(center - extent)));
			const int32 end = Min(static_cast<int32>(row.size()), static_cast<int32>(center + extent + 1.0));
			for (int32 x = first; x < end; ++x)
			{
				const double d = ((x - center) * invExtent);
				const double f = (1.0 - d * d);
				row[x] += ((1.0 - row[x]) * peak * f * f);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Wisp
	//
	////////////////////////////////////////////////////////////////

	Image Wisp(const int32 size, const WispOptions& options)
	{
		Image image{ size };
		Wisp(image, options);
		return image;
	}

	bool Wisp(const MutableImageView dst, const WispOptions& options)
	{
		if (not dst)
		{
			return false;
		}
		if (options.width <= 0.0)
		{
			dst.fill(Clear);
			return true;
		}

		const double width = Min(options.width, 1.0);
		const double curl = Clamp(options.curl, 0.0, 1.0);
		const double angle = (Math::TwoPi * (options.phase - std::floor(options.phase)));
		DefaultRNG rng{ options.seed };
		const double flow = (Math::TwoPi * rng.generateReal() - angle);
		const double twist = (Math::TwoPi * rng.generateReal() - angle);
		const double ripple = (Math::TwoPi * rng.generateReal() - 2.0 * angle);

		// 束の左右に筋を分散させ、それぞれの明るい部分とうねりを少しずつずらす。
		struct Strand
		{
			double offset, wave, pulse, opacity, radius;
			double previous = 0;
		};
		std::array<Strand, 24> strands;
		for (size_t i = 0; i < strands.size(); ++i)
		{
			const double offset = (2.0 * (static_cast<double>(i) + 0.1 + 0.8 * rng.generateReal()) / strands.size() - 1.0);
			const double phase = (Math::TwoPi * rng.generateReal());
			strands[i] = { offset, (0.32 * std::sin(phase) - 1.7 * offset), (phase + 1.8 * offset),
				(0.16 + 0.54 * rng.generateReal()), (0.009 + 0.018 * rng.generateReal()) };
		}

		const int32 w = dst.width(), h = dst.height();
		Array<double> alpha(w);
		for (int32 y = 0; y < h; ++y)
		{
			alpha.fill(0.0);
			const double t = (1.0 - (y + 0.5) / h);
			const double swell = std::sin(Math::Pi * t);
			const double fade = (Math::Smoothstep(0.015, 0.35, t) * (1.0 - Math::Smoothstep(0.58, 0.985, t)));
			const double eddy = (twist + 1.21 * Math::TwoPi * t);
			const double wave = (ripple + 2.11 * Math::TwoPi * t);
			const double drift = ((0.065 + 0.19 * t) * std::sin(flow + 0.97 * Math::TwoPi * t));
			const double center = (0.5 + curl * (drift + 0.047 * std::sin(wave)));
			const double spread = (width * (0.15 + 0.90 * swell));
			const double thickness = (w * width * (0.25 + 0.75 * swell));
			for (auto& strand : strands)
			{
				const double u = (center + spread * (strand.offset * (0.26 - 0.15 * curl)
					+ curl * (0.22 * std::sin(eddy + 3.4 * strand.offset) + 0.065 * std::sin(wave + strand.wave))));
				const double opacity = (fade * strand.opacity * (0.555 + 0.445 * std::cos(wave + strand.pulse)));

				// 行間の移動量から傾きを見積もり、斜めの筋に隙間ができないようにする。
				const double du = (y ? (u - strand.previous) : 0.0);
				strand.previous = u;
				const double slope = (du * h);
				const double blurSq = (0.82 * 0.82 * (1.0 + (du * w) * (du * w)));
				const double radius = (thickness * strand.radius * std::sqrt(1.0 + 0.25 * slope * slope));
				const double x = (u * w - 0.5);
				AddWispStroke(alpha, x, radius, blurSq, opacity);
				AddWispStroke(alpha, x, radius * 6.0, blurSq, opacity * 0.19);
			}

			Color* row = dst[y];
			for (int32 x = 0; x < w; ++x)
			{
				const double edge = ((Min(x, w - 1 - x) + 0.5) / w);
				const double a = (alpha[x] * Math::Smoothstep(0.015, 0.1, edge));
				row[x] = (options.gradient ? Shade(*options.gradient, a, a) : ColorF{ a, a }.toColor());
			}
		}
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Shockwave
	//
	////////////////////////////////////////////////////////////////

	Image Shockwave(const int32 size, const ShockwaveOptions& options)
	{
		Image image{ size };
		Shockwave(image, options);
		return image;
	}

	bool Shockwave(const MutableImageView dst, const ShockwaveOptions& options)
	{
		if (not dst)
		{
			return false;
		}
		if ((options.radius <= 0.0) || (options.thickness <= 0.0))
		{
			dst.fill(Clear);
			return true;
		}

		static const ColorGradient ice{
			{ 0, Color{ 40, 78, 248 } }, { 0.53, Color{ 11, 203, 255 } }, { 1, Color{ 222, 255, 255 } }
		};
		const auto& gradient = (options.gradient ? *options.gradient : ice);
		const double radius = Min(options.radius, 1.0);
		const double pixelSize = (2.0 / Min(dst.width(), dst.height()));
		const double thickness = Max(pixelSize, Min(options.thickness, 1.0));
		const double coverage = Min(1.0, Min(radius, options.thickness) / pixelSize);
		const double roughness = Clamp(options.roughness, 0.0, 1.0);
		const double spray = Clamp(options.spray, 0.0, 1.0);
		const Vec2 drift = Orbit(options.phase);
		const PerlinNoise noise{ options.seed };
		const double feather = Max(0.075, 0.5 * pixelSize / thickness);
		ImageProcessing::Generate0_1(dst, [&](const Vec2 uv)
		{
			const Vec2 p = (uv * 2.0 - Vec2{ 1, 1 });
			const double r = p.length();
			const double offset = ((r - radius) / thickness);
			if ((offset < -3.5) || (4.0 < offset))
			{
				return Clear;
			}

			// 単位円上で模様を引き、輪のつなぎ目にも同じ変位を与える。
			const Vec2 dir = ((0.0 < r) ? (p / r) : Vec2{ 1, 0 });
			double d = offset, width = 0.5;
			if (0.0 < roughness)
			{
				// 波頭は長いうねりを残し、内側ほど斜めに引き延ばしてちぎる。
				const Vec2 trail = (dir + Vec2{ -dir.y, dir.x } * (0.11 * offset * roughness));
				const double shift = noise.octaveSum(dir * 2.3 + drift * 0.5, { 3, 0.38 });
				const double split = noise.octaveSum(trail * 1.75 + drift * 0.72, { 3, 0.36 });
				width += (roughness * Clamp(1.70 * split - 0.13, -1.0, 0.70));
				d += (roughness * (0.72 * (width - 0.5) - Clamp(shift, -1.0, 1.0)));
			}

			const double depth = (width - std::abs(d));
			const double edge = (Math::Smoothstep(-feather, feather, depth) * Math::Smoothstep(0.0, 0.18, width));
			const double crest = Math::Smoothstep(-0.60, 0.25, (d - width + 0.52));
			double intensity = (edge * (0.32 + 0.68 * crest));
			if ((0.0 < spray) && (0.4 < d))
			{
				const double ripple = noise.octaveSum(dir * 4.5 + drift * 0.83, { 2, 0.32 });
				const double fleck = noise.noise(dir * 16.0 + drift);
				const double arc = (0.18 - std::abs(d - 1.26 - 0.76 * ripple));
				const double glint = Math::Smoothstep(-0.10, 0.26, ripple + 0.22 * fleck);
				const double mist = (0.14 - std::abs(d - 2.08 - 0.45 * ripple));
				const double dust = Math::Smoothstep(0.23, 0.49, fleck);
				intensity = Max(intensity, spray * Max(glint * Math::Smoothstep(-feather, feather, arc),
					dust * Math::Smoothstep(-feather, feather, mist)));
			}
			return Shade(gradient, intensity, coverage * Math::Smoothstep(0.0, 0.58, intensity));
		});
		return true;
	}
}
