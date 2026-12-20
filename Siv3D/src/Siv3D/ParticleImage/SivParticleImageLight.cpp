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
# include <Siv3D/ParticleImageLight.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Random.hpp>

namespace s3d::ParticleImage
{
	namespace
	{
		[[nodiscard]]
		double Square(const double x) noexcept
		{
			return (x * x);
		}

		// The optical profiles use a radius of 1 from the center to each side.
		[[nodiscard]]
		Vec2 Centered(const Vec2 uv) noexcept
		{
			return (uv * 2.0 - Vec2{ 1, 1 });
		}

		[[nodiscard]]
		Color WhiteMaskPixel(const double opacity) noexcept
		{
			const uint8 alpha = Color::ToUint8(opacity);
			return { alpha, alpha };
		}

		[[nodiscard]]
		Color Pixel(const Vec3 rgb, const double opacity) noexcept
		{
			return ColorF{ rgb, opacity }.premultiplied().toColor();
		}

		// A pair of opposite spikes has the same transverse profile on either
		// side. Broaden the profile for small sprites while reducing its peak.
		[[nodiscard]]
		double Spike(const double distance, const double width, const double pixelRadius) noexcept
		{
			const double w = std::sqrt(Square(width) + Square(pixelRadius));
			return (width * w / (Square(w) + Square(distance)));
		}

		// Signed distance to a facet edge in output pixels, positive inside.
		struct FacetEdge
		{
			Vec2 normal;
			double offset;

			FacetEdge(const Vec2 a, const Vec2 b) noexcept
				: normal{ (b - a).rotated90().normalized() }
				, offset{ normal.dot(a) } {}

			[[nodiscard]]
			double distance(const Vec2 p) const noexcept
			{
				return (p.dot(normal) - offset);
			}
		};

		struct Facet
		{
			FacetEdge ab, bc, ca;
			Vec3 color;

			Facet(const Vec2 a, const Vec2 b, const Vec2 c, const Vec3 rgb) noexcept
				: ab{ a, b }, bc{ b, c }, ca{ c, a }, color{ rgb } {}

			[[nodiscard]]
			double distance(const Vec2 p) const noexcept
			{
				return std::min({ ab.distance(p), bc.distance(p), ca.distance(p) });
			}
		};

