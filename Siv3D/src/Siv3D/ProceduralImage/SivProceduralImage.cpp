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
# include <bit>
# include <cmath>
# include <memory>
# include <type_traits>
# include <Siv3D/ProceduralImage.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/SIMD.hpp>
# include <Siv3D/Utility.hpp>
# include "ProceduralField.hpp"
# include "ProceduralFieldSIMD.hpp"

namespace s3d::ProceduralImage::inline v1
{
	namespace
	{
		[[nodiscard]]
		constexpr double Unit(const double x) noexcept
		{
			return Clamp(x, 0.0, 1.0);
		}

		struct Slope
		{
			double dx = 0, dy = 0;
		};

		// Accumulate taps in increasing order along both axes.
		// The two independent lanes store a derivative and a smoothing value
		// during the first pass, then the actual x and y slopes during the second.
		inline void AddSpan(Slope* dst, const Slope* src, const int32 count, const Slope gain) noexcept
		{
		# if SIV3D_INTRINSIC(SSE)
			const __m128d scale = std::bit_cast<__m128d>(gain);
			for (int32 i = 0; i < count; ++i)
			{
				const __m128d old = std::bit_cast<__m128d>(dst[i]);
				const __m128d in = std::bit_cast<__m128d>(src[i]);
				dst[i] = std::bit_cast<Slope>(_mm_add_pd(old, _mm_mul_pd(in, scale)));
			}
		# else
			for (int32 i = 0; i < count; ++i)
			{
				dst[i].dx += src[i].dx * gain.dx;
				dst[i].dy += src[i].dy * gain.dy;
			}
		# endif
		}

		struct Slopes
		{
			struct Span
			{
				int32 begin, end;
			};
			const int32 w, h;
			int32 r = 0;
			Array<Slope> kernel, horizontal, row;
			Array<Span> active;

			Slopes(const ImageView image, const double strength)
				: w{ image.width() }, h{ image.height() }
			{
				if (strength <= 0)
				{
					return;
				}

				// Integrate the Gaussian over a pixel at fractional offsets ±s.
				const double s = (0.018 * Min(w, h));
				const double sigma = (2.05 * s);
				r = static_cast<int32>(std::ceil(4 * sigma + s + 0.5));
				const double scale = 1 / (std::sqrt(2.0) * sigma);
				const auto gaussian = [scale](double v)
				{
					return (0.5 * (std::erf((v + 0.5) * scale) - std::erf((v - 0.5) * scale)));
				};

				// The reversed horizontal kernel lets a nonzero source texel
				// contribute to its neighbours with a single alpha conversion.
				kernel.resize(2 * r + 1);
				for (int32 i = 0; i <= r; ++i)
				{
					const double d = (gaussian(i - s) - gaussian(i + s)), k = gaussian(i);
					kernel[r - i] = { d, k };
					kernel[r + i] = { -d, k };
				}
				row.resize(w);
				active.resize(h);
				horizontal.resize(static_cast<size_t>(w) * h);
				for (int32 y = 0; y < h; ++y)
				{
					const Color* src = image[y];
					Slope* dst = horizontal.data() + static_cast<size_t>(y) * w;
					Span bounds{ w, 0 };
					for (int32 x = 0; x < w; ++x)
					{
						if (not src[x].a)
						{
							continue;
						}
						const double a = src[x].a / 255.0;
						const int32 l = Max(x - r, 0);
						const int32 u = Min(x + r + 1, w);
						bounds.begin = Min(bounds.begin, l);
						bounds.end = u;
						AddSpan(dst + l, kernel.data() + (l - x + r), u - l, { a, a });
					}
					active[y] = bounds;
				}
			}

			// Process only the part of this row that can show a highlight.
			// The vertical pass needs a single row of storage.
			[[nodiscard]]
			const Slope* line(const int32 y, const Color* face, const Color* rim) noexcept
			{
				if (row.empty())
				{
					return nullptr;
				}
				const auto visible = [&](int32 x) { return (face[x].a || (rim && rim[x].a)); };
				int32 left = 0, right = w;
				while ((left < right) && (not visible(left)))
				{
					++left;
				}
				if (left == right)
				{
					return nullptr;
				}
				while (not visible(right - 1))
				{
					--right;
				}

				std::fill(row.begin() + left, row.begin() + right, Slope{});
				for (int32 i = Max(0, y - r); i <= Min(h - 1, y + r); ++i)
				{
					const int32 l = Max(left, active[i].begin), u = Min(right, active[i].end);
					if (u > l)
					{
						const Slope g = kernel[y - i + r];
						AddSpan(row.data() + l, horizontal.data() + static_cast<size_t>(i) * w + l, u - l, { g.dy, g.dx });
					}
				}
				return row.data();
			}
		};

