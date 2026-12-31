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
# include <limits>
# include <span>
# include <Siv3D/ParticleImageLight.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Random.hpp>
# include <Siv3D/Utility.hpp>
# include "GemPalette.hpp"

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

		struct ShardVertex
		{
			Vec2 pos;
			Vec3 color;
		};

		struct ShardFacet
		{
			ShardVertex top, middle, bottom;
		};

		struct ShardPixel
		{
			Vec3 color{ 0, 0, 0 };
			double coverage = 0.0;
		};

		// Traverse shared edges in the same direction so adjacent faces meet
		// at the same subpixel coordinate. Horizontal edges are never sampled.
		[[nodiscard]]
		ShardVertex IntersectShardEdge(const ShardVertex& a, const ShardVertex& b, const double y) noexcept
		{
			const double t = ((y - a.pos.y) / (b.pos.y - a.pos.y));
			return{ a.pos.lerp(b.pos, t), a.color.lerp(b.color, t) };
		}

		void AddShardSpan(ShardPixel* row, const ShardFacet& face, const double y) noexcept
		{
			if ((y < face.top.pos.y) || (face.bottom.pos.y <= y))
			{
				return;
			}

			ShardVertex left = IntersectShardEdge(face.top, face.bottom, y);
			ShardVertex right = (y < face.middle.pos.y)
				? IntersectShardEdge(face.top, face.middle, y)
				: IntersectShardEdge(face.middle, face.bottom, y);
			if (right.pos.x < left.pos.x)
			{
				std::swap(left, right);
			}
			const double x0 = left.pos.x, x1 = right.pos.x;
			if (x0 == x1)
			{
				return;
			}

			// The mean of the linear color over a clipped pixel is its midpoint color.
			const Vec3 slope = ((right.color - left.color) / (x1 - x0));
			for (int32 x = static_cast<int32>(x0); x < x1; ++x)
			{
				const double a = Max(x0, static_cast<double>(x));
				const double b = Min(x1, x + 1.0);
				const Vec3 color = (left.color + slope * ((a + b) * 0.5 - x0));
				row[x].color += (color * (b - a));
				row[x].coverage += (b - a);
			}
		}

		void RasterizeShard(const MutableImageView dst, const std::span<const ShardFacet> facets, const double alpha)
		{
			constexpr int32 Samples = 4;
			const double gain = (alpha / Samples);
			Array<ShardPixel> row(dst.width());
			for (int32 y = 0; y < dst.height(); ++y)
			{
				row.fill(ShardPixel{});
				for (int32 k = 0; k < Samples; ++k)
				{
					const double scan = (y + (k + 0.5) / Samples);
					for (const auto& facet : facets)
					{
						AddShardSpan(row.data(), facet, scan);
					}
				}

				// Resolve shared pixels once. A sum rounded just below full coverage
				// would turn half opacity into 127 instead of 128 along a cut.
				constexpr double FullCoverage = (Samples * (1.0 - 64 * std::numeric_limits<double>::epsilon()));
				Color* out = dst[y];
				for (int32 x = 0; x < dst.width(); ++x)
				{
					const Vec3 rgb = (row[x].color * gain);
					const double a = ((FullCoverage <= row[x].coverage) ? alpha : (row[x].coverage * gain));
					out[x] = ColorF{ rgb, a }.toColor();
				}
			}
		}

		// Resolve the brightest contribution once at crossings and junctions.
		void BoltSegment(Grid<float>& light, const Vec2 start, const Vec2 end, const double width)
		{
			const Vec2 axis = (end - start);
			const Vec2 projection = (axis / axis.lengthSq());
			const double core = std::sqrt(Square(width) + 0.25);
			const double range = (core * 10);
			const auto x0 = Max(0, static_cast<int32>(Min(start.x, end.x) - range));
			const auto x1 = Min(light.size().x, static_cast<int32>(Max(start.x, end.x) + range + 1));
			const auto y0 = Max(0, static_cast<int32>(Min(start.y, end.y) - range));
			const auto y1 = Min(light.size().y, static_cast<int32>(Max(start.y, end.y) + range + 1));

			for (int32 y = y0; y < y1; ++y)
			{
				float* row = light[y];
				for (int32 x = x0; x < x1; ++x)
				{
					const Vec2 p = (Vec2{ x + 0.5, y + 0.5 } - start);
					const Vec2 delta = (p - axis * Math::Saturate(p.dot(projection)));
					const double d = (delta.lengthSq() / Square(core));
					const double peak = (1.08 / (1.0 + d) + 0.37 / (1.0 + 0.065 * d));
					const double intensity = (width / core * peak * Max(0.0, 1.0 - d * 0.01));
					row[x] = Max(row[x], static_cast<float>(intensity));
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
				const double v = Max(0.0, 1.0 - Centered(uv).lengthSq());
				return WhiteMaskPixel(power(v));
			});
		};
		const double falloff = Clamp(options.falloff, 0.25, 32.0);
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
		const double falloff = Clamp(options.falloff, 0.25, 32.0);
		const double dy = (1.0 / dst.height());
		for (int32 y = 0; y < dst.height(); ++y)
		{
			Color* row = dst[y];
			const double v = ((y + 0.5) * dy);
			const double tail = Max(0.0, (v - 0.2) / 0.8);
			const double cap = (1.0 - Square(Max(0.0, 1.0 - v * 5.0)));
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
				const double u = Clamp((x + 1.0 - center) * invRadius, -1.0, 1.0);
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
		const double halfWidth = Min(radius, thickness * 0.5);
		const double outer = (radius + halfWidth);
		const double inner = (radius - halfWidth);
		const double pixelRadius = (1.0 / Min(dst.width(), dst.height()));
		const double feather = Max(pixelRadius, thickness * Math::Saturate(options.softness));
		const double outerWeight = Min(1.0, outer / feather);
		const double innerWeight = ((1.0 - fill) * Min(1.0, inner / feather));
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

		const int32 pairs = Clamp(options.rayPairs, 1, 8);
		const double width = Clamp(options.width, 0.0, 3.0);
		const double glow = Math::Saturate(options.glow);
		const Vec3 color = Math::Saturate(options.color.rgb());
		const double opacity = Math::Saturate(options.color.a);
		const double pixelRadius = (0.8 / Min(dst.width(), dst.height()));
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
				main = Min(main, std::abs(p.dot(mainNormals[i])));
				side = Min(side, std::abs(p.dot(sideNormals[i])));
			}

			const double core = std::exp(-72.0 * r2);
			const double halo = (glow * Square(1.0 - r2) / (1.0 + 9.0 * r2));
			const double taper = (width * (0.008 + 0.12 / (1.0 + 65.0 * r2)));
			const double rays = ((1.0 - r2) * Spike(main, taper, pixelRadius)
				+ (pairs == 1 ? 0.0 : 0.74 * Square(Max(0.0, 1.0 - 3.0 * r2)) * Spike(side, taper * 0.5, pixelRadius)));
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
		const double rimWidth = Max(0.018, 1.0 / Min(dst.width(), dst.height()));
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
		const double opacity = Math::Saturate(options.color.a);
		if ((width == 0.0) || (opacity == 0.0))
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		// Rotate a hexagonal bipyramid with a tilted rim. A vertex is always
		// within pi/6 + 0.125 of either projected extreme of the rim ellipse.
		// Even the shallowest cut retains 0.76 * cos(pi/6 + 0.125) > 60% of its span.
		constexpr double radius = 0.97;
		DefaultRNG rng{ options.seed };
		const auto jitter = [&]() { return (2.0 * rng.generateReal() - 1.0); };
		const double tilt = (0.23 * jitter());
		const double depth = (radius * (0.80 + 0.04 * jitter()));
		const double skew = (-0.33 + 0.14 * jitter());
		const double first = (0.16 + 0.17 * jitter());
		const double angle = ((options.phase - std::floor(options.phase)) * Math::TwoPi);
		const double c = std::cos(angle), s = std::sin(angle);
		const auto rotate = [=](const Vec3 p)
		{
			return Vec3{ (c * p.x + s * p.z), p.y, (c * p.z - s * p.x) };
		};

		const Vec3 top = rotate({ tilt, -1.90, 0.0 });
		const Vec3 bottom = rotate({ -0.8 * tilt, 1.88, 0.0 });
		std::array<Vec3, 6> rim;
		for (size_t i = 0; i < rim.size(); ++i)
		{
			const double a = (first + static_cast<double>(i) * Math::Pi / 3 + 0.125 * jitter());
			const double x = (radius * std::sin(a));
			const double z = (depth * std::cos(a));
			rim[i] = rotate({ x, (skew * x + 0.32 * z), z });
		}

		// The rim's horizontal radius never exceeds 0.97. Every projected
		// vertex stays inside the view, even at full width.
		const auto project = [&](const Vec3 p)
		{
			return Vec2{ (0.5 + 0.5 * width * p.x) * dst.width(), (0.5 + 0.25 * p.y) * dst.height() };
		};

		const detail::GemPalette palette{ options.color };
		const Vec3 key = Vec3{ -0.57, -0.41, 0.79 }.normalized();
		const Vec3 bounce = Vec3{ 0.60, 0.49, 0.74 }.normalized();
		std::array<ShardFacet, 12> facets;
		size_t count = 0;
		const auto addFacet = [&](const Vec3 apex, const Vec3 a, const Vec3 b, const bool upper)
		{
			const Vec3 normal = (a - apex).cross(b - apex);
			if (normal.z <= 0.0)
			{
				return;
			}

			// The light above the crystal and the reflected light below
			// stay fixed in view space as the facets turn.
			const double d = Math::Saturate(normal.normalized().dot(upper ? key : bounce));
			const double highlight = Math::Smoothstep(0.90, 0.997, d);
			const double value = (0.11 + 0.60 * d * d);
			const Vec3 glint = palette(value + 0.19).lerp(Vec3::One(), highlight * (upper ? 1.0 : 0.60));
			const Vec3 tip = palette(0.48 + 0.35 * d).lerp(glint, 0.71);
			const Vec3 outer = palette(value + 0.058).lerp(glint, 0.15 + 0.82 * highlight);
			const ShardVertex pole{ project(apex), tip };
			ShardVertex firstEdge{ project(a), outer };
			ShardVertex secondEdge{ project(b), palette(value - 0.095) };
			if (secondEdge.pos.y < firstEdge.pos.y)
			{
				std::swap(firstEdge, secondEdge);
			}
			facets[count++] = (upper ? ShardFacet{ pole, firstEdge, secondEdge } : ShardFacet{ firstEdge, secondEdge, pole });
		};
		for (size_t i = 0; i < rim.size(); ++i)
		{
			const Vec3 a = rim[i], b = rim[(i + 1) % rim.size()];
			addFacet(top, b, a, true);
			addFacet(bottom, a, b, false);
		}

		RasterizeShard(dst, std::span{ facets }.first(count), opacity);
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
		const double width = (0.0065 * Min(dst.width(), dst.height()) * Clamp(options.width, 0.0, 3.0));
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
					p.x = Clamp(p.x, 0.055, 0.945);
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
		const int32 branches = Clamp(options.branches, 0, 8);
		for (int32 i = 0; i < branches; ++i)
		{
			const Vec2 start = trunk[4 + (19 * i / branches) + Random(0, 2, rng)];
			const double dx = ((i % 2 ? 1 : -1) * Random(0.16, 0.32, rng));
			const Vec2 end{ Clamp(start.x + dx, 0.07, 0.93), Min(0.93, start.y + Random(0.09, 0.28, rng)) };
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
