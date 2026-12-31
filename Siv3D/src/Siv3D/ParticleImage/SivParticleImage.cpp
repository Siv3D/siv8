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

# include <cmath>
# include <type_traits>
# include <Siv3D/ParticleImage.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/Utility.hpp>
# include "ParticleField.hpp"
# include "ParticleFieldSIMD.hpp"

namespace s3d::ParticleImage
{
	namespace
	{
		[[nodiscard]]
		constexpr double Unit(const double x) noexcept
		{
			return Clamp(x, 0.0, 1.0);
		}

		// Smooth only the distance used to expand the backing. Keep the original
		// antialiased coverage for the face, including subpixel details.
		[[nodiscard]]
		Image MakeBacking(const ImageView mask, const double radius)
		{
			const Grid<float> field = ImageProcessing::SignedDistanceField(mask);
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

		// Sample the slope of a rounded surface under a soft light from the
		// upper left. Highlights follow the shape, including interior cutouts.
		[[nodiscard]]
		ColorF Gloss(const ColorF color, const Image& surface, const int32 x, const int32 y,
			const int32 step, const double strength) noexcept
		{
			const auto alpha = [&](const int32 u, const int32 v)
			{
				return (((0 <= u) && (u < surface.width()) && (0 <= v) && (v < surface.height()))
					? (surface[v][u].a / 255.0) : 0.0);
			};
			const double dx = (alpha(x + step, y) - alpha(x - step, y));
			const double dy = (alpha(x, y + step) - alpha(x, y - step));
			const double light = (0.6 * dx + 0.8 * dy);
			const double specular = Unit(1.0 - 14.0 * ((dx - 0.20) * (dx - 0.20) + (dy - 0.28) * (dy - 0.28)));
			const double white = (strength * Unit(Max(light, 0.0) * 0.68 + specular * specular * 0.76));
			return (color * (1.0 + Min(light, 0.0) * strength * 0.68)).lerp(ColorF{ 1, color.a }, white);
		}

		// Both layers are premultiplied.
		[[nodiscard]]
		ColorF Over(const ColorF front, const ColorF back) noexcept
		{
			const double k = (1.0 - front.a);
			return{ front.r + k * back.r, front.g + k * back.g, front.b + k * back.b, front.a + k * back.a };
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

		# if SIV3D_PARTICLE_AVX2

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

			# if SIV3D_PARTICLE_AVX2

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
					# if SIV3D_PARTICLE_AVX2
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
				# if SIV3D_PARTICLE_AVX2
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
			.gradient = { { 0.14, Color{ 255, 243, 132 } }, { 0.52, Color{ 255, 147, 88 } }, { 0.90, Color{ 243, 56, 126 } } },
			.gloss = 0.95,
			.outline = 0.026,
			.shadowColor = ColorF{ 0.28, 0.08, 0.31, 0.50 },
			.shadowOffset = Vec2{ 0, 0.028 },
			.shadowBlur = 0.058
		};
	}

	PaintOptions PaintOptions::Gold()
	{
		return{
			.gradient = {
				{ 0.10, Color{ 255, 219, 95 } }, { 0.35, Color{ 255, 250, 202 } },
				{ 0.46, Color{ 255, 202, 64 } }, { 0.49, Color{ 165, 78, 16 } },
				{ 0.63, Color{ 242, 166, 45 } }, { 0.80, Color{ 255, 246, 149 } },
				{ 0.96, Color{ 199, 96, 24 } } },
			.angle = 0.42,
			.gloss = 0.85,
			.grain = 0.14,
			.outline = 0.014,
			.outlineColor = ColorF{ 0.68, 0.34, 0.05 }
		};
	}

	bool Paint(const MutableImageView image, const PaintOptions& options)
	{
		if (not image)
		{
			return false;
		}

		const int32 w = image.width(), h = image.height();
		const double scale = Min(w, h);
		const double outline = (Clamp(options.outline, 0.0, 0.25) * scale);
		const double gloss = Unit(options.gloss), grain = Unit(options.grain);
		const int32 step = Max(1, static_cast<int32>(scale * 0.018 + 0.5));
		const Point offset{
			static_cast<int32>(std::round(Clamp(options.shadowOffset.x, -1.0, 1.0) * scale)),
			static_cast<int32>(std::round(Clamp(options.shadowOffset.y, -1.0, 1.0) * scale)) };

		const Image backing = (outline > 0.0 ? MakeBacking(image, outline) : Image{});
		const Image surface = (gloss > 0.0 ? ImageProcessing::GaussianBlur(image, step * 6) : Image{});
		Image shadow;
		if (options.shadowColor.a > 0.0)
		{
			const auto radius = static_cast<int32>(Clamp(options.shadowBlur, 0.0, 0.5) * scale + 0.5);
			shadow = ImageProcessing::GaussianBlur((backing ? ImageView{ backing } : ImageView{ image }), radius);
		}

		DefaultRNG random{ options.seed };
		const double dx = (-std::sin(options.angle) / w), dy = (std::cos(options.angle) / h);
		for (int32 y = 0; y < h; ++y)
		{
			const double base = (0.5 + (y + 0.5 - 0.5 * h) * dy);
			const ColorF rowColor = options.gradient(base);
			for (int32 x = 0; x < w; ++x)
			{
				Color& pixel = image[y][x];
				ColorF output{ 0, 0 };
				const double shade = ((grain > 0) ? (random.generateReal() - 0.5) * grain : 0.0);
				if (pixel.a)
				{
					ColorF color = (dx == 0.0 ? rowColor : options.gradient(base + (x + 0.5 - 0.5 * w) * dx));
					if (surface)
					{
						color = Gloss(color, surface, x, y, step, gloss);
					}
					if (grain > 0)
					{
						color = color.lerp(ColorF{ (shade > 0 ? 1.0 : 0.0), color.a }, std::abs(shade));
					}
					color.a *= (pixel.a / 255.0);
					output = color.premultiplied();
				}
				if (backing && (output.a < 1.0))
				{
					ColorF rim = options.outlineColor;
					rim.a *= (backing[y][x].a / 255.0);
					output = Over(output, rim.premultiplied());
				}
				if (shadow && (output.a < 1.0))
				{
					const Point p{ x - offset.x, y - offset.y };
					if ((0 <= p.x) && (p.x < w) && (0 <= p.y) && (p.y < h))
					{
						ColorF tint = options.shadowColor;
						tint.a *= (shadow[p].a / 255.0);
						output = Over(output, tint.premultiplied());
					}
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
}