		// An inside neighbour of an outside texel is exactly +0.5.
		// With at most three outside neighbours, even replacing all inside
		// distances by +0.5 gives >= 0.5 - 3/8 before adding the outline.
		// At 0.375 px and up that saturates. Four outside neighbours need
		// no approximation because all five distances are known exactly.
		[[nodiscard]]
		Grid<float> OutlineDistances(const ImageView mask, const double radius)
		{
			// Keep the full distance field for wide outlines.
			if (radius > 12.0)
			{
				return ImageProcessing::SignedDistanceField(mask);
			}

			const int32 w = mask.width(), h = mask.height();
			// Clamping one sample at cap leaves its neighbours at least
			// cap-1 away. Their entire cross lies at distance >= radius+1,
			// where the resulting outline alpha is already zero.
			const int32 cap = static_cast<int32>(std::ceil(radius + 3));
			const auto horizontal = std::make_unique_for_overwrite<float[]>(static_cast<size_t>(w) * h);
			for (int32 y = 0; y < h; ++y)
			{
				const auto* src = mask[y];
				float* row = horizontal.get() + y * w;
				int32 dx = cap;
				for (int32 x = 0; x < w; ++x)
				{
					dx = ((src[x].a >= 128) ? 0 : Min(cap, dx + 1));
					row[x] = static_cast<float>(dx * dx);
				}
				dx = cap;
				for (int32 x = w; x-- > 0;)
				{
					dx = ((src[x].a >= 128) ? 0 : Min(cap, dx + 1));
					row[x] = Min(row[x], static_cast<float>(dx * dx));
				}
			}

			Grid<float> field{ mask.size() };
			for (int32 y = 0; y < h; ++y)
			{
				float* row = field[y];
				const float* center = horizontal.get() + y * w;
				std::copy_n(center, w, row);
				for (int32 i = 1; i < cap; ++i)
				{
					const float* a = y >= i ? center - i * w : center;
					const float* b = y + i < h ? center + i * w : center;
					const float dy2 = static_cast<float>(i * i);
					int32 x = 0;
		# if SIV3D_INTRINSIC(SSE)
					const __m128 bias = _mm_set1_ps(dy2);
					for (; x + 4 <= w; x += 4)
					{
						const auto best = _mm_min_ps(_mm_loadu_ps(a + x), _mm_loadu_ps(b + x));
						_mm_storeu_ps(row + x, _mm_min_ps(_mm_loadu_ps(row + x), _mm_add_ps(best, bias)));
					}
		# endif
					for (; x < w; ++x)
					{
						row[x] = Min(row[x], Min(a[x], b[x]) + dy2);
					}
				}
				for (int32 x = 0; x < w; ++x)
				{
					row[x] = 0.5f - std::sqrt(row[x]);
				}
			}
			// For thin outlines a boundary texel can depend on the next
			// layer inside. Its neighbours are at most two lattice steps
			// from the outside. Only 1, sqrt(2), and 2 can occur there.
			if (radius < 0.375)
			{
				for (int32 y = 1; y + 1 < h; ++y)
				{
					const float* a = field[y - 1];
					float* b = field[y];
					const float* c = field[y + 1];
					for (int32 x = 1; x + 1 < w; ++x)
					{
						if ((b[x] > 0) && (a[x] > 0) && (c[x] > 0) && (b[x - 1] > 0) && (b[x + 1] > 0))
						{
							const bool corner = ((a[x - 1] < 0) || (a[x + 1] < 0) || (c[x - 1] < 0) || (c[x + 1] < 0));
							b[x] = corner ? std::sqrt(2.0f) - 0.5f : 1.5f;
						}
					}
				}
			}
			return field;
		}

		// Smooth only the distance used to expand the backing. Keep the original
		// antialiased coverage for the face, including subpixel details.
		[[nodiscard]]
		Image MakeBacking(const ImageView mask, const double radius)
		{
			const Grid<float> field = OutlineDistances(mask, radius);
			Image result{ mask.size() };
			for (int32 y = 0; y < mask.height(); ++y)
			{
				const float* row = field[y];
				const float* above = field[Max(0, y - 1)];
				const float* below = field[Min(y + 1, mask.height() - 1)];
				for (int32 x = 0; x < mask.width(); ++x)
				{
					const double neighbors = (above[x] + below[x] + row[Max(0, x - 1)] + row[Min(x + 1, mask.width() - 1)]);
					const double distance = (0.5 * row[x] + 0.125 * neighbors);
					const auto a = static_cast<uint8>(255 * Unit(distance + radius + 0.5) + 0.5);
					result[y][x] = Color{ a, a };
				}
			}
			return result;
		}

		// The shadow uses only alpha. Preserve GaussianBlur's two rounding
		// steps for weights and its centre-first, symmetric pair order.
		[[nodiscard]]
		Image ShadowAlpha(const ImageView mask, const int32 radius)
		{
			if (radius == 0)
			{
				return ImageProcessing::WhiteMask(mask);
			}

			const int32 w = mask.width(), h = mask.height();
			const size_t count = (static_cast<size_t>(w) * h);
			// Horizontal results, a padded row and half the kernel share one allocation.
			const auto storage = std::make_unique_for_overwrite<float[]>(count + w + 3 * radius + 1);
			float* const temp = storage.get();
			float* const row = (temp + count + radius);
			float* const weights = (row + w + radius);
			const double sigma = (0.3 * radius + 0.5);
			const double scale = (-0.5 / (sigma * sigma));
			double sum = 1.0;
			weights[0] = 1.0f;
			for (int32 i = 1; i <= radius; ++i)
			{
				const double value = std::exp(scale * i * i);
				weights[i] = static_cast<float>(value);
				sum += (2.0 * value);
			}
			for (int32 i = 0; i <= radius; ++i)
			{
				weights[i] = static_cast<float>(weights[i] / sum);
			}

			// Accumulate across x for both axes so each vector lane can handle
			// a different output pixel without reordering any floating-point sums.
			const auto addPair = [w](float* dst, const float* a, const float* b, float weight) {
				for (int32 x = 0; x < w; ++x)
				{
					dst[x] += ((a[x] + b[x]) * weight);
				}
			};
			std::fill_n(row - radius, radius, 0.0f);
			std::fill_n(row + w, radius, 0.0f);
			const int32 reach = Min(radius, w - 1);
			for (int32 y = 0; y < h; ++y)
			{
				const Color* const src = mask[y];
				float* const dst = (temp + y * w);
				for (int32 x = 0; x < w; ++x)
				{
					row[x] = src[x].a;
					dst[x] = (row[x] * weights[0]);
				}
				for (int32 i = 1; i <= reach; ++i)
				{
					addPair(dst, row - i, row + i, weights[i]);
				}
			}

			Image result{ mask.size() };
			for (int32 y = 0; y < h; ++y)
			{
				const float* const center = (temp + y * w);
				for (int32 x = 0; x < w; ++x)
				{
					row[x] = (center[x] * weights[0]);
				}
				const int32 above = Min(y, radius), below = Min(h - 1 - y, radius);
				const int32 pairs = Min(above, below);
				for (int32 i = 1; i <= pairs; ++i)
				{
					addPair(row, center - i * w, center + i * w, weights[i]);
				}
				// Outside the view the missing half of a pair is transparent.
				const int32 stride = ((above < below) ? w : -w);
				const int32 last = Max(above, below);
				for (int32 i = (pairs + 1); i <= last; ++i)
				{
					const float* const src = (center + i * stride);
					const float weight = weights[i];
					for (int32 x = 0; x < w; ++x)
					{
						row[x] += (src[x] * weight);
					}
				}
				Color* const dst = result[y];
				for (int32 x = 0; x < w; ++x)
				{
					const auto a = static_cast<uint8>(row[x] + 0.5f);
					dst[x] = Color{ a, a };
				}
			}
			return result;
		}