		// Resolve the brightest contribution once at crossings and junctions.
		void BoltSegment(Grid<float>& light, const Vec2 start, const Vec2 end, const double width)
		{
			const Vec2 axis = (end - start);
			const Vec2 projection = (axis / axis.lengthSq());
			const double core = std::sqrt(Square(width) + 0.25);
			const double range = (core * 10);
			const auto x0 = std::max(0, static_cast<int32>(std::min(start.x, end.x) - range));
			const auto x1 = std::min(light.size().x, static_cast<int32>(std::max(start.x, end.x) + range + 1));
			const auto y0 = std::max(0, static_cast<int32>(std::min(start.y, end.y) - range));
			const auto y1 = std::min(light.size().y, static_cast<int32>(std::max(start.y, end.y) + range + 1));

			for (int32 y = y0; y < y1; ++y)
			{
				float* row = light[y];
				for (int32 x = x0; x < x1; ++x)
				{
					const Vec2 p = (Vec2{ x + 0.5, y + 0.5 } - start);
					const Vec2 delta = (p - axis * Math::Saturate(p.dot(projection)));
					const double d = (delta.lengthSq() / Square(core));
					const double peak = (1.08 / (1.0 + d) + 0.37 / (1.0 + 0.065 * d));
					const double intensity = (width / core * peak * std::max(0.0, 1.0 - d * 0.01));
					row[x] = std::max(row[x], static_cast<float>(intensity));
				}
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	SoftDot
	//
	////////////////////////////////////////////////////////////////

	Image SoftDot(const int32 size, const SoftDotOptions& options)
	{
		Image image{ size };
		SoftDot(image, options);
		return image;
	}

	bool SoftDot(const MutableImageView dst, const SoftDotOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		const auto generate = [&](const auto& power)
		{
			ImageProcessing::Generate0_1(dst, [&](const Vec2 uv)
			{
				const double v = std::max(0.0, 1.0 - Centered(uv).lengthSq());
				return WhiteMaskPixel(power(v));
			});
		};
		const double falloff = std::clamp(options.falloff, 0.25, 32.0);
		if (falloff == 3.0)
		{
			generate([](const double v) { return (v * v * v); });
		}
		else if (falloff == 6.0)
		{
			generate([](const double v) { return Square(v * v * v); });
		}
		else
		{
			generate([falloff](const double v) { return std::pow(v, falloff); });
		}
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Streak
	//
	////////////////////////////////////////////////////////////////

	Image Streak(const int32 size, const StreakOptions& options)
	{
		Image image{ size };
		Streak(image, options);
		return image;
	}

	bool Streak(const MutableImageView dst, const StreakOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		const double center = (dst.width() * 0.5);
		const double halfWidth = (center * Math::Saturate(options.width));
		const double taper = Math::Saturate(options.taper);
		const double falloff = std::clamp(options.falloff, 0.25, 32.0);
		const double dy = (1.0 / dst.height());
		for (int32 y = 0; y < dst.height(); ++y)
		{
			Color* row = dst[y];
			const double v = ((y + 0.5) * dy);
			const double tail = std::max(0.0, (v - 0.2) / 0.8);
			const double cap = (1.0 - Square(std::max(0.0, 1.0 - v * 5.0)));
			const double radius = (halfWidth * std::sqrt(cap) * (1.0 - taper * tail));
			const double opacity = (Square(cap) * std::pow(1.0 - tail, falloff));

			// Integrate (1 - x²)² across each pixel. A narrowing tail can lie
			// between two columns even when neither center hits the streak.
			const double gain = (radius * opacity);
			if ((gain * (16.0 / 15.0)) < (0.5 / 255.0))
			{
				std::fill_n(row, dst.width(), Color{ 0, 0 });
				continue;
			}
			const double invRadius = (1.0 / radius);
			double left = (-8.0 / 15.0);
			for (int32 x = 0; x < dst.width(); ++x)
			{
				const double u = std::clamp((x + 1.0 - center) * invRadius, -1.0, 1.0);
				const double u2 = Square(u);
				const double right = (u * (1.0 + u2 * (u2 * 0.2 - (2.0 / 3.0))));
				row[x] = WhiteMaskPixel(gain * (right - left));
				left = right;
			}
		}
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	SoftRing
	//
	////////////////////////////////////////////////////////////////

	SoftRingOptions SoftRingOptions::Bokeh() noexcept
	{
		return { .radius = 0.80, .thickness = 0.10, .softness = 0.85, .fill = 0.46 };
	}

	Image SoftRing(const int32 size, const SoftRingOptions& options)
	{
		Image image{ size };
		SoftRing(image, options);
		return image;
	}

	bool SoftRing(const MutableImageView dst, const SoftRingOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		const double radius = Math::Saturate(options.radius);
		const double thickness = Math::Saturate(options.thickness);
		const double fill = Math::Saturate(options.fill);
		if ((radius == 0.0) || ((thickness == 0.0) && (fill == 0.0)))
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		// Subtract two softened disks. The opacity difference also covers
		// subpixel rings, and a vanishing inner disk leaves no central pinhole.
		const double halfWidth = std::min(radius, thickness * 0.5);
		const double outer = (radius + halfWidth);
		const double inner = (radius - halfWidth);
		const double pixelRadius = (1.0 / std::min(dst.width(), dst.height()));
		const double feather = std::max(pixelRadius, thickness * Math::Saturate(options.softness));
		const double outerWeight = std::min(1.0, outer / feather);
		const double innerWeight = ((1.0 - fill) * std::min(1.0, inner / feather));
		ImageProcessing::Generate0_1(dst, [&](const Vec2 uv)
		{
			const double r = Centered(uv).length();
			const double disk = (outerWeight * Math::Smoothstep(-feather, feather, outer - r));
			const double hole = (innerWeight * Math::Smoothstep(-feather, feather, inner - r));
			return WhiteMaskPixel(disk - hole);
		});
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Sparkle
	//
	////////////////////////////////////////////////////////////////

	Image Sparkle(const int32 size, const SparkleOptions& options)
	{
		Image image{ size };
		Sparkle(image, options);
		return image;
	}

	bool Sparkle(const MutableImageView dst, const SparkleOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		const int32 pairs = std::clamp(options.rayPairs, 1, 8);
		const double width = std::clamp(options.width, 0.0, 3.0);
		const double glow = Math::Saturate(options.glow);
		const Vec3 color = Math::Saturate(options.color.rgb());
		const double opacity = Math::Saturate(options.color.a);
		const double pixelRadius = (0.8 / std::min(dst.width(), dst.height()));
		std::array<Vec2, 8> mainNormals, sideNormals;
		for (int32 i = 0; i < pairs; ++i)
		{
			mainNormals[i] = Vec2{ 1, 0 }.rotated(options.angle + i * Math::Pi / pairs);
			sideNormals[i] = Vec2{ 1, 0 }.rotated(options.angle + (i + 0.5) * Math::Pi / pairs);
		}

		ImageProcessing::Generate0_1(dst, [&](const Vec2 uv)
		{
			const Vec2 p = Centered(uv);
			const double r2 = p.lengthSq();
			if (1.0 <= r2)
			{
				return Color{ 0, 0 };
			}

			double main = 1.0, side = 1.0;
			for (int32 i = 0; i < pairs; ++i)
			{
				main = std::min(main, std::abs(p.dot(mainNormals[i])));
				side = std::min(side, std::abs(p.dot(sideNormals[i])));
			}

			const double core = std::exp(-72.0 * r2);
			const double halo = (glow * Square(1.0 - r2) / (1.0 + 9.0 * r2));
			const double taper = (width * (0.008 + 0.12 / (1.0 + 65.0 * r2)));
			const double rays = ((1.0 - r2) * Spike(main, taper, pixelRadius)
				+ (pairs == 1 ? 0.0 : 0.74 * Square(std::max(0.0, 1.0 - 3.0 * r2)) * Spike(side, taper * 0.5, pixelRadius)));
			const double white = Math::Saturate(1.8 * core + 0.67 * rays);
			return Pixel(color.lerp(Vec3::One(), white), opacity * Math::Saturate(core + halo + rays));
		});
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Bubble
	//
	////////////////////////////////////////////////////////////////

	Image Bubble(const int32 size, const BubbleOptions& options)
	{
		Image image{ size };
		Bubble(image, options);
		return image;
	}

	bool Bubble(const MutableImageView dst, const BubbleOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		const Vec3 color = Math::Saturate(options.color.rgb());
		const double opacity = Math::Saturate(options.color.a);
		const double iridescence = Math::Saturate(options.iridescence);
		const Vec2 light = Vec2{ -Math::InvSqrt2, -Math::InvSqrt2 }.rotated(options.angle);
		const double rimWidth = std::max(0.018, 1.0 / std::min(dst.width(), dst.height()));
		ImageProcessing::Generate0_1(dst, [&](const Vec2 uv)
		{
			const Vec2 p = Centered(uv);
			const double r = p.length();
			if (1.0 <= r)
			{
				return Color{ 0, 0 };
			}

			const double along = p.dot(light);
			const double across = p.cross(light);
			// A thin, bright rim, a broader band of color just inside it,
			// and a soft fringe outside the sphere.
			const double edge = (r - 0.9);
			const double rim = (1.0 / (1.0 + Square(edge / rimWidth)));
			const double film = (1.0 / (1.0 + Square((edge + 0.055) * 7.0)));
			const double fade = (1.0 - Math::Smoothstep(0.90, 0.99, r));

			// Three phases of the same wave give a continuous hue shift.
			const double phase = (4.8 * along + 2.6 * across + 12.0 * edge + 2.3 * across * along);
			const double c = (0.38 * std::cos(phase));
			const double s = (0.38 * std::sin(phase) * Math::Sqrt3 * 0.5);
			const Vec3 spectrum{ 0.62 + c, 0.62 - c * 0.5 + s, 0.62 - c * 0.5 - s };
			const Vec3 tint = color.lerp(spectrum, iridescence);

			// A curved reflection with a detached glint, and a secondary
			// reflection on the opposite side of the film.
			const double arc = Square((r - 0.735) / 0.070) + Square((across + 0.09) / 0.36);
			const double spot = Square((along - 0.565) / 0.057) + Square((across - 0.27) / 0.068);
			const double bounce = Square((r - 0.805) / 0.044) + Square((across + 0.16) / 0.48);
			const double reflection = (0.95 * (1.0 - Math::Smoothstep(0.3, 1.3, (along > 0 ? arc : bounce)))
				+ 0.92 * (1.0 - Math::Smoothstep(0.3, 1.3, spot)));
			const double white = Math::Saturate(reflection + rim * (0.28 + 0.60 * Square(along)));
			const double alpha = (0.025 + 0.41 * film + 0.46 * rim + reflection);
			return Pixel(tint.lerp(Vec3::One(), white), opacity * fade * Math::Saturate(alpha));
		});
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Shard
	//
	////////////////////////////////////////////////////////////////

	Image Shard(const int32 size, const ShardOptions& options)
	{
		Image image{ size };
		Shard(image, options);
		return image;
	}

	bool Shard(const MutableImageView dst, const ShardOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		const double width = Math::Saturate(options.width);
		if (width == 0.0)
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		DefaultRNG rng{ options.seed };
		const Vec2 halfSize{ (dst.width() * 0.5), (dst.height() * 0.5) };
		const Vec2 scale{ (halfSize.x * width), halfSize.y };
		// Keep each facet clockwise even at the corners of the sampling ranges.
		const Vec2 top = scale * Vec2{ Random(-0.22, 0.22, rng), -0.95 };
		const Vec2 right = scale * Vec2{ Random(0.66, 0.95, rng), Random(-0.52, -0.19, rng) };
		const Vec2 lowerRight = scale * Vec2{ Random(0.48, 0.83, rng), Random(0.21, 0.56, rng) };
		const Vec2 bottom = scale * Vec2{ Random(-0.24, 0.24, rng), 0.92 };
		const Vec2 lowerLeft = scale * Vec2{ Random(-0.92, -0.58, rng), Random(0.19, 0.52, rng) };
		const Vec2 left = scale * Vec2{ Random(-0.94, -0.63, rng), Random(-0.48, -0.16, rng) };
		const Vec2 crown = scale * Vec2{ Random(-0.15, 0.14, rng), Random(-0.38, -0.20, rng) };
		const Vec2 keel = scale * Vec2{ Random(-0.18, 0.12, rng), Random(0.20, 0.38, rng) };

		const Vec3 color = Math::Saturate(options.color.rgb());
		const Vec3 light = color.lerp(Vec3::One(), 0.64);
		const Vec3 prism = color.lerp(Vec3{ color.z, color.x, color.y }, 0.65);
		const double opacity = (Math::Saturate(options.color.a) * std::min(1.0, width * dst.width()));
		const Facet facets[]{
			{ top, right, crown, color },
			{ top, crown, left, light },
			{ crown, right, lowerRight, prism * 0.63 },
			{ crown, lowerRight, keel, color * 0.75 },
			{ keel, lowerRight, bottom, prism },
			{ keel, bottom, lowerLeft, light },
			{ keel, lowerLeft, left, color },
			{ keel, left, crown, color.lerp(light, 0.57) },
		};

		const double bevel = std::max(0.85, std::min(halfSize.x * width, halfSize.y) * 0.035);
		ImageProcessing::Generate0_1(dst, [&](const Vec2 uv)
		{
			const Vec2 local = Centered(uv);
			const Vec2 p = (local * halfSize);
			if (halfSize.x * width + 0.5 < std::abs(p.x))
			{
				return Color{ 0, 0 };
			}

			// Blend coverage before applying alpha. Compositing individual
			// translucent triangles would leave seams along the internal cuts.
			Vec3 sum = Vec3::Zero();
			double coverage = 0.0;
			for (const auto& facet : facets)
			{
				const double d = facet.distance(p);
				if (d <= -0.5)
				{
					continue;
				}
				const double weight = std::min(1.0, d + 0.5);
				const double shine = (1.0 - Math::Smoothstep(0.0, bevel, d));
				sum += (facet.color.lerp(Vec3::One(), 0.63 * shine) * weight);
				coverage += weight;
				if (0.5 <= d)
				{
					break;
				}
			}
			if (coverage == 0.0)
			{
				return Color{ 0, 0 };
			}
			const double reflection = (0.45 / (1.0 + Square(12.0 * (local.y + 0.7 * local.x + 0.25))));
			return Pixel((sum / coverage).lerp(Vec3::One(), reflection), opacity * std::min(coverage, 1.0));
		});
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Lightning
	//
	////////////////////////////////////////////////////////////////

	Image Lightning(const int32 size, const LightningOptions& options)
	{
		Image image{ size };
		Lightning(image, options);
		return image;
	}

	bool Lightning(const MutableImageView dst, const LightningOptions& options)
	{
		if (not dst)
		{
			return false;
		}
		const double width = (0.0065 * std::min(dst.width(), dst.height()) * std::clamp(options.width, 0.0, 3.0));
		if (width == 0.0)
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		Grid<float> light{ dst.size(), 0.0f };
		DefaultRNG rng{ options.seed };
		const Vec2 size{ dst.size() };
		const double angle = ((options.phase - std::floor(options.phase)) * Math::TwoPi);
		const double roughness = Math::Saturate(options.roughness);
		// Keep each root on the moving trunk. Each subdivision adds a shorter,
		// faster oscillation while retaining the same endpoints and period.
		const auto bolt = [&](const Vec2 start, const Vec2 end, const bool branch)
		{
			std::array<Vec2, 33> path{};
			const int32 count = (branch ? 8 : 32);
			path[0] = start;
			path[count] = end;
			for (int32 n = count; n > 1; n /= 2)
			{
				for (int32 i = n / 2; i < count; i += n)
				{
					Vec2 p = (path[i - n / 2] + path[i + n / 2]) * 0.5;
					const double wave = std::sin(angle * (n < 8 ? 2 : 1) + Random(0.0, Math::TwoPi, rng));
					p.x += (roughness * std::sqrt(n / 32.0) * (Random(-0.17, 0.17, rng) + 0.066 * wave));
					p.x = std::clamp(p.x, 0.055, 0.945);
					path[i] = p;
				}
			}
			for (int32 i = 0; i < count; ++i)
			{
				const double taper = (branch ? (0.72 - 0.58 * i / count) : 1.0);
				BoltSegment(light, path[i] * size, path[i + 1] * size, width * taper);
			}
			return path;
		};

		const auto trunk = bolt({ 0.5, 0.06 }, { 0.5, 0.94 }, false);
		const int32 branches = std::clamp(options.branches, 0, 8);
		for (int32 i = 0; i < branches; ++i)
		{
			const Vec2 start = trunk[4 + (19 * i / branches) + Random(0, 2, rng)];
			const double dx = ((i % 2 ? 1 : -1) * Random(0.16, 0.32, rng));
			const Vec2 end{ std::clamp(start.x + dx, 0.07, 0.93), std::min(0.93, start.y + Random(0.09, 0.28, rng)) };
			bolt(start, end, true);
		}

		const Vec3 color = Math::Saturate(options.color.rgb());
		const double opacity = Math::Saturate(options.color.a);
		ImageProcessing::Generate(dst, [&](const int32 x, const int32 y)
		{
			const double value = light[y][x];
			return Pixel(color.lerp(Vec3::One(), Math::Smoothstep(0.42, 1.14, value)), opacity * Math::Saturate(value));
		});
		return true;
	}
}
