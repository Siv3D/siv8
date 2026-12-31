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
# include <cstring>
# include <numbers>
# include <Siv3D/ParticleImageLight.hpp>
# include <Siv3D/Math.hpp>
# include "ParticleFieldSIMD.hpp"

namespace s3d::ParticleImage
{
	namespace
	{
		template <class V>
		struct RGB { V r, g, b; };

		template <class V>
		struct Sample { V r, g, b, a; };

		template <class V>
		struct Phase { V sin, cos; };

		template <class V>
		[[nodiscard]] inline V Square(V x) noexcept { return (x * x); }

		template <class V>
		[[nodiscard]] inline V Saturate(V x) noexcept { return Field::Min(1.0f, Field::Max(0.0f, x)); }

		template <class V>
		[[nodiscard]] inline V Smooth(float a, float b, V x) noexcept
		{
			const V t = Saturate((x - a) * (1.0f / (b - a)));
			return (t * t * (3.0f - 2.0f * t));
		}

		[[nodiscard]] inline float Root(float x) noexcept { return std::sqrt(x); }
		[[nodiscard]] inline float Inverse(float x) noexcept { return (1.0f / x); }
		[[nodiscard]] inline float Exp(float x) noexcept { return std::exp(x); }
		[[nodiscard]] inline float Tanh(float x) noexcept { return std::tanh(x); }
		[[nodiscard]] inline Phase<float> SinCos(float x) noexcept { return { std::sin(x), std::cos(x) }; }

	# if SIV3D_PARTICLE_AVX2

		using Field::Float8;

		[[nodiscard]] inline Float8 Root(Float8 x) noexcept { return _mm256_sqrt_ps(x.value); }

		[[nodiscard]] inline Float8 Inverse(Float8 x) noexcept
		{
			const Float8 a = _mm256_rcp_ps(x.value);
			return (a * (2.0f - x * a));
		}