		[[nodiscard]]
		double Ease(const double a, const double b, const double x) noexcept
		{
			const double t = Unit((x - a) / (b - a));
			return (t * t * (3 - 2 * t));
		}

		[[nodiscard]]
		double Peak(const double value, const double center, const double width) noexcept
		{
			const double z = ((value - center) / width);
			return std::exp(-0.5 * z * z);
		}

		// Sample colours from the caller's gradient once. Only the original
		// gradient coordinate supplies opacity, even where a reflection bends.
		struct Lighting
		{
			const PaintOptions& options;
			const double scale;
			const double gloss;
			const double bevel = Unit(options.bevel);
			const double lx = -std::sin(options.lightAngle), ly = std::cos(options.lightAngle);
			const double gx = -std::sin(options.gradientAngle), gy = std::cos(options.gradientAngle);
			const bool metal = (options.surface == PaintSurface::Metal);

			// Blend from smooth to the material, then widen the metal bevel.
			const double relief = ((options.surface == PaintSurface::Smooth) ? 0.0 : Ease(0, 0.35, bevel));
			const double profile = Ease(0.35, 1, bevel);
			const double resinGain = Ease(12, 56, scale);
			const double blur = ((2.3 - 0.9 * profile) / scale);
			const double polish = (1 - 0.60 * (1 - profile) * (1 - Ease(16, 90, scale)));
			const double metalGain = (0.45 + 0.55 * Ease(15, 49, scale));
			const double grainScale = (metal ? Min(1.0, scale / 128) : 1.0);

			const ColorF white{ 1 };
			const ColorF pale = options.gradient(0.4), mid = options.gradient(0.5), dark = options.gradient(0.545);
			const ColorF glintColor = pale.lerp(white, 0.35);
			const ColorF light = options.gradient(0.1), resinDark = (options.gradient(0.94) * 0.7);
			const ColorF resinGlow = light.lerp(white, 0.6), reflection = light.lerp(white, 0.78);
			const ColorF bounce = options.gradient(0.56).lerp(white, 0.50);

			struct Local
			{
				double dot, magnitude, edge, facing, tangent;
			};

			[[nodiscard]]
			Local local(const Slope p) const noexcept
			{
				const double dot = (lx * p.dx + ly * p.dy);
				const double magnitude = std::sqrt(p.dx * p.dx + p.dy * p.dy);
				const double divisor = Max(0.001, magnitude);
				// A straight alpha step gives a peak slope of about 0.374.
				return{ dot, magnitude, Unit(magnitude / 0.374), dot / divisor, (ly * p.dx - lx * p.dy) / divisor };
			}

			[[nodiscard]]
			ColorF smooth(const ColorF color, const Local s) const noexcept
			{
				const double h = Unit(1 - 14 * (s.magnitude * s.magnitude + 0.1184 - 2 * 0.344 * s.dot));
				const double shine = Unit(Max(s.dot, 0.0) * 0.68 + 0.76 * h * h);
				return (color * (1 + Min(s.dot, 0.0) * 0.68)).lerp(white, shine);
			}

			[[nodiscard]]
			ColorF resin(ColorF color, const Local s, const double u, const double v) const noexcept
			{
				const double q = s.edge;
				const double direct = Max(0.0, s.facing), fill = Max(0.0, -s.facing);
				const double edge = Ease(0.7, 1, q);
				color = color.lerp(resinDark, edge * (0.31 - 0.16 * direct) + q * 0.27 * fill);
				color = color.lerp(resinGlow, 0.33 * direct * q);

				// A small, bright highlight faces the light. The opposite side
				// catches a broader, tinted reflection through the resin.
				const double highlight = ((direct == 0) ? 0.0
					: Peak(q, 0.85 - 0.37 * bevel, 0.105 + 1.7 / scale) * direct * direct * (0.42 + 0.54 * resinGain));
				const double reflected = ((fill == 0) ? 0.0
					: Peak(q, 0.87 - 0.29 * bevel, 0.17 + 0.8 / scale) * fill * fill * (0.19 + 0.12 * resinGain));
				color = color.lerp(bounce, reflected);
				const double band = (v + 0.15 * u - 0.16 * u * u);
				color = color.lerp(reflection, 0.17 * (1 - Ease(-0.129 - 1 / scale, -0.113 + 1 / scale, band)) * (1 - edge));
				return color.lerp(white, Unit(highlight));
			}

