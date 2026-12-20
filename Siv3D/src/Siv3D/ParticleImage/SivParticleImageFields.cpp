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
# include <Siv3D/ParticleImageFields.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/PerlinNoise.hpp>
# include <Siv3D/Random.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d::ParticleImage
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
	//	Smoke
	//
	////////////////////////////////////////////////////////////////

	Image Smoke(const int32 size, const SmokeOptions& options)
	{
		Image image{ size };
		Smoke(image, options);
		return image;
	}

	bool Smoke(const MutableImageView dst, const SmokeOptions& options)
	{
		if (not dst)
		{
			return false;
		}
		if (options.density <= 0.0)
		{
			dst.fill(Clear);
			return true;
		}

		const double density = Min(options.density, 1.0);
		const double roughness = Clamp(options.roughness, 0.0, 1.0);
		const double softness = Clamp(options.softness, 0.0, 1.0);
		const Vec2 wind = Orbit(options.phase);
		const PerlinNoise noise{ options.seed };

		// 房の配置と縁の細かな揺れを分け、輪郭を滑らかにしても大きな起伏を残す。
		struct Billow
		{
			Vec2 center;
			double radius;
		};
		std::array<Billow, 7> billows;
		for (size_t i = 0; i < billows.size(); ++i)
		{
			const double k = static_cast<double>(i);
			const double angle = (k * Math::TwoPi / billows.size() + 0.21 * noise.noise(k + 0.4) + 0.1 * wind.x);
			const double reach = (0.43 + 0.14 * noise.noise(k, 7.3));
			const double radius = (0.32 + 0.13 * noise.noise(k + 3.7, 2.8) + 0.035 * std::sin(angle) * wind.y);
			billows[i] = { Vec2{ std::cos(angle), std::sin(angle) } * reach, radius };
		}

		const double feather = (0.5 / Min(dst.width(), dst.height()));
		const double outer = -(feather + 0.24 * softness);
		const double inner = (feather + 0.02 + 0.56 * softness);
		ImageProcessing::Generate0_1(dst, [&](const Vec2 uv)
		{
			const Vec2 p = (uv * 2.0 - Vec2{ 1, 1 });
			const double r = p.length();
			if (0.99 <= r)
			{
				return Clear;
			}

			double distance = (0.49 - r);
			for (const auto& billow : billows)
			{
				distance = Max(distance, billow.radius - p.distanceFrom(billow.center));
			}

			double eddy = 0.0;
			if (0.0 < roughness)
			{
				const Vec2 q = (p * 2.5 + wind * 0.28);
				const Vec2 bend{ noise.octaveNoise(q, { 2 }), noise.octaveNoise(q + Vec2{ 3, 8 }, { 2 }) };
				eddy = noise.octaveNoise(q + bend * 0.94 + wind * 0.12, { 5, 0.56 });
			}
			const double shape = Math::Smoothstep(outer, inner, distance + roughness * 0.37 * eddy);
			const double depth = Clamp(1.0 - roughness * (0.36 - 0.92 * eddy), 0.0, 1.0);
			const double alpha = (density * shape * depth * (1.0 - Math::Smoothstep(0.78, 0.99, r)));
			return (options.gradient ? Shade(*options.gradient, alpha, alpha) : ColorF{ alpha, alpha }.toColor());
		});
		return true;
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
	//	Flame
	//
	////////////////////////////////////////////////////////////////

	Image Flame(const int32 size, const FlameOptions& options)
	{
		Image image{ size };
		Flame(image, options);
		return image;
	}

	bool Flame(const MutableImageView dst, const FlameOptions& options)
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

		static const ColorGradient fire{
			{ 0.00, Color{ 190, 18, 26 } }, { 0.24, Color{ 255, 61, 13 } },
			{ 0.52, Color{ 255, 142, 14 } }, { 0.74, Color{ 255, 218, 53 } }, { 1.00, Color{ 255, 255, 224 } }
		};
		const auto& gradient = (options.gradient ? *options.gradient : fire);
		const double width = Min(options.width, 1.0);
		const double bend = Clamp(options.bend, -1.0, 1.0);
		const double turbulence = Clamp(options.turbulence, 0.0, 1.0);
		const PerlinNoise noise{ options.seed };

		// 上昇する模様を 1 周分ずらした模様に引き継ぎ、周期の境目でも上へ流す。
		const double phase = (options.phase - std::floor(options.phase));
		const double angle = (phase * Math::TwoPi);
		const double blend = Math::Smoothstep(phase);
		const double gain = (turbulence / std::sqrt(blend * blend + (1.0 - blend) * (1.0 - blend)));
		const double dx = (1.0 / dst.width());
		const double dy = (1.0 / dst.height());
		const double halfWidth = (0.43 * Max(dx, width));
		const double coverage = Min(1.0, width * dst.width());
		for (int32 y = 0; y < dst.height(); ++y)
		{
			Color* row = dst[y];
			const double height = ((0.96 - (y + 0.5) * dy) / 0.93);
			if ((height <= 0.0) || (1.0 <= height))
			{
				std::fill_n(row, dst.width(), Clear);
				continue;
			}

			const double wave = (0.31 * std::sin(angle - 7.0 * height) + 0.10 * std::sin(2 * angle - 13.0 * height));
			const double center = (0.5 + 0.30 * bend * height * height + width * turbulence * wave * height);
			// 根元は下半分を丸く閉じ、上半分だけを伸ばして炎の先へつなぐ。
			const double base = ((height - 0.29) * ((height < 0.29) ? 4.8 : 3.2));
			const double lift = Math::Smoothstep(0.15, 0.39, height);
			const double fade = (coverage * Math::Smoothstep(0.0, 0.045, height) * (1.0 - Math::Smoothstep(0.85, 1.0, height)));
			const double rise = (2.1 * height - 1.8 * phase);
			for (int32 x = 0; x < dst.width(); ++x)
			{
				const double u = ((x + 0.5) * dx);
				const double side = ((u - center) / halfWidth);
				if (1.65 <= std::abs(side))
				{
					row[x] = Clear;
					continue;
				}

				double n = 0.0;
				if (0.0 < turbulence)
				{
					const double a = noise.octaveNoise(side * 2.3, rise, { 3 });
					const double b = noise.octaveNoise(side * 2.3, rise + 1.8, { 3 });
					n = (gain * (a + (b - a) * blend));
				}
				const double streak = (1.13 * side - 0.38 * lift * n);
				const double core = (1.10 - std::sqrt(streak * streak + base * base) + (0.12 + 0.30 * lift) * n);
				const double tongue = (0.89 - height - 0.72 * std::abs(side) + n * (0.48 + 0.38 * height));
				const double heat = (core + lift * Max(0.0, tongue - core));
				const double edge = Math::Smoothstep(0.0, 0.07, Min(u, 1.0 - u));
				const double alpha = (Math::Smoothstep(-0.08, 0.20, heat) * fade * edge);
				row[x] = Shade(gradient, heat, alpha);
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
				const double shift = noise.octaveNoise(dir * 2.3 + drift * 0.5, { 3, 0.38 });
				const double split = noise.octaveNoise(trail * 1.75 + drift * 0.72, { 3, 0.36 });
				width += (roughness * Clamp(1.70 * split - 0.13, -1.0, 0.70));
				d += (roughness * (0.72 * (width - 0.5) - Clamp(shift, -1.0, 1.0)));
			}

			const double depth = (width - std::abs(d));
			const double edge = (Math::Smoothstep(-feather, feather, depth) * Math::Smoothstep(0.0, 0.18, width));
			const double crest = Math::Smoothstep(-0.60, 0.25, (d - width + 0.52));
			double intensity = (edge * (0.32 + 0.68 * crest));
			if ((0.0 < spray) && (0.4 < d))
			{
				const double ripple = noise.octaveNoise(dir * 4.5 + drift * 0.83, { 2, 0.32 });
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