		// Range reduction for the bounded film functions. Only the Gaussian
		// tails can underflow, well below the precision of a color channel.
		[[nodiscard]] inline Float8 Exp(Float8 x) noexcept
		{
			const Float8 t = Field::Max(-125.0f, x * std::numbers::log2e_v<float>);
			const Float8 k = _mm256_round_ps(t.value, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
			const Float8 r = (t - k) * std::numbers::ln2_v<float>;
			const __m256i exponent = _mm256_add_epi32(_mm256_cvtps_epi32(k.value), _mm256_set1_epi32(127));
			const Float8 scale = _mm256_castsi256_ps(_mm256_slli_epi32(exponent, 23));
			return (scale * (1 + r * (1 + r * (0.5f + r * (1.f/6 + r * (1.f/24 + r * (1.f/120 + r * (1.f/720))))))));
		}

		[[nodiscard]] inline Float8 Tanh(Float8 x) noexcept
		{
			const Float8 e = Exp(2 * x);
			return ((e - 1) * Inverse(e + 1));
		}

		[[nodiscard]] inline Phase<Float8> SinCos(Float8 x) noexcept
		{
			// Reduce to [-pi/2, pi/2]. The small residual corrects float(pi).
			const Float8 t = x * std::numbers::inv_pi_v<float>;
			const Float8 k = _mm256_round_ps(t.value, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
			const Float8 r = (x - k * std::numbers::pi_v<float>) + k * 8.74227766e-8f;
			const Float8 z = Square(r);
			const __m256 sign = _mm256_castsi256_ps(_mm256_slli_epi32(_mm256_cvtps_epi32(k.value), 31));
			const Float8 s = r * (1 + z * (-1.f/6 + z * (1.f/120 + z * (-1.f/5040 + z * (1.f/362880 - z * (1.f/39916800))))));
			const Float8 c = 1 + z * (-0.5f + z * (1.f/24 + z * (-1.f/720 + z * (1.f/40320 + z * (-1.f/3628800 + z * (1.f/479001600))))));
			return { _mm256_xor_ps(s.value, sign), _mm256_xor_ps(c.value, sign) };
		}

	# endif

		constexpr float WaterIndex = 1.333f;

		template <class V>
		[[nodiscard]] V RefractedCosine(V z) noexcept
		{
			return Root(1.0f - (1.0f - Square(z)) * (1.0f / Square(WaterIndex)));
		}

		// Air / water / air, averaged over the two polarizations. The phase
		// reversal at the first interface is included in 4 sin²(phase).
		template <class V>
		struct Film
		{
			V s, p, baseS, baseP;

			Film(V z, V ct) noexcept
				: s{ Square((z - WaterIndex * ct) / (z + WaterIndex * ct)) }
				, p{ Square((WaterIndex * z - ct) / (WaterIndex * z + ct)) }
				, baseS{ Square(1.0f - s) }
				, baseP{ Square(1.0f - p) } {}

			[[nodiscard]] V reflectance(V phase) const noexcept
			{
				const V ds = (s * phase), dp = (p * phase);
				return (0.5f * (ds * Inverse(baseS + ds) + dp * Inverse(baseP + dp)));
			}
		};

		// Row = view cosine, column = thickness times refracted cosine (nm).
		// Each channel occupies a contiguous strip within a row.
		struct Spectrum
		{
			static constexpr int32 Width = 384, Intervals = 80, Stride = (Width * 3);
			static constexpr float MinZ = 0.054f, Origin = 64.0f, Step = 1.5f;
			static constexpr int32 BandCount = 41;

			struct Band { float frequency; RGB<float> weight; };
			std::array<Band, BandCount> bands;
			std::array<float, Stride * (Intervals + 1)> table;

			Spectrum()
			{
				// CIE 1931 approximation by Wyman, Sloan & Shirley (2013),
				// Eq. 4 and Table 1. Normalize linear RGB under equal-energy light.
				Vec3 white{ 0, 0, 0 };
				for (int32 i = 0; i < BandCount; ++i)
				{
					const double nm = (380 + 10 * i);
					const auto bell = [nm](double center, double left, double right)
					{
						return std::exp(-0.5 * Square((nm - center) * ((nm < center) ? left : right)));
					};
					const double x = (0.362 * bell(442, 0.0624, 0.0374) + 1.056 * bell(599.8, 0.0264, 0.0323)
						- 0.065 * bell(501.1, 0.049, 0.0382));
					const double y = (0.821 * bell(568.8, 0.0213, 0.0247) + 0.286 * bell(530.9, 0.0613, 0.0322));
					const double z = (1.217 * bell(437, 0.0845, 0.0278) + 0.681 * bell(459, 0.0385, 0.0725));
					const Vec3 rgb{ 3.2406*x - 1.5372*y - 0.4986*z, -0.9689*x + 1.8758*y + 0.0415*z, 0.0557*x - 0.2040*y + 1.0570*z };
					bands[i] = { float(2 * std::numbers::pi * WaterIndex / nm), { float(rgb.x), float(rgb.y), float(rgb.z) } };
					white += rgb;
				}
				for (auto& band : bands)
				{
					band.weight.r /= float(white.x);
					band.weight.g /= float(white.y);
					band.weight.b /= float(white.z);
				}
				Field::Dispatch([this]<class V>() { build<V>(); });
			}

			template <class V>
			[[nodiscard]] std::array<V, BandCount> phases(V distance) const noexcept
			{
				std::array<V, BandCount> result;
				for (int32 i = 0; i < BandCount; ++i)
				{
					result[i] = (4.0f * Square(SinCos(distance * bands[i].frequency).sin));
				}
				return result;
			}

			template <class V>
			[[nodiscard]] RGB<V> integrate(V z, const std::array<V, BandCount>& phase) const noexcept
			{
				const Film<V> film{ z, RefractedCosine(z) };
				RGB<V> rgb{ 0, 0, 0 };
				for (int32 i = 0; i < BandCount; ++i)
				{
					const V intensity = film.reflectance(phase[i]);
					const auto& w = bands[i].weight;
					rgb.r = (rgb.r + intensity * w.r);
					rgb.g = (rgb.g + intensity * w.g);
					rgb.b = (rgb.b + intensity * w.b);
				}
				return rgb;
			}

			template <class V>
			void build() noexcept
			{
				static_assert((Width % Field::Lanes<V>) == 0);
				for (int32 i = 0; i < Width; i += Field::Lanes<V>)
				{
					// The same phase factors apply at every view angle in a column.
					float distances[Field::Lanes<V>];
					for (int32 d = 0; d < Field::Lanes<V>; ++d)
					{
						distances[d] = (Origin + Step * (i + d));
					}
					const auto phase = phases(Field::Load<V>(distances));
					for (int32 j = 0; j <= Intervals; ++j)
					{
						const V z = (MinZ + (1.0f - MinZ) * j / Intervals);
						const auto rgb = integrate(z, phase);
						float* row = (table.data() + j * Stride + i);
						Field::Store(row, rgb.r);
						Field::Store(row + Width, rgb.g);
						Field::Store(row + 2 * Width, rgb.b);
					}
				}
			}

			template <class V>
			[[nodiscard]] static V interpolate(V a, V b, V c, V d, V u, V v) noexcept
			{
				const V top = (a + (b - a) * u);
				const V bottom = (c + (d - c) * u);
				return (top + (bottom - top) * v);
			}

			// At grazing angles the fringes become too sharp for interpolation.
			[[nodiscard]] RGB<float> lookup(float z, float distance) const noexcept
			{
				const float x = (distance - Origin) * (1.0f / Step);
				if ((z < MinZ) || (x < 0) || (Width - 1 <= x))
				{
					return integrate(z, phases(distance));
				}

				const float y = (z - MinZ) * (Intervals / (1.0f - MinZ));
				const int32 i = static_cast<int32>(x), j = std::min(static_cast<int32>(y), Intervals - 1);
				const auto fetch = [&](const float* row)
				{
					return interpolate(row[0], row[1], row[Stride], row[Stride + 1], (x - i), (y - j));
				};
				const float* row = (table.data() + j * Stride + i);
				return { fetch(row), fetch(row + Width), fetch(row + 2 * Width) };
			}

		# if SIV3D_PARTICLE_AVX2

			[[nodiscard]] RGB<Float8> lookup(Float8 z, Float8 distance) const noexcept
			{
				const Float8 x = (distance - Origin) * (1.0f / Step);
				const __m256 outside = _mm256_or_ps(_mm256_cmp_ps(x.value, _mm256_setzero_ps(), _CMP_LT_OQ),
					_mm256_cmp_ps(x.value, _mm256_set1_ps(Width - 1), _CMP_GE_OQ));
				if (_mm256_movemask_ps(_mm256_or_ps(outside, _mm256_cmp_ps(z.value, _mm256_set1_ps(MinZ), _CMP_LT_OQ))))
				{
					return integrate(z, phases(distance));
				}

				const Float8 y = (z - MinZ) * (Intervals / (1.0f - MinZ));
				const __m256i i = _mm256_cvttps_epi32(x.value);
				const __m256i j = _mm256_min_epi32(_mm256_cvttps_epi32(y.value), _mm256_set1_epi32(Intervals - 1));
				const __m256i index = _mm256_add_epi32(i, _mm256_mullo_epi32(j, _mm256_set1_epi32(Stride)));
				const Float8 u = (x - _mm256_cvtepi32_ps(i)), v = (y - _mm256_cvtepi32_ps(j));
				const auto fetch = [&](const float* row) -> Float8
				{
					return interpolate<Float8>(_mm256_i32gather_ps(row, index, 4), _mm256_i32gather_ps(row + 1, index, 4),
						_mm256_i32gather_ps(row + Stride, index, 4), _mm256_i32gather_ps(row + Stride + 1, index, 4), u, v);
				};
				const float* row = table.data();
				return { fetch(row), fetch(row + Width), fetch(row + 2 * Width) };
			}

		# endif
		};

		template <class V>
		void Twist(V& x, V& y, float cx, float cy, float radius, V spin) noexcept
		{
			const V u = (x - cx), v = (y - cy);
			const auto [s, c] = SinCos(spin * Exp((-1.0f / Square(radius)) * (Square(u) + Square(v))));
			x = (cx + u * c - v * s);
			y = (cy + u * s + v * c);
		}

		// An authored thickness field in nm. Drainage and swirls stay fixed
		// in image space as the reflected light turns. Both sides share folds.
		template <class V>
		[[nodiscard]] RGB<V> FilmColor(const Spectrum& spectrum, V x, V y, V z, V mix) noexcept
		{
			const V drift = (-32.0f * mix) * Exp((-1.0f / 0.132f) * (Square(x - 0.75f) + Square(y + 0.27f)));
			const V flow = (0.32f + 0.68f * mix);
			Twist(x, y, 0.76f, -0.34f, 0.325f, 1.584f + 0.176f * mix);
			Twist(x, y, -0.61f, 0.53f, 0.297f, -5.35f * flow);
			Twist(x, y, -0.77f, -0.31f, 0.23f, 2.05f * flow);

			const V t = (y + 0.18f * x - 0.045f * SinCos(8.0f * x).cos);
			const V folds = flow * (0.088f * Tanh(14.0f * (t - 0.12f)) - 0.17f * t
				+ 0.09f * (Tanh(14.0f * (t + 0.30f)) + Tanh(25.0f * (t - 0.52f))));
			const V ribbons = mix * (21.0f * Exp(-Square((t + 0.255f) * (1.0f / 0.070f)))
				- 19.0f * Exp(-Square((t - 0.18f) * (1.0f / 0.055f))) + 24.0f * Exp(-Square((t - 0.575f) * (1.0f / 0.042f))));
			const V thickness = (428.0f + 2.0f * mix + 182.0f * (y + folds + 0.2f * x) + ribbons + drift);
			const V offset = (24.0f * z * (0.18f - x));
			const V a = (5.0f * x + 3.6f * y), b = (10.0f * y - 7.0f * x);
			const V da = (182.0f * flow * 0.078f), db = (182.0f * flow * 0.036f);
			const V front = (thickness + offset + da * SinCos(a + 1.7f * z).sin + db * SinCos(b - 3.0f * z).cos);
			const V back = (thickness - offset + da * SinCos(a - 1.7f * z).sin + db * SinCos(b + 3.0f * z).cos);
			const V ct = RefractedCosine(z);
			const auto nearFilm = spectrum.lookup(z, ct * front);
			const auto farFilm = spectrum.lookup(z, ct * back);

			// Light from the far side passes through the near film twice.
			const auto combine = [](V f, V g) { return (f + 0.12f * g * Square(1.0f - Saturate(f))); };
			return { combine(nearFilm.r, farFilm.r), combine(nearFilm.g, farFilm.g), combine(nearFilm.b, farFilm.b) };
		}

		template <class V>
		[[nodiscard]] V Panel(V across, V depth) noexcept
		{
			return (Square((across + 0.095f) * (1.0f / 0.51f)) + Square((depth - 0.025f - 0.12f * across) * (1.0f / 0.214f)));
		}

		template <class V>
		[[nodiscard]] V Crescent(V r, V across) noexcept
		{
			return (Square((r - 0.865f) * (1.0f / 0.076f)) + Square((across + 0.02f) * (1.0f / 0.63f)));
		}

		// A reflected area light and two small glints, in reflection space.
		template <class V>
		[[nodiscard]] V Reflection(V along, V across, V depth) noexcept
		{
			const V spot = (Square((across - 0.493f) * (1.0f / 0.091f)) + Square((depth - 0.372f) * (1.0f / 0.169f)));
			const V dot = (Square((across - 0.648f) * (1.0f / 0.041f)) + Square((depth - 0.262f) * (1.0f / 0.067f)));
			return Saturate(Smooth(0.1f, 0.45f, along) * (2.0f - Smooth(0.955f, 1.045f, Panel(across, depth))
				- Smooth(0.915f, 1.045f, spot) + 0.87f * (1.0f - Smooth(0.915f, 1.045f, dot))));
		}

		constexpr double Radius = 0.917;
		constexpr float HalfStep = 0.27950849718747f; // sqrt(5)/8 matches the second moment of the four taps per axis.

		struct Renderer
		{
			const Spectrum& spectrum;
			const int32 size;
			const float sx, sy, margin, small;
			const float iridescence, variation, opacity;
			const Vec3 base;
			const Float2 light;

			Renderer(const Spectrum& table, MutableImageView dst, const BubbleOptions& options)
				: spectrum{ table }
				, size{ std::min(dst.width(), dst.height()) }
				, sx{ 2.0f / (float(Radius) * dst.width()) }
				, sy{ 2.0f / (float(Radius) * dst.height()) }
				, margin{ 0.534f * std::max(sx, sy) }
				, small{ Saturate(32.0f / size - 0.25f) }
				, iridescence{ Saturate(float(options.iridescence)) }
				, variation{ Smooth(0.0f, 0.82f, iridescence) * (1.0f - 0.28f * small) }
				, opacity{ Saturate(float(options.color.a)) }
				, base{ Math::Saturate(options.color.rgb()) }
				, light{ Vec2{ -Math::InvSqrt2, -Math::InvSqrt2 }.rotated(options.angle) } {}

			template <class V>
			[[nodiscard]] Sample<V> shade(V x, V y, V r2, V z) const noexcept
			{
				const V r = Root(r2);
				const V eddy = Exp((-1.0f / 0.215f) * (Square(x + 0.61f) + Square(y - 0.53f)));
				const V mix = variation * (0.47f + 0.2f * eddy) * Smooth(0.30f, 0.70f, r) * (1.0f - Smooth(0.975f, 1.0f, r));
				const auto [red, green, blue] = FilmColor(spectrum, x, y, z, mix);
				const V strength = Saturate(Field::Max(red, Field::Max(green, blue)));
				const V norm = Inverse(Field::Max(0.000001f, strength));
				const V energy = Saturate(0.2126f * red + 0.7152f * green + 0.0722f * blue);
				const V fresnel = (0.54f * energy + 0.46f * strength);

				// Keep the center clear on an unknown background. Widen the
				// colored band and the white outline for small sprites.
				const V u = (x * light.x + y * light.y), v = (x * light.y - y * light.x);
				const V crescent = (1.0f - Smooth(0.77f, 0.79f, Crescent(r, v))) * Smooth(0.12f, 0.45f, -u);
				const V ring = Smooth(0.79f, 0.815f, r + 0.025f * small);
				const V band = Smooth(0.68f, 0.92f, r + 0.025f * small);
				const V edge = Smooth(0.937f, 0.951f, r + 0.035f * small);
				const V stripe = Smooth(0.53f, 0.55f, r2 + 0.35f * y - 0.29f * x);
				const V tint = (ring + (band - ring) * mix * (0.48f + 0.45f * eddy));
				const V alpha = Saturate(0.017f + 0.030f * Smooth(0.03f, 0.13f, fresnel) + 0.10f * stripe
					+ 0.18f * Smooth(0.29f, 0.98f, r) + 0.19f * tint + 0.28f * edge + 0.09f * crescent
					+ mix * (0.04f * eddy + 0.34f * (fresnel - 0.14f) + 0.026f));

				const V key = Reflection(2.0f * z * u, 2.0f * z * v, 1.0f - 2.0f * r2);
				const V side = Square(u) * Inverse(Field::Max(0.00001f, r2));
				const V white = 0.87f * edge * Smooth(0.05f, 0.62f, side) * (1.0f - Smooth(0.975f, 0.993f, r));
				const V shadow = 0.32f * Smooth(0.972f, 0.984f, r);
				const V accent = (Square((r - 0.881f) * 40.0f) + Square((v + 0.34f) * (1.0f / 0.36f)));
				const V rim = (Square((r - 0.935f) * (1.0f / 0.021f)) + Square((u + 0.18f) * (1.0f / 0.26f)));
				const V detail = 0.95f * (1.0f - Smooth(0.90f, 1.0f, accent)) * Smooth(0.32f, 0.55f, u);
				const V glint = 0.68f * (1.0f - Smooth(0.87f, 1.0f, rim)) * Smooth(0.5f, 0.7f, v);

				// Factor the source-over layers into a single gain and white
				// contribution, common to all three premultiplied channels.
				const V bounce = 0.87f * crescent;
				const V under = (1.0f - detail) * (1.0f - glint) * (1.0f - key);
				const V scale = (1.0f - white) * (1.0f - shadow) * under;
				const V coverage = 1.0f - (1.0f - alpha) * (1.0f - bounce) * scale;
				const V gain = (alpha + (0.13f - alpha) * bounce) * scale + 0.5f * shadow * under;
				const V offset = 0.87f * bounce * scale + white * (1.0f - shadow) * under + (1.0f - under);
				const V air = (0.23f - 0.13f * mix);
				const auto channel = [&](V value, float color)
				{
					const V hue = Saturate((value * norm - 0.12f) * 1.15f);
					const V rgb = Saturate((color + (hue - color) * iridescence) * 1.18f);
					return ((rgb + (1.0f - rgb) * air) * gain + offset);
				};
				return { channel(red, float(base.x)), channel(green, float(base.y)), channel(blue, float(base.z)), coverage };
			}

			// Expand the narrow features by the distance to the outermost
			// sample (3 sqrt(2)/8 px, rounded up). Keep a full 4x4 grid there.
			[[nodiscard]] int32 samples(float x, float y) const noexcept
			{
				const float r2 = (x * x + y * y);
				const float m = margin;
				if (Square(1.000001f + m) <= r2)
				{
					return 0;
				}
				if ((size < 24) || (Square(0.973f - m) <= r2))
				{
					return 16;
				}
				const float r = std::sqrt(r2);
				if ((r + m) < 0.445f)
				{
					return ((size < 100) ? 4 : 1);
				}
				if (((size < 48) && (0.60f < r)) || ((size < 116) && ((0.818f < r)
					|| ((Square(x + 0.61f) + Square(y - 0.53f)) < 0.082f))))
				{
					return 16;
				}
				if ((size < 110) && ((std::abs(r2 + 0.35f * y - 0.29f * x - 0.54f) < (0.011f + 1.57f * m))
					|| (std::abs(r - (0.8025f - 0.025f * small)) < (0.013f + m))))
				{
					return 16;
				}

				const float u = (x * light.x + y * light.y), v = (x * light.y - y * light.x);
				if ((0.789f - m) < r)
				{
					if ((std::abs(r - (0.944f - 0.035f * small)) < (m + 0.0071f))
						|| ((0.0f < u) && (std::abs(r - 0.881f) < (m + 0.0251f)) && (std::abs(v + 0.34f) < (0.36f + m)))
						|| ((0.45f < v) && (std::abs(r - 0.935f) < (m + 0.0211f)) && (std::abs(u + 0.18f) < (0.26f + m))))
					{
						return 16;
					}
					if ((u < -0.10f) && (std::abs(r - 0.865f) < (m + 0.068f))
						&& (std::abs(std::sqrt(Crescent(r, v)) - 0.8832f) < (0.007f + 13.3f * m)))
					{
						return 16;
					}
				}

				// Bound the panel and its two glints in reflected coordinates.
				if (((0.453f - m) < r) && (r < (0.793f + m)) && ((0.1f - m) < u))
				{
					const float across = (2.0f * std::sqrt(1.0f - r2) * v), depth = (1.0f - 2.0f * r2);
					if ((std::abs(std::sqrt(Panel(across, depth)) - 1.0f) < (0.025f + 17.4f * m))
						|| ((std::abs(across - 0.493f) < (0.093f + 2.25f * m)) && (std::abs(depth - 0.372f) < (0.174f + 3.3f * m)))
						|| ((std::abs(across - 0.648f) < (0.042f + 2.25f * m)) && (std::abs(depth - 0.262f) < (0.069f + 3.3f * m))))
					{
						return 16;
					}
				}
				return 4;
			}

			[[nodiscard]] Color pixel(int32 x, int32 y, Size dimensions, int32 count) const noexcept
			{
				const int32 axis = ((count == 16) ? 4 : ((count == 4) ? 2 : 1));
				const double step = ((axis == 4) ? 0.25 : (2.0 * HalfStep));
				Sample<float> sum{};
				for (int32 j = 0; j < axis; ++j)
				{
					const double py = (((y + 0.5 + (j - (axis - 1) * 0.5) * step) * 2 / dimensions.y - 1) / Radius);
					for (int32 i = 0; i < axis; ++i)
					{
						const double px = (((x + 0.5 + (i - (axis - 1) * 0.5) * step) * 2 / dimensions.x - 1) / Radius);
						const double r2 = (px * px + py * py);
						if (r2 < 1.0)
						{
							const auto s = shade(float(px), float(py), float(r2), float(std::sqrt(1.0 - r2)));
							sum.r += s.r;
							sum.g += s.g;
							sum.b += s.b;
							sum.a += s.a;
						}
					}
				}
				const float scale = (opacity / count);
				return ColorF{ std::min(sum.r, sum.a) * scale, std::min(sum.g, sum.a) * scale,
					std::min(sum.b, sum.a) * scale, sum.a * scale }.toColor();
			}
		};

		template <class V>
		struct Writer
		{
			const Renderer& renderer;
			MutableImageView dst;

			void write(int32 x, int32 y, float, float, int32 count) const noexcept
			{
				dst[y][x] = renderer.pixel(x, y, dst.size(), count);
			}

			void finish() const noexcept {}
		};

	# if SIV3D_PARTICLE_AVX2

		// An eight-lane packet holds half a 4x4 grid, two 2x2 grids or
		// eight pixel centers. Queue only the latter two across pixels.
		template <>
		struct Writer<Float8>
		{
			struct PointSample { float x, y; Color* dst; };
			const Renderer& renderer;
			MutableImageView dst;
			PointSample centers[8]{}, pairs[2]{};
			int32 centerCount = 0, pairCount = 0;

			static void store(Color* out, __m128 sum, float factor) noexcept
			{
				// Clamp before rounding. Independent accumulations of RGB and
				// alpha can fall on opposite sides of a quantization boundary.
				sum = _mm_min_ps(sum, _mm_shuffle_ps(sum, sum, 0xff));
				const __m128 scaled = _mm_add_ps(_mm_mul_ps(sum, _mm_set1_ps(factor)), _mm_set1_ps(0.5f));
				const __m128i value = _mm_cvttps_epi32(scaled);
				const __m128i packed = _mm_packus_epi16(_mm_packs_epi32(value, value), _mm_setzero_si128());
				const int32 bits = _mm_cvtsi128_si32(packed);
				std::memcpy(out, &bits, sizeof(Color));
			}

			[[nodiscard]] static __m256 sumQuads(Float8 r, Float8 g, Float8 b, Float8 a) noexcept
			{
				return _mm256_hadd_ps(_mm256_hadd_ps(r.value, g.value), _mm256_hadd_ps(b.value, a.value));
			}

			[[nodiscard]] Sample<Float8> clipped(Float8 x, Float8 y, Float8 r2) const noexcept
			{
				const __m256 mask = _mm256_cmp_ps(r2.value, _mm256_set1_ps(1.0f), _CMP_LT_OQ);
				const auto inside = [mask](Float8 value) -> Float8 { return _mm256_and_ps(value.value, mask); };
				r2 = inside(r2);
				const auto s = renderer.shade(inside(x), inside(y), r2, Root(1.0f - r2));
				return { inside(s.r), inside(s.g), inside(s.b), inside(s.a) };
			}

			void fine(int32 x, int32 y, float px, float py) const noexcept
			{
				const Float8 dx = _mm256_setr_ps(-0.375f, -0.125f, 0.125f, 0.375f, -0.375f, -0.125f, 0.125f, 0.375f);
				const Float8 dy = _mm256_setr_ps(-0.375f, -0.375f, -0.375f, -0.375f, -0.125f, -0.125f, -0.125f, -0.125f);
				const Float8 u = (px + dx * renderer.sx);
				const Float8 v0 = (py + dy * renderer.sy), v1 = (py + (dy + 0.5f) * renderer.sy);
				const Float8 r0 = (Square(u) + Square(v0)), r1 = (Square(u) + Square(v1));

				// A rounding error at the silhouette can change coverage by
				// 1/16. Recheck these rare pixels with double coordinates.
				const auto nearEdge = [](Float8 r2)
				{
					const __m256 delta = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), (r2 - 1.0f).value);
					return _mm256_cmp_ps(delta, _mm256_set1_ps(6e-7f), _CMP_LT_OQ);
				};
				if (_mm256_movemask_ps(_mm256_or_ps(nearEdge(r0), nearEdge(r1))))
				{
					dst[y][x] = renderer.pixel(x, y, dst.size(), 16);
					return;
				}

				const auto a = clipped(u, v0, r0), b = clipped(u, v1, r1);
				const __m256 sum = sumQuads(a.r + b.r, a.g + b.g, a.b + b.b, a.a + b.a);
				const __m128 total = _mm_add_ps(_mm256_castps256_ps128(sum), _mm256_extractf128_ps(sum, 1));
				store(&dst[y][x], total, renderer.opacity * (255.0f / 16));
			}

			void writePair() const noexcept
			{
				constexpr float h = HalfStep;
				const Float8 px = _mm256_set_m128(_mm_set1_ps(pairs[1].x), _mm_set1_ps(pairs[0].x));
				const Float8 py = _mm256_set_m128(_mm_set1_ps(pairs[1].y), _mm_set1_ps(pairs[0].y));
				const Float8 x = px + Float8{ _mm256_setr_ps(-h, h, -h, h, -h, h, -h, h) } * renderer.sx;
				const Float8 y = py + Float8{ _mm256_setr_ps(-h, -h, h, h, -h, -h, h, h) } * renderer.sy;
				const Float8 r2 = (Square(x) + Square(y));
				const auto s = renderer.shade(x, y, r2, Root(1.0f - r2));
				const __m256 sum = sumQuads(s.r, s.g, s.b, s.a);
				const float factor = (renderer.opacity * (255.0f / 4));
				store(pairs[0].dst, _mm256_castps256_ps128(sum), factor);
				store(pairs[1].dst, _mm256_extractf128_ps(sum, 1), factor);
			}

			void writeCenters() const noexcept
			{
				const auto* p = centers;
				const Float8 x = _mm256_setr_ps(p[0].x, p[1].x, p[2].x, p[3].x, p[4].x, p[5].x, p[6].x, p[7].x);
				const Float8 y = _mm256_setr_ps(p[0].y, p[1].y, p[2].y, p[3].y, p[4].y, p[5].y, p[6].y, p[7].y);
				const Float8 r2 = (Square(x) + Square(y));
				const auto s = renderer.shade(x, y, r2, Root(1.0f - r2));
				const __m256 a = _mm256_unpacklo_ps(s.r.value, s.g.value), b = _mm256_unpackhi_ps(s.r.value, s.g.value);
				const __m256 c = _mm256_unpacklo_ps(s.b.value, s.a.value), d = _mm256_unpackhi_ps(s.b.value, s.a.value);
				const auto writeTwo = [&](int32 i, __m256 rgba)
				{
					store(p[i].dst, _mm256_castps256_ps128(rgba), renderer.opacity * 255.0f);
					store(p[i + 4].dst, _mm256_extractf128_ps(rgba, 1), renderer.opacity * 255.0f);
				};
				writeTwo(0, _mm256_shuffle_ps(a, c, 0x44));
				writeTwo(1, _mm256_shuffle_ps(a, c, 0xee));
				writeTwo(2, _mm256_shuffle_ps(b, d, 0x44));
				writeTwo(3, _mm256_shuffle_ps(b, d, 0xee));
			}

			void write(int32 x, int32 y, float px, float py, int32 count) noexcept
			{
				if (count == 16)
				{
					fine(x, y, px, py);
				}
				else if (count == 4)
				{
					pairs[pairCount++] = { px, py, &dst[y][x] };
					if (pairCount == 2)
					{
						writePair();
						pairCount = 0;
					}
				}
				else
				{
					centers[centerCount++] = { px, py, &dst[y][x] };
					if (centerCount == 8)
					{
						writeCenters();
						centerCount = 0;
					}
				}
			}

			void finish() noexcept
			{
				if (pairCount)
				{
					pairs[1] = pairs[0];
					writePair();
				}
				if (centerCount)
				{
					std::fill(centers + centerCount, centers + 8, centers[0]);
					writeCenters();
				}
			}
		};

	# endif

		template <class V>
		void Render(MutableImageView dst, const Renderer& renderer)
		{
			Writer<V> writer{ renderer, dst };
			for (int32 y = 0; y < dst.height(); ++y)
			{
				const float py = (y + 0.5f - dst.height() * 0.5f) * renderer.sy;
				for (int32 x = 0; x < dst.width(); ++x)
				{
					const float px = (x + 0.5f - dst.width() * 0.5f) * renderer.sx;
					if (const int32 count = renderer.samples(px, py))
					{
						writer.write(x, y, px, py, count);
					}
					else
					{
						dst[y][x] = Color{ 0, 0 };
					}
				}
			}
			writer.finish();
		}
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
		if (options.color.a <= 0.0)
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		static const Spectrum spectrum;
		const Renderer renderer{ spectrum, dst, options };
		Field::Dispatch([&]<class V>() { Render<V>(dst, renderer); });
		return true;
	}
}