			[[nodiscard]]
			ColorF metalFace(ColorF color, const Local s) const noexcept
			{
				const double f = profile, q = s.edge, l = s.facing, t = s.tangent;
				const double lip = Ease(0.67 * (1 - f) + 0.04 * f - blur * (1 - f), 0.77 - 0.23 * f + blur * (1 - f), q);
				if (f < 1)
				{
					color = color.lerp(dark * 0.88, 0.55 * Peak(q, 0.52, 0.09 + blur) * polish * (1 - f));
				}

				// Reflect alternating light and dark bands around the bevel.
				// The flat centre does not need the angular reflection profile.
				if (lip > 0)
				{
					const double k = (l + 0.26 * t);
					const double z = (0.52 + (0.29 * k * (1 - f) + (0.31 * l + 0.18 * t) * f)
						+ 0.29 * std::sin(6.8 * k * (1 - f) + 5.2 * q * (0.76 * l + 0.19 * t) * f + 0.3 + 0.4 * f));
					auto rim = (dark * 0.67).lerp(mid * 0.94, Ease(-0.02, 0.53, z)).lerp(pale, Ease(0.54, 0.86, z));
					rim = rim.lerp(white, 0.94 * Peak(z, 0.88 + 0.04 * f, 0.12 + blur));
					color = color.lerp(rim, lip * polish);
				}
				if (f > 0)
				{
					color = color.lerp(pale, Ease(0.78 - 0.2 * blur, 0.98, q) * (0.49 + 0.36 * l) * f);
				}
				const double glint = (Peak(q, 0.695 - 0.345 * f, 0.042 + 0.036 * f + blur) * polish
					* (0.85 * (1 - f) + f * (0.4 + 0.58 * Max(l, 0.0))));
				return color.lerp(glintColor, glint);
			}

			[[nodiscard]]
			ColorF face(const double u, const double v, const Slope p, const double grain) const noexcept
			{
				const double z = (0.5 + gx * u + gy * v);
				const ColorF base = options.gradient(z);
				ColorF color = base;
				if (gloss > 0)
				{
					const Local s = local(p);
					const ColorF common = smooth(base, s);
					ColorF raised = common;
					if (relief > 0)
					{
						if (metal)
						{
							const double f = profile;
							const double pos = (z + 0.055 * f * p.dx + (0.022 + 0.103 * f) * p.dy
								+ (0.046 + 0.144 * f) * u * u - 0.005 - 0.011 * f);
							const ColorF pigment = options.gradient(pos);
							raised = pigment.lerp(metalFace(pigment, s), metalGain);
						}
						else
						{
							raised = resin(base, s, u, v);
						}
					}
					color = base.lerp(common.lerp(raised, relief), gloss);
				}
				if (grain != 0)
				{
					color = color.lerp(ColorF{ (grain > 0 ? 1.0 : 0.0) }, std::abs(grain) * grainScale);
				}
				color.a = base.a;
				return color;
			}

			[[nodiscard]]
			ColorF metalRim(const Slope p) const noexcept
			{
				ColorF color = options.outlineColor;
				const double k = Ease(-0.12, 0.92, (lx * p.dx + ly * p.dy) / 0.374);
				const ColorF tone = (color * 0.76).lerp(color.lerp(mid, 0.87), k);
				color = color.lerp(tone, gloss * relief);
				color.a = options.outlineColor.a;
				return color;
			}
		};

		// Both layers are premultiplied.
		[[nodiscard]]
		ColorF Over(const ColorF front, const ColorF back) noexcept
		{
			const double k = (1.0 - front.a);
			return{ front.r + k * back.r, front.g + k * back.g, front.b + k * back.b, front.a + k * back.a };
		}

		// A vertical gradient needs only one lookup per scanline.
		void PaintRows(const MutableImageView image, const ColorGradient& gradient)
		{
			for (int32 y = 0; y < image.height(); ++y)
			{
				const ColorF tint = gradient(0.5 + ((y + 0.5) / image.height() - 0.5));
				const Color solid = tint.premultiplied().toColor();
				Color* const row = image[y];
				for (int32 x = 0; x < image.width(); ++x)
				{
					const uint8 a = row[x].a;
					if (a == 0)
					{
						row[x] = Color{ 0, 0 };
					}
					else if (a == 255)
					{
						row[x] = solid;
					}
					else
					{
						ColorF color = tint;
						color.a *= (a / 255.0);
						row[x] = color.premultiplied().toColor();
					}
				}
			}
		}

		[[nodiscard]]
		int32 FramesPerVariant(const SpriteSheetLayout& layout, const SheetRange& range) noexcept
		{
			if ((layout.size().x == 0) || (range.first < 0) || (range.variants <= 0))
			{
				return 0;
			}
			const int32 remaining = (layout.columns * layout.rows - range.first);
			const int32 count = range.count.value_or(remaining);
			if ((count <= 0) || (remaining < count) || (count % range.variants != 0))
			{
				return 0;
			}
			return (count / range.variants);
		}

		// Keep the validated placement independent of settings captured by the callback.
		void WriteFrames(const MutableImageView dst, const SpriteSheetLayout layout, const SheetRange range,
			const int32 length, const FunctionRef<void(MutableImageView, const SheetFrame&)> generate)
		{
			int32 cell = range.first;
			for (int32 variant = 0; variant < range.variants; ++variant)
			{
				for (int32 i = 0; i < length; ++i)
				{
					const double phase = (static_cast<double>(i) / length);
					const double progress = ((length == 1) ? 0.0 : (static_cast<double>(i) / (length - 1)));
					generate(dst.subview(layout.region(cell++)), SheetFrame{ variant, i, phase, progress });
				}
			}
		}

		namespace brush
		{
			template <class V>
			[[nodiscard]] inline V Ease(V t) noexcept
			{
				return (t * t * (3.0f - 2.0f * t));
			}

			template <class V>
			[[nodiscard]] inline V Smooth(V t) noexcept
			{
				return Ease(Field::Min(1.0f, Field::Max(0.0f, t)));
			}

			[[nodiscard]] inline bool Below(float x, float y) noexcept { return (x < y); }
			[[nodiscard]] inline float Sine(float x) noexcept { return std::sin(x); }

			[[nodiscard]] inline float Lattice(uint32 q) noexcept
			{
				q ^= (q >> 16);
				q *= 0x7FEB352Du;
				q ^= (q >> 15);
				q *= 0x846CA68Bu;
				q ^= (q >> 16);
				return (static_cast<float>(q) * 0x1p-31f - 1.0f);
			}

