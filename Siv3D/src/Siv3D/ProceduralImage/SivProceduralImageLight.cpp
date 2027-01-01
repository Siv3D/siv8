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
# include <bit>
# include <cmath>
# include <cstring>
# include <limits>
# include <span>
# include <type_traits>
# include <Siv3D/ProceduralImageLight.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Utility.hpp>
# include "GemPalette.hpp"
# include "ProceduralFieldSIMD.hpp"

namespace s3d::ProceduralImage::inline v1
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
		const double thickness = Min(2.0 * radius, Math::Saturate(options.thickness));
		const double fill = Math::Saturate(options.fill);
		if ((radius == 0.0) || ((thickness == 0.0) && (fill == 0.0)))
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		// Subtract two softened disks. The opacity difference also covers
		// subpixel rings, and a vanishing inner disk leaves no central pinhole.
		const double halfWidth = (thickness * 0.5);
		const double outer = (radius + halfWidth);
		const double inner = (radius - halfWidth);
		const int32 width = dst.width(), height = dst.height();
		const double dx = (1.0 / width), dy = (1.0 / height);
		const double feather = Max(Max(dx, dy), thickness * Math::Saturate(options.softness));
		const double outerWeight = Min(1.0, outer / feather);
		const double innerWeight = ((1.0 - fill) * Min(1.0, inner / feather));
		const int32 columns = ((width + 1) / 2);
		const bool square = (width == height);
		Field::Dispatch([&]<class V>()
		{
			for (int32 y = 0; y < ((height + 1) / 2); ++y)
			{
				Color* row = dst[y];
				const double v2 = Square(2.0 * (y * dy + 0.5 * dy) - 1.0);

				// Reflect the top-left quadrant. In a square the preceding rows
				// have already filled [0, y) by reflection across the diagonal.
				int32 x = (square ? y : 0);
			# if SIV3D_PROCEDURAL_IMAGE_AVX2
				if constexpr (std::is_same_v<V, Field::Float8>)
				{
					// Evaluate four radii in double precision to resolve narrow rings.
					const auto broadcast = [](const double t) { return _mm256_set1_pd(t); };
					const auto disk = [&](const __m256d r, const double edge, const double weight)
					{
						const __m256d d = _mm256_sub_pd(broadcast(edge), r);
						const __m256d t = _mm256_mul_pd(_mm256_add_pd(d, broadcast(feather)), broadcast(0.5 / feather));
						const __m256d u = _mm256_min_pd(broadcast(1.0), _mm256_max_pd(broadcast(0.0), t));
						const __m256d s = _mm256_mul_pd(_mm256_mul_pd(u, u), _mm256_sub_pd(broadcast(3.0), _mm256_add_pd(u, u)));
						return _mm256_mul_pd(broadcast(weight), s);
					};
					for (; (x + 4) <= columns; x += 4)
					{
						const __m256d index = _mm256_add_pd(broadcast(x), _mm256_setr_pd(0.0, 1.0, 2.0, 3.0));
						const __m256d uv = _mm256_add_pd(_mm256_mul_pd(index, broadcast(dx)), broadcast(0.5 * dx));
						const __m256d u = _mm256_sub_pd(_mm256_add_pd(uv, uv), broadcast(1.0));
						const __m256d r = _mm256_sqrt_pd(_mm256_add_pd(_mm256_mul_pd(u, u), broadcast(v2)));
						const __m256d a = _mm256_sub_pd(disk(r, outer, outerWeight), disk(r, inner, innerWeight));
						const __m128i alpha = _mm256_cvttpd_epi32(_mm256_add_pd(_mm256_mul_pd(a, broadcast(255.0)), broadcast(0.5)));
						const __m128i pixels = _mm_mullo_epi32(alpha, _mm_set1_epi32(0x01010101));
						std::memcpy(row + x, &pixels, sizeof(pixels));
					}
				}
			# endif
				for (; x < columns; ++x)
				{
					const double r = std::sqrt(Square(2.0 * (x * dx + 0.5 * dx) - 1.0) + v2);
					const double disk = (outerWeight * Math::Smoothstep(-feather, feather, outer - r));
					const double hole = (innerWeight * Math::Smoothstep(-feather, feather, inner - r));
					row[x] = WhiteMaskPixel(disk - hole);
				}
				if (square)
				{
					for (int32 i = (y + 1); i < columns; ++i)
					{
						dst[i][y] = row[i];
					}
				}
				std::reverse_copy(row, row + width / 2, row + columns);
				if (y < (height / 2))
				{
					std::copy_n(row, width, dst[height - 1 - y]);
				}
			}
		});
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Sparkle
	//
	////////////////////////////////////////////////////////////////

	namespace
	{
		template <class V>
		struct SparkleSample
		{
			V alpha, white;
		};

		[[nodiscard]] inline float SpikeRoot(float x) noexcept { return std::sqrt(x); }

	# if SIV3D_PROCEDURAL_IMAGE_AVX2

		using Field::Float8;

		[[nodiscard]] inline Float8 SpikeRoot(Float8 x) noexcept { return _mm256_sqrt_ps(x.value); }

		[[nodiscard]] inline float SumLanes(Float8 x) noexcept
		{
			__m128 v = _mm_add_ps(_mm256_castps256_ps128(x.value), _mm256_extractf128_ps(x.value, 1));
			v = _mm_add_ps(v, _mm_movehl_ps(v, v));
			return _mm_cvtss_f32(_mm_add_ss(v, _mm_shuffle_ps(v, v, 0x55)));
		}

	# endif

		template <bool Cross>
		struct SparkleProfile
		{
			struct Axis { Float2 main, side; };

			std::array<Axis, 8> axes;
			int32 pairs;
			float width, glow, opacity;
			Float3 tintLoss;
			float dx, dy, span, filterSq;
			float offsetX, offsetY;

			SparkleProfile(const Size size, const SparkleOptions& options, const int32 rayPairs) noexcept
				: pairs{ rayPairs }
			{
				width = static_cast<float>(Clamp(options.rayWidthScale, 0.0, 3.0));
				glow = static_cast<float>(Math::Saturate(options.glow));
				opacity = static_cast<float>(Math::Saturate(options.color.a));
				tintLoss = Float3{ Vec3::One() - Math::Saturate(options.color.rgb()) };
				for (int32 i = 0; i < (Cross ? 1 : pairs); ++i)
				{
					const double a = (options.angle + i * Math::Pi / pairs);
					axes[i] = { Float2{ Vec2{ 1, 0 }.rotated(a) }, Float2{ Vec2{ 1, 0 }.rotated(a + 0.5 * Math::Pi / pairs) } };
				}

				// Keep the optical filter independent of the integration rule. Match
				// the second moment of the dense grid with two samples per axis.
				dx = (2.0f / size.x);
				dy = (2.0f / size.y);
				span = Max(dx, dy);
				const float grid = static_cast<float>(Max(4, 512 / Min(size.x, size.y)));
				const float filter = (0.4f * span / grid);
				filterSq = (filter * filter);
				const float offset = std::sqrt((1.0f - 1.0f / (grid * grid)) / 12.0f);
				offsetX = (dx * offset);
				offsetY = (dy * offset);
			}

			template <class V>
			struct Distances { V main, side; };

			template <class V>
			[[nodiscard]] Distances<V> distances(V x, V y) const noexcept
			{
				const auto distance = [=](Float2 n)
				{
					const V d = (x * n.x + y * n.y);
					return Field::Max(d, -d);
				};
				if constexpr (Cross)
				{
					// In a cross the secondary rays bisect the two perpendicular axes.
					const Float2 n = axes[0].main;
					const V u = distance(n), v = distance({ -n.y, n.x });
					return { Field::Min(u, v), Field::Max(u - v, v - u) * 0.70710678f };
				}
				Distances<V> d{ 1.0f, 1.0f };
				for (int32 i = 0; i < pairs; ++i)
				{
					d.main = Field::Min(d.main, distance(axes[i].main));
					d.side = Field::Min(d.side, distance(axes[i].side));
				}
				return d;
			}

			template <class V>
			[[nodiscard]] V taper(V r2) const noexcept
			{
				return (width * (0.012f + 0.085f * Field::Inverse(1.0f + 60.0f * r2)));
			}

			template <class V>
			[[nodiscard]] V spike(V distance, V halfWidth) const noexcept
			{
				// Broaden a narrow spike without changing its transverse integral.
				const V w2 = (halfWidth * halfWidth + filterSq);
				return (halfWidth * SpikeRoot(w2) * Field::Inverse(w2 + distance * distance));
			}

			template <class V>
			[[nodiscard]] SparkleSample<V> sample(V x, V y) const noexcept
			{
				const V r2 = Field::Min(1.0f, x * x + y * y);
				const V core = Field::Exp(-72.0f * r2);
				const V halo = (glow * (1.0f - r2) * (1.0f - r2) * Field::Inverse(1.0f + 9.0f * r2));
				const V base = Field::Min(1.0f, core + halo);
				const V center = Field::Min(1.0f, 1.8f * core);

				const auto d = distances(x, y);
				const V w = taper(r2);
				const V main = ((1.0f - r2 * r2) * spike(d.main, w));
				const V fade = Field::Max(0.0f, 1.0f - 2.6f * r2);
				const V side = ((Cross || (1 < pairs)) ? (0.67f * fade * fade * spike(d.side, 0.46f * w)) : V{ 0.0f });

				// Screen the rays into the light left by the core. Squaring their
				// contribution to white keeps the shoulders and tips tinted.
				const V rays = (main + (1.0f - main) * side);
				const V sheen = (0.91f * main * main + (1.0f - main * main) * 0.30f * side * side);
				const V alpha = (base + (1.0f - base) * rays);
				return { alpha, alpha * (center + (1.0f - center) * sheen) };
			}

			template <class V>
			[[nodiscard]] SparkleSample<V> fourSamples(V x, V y) const noexcept
			{
				const auto a = sample(x - offsetX, y - offsetY), b = sample(x + offsetX, y - offsetY);
				const auto c = sample(x - offsetX, y + offsetY), d = sample(x + offsetX, y + offsetY);
				return { (a.alpha + b.alpha + c.alpha + d.alpha), (a.white + b.white + c.white + d.white) };
			}

			// Estimate the shortest scale across the pixel. Close to a ray it is
			// the half-width, farther away it is the distance to the nearest edge.
			template <class V>
			[[nodiscard]] V spacing(V x, V y) const noexcept
			{
				const V r2 = (x * x + y * y);
				const V w = taper(r2);
				const auto d = distances(x, y);
				const float reach = (0.65f * span);
				V scale = Field::Max(w, d.main - reach);
				if (Cross || (1 < pairs))
				{
					const V side = Field::Max(0.46f * w, d.side - reach);
					scale = Field::Min(scale, Field::Max(1.45f * side, r2 - 0.32f));
				}
				// A pixel straddling the white core needs extra samples even
				// when a ray is broad compared with the pixel footprint.
				const V core = Field::Max(Min(1.0f / 64.0f, 0.45f * span), r2 - 0.025f);
				return Field::Max(r2 - 1.0f, Field::Min(core, scale * (1.0f / 1.35f)));
			}

			[[nodiscard]] Color resolve(float alpha, float white, float weight) const noexcept
			{
				const float a = (Min(1.0f, alpha * weight) * opacity);
				const float w = Min(a, white * weight * opacity);
				const float k = (a - w);
				return { Color::ToUint8(a - k * tintLoss.x), Color::ToUint8(a - k * tintLoss.y),
					Color::ToUint8(a - k * tintLoss.z), Color::ToUint8(a) };
			}

			template <class V>
			[[nodiscard]] Color integrate(float x, float y, float pitch) const noexcept
			{
				// A multiple of four fits a 4 x 2 SIMD tile without padded lanes.
				// Bound the work separately on each axis for non-square cells.
				const float blocks = (0.25f / Max(1.0f / 256.0f, pitch));
				const int32 nx = (4 * Clamp(static_cast<int32>(std::ceil(dx * blocks)), 1, 16));
				const int32 ny = (4 * Clamp(static_cast<int32>(std::ceil(dy * blocks)), 1, 16));
				const float sx = (dx / nx), sy = (dy / ny);
				const float weight = (1.0f / (nx * ny));
				V left = (x - 0.5f * (dx - sx)), top = (y - 0.5f * (dy - sy));
				constexpr int32 StepX = (Field::Lanes<V> == 8 ? 4 : 1);
				constexpr int32 StepY = (Field::Lanes<V> / StepX);
			# if SIV3D_PROCEDURAL_IMAGE_AVX2
				if constexpr (std::is_same_v<V, Float8>)
				{
					left = (left + Float8{ _mm256_setr_ps(0, 1, 2, 3, 0, 1, 2, 3) } * sx);
					top = (top + Float8{ _mm256_setr_ps(0, 0, 0, 0, 1, 1, 1, 1) } * sy);
				}
			# endif
				V alpha = 0.0f, white = 0.0f;
				for (int32 j = 0; j < ny; j += StepY)
				{
					for (int32 i = 0; i < nx; i += StepX)
					{
						const auto p = sample(left + i * sx, top + j * sy);
						alpha = (alpha + p.alpha);
						white = (white + p.white);
					}
				}
			# if SIV3D_PROCEDURAL_IMAGE_AVX2
				if constexpr (std::is_same_v<V, Float8>)
				{
					return resolve(SumLanes(alpha), SumLanes(white), weight);
				}
				else
			# endif
				{
					return resolve(alpha, white, weight);
				}
			}

		# if SIV3D_PROCEDURAL_IMAGE_AVX2

			void store(Color* row, SparkleSample<Float8> s, int32 count) const noexcept
			{
				const Float8 a = (s.alpha * (opacity * (255.0f / 4)));
				const Float8 w = (s.white * (opacity * (255.0f / 4)));
				const Float8 k = (a - w);
				const auto channel = [](Float8 v) { return _mm256_cvttps_epi32((v + 0.5f).value); };
				const __m256i rg = _mm256_or_si256(channel(a - k * tintLoss.x), _mm256_slli_epi32(channel(a - k * tintLoss.y), 8));
				const __m256i ba = _mm256_or_si256(channel(a - k * tintLoss.z), _mm256_slli_epi32(channel(a), 8));
				const __m256i pixels = _mm256_or_si256(rg, _mm256_slli_epi32(ba, 16));
				if (count == Field::Lanes<Float8>)
				{
					std::memcpy(row, &pixels, sizeof(pixels));
				}
				else
				{
					std::memcpy(row, &pixels, count * sizeof(Color));
				}
			}

		# endif

			template <class V>
			void scan(Color* row, int32 count, float left, float y) const noexcept
			{
				constexpr int32 Lanes = Field::Lanes<V>;
				for (int32 x = 0; x < count; x += Lanes)
				{
					const float u = ((x - left) * dx);
				# if SIV3D_PROCEDURAL_IMAGE_AVX2
					if constexpr (std::is_same_v<V, Float8>)
					{
						// Shade adjacent pixels together, then refine only the lanes
						// where two samples per axis cannot resolve the profile.
						const Float8 centers = (u + Float8{ _mm256_setr_ps(0, 1, 2, 3, 4, 5, 6, 7) } * dx);
						const int32 valid = Min(Lanes, count - x);
						store(row + x, fourSamples(centers, Float8{ y }), valid);
						const Float8 pitch = spacing(centers, Float8{ y });
						const Float8 test = (pitch - 0.5f * span);
						uint32 mask = (_mm256_movemask_ps(test.value) & ((1u << valid) - 1));
						float steps[Lanes];
						Field::Store(steps, pitch);
						while (mask)
						{
							const int32 i = std::countr_zero(mask);
							row[x + i] = integrate<V>(u + i * dx, y, steps[i]);
							mask &= (mask - 1);
						}
					}
					else
				# endif
					{
						const float pitch = spacing(u, y);
						if (pitch < 0.5f * span)
						{
							row[x] = integrate<float>(u, y, pitch);
						}
						else
						{
							const auto s = fourSamples(u, y);
							row[x] = resolve(s.alpha, s.white, 0.25f);
						}
					}
				}
			}

			template <class V>
			void draw(const MutableImageView dst, const bool mirror) const
			{
				const int32 w = dst.width(), h = dst.height();
				const int32 columns = ((w + 1) / 2), rows = ((h + 1) / 2);
				// All profiles repeat after half a turn. An even number of pairs
				// also repeats after a quarter turn on a square pixel grid.
				const bool quarter = ((w == h) && (pairs % 2 == 0));
				for (int32 y = 0; y < rows; ++y)
				{
					const int32 count = ((mirror && quarter) ? (y + 1) : ((mirror || quarter) ? columns : w));
					scan<V>(dst[y], count, (w - 1) * 0.5f, (y - (h - 1) * 0.5f) * dy);
				}
				for (int32 y = 0; y < rows; ++y)
				{
					Color* row = dst[y];
					if (quarter)
					{
						for (int32 x = (mirror ? y + 1 : columns); x < (mirror ? columns : w); ++x)
						{
							row[x] = dst[mirror ? x : w - 1 - x][y];
						}
					}
					if (mirror)
					{
						std::reverse_copy(row, row + w / 2, row + columns);
						if (y < h / 2)
						{
							std::copy_n(row, w, dst[h - 1 - y]);
						}
					}
					else if (y < h / 2)
					{
						std::reverse_copy(row, row + w, dst[h - 1 - y]);
					}
				}
			}
		};
	}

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

		if (options.color.a <= 0.0)
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		const int32 pairs = ((0.0 < options.rayWidthScale) ? Clamp(options.rayPairs, 1, 8) : 0);
		Field::Dispatch([&]<class V>()
		{
			if (pairs == 2)
			{
				const SparkleProfile<true> profile{ dst.size(), options, pairs };
				profile.draw<V>(dst, (options.angle == 0.0));
			}
			else
			{
				const SparkleProfile<false> profile{ dst.size(), options, pairs };
				profile.draw<V>(dst, (options.angle == 0.0) || (pairs == 0));
			}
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
}