		# if SIV3D_PROCEDURAL_IMAGE_AVX2

			using Field::Float8;

			[[nodiscard]] inline bool Below(Float8 x, Float8 y) noexcept
			{
				return (_mm256_movemask_ps(_mm256_cmp_ps(x.value, y.value, _CMP_LT_OQ)) == 0xFF);
			}

			[[nodiscard]] inline Float8 Sine(Float8 angle) noexcept
			{
				// All angles are small. Evaluate the odd series on [-pi/2, pi/2].
				const Float8 k = _mm256_round_ps((angle * 0.318309886f).value, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
				const Float8 x = (angle - k * 3.14159265f), z = (x * x);
				const Float8 s = x * (1 + z * (-1.f/6 + z * (1.f/120 + z * (-1.f/5040 + z * (1.f/362880 - z/39916800.f)))));
				const __m256i sign = _mm256_slli_epi32(_mm256_cvtps_epi32(k.value), 31);
				return _mm256_xor_ps(s.value, _mm256_castsi256_ps(sign));
			}

			[[nodiscard]] inline Float8 Lattice(__m256i q) noexcept
			{
				q = _mm256_xor_si256(q, _mm256_srli_epi32(q, 16));
				q = _mm256_mullo_epi32(q, _mm256_set1_epi32(0x7FEB352Du));
				q = _mm256_xor_si256(q, _mm256_srli_epi32(q, 15));
				q = _mm256_mullo_epi32(q, _mm256_set1_epi32(0x846CA68Bu));
				q = _mm256_xor_si256(q, _mm256_srli_epi32(q, 16));
				const auto centered = _mm256_xor_si256(q, _mm256_set1_epi32(0x80000000u));
				return (Float8{ _mm256_cvtepi32_ps(centered) } * 0x1p-31f);
			}

		# endif

			// Value noise at a fixed abscissa. Keys depend on position, never on which
			// parts of the bundle were in contact with the page in preceding columns.
			struct Slice
			{
				static constexpr uint32 X = 0x9E3779B1u, Y = 0xEBCA6B07u;
				uint32 key;
				float weight;

				Slice(uint32 seed, uint32 layer, float x, uint32 stride = X) noexcept
				{
					const float i = std::floor(x);
					key = (seed + layer * 0x632BE5ABu + static_cast<uint32>(static_cast<int32>(i)) * stride);
					weight = Ease(x - i);
				}

				[[nodiscard]] float point(uint32 k, uint32 stride = X) const noexcept
				{
					const float a = Lattice(k);
					return (a + weight * (Lattice(k + stride) - a));
				}

				[[nodiscard]] float operator ()(float y) const noexcept
				{
					const float i = std::floor(y);
					const uint32 k = (key + static_cast<uint32>(static_cast<int32>(i)) * Y);
					const float a = point(k);
					return (a + Ease(y - i) * (point(k + Y) - a));
				}

			# if SIV3D_PROCEDURAL_IMAGE_AVX2

				[[nodiscard]] Float8 point(__m256i k, uint32 stride = X) const noexcept
				{
					const Float8 a = Lattice(k);
					return (a + weight * (Lattice(_mm256_add_epi32(k, _mm256_set1_epi32(stride))) - a));
				}

				[[nodiscard]] Float8 operator ()(Float8 y) const noexcept
				{
					const Float8 i = _mm256_floor_ps(y.value);
					const auto step = _mm256_set1_epi32(Y);
					const auto k = _mm256_add_epi32(_mm256_set1_epi32(key), _mm256_mullo_epi32(_mm256_cvttps_epi32(i.value), step));
					const Float8 a = point(k);
					return (a + Ease(y - i) * (point(_mm256_add_epi32(k, step)) - a));
				}

			# endif
			};

			// Coarse layers share lattice points across many hairs. Cache only their
			// current column. The fine paper texture is evaluated only where it can show.
			template <class V, int32 Radius, bool Transpose = false>
			struct NoiseLine
			{
				float values[2 * Radius];

				NoiseLine(uint32 seed, uint32 layer, float x) noexcept
				{
					constexpr uint32 dx = (Transpose ? Slice::Y : Slice::X), dy = (Transpose ? Slice::X : Slice::Y);
					const Slice slice{ seed, layer, x, dx };
					static_assert((Radius % Field::Lanes<V>) == 0);
					for (int32 i = -Radius; i < Radius; i += Field::Lanes<V>)
					{
						const uint32 k = (slice.key + static_cast<uint32>(i) * dy);
					# if SIV3D_PROCEDURAL_IMAGE_AVX2
						if constexpr (std::is_same_v<V, Float8>)
						{
							const auto offsets = _mm256_mullo_epi32(_mm256_set1_epi32(dy), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
							Field::Store(values + (Radius + i), slice.point(_mm256_add_epi32(_mm256_set1_epi32(k), offsets), dx));
						}
						else
					# endif
						{
							values[Radius + i] = slice.point(k, dx);
						}
					}
				}

				[[nodiscard]] V operator ()(V y) const noexcept
				{
					const float* center = (values + Radius);
				# if SIV3D_PROCEDURAL_IMAGE_AVX2
					if constexpr (std::is_same_v<V, Float8>)
					{
						const Float8 i = _mm256_floor_ps(y.value);
						const auto idx = _mm256_cvttps_epi32(i.value);
						const Float8 a = _mm256_i32gather_ps(center, idx, 4);
						const Float8 b = _mm256_i32gather_ps(center + 1, idx, 4);
						return (a + Ease(y - i) * (b - a));
					}
					else
				# endif
					{
						const int32 i = static_cast<int32>(std::floor(y));
						return (center[i] + Ease(y - i) * (center[i + 1] - center[i]));
					}
				}
			};

			// Integrate a vertical ribbon instead of sampling pixel centers. A ribbon
			// narrower than one pixel contributes to each pixel it actually overlaps.
			inline void Deposit(float* column, int32 height, float top, float bottom, float alpha) noexcept
			{
				top = Max(0.0f, top);
				bottom = Min(static_cast<float>(height), bottom);
				if (bottom <= top)
				{
					return;
				}
				const int32 first = static_cast<int32>(top), last = static_cast<int32>(bottom);
				if (first == last)
				{
					column[first] += (alpha * (bottom - top));
					return;
				}
				column[first] += (alpha * (first + 1 - top));
				for (int32 y = (first + 1); y < last; ++y)
				{
					column[y] += alpha;
				}
				column[last] += (alpha * (bottom - last));
			}

			template <class V>
			struct Bundle
			{
				uint32 key;
				const NoiseLine<V, 8, true> heel{ key, 25, 1.5f };
				const NoiseLine<V, 32, true> tips{ key, 26, 1.5f };
				const NoiseLine<V, 8> reserve{ key, 14, 1.73f };
				const NoiseLine<V, 24> variation{ key, 15, 1.63f };
			};

			// t follows the gesture. s tracks the bristles and (u, v) stays on the paper.
			// The warped coordinate is bounded by 1.22 + .115 + .032 in magnitude.
			// The noise lines include both lattice neighbors over that entire range.
			template <class V>
			struct Section
			{
				const Bundle<V>& bundle;
				float u, t, dry, taper;
				const uint32 key = bundle.key;
				const float wave = (0.08f * Slice{ key, 3, t * 3.4f }(1) + 0.035f * Slice{ key, 4, t * 5 }(1));
				const float lift = Smooth((t - 0.38f) / 0.62f);

				// Integrate the nominal width 1 - taper * t^2 and normalize by total
				// area. The initial ink reserve bridges the gaps between bristles.
				const float spent = ((t - taper * t * t * t / 3) / (1 - taper / 3));

				const NoiseLine<V, 8> warp{ key, 7, t * 3.2f };
				const NoiseLine<V, 16> tufts{ key, 8, t * 2.6f + 0.18f };
				const NoiseLine<V, 24> locks{ key, 9, t * 2.2f + 1.76f };
				const NoiseLine<V, 80> strands{ key, 10, t * 3.5f + 2.4f };
				const NoiseLine<V, 192> hairs{ key, 11, t * 4.8f };
				const NoiseLine<V, 24> flecks{ key, 12, t * 15 };
				const NoiseLine<V, 8> phase{ key, 13, t * 1.6f }, rim{ key, 17, t * 17 }, fringe{ key, 18, t * 58 };
				const Slice side{ key, 16, u * 348 }, start{ key, 19, u * 379 };
				const Slice paper{ key, 21, u * 387 }, tooth{ key, 22, u * 1019 }, grain{ key, 23, u * 147 };

				[[nodiscard]] V coverage(V s, V v) const noexcept
				{
					const V a = (s + wave * (1 - 0.6f * s * s) + 0.032f * warp(2.1f * s));
					const V m = Field::Max(a, -a), m2 = (a * a);
					V alpha = 1;
					if ((t < 0.2f) || ((t < 0.5f) && (not Below(m, 1.05f))))
					{
						const V m5 = (m2 * m2 * m);
						const V begin = (0.063f + 0.028f * (a + 0.11f) * (a + 0.11f) + 0.048f * a
							+ 0.009f * bundle.heel(2 * a) + 0.0019f * bundle.tips(17 * a) + 0.011f * m5 * m5);
						alpha = Smooth(0.5f + 500 * (t - begin + 0.0016f * start(v * 250)));
						if (Below(alpha, 0.000001f))
						{
							return 0;
						}
					}

					const V loss = (spent + (0.14f * m2 - 0.145f * bundle.reserve(4.2f * a)
						- 0.065f * bundle.variation(13 * a)) * Smooth(spent / 0.52f));
					const V exposed = (dry * Smooth((loss - (0.305f - 0.18f * dry)) * (1 / (0.585f + 0.04f * dry))));
					const V spread = (0.345f * exposed);
					if (Below(1.051f + spread, m))
					{
						return 0;
					}
					// Maximal side perturbation is .345 * exposed + .039.
					// With under .18 exposed, even the driest lock is opaque.
					const bool edge = (not Below(m + spread, 0.949f));
					const bool split = (not Below(exposed, 0.18f));
					if ((not edge) && (not split) && (t <= 0.4f))
					{
						return alpha;
					}

					const V tuft = tufts(4.8f * a + 4.1f), lock = locks(15.6f * a);
					const V strand = strands(56 * a), hair = hairs(138 * a);
					const V group = (0.50f * tuft + 0.33f * lock + 0.17f * strand);
					if (edge)
					{
						const V boundary = (1 - m + exposed * (0.23f * group + 0.07f * hair + 0.045f * strand)
							+ 0.021f * rim(2 * s) + 0.008f * fringe(2 * s) + 0.01f * side(115 * v));
						alpha = (alpha * Smooth(0.5f + boundary * (0.5f / 0.012f)));
					}
					if (0.4f < t)
					{
						const V end = (1 - (0.004f + 0.046f * m2) * taper
							- dry * (0.046f + 0.135f * m2 - 0.146f * group - 0.051f * hair));
						alpha = (alpha * Smooth(0.5f + (end - t) * (0.5f / 0.008f)));
					}
					if (Below(alpha, 0.000001f))
					{
						return 0;
					}
					if (split)
					{
						const V flow = (0.75f + 0.66f * t + 0.44f * m2 + 0.23f * lift
							+ 0.16f * lift * Sine(7.5f * a + 3.5f * t + 2 * phase(1.8f * a)));
						V ink = (1.09f + exposed * (0.63f * tuft + 0.47f * lock + 0.32f * strand + 0.29f * hair
							+ 0.17f * flecks(12 * a) - flow));
						if (Below(ink + 0.53f * exposed, -0.15f))
						{
							return 0;
						}
						if (not Below(0.15f, ink - 0.53f * exposed))
						{
							ink = (ink + 0.53f * exposed * (0.52f * paper(121 * v) + 0.36f * tooth(405 * v) + 0.12f * grain(39 * v)));
						}
						alpha = (alpha * Smooth(0.5f + ink * (0.5f / 0.15f)));
					}
					return alpha;
				}
			};

			template <class V>
			void Render(MutableImageView dst, const BrushOptions& options, int32 nx, int32 count)
			{
				const int32 w = dst.width(), h = dst.height();
				const float width = static_cast<float>(Unit(options.width));
				const float dry = static_cast<float>(Unit(options.dryness)), taper = static_cast<float>(Unit(options.taper));
				const float bend = static_cast<float>(Clamp(options.bend, -1.0, 1.0));
				const uint32 key = (static_cast<uint32>(options.seed) ^ (static_cast<uint32>(options.seed >> 32) * 0x399B14D3u));
				constexpr int32 lanes = Field::Lanes<V>;
				const float step = (2.44f / count);
				float lane[lanes];
				for (int32 k = 0; k < lanes; ++k)
				{
					lane[k] = (k + 0.5f) * step;
				}

				const Bundle<V> bundle{ key };
				// The last slot receives the zero-length end of spans clipped at h.
				Array<float> column(h + 1);
				for (int32 x = 0; x < w; ++x)
				{
					column.fill(0.0f);
					for (int32 j = 0; j < nx; ++j)
					{
						const float u = ((x + (j + 0.5f) / nx) / w);
						const float t = ((u - 0.05f) / 0.90f);
						if ((t <= 0) || (1 <= t))
						{
							continue;
						}
						const Section<V> section{ bundle, u, t, dry, taper };
						const float f = (2 * t - 1);
						const float pressure = (0.78f + 0.22f * Smooth(t / 0.21f) + 0.043f * std::sin(6 * t - 0.36f)
							+ 0.028f * Slice{ key, 1, t * 4 }(0.47f));
						const float radius = (0.257f * width * pressure * (1 + 0.064f * (0.74f - dry)) * (1 - taper * t * t * (0.62f + 0.38f * t)));
						const float center = (0.5f + 0.2f * bend * (2 * f * f - 1)
							+ width * (0.011f * Slice{ key, 2, t * 3.7f }(7.3f) + 0.014f * std::sin(t * 6.283f)));
						const float splay = (0.257f * 0.47f * width * dry * taper * section.lift);
						const auto position = [&](auto s)
						{
							return (center + radius * (s + dry * 0.15f * Sine(9 * t + 2.9f * s)) + splay * s * s * s);
						};
						float y[lanes + 1];
						float previous = position(-1.22f);
						for (int32 i = 0; i < count; i += lanes)
						{
							const V s = ((i * step - 1.22f) + Field::Load<V>(lane));
							const V bottom = position(s + 0.5f * step);
							y[0] = previous;
							Field::Store(y + 1, bottom);
							previous = y[lanes];
							const V v = (0.5f * (Field::Load<V>(y) + bottom));
							const V alpha = section.coverage(s, v);
							if (Below(alpha, 0.000001f))
							{
								continue;
							}
							if (Below(0.999999f, alpha))
							{
								Deposit(column.data(), h, y[0] * h, previous * h, 1);
							}
							else
							{
								float coverage[lanes];
								Field::Store(coverage, alpha);
								for (int32 k = 0; k < lanes; ++k)
								{
									Deposit(column.data(), h, y[k] * h, y[k + 1] * h, coverage[k]);
								}
							}
						}
					}
					for (int32 y = 0; y < h; ++y)
					{
						const uint8 a = static_cast<uint8>(Min(255.0f, column[y] * (255.0f / nx) + 0.5f));
						dst[y][x] = Color{ a, a };
					}
				}
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Brush
	//
	////////////////////////////////////////////////////////////////

	Image Brush(const int32 size, const BrushOptions& options)
	{
		Image result{ size };
		Brush(result, options);
		return result;
	}

	bool Brush(const MutableImageView dst, const BrushOptions& options)
	{
		if (not dst)
		{
			return false;
		}
		if (options.width <= 0.0)
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		// Keep the frequencies fixed. Sample broad pixels and steep paths
		// more densely along x, and integrate across every bristle in y.
		const int32 w = dst.width(), h = dst.height();
		const int32 samples = Clamp(4 * w, 128, 640);
		const int32 nx = Max((samples + w - 1) / w, Min(8, (2 * h + w - 1) / w));
		const int32 count = ((Max(384, 2 * h) + 7) / 8 * 8);
		Field::Dispatch([&]<class V>() { brush::Render<V>(dst, options, nx, count); });
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Paint
	//
	////////////////////////////////////////////////////////////////

	PaintOptions PaintOptions::Sticker()
	{
		return{
			.gradient = {
				{ 0.09, Color{ 255, 181, 58 } }, { 0.32, Color{ 255, 135, 58 } },
				{ 0.57, Color{ 255, 75, 86 } }, { 0.81, Color{ 230, 27, 108 } },
				{ 0.95, Color{ 182, 26, 114 } } },
			.gradientAngle = -0.19,
			.surface = PaintSurface::Resin,
			.outline = 0.035,
			.shadowColor = ColorF{ 0.16, 0.045, 0.25, 0.49 },
			.shadowOffset = Vec2{ 0, 0.031 },
			.shadowBlur = 0.052
		};
	}

	PaintOptions PaintOptions::Gold()
	{
		return{
			.gradient = {
				{ 0.03, Color{ 215, 115, 10 } }, { 0.19, Color{ 255, 188, 37 } },
				{ 0.35, Color{ 255, 240, 129 } }, { 0.40, Color{ 255, 249, 179 } },
				{ 0.50, Color{ 255, 180, 21 } }, { 0.545, Color{ 180, 80, 6 } },
				{ 0.63, Color{ 230, 129, 9 } }, { 0.80, Color{ 255, 217, 56 } },
				{ 0.92, Color{ 255, 244, 139 } }, { 0.99, Color{ 204, 104, 7 } } },
			.gradientAngle = 0.52,
			.surface = PaintSurface::Metal,
			.bevel = 0.35,
			.grain = 0.093,
			.outline = 0.014,
			.outlineColor = Color{ 158, 70, 6 }
		};
	}

	bool Paint(const MutableImageView image, const PaintOptions& options)
	{
		if (not image)
		{
			return false;
		}

		const double gloss = Unit(options.gloss.value_or((options.surface == PaintSurface::Smooth) ? 0.0 : 1.0));
		if ((options.gradientAngle == 0) && (gloss == 0) && (options.outline <= 0)
			&& (options.grain <= 0) && (options.shadowColor.a <= 0))
		{
			PaintRows(image, options.gradient);
			return true;
		}

		const int32 w = image.width(), h = image.height();
		const double scale = Min(w, h);
		const Lighting light{ options, scale, gloss };
		const double outline = (Clamp(options.outline, 0.0, 0.25) * scale);
		const Image backing = (outline > 0.0 ? MakeBacking(image, outline) : Image{});
		const bool litRim = (backing && light.metal && (light.gloss > 0) && (light.relief > 0));
		Slopes slopes{ image, light.gloss };
		const Point offset{
			static_cast<int32>(std::round(Clamp(options.shadowOffset.x, -1.0, 1.0) * scale)),
			static_cast<int32>(std::round(Clamp(options.shadowOffset.y, -1.0, 1.0) * scale)) };

		Image shadow;
		if (options.shadowColor.a > 0.0)
		{
			const auto radius = static_cast<int32>(Clamp(options.shadowBlur, 0.0, 0.5) * scale + 0.5);
			shadow = ShadowAlpha((backing ? ImageView{ backing } : ImageView{ image }), radius);
		}

		DefaultRNG random{ options.seed };
		const double grain = Unit(options.grain);
		for (int32 y = 0; y < h; ++y)
		{
			const double v = ((y + 0.5) / h - 0.5);
			Color* const row = image[y];
			const Color* const edge = (backing ? backing[y] : nullptr);
			const int32 sy = (y - offset.y);
			const Color* const shade = ((shadow && (0 <= sy) && (sy < h)) ? shadow[sy] : nullptr);
			const Slope* const gradient = slopes.line(y, row, (litRim ? edge : nullptr));
			for (int32 x = 0; x < w; ++x)
			{
				// Consume a sample even in the transparent margin to keep the grain in place.
				const double noise = ((grain > 0) ? (random.generateReal() - 0.5) * grain : 0.0);
				Color& pixel = row[x];
				const int32 sx = (x - offset.x);
				const auto shadowAlpha = ((shade && (0 <= sx) && (sx < w)) ? shade[sx].a : 0);
				if ((not pixel.a) && (not (edge && edge[x].a)) && (not shadowAlpha))
				{
					pixel = Color{ 0, 0 };
					continue;
				}

				ColorF output{ 0, 0 };
				if (pixel.a)
				{
					const double u = ((x + 0.5) / w - 0.5);
					ColorF color = light.face(u, v, (gradient ? gradient[x] : Slope{}), noise);
					color.a *= (pixel.a / 255.0);
					output = color.premultiplied();
				}
				if (edge && edge[x].a && (output.a < 1.0))
				{
					ColorF rim = (litRim ? light.metalRim(gradient[x]) : options.outlineColor);
					rim.a *= (edge[x].a / 255.0);
					output = Over(output, rim.premultiplied());
				}
				if (shadowAlpha && (output.a < 1.0))
				{
					ColorF tint = options.shadowColor;
					tint.a *= (shadowAlpha / 255.0);
					output = Over(output, tint.premultiplied());
				}
				pixel = output.toColor();
			}
		}
		return true;
	}

	Image Painted(Image image, const PaintOptions& options)
	{
		Paint(image, options);
		return image;
	}

	////////////////////////////////////////////////////////////////
	//
	//	GenerateSheet
	//
	////////////////////////////////////////////////////////////////

	Image GenerateSheet(const SpriteSheetLayout& layout, const FunctionRef<void(MutableImageView, const SheetFrame&)> generate,
		const SheetRange& range)
	{
		const int32 length = FramesPerVariant(layout, range);
		if (length == 0)
		{
			return{};
		}
		Image atlas{ layout.size(), Color{ 0, 0 } };
		WriteFrames(atlas, layout, range, length, generate);
		return atlas;
	}

	bool GenerateSheet(const MutableImageView dst, const SpriteSheetLayout& layout,
		const FunctionRef<void(MutableImageView, const SheetFrame&)> generate, const SheetRange& range)
	{
		const int32 length = FramesPerVariant(layout, range);
		if ((length == 0) || (dst.size() != layout.size()))
		{
			return false;
		}
		WriteFrames(dst, layout, range, length, generate);
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	WispSheet, ShockwaveSheet, LightningSheet
	//
	////////////////////////////////////////////////////////////////

	Image WispSheet(const SpriteSheetLayout& layout, WispOptions options)
	{
		return Field::MakeSheet(layout, options, Wisp);
	}

	Image ShockwaveSheet(const SpriteSheetLayout& layout, ShockwaveOptions options)
	{
		return Field::MakeSheet(layout, options, Shockwave);
	}

	Image LightningSheet(const SpriteSheetLayout& layout, LightningOptions options)
	{
		return Field::MakeSheet(layout, options, Lightning);
	}

	Image ShardSheet(const SpriteSheetLayout& layout, ShardOptions options)
	{
		return Field::MakeSheet(layout, options, Shard);
	}
}
