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
# include <memory>
# include <numbers>
# include <type_traits>
# include <utility>
# include <vector>
# include <Siv3D/ProceduralImage.hpp>
# include <Siv3D/Vector3D.hpp>
# include "ProceduralField.hpp"
# include "ProceduralFieldSIMD.hpp"

namespace s3d::ProceduralImage::inline v1
{
	namespace
	{
		using Field::Resolution;
		using Field::Steps;
		using Field::Load;
		using Field::Store;

		constexpr int32 Area = (Resolution * Resolution);
		constexpr int32 Ring = 16;
		constexpr int32 Stride = (Resolution * Steps);
		constexpr float Tau = (2.0f * std::numbers::pi_v<float>);
		constexpr float Step = (float(Resolution) / Steps);

		// Both source rows of the bilinear filter must be below the current row.
		// This lets us solve the loop from the base upwards, without a warm-up.
		static_assert((1 < 0.5f * Step) && (2.75f * Step < Ring - 1));

		using Line = std::array<float, Resolution>;
		using Plane = std::vector<float>;

		template <class V, class T>
		[[nodiscard]] inline V Mix(V a, V b, T t) noexcept
		{
			return (a + (b - a) * t);
		}

		template <class V>
		[[nodiscard]] inline V Smooth(float a, float b, V x) noexcept
		{
			const V u = Field::Min(1.0f, Field::Max(0.0f, (x - a) / (b - a)));
			return (u * u * (3.0f - 2.0f * u));
		}

		[[nodiscard]] inline float Height(int32 y) noexcept
		{
			return (((y + 0.5f) / Resolution - 0.04f) / 0.93f);
		}

		// During the solve we sample the 16-row history with zero exterior.
		// For subframe interpolation we sample a whole plane with clamped edges.
		template <class V, bool History>
		struct Lookup
		{
			int32 lower, upper;
			float dx, dy;
			bool valid;

			Lookup(float x, float y) noexcept
			{
				if constexpr (History)
				{
					valid = ((0 <= x) && (x < Resolution - 1) && (0 <= y));
					if (not valid)
					{
						return;
					}
				}
				else
				{
					x = std::clamp(x, 0.0f, Resolution - 1.001f);
					y = std::clamp(y, 0.0f, Resolution - 1.001f);
				}
				const int32 i = static_cast<int32>(x), j = static_cast<int32>(y);
				dx = (x - i);
				dy = (y - j);
				lower = (i + (History ? ((j % Ring) * Stride) : (j * Resolution)));
				upper = (i + (History ? (((j + 1) % Ring) * Stride) : ((j + 1) * Resolution)));
			}

			[[nodiscard]] float operator ()(const float* src) const noexcept
			{
				if (History && (not valid))
				{
					return 0.0f;
				}
				return Mix(Mix(src[lower], src[lower + 1], dx), Mix(src[upper], src[upper + 1], dx), dy);
			}
		};

	# if SIV3D_PROCEDURAL_IMAGE_AVX2

		template <bool History>
		struct Lookup<Field::Float8, History>
		{
			using V = Field::Float8;
			__m256i lower, upper;
			__m256 valid;
			V dx, dy;

			Lookup(V x, V y) noexcept
			{
				if constexpr (History)
				{
					valid = _mm256_and_ps(_mm256_cmp_ps(Field::Min(x, y).value, _mm256_setzero_ps(), _CMP_GE_OQ),
						_mm256_cmp_ps(x.value, _mm256_set1_ps(Resolution - 1.0f), _CMP_LT_OQ));
					x = _mm256_and_ps(x.value, valid);
					y = _mm256_and_ps(y.value, valid);
				}
				else
				{
					x = Field::Min(Resolution - 1.001f, Field::Max(0.0f, x));
					y = Field::Min(Resolution - 1.001f, Field::Max(0.0f, y));
				}
				const __m256i i = _mm256_cvttps_epi32(x.value), j = _mm256_cvttps_epi32(y.value);
				dx = (x - V{ _mm256_cvtepi32_ps(i) });
				dy = (y - V{ _mm256_cvtepi32_ps(j) });
				if constexpr (History)
				{
					const __m256i mask = _mm256_set1_epi32(Ring - 1), stride = _mm256_set1_epi32(Stride);
					lower = _mm256_add_epi32(i, _mm256_mullo_epi32(_mm256_and_si256(j, mask), stride));
					const __m256i next = _mm256_add_epi32(j, _mm256_set1_epi32(1));
					upper = _mm256_add_epi32(i, _mm256_mullo_epi32(_mm256_and_si256(next, mask), stride));
				}
				else
				{
					lower = _mm256_add_epi32(i, _mm256_mullo_epi32(j, _mm256_set1_epi32(Resolution)));
					upper = _mm256_add_epi32(lower, _mm256_set1_epi32(Resolution));
				}
			}

			[[nodiscard]] V operator ()(const float* src) const noexcept
			{
				const V l = _mm256_i32gather_ps(src, lower, 4), r = _mm256_i32gather_ps(src + 1, lower, 4);
				const V u = _mm256_i32gather_ps(src, upper, 4), v = _mm256_i32gather_ps(src + 1, upper, 4);
				const V sample = Mix(Mix(l, r, dx), Mix(u, v, dx), dy);
				if constexpr (History)
				{
					return _mm256_and_ps(sample.value, valid);
				}
				else
				{
					return sample;
				}
			}
		};

	# endif

		// A stream function made of vertically periodic modes gives the two
		// components of a curl field that can travel upwards for a whole cycle.
		struct Flow
		{
			Plane curlX = Plane(Area), curlY = Plane(Area);
			Line index, position, radius, rise, cooling;
			std::array<float, Steps> gust{};
			float strength;

			Flow(std::mt19937& rng, float turbulence)
				: strength{ turbulence / 0.65f }
			{
				for (int32 i = 0; i < Resolution; ++i)
				{
					index[i] = static_cast<float>(i);
					position[i] = ((i + 0.5f) / Resolution - 0.5f);
					radius[i] = (position[i] / (0.55f * 0.43f));
					rise[i] = (1.71f - 0.54f * std::min(1.0f, std::abs(radius[i])));
					cooling[i] = (0.28f * std::abs(radius[i]));
				}
				if (strength == 0)
				{
					return;
				}

				const auto random = [&]() { return (static_cast<float>(rng() >> 8) / 16777216.0f); };
				for (int32 k = 0; k < 54; ++k)
				{
					const float octave = std::exp2(k / 13.0f);
					const float angle = (Tau * random());
					const float fx = ((4.25f + 2.2f * random()) * octave * std::cos(angle));
					const float fy = std::round((2.55f + random()) * octave * std::sin(angle));
					const float phase = (Tau * random());
					const float frequency = std::sqrt(fx * fx + fy * fy);
					if (frequency < 1.0f)
					{
						continue;
					}
					const float power = (0.286f / std::pow(octave, 0.71f));
					Line sine, cosine;
					for (int32 i = 0; i < Resolution; ++i)
					{
						const float a = (phase + Tau * (fx * i) / Resolution);
						sine[i] = std::sin(a);
						cosine[i] = std::cos(a);
					}
					for (int32 j = 0; j < Resolution; ++j)
					{
						const float a = (Tau * (fy * j) / Resolution);
						const float s = std::sin(a), c = std::cos(a);
						for (int32 i = 0; i < Resolution; ++i)
						{
							const float f = (power * (sine[i] * c + cosine[i] * s) / frequency);
							curlX[j * Resolution + i] += (f * fy);
							curlY[j * Resolution + i] -= (f * fx);
						}
					}
				}

				for (int32 t = 0; t < Steps; ++t)
				{
					const float a = (Tau * t / Steps);
					gust[t] = (0.33f * std::sin(a + 0.18f) + 0.21f * std::sin(3 * a + 1.0f) + 0.12f * std::sin(5 * a - 1.0f));
				}
			}

			struct Row
			{
				int32 lower, upper;
				float shift, wind, convergence, sway, lift, pulse;
			};

			[[nodiscard]] Row row(int32 y, int32 t) const noexcept
			{
				const float h = Height(y);
				const float lift = Smooth(0.015f, 0.345f, h);
				const float pulse = std::cos(Tau * (3.14f * h - 4.0f * t / Steps) + 0.4f);
				const float wind = (gust[t] * lift + 0.38f * std::sin(Tau * (2.21f * h - 3.0f * t / Steps) + 0.3f) * lift);
				const float p = (y - float(t) * Resolution / Steps + Resolution);
				const int32 j = static_cast<int32>(p);
				return { (j % Resolution) * Resolution, ((j + 1) % Resolution) * Resolution, p - j, wind,
					-(1.33f + lift * 1.32f * pulse * strength), 0.31f + 0.47f * lift, 0.51f + 0.76f * lift, 0.43f * pulse * lift };
			}

			template <class V>
			void displacement(const Row& line, int32 x, V& dx, V& dy, V& cx) const noexcept
			{
				const int32 a = (line.lower + x), b = (line.upper + x);
				cx = Mix(Load<V>(&curlX[a]), Load<V>(&curlX[b]), line.shift);
				const V cy = Mix(Load<V>(&curlY[a]), Load<V>(&curlY[b]), line.shift);
				const V vx = (line.convergence * Load<V>(&position[x]) + strength * (line.wind + line.sway * cx));
				const V vy = (Load<V>(&rise[x]) + strength * (line.lift * cy + line.pulse));
				dx = (vx * Step);
				dy = (Field::Min(2.75f, Field::Max(0.5f, vy)) * Step);
			}
		};

		// Keep fuel and ignition at the base separate from the transported heat.
		struct Burner
		{
			Plane heat = Plane(Stride), fuel = Plane(Stride);

			Burner(const Flow& flow, std::mt19937& rng)
			{
				const float strength = flow.strength;
				const int32 count = ((strength == 0.0f) ? 1 : Steps);
				for (int32 t = 0; t < count; ++t)
				{
					const float a = (Tau * t / Steps);
					for (int32 i = 0; i < Resolution; ++i)
					{
						const float x = flow.radius[i];
						const float r = (x + 0.16f * strength * std::sin(3 * a));
						heat[t * Resolution + i] = (0.463f - 0.33f * x * x + 0.216f * std::exp(-11.0f * (r * r))
							+ 0.188f * strength * std::sin(5 * a + 3 * x + 1.25f) + 0.122f * strength * std::sin(3 * a - 6 * x)
							+ 0.146f * (1.0f - strength));
					}
				}

				// Each fuel patch occupies a bounded interval of the periodic time axis.
				const auto random = [&]() { return (static_cast<float>(rng() >> 8) / 16777216.0f); };
				for (int32 k = 0; k < 32; ++k)
				{
					const float position = ((random() - 0.5f) * 1.84f);
					const float center = ((k + random()) / 32);
					const float width = (0.21f + 0.38f * random());
					const float duration = (0.029f + 0.042f * random());
					const float amount = (0.45f + 0.55f * random());
					for (int32 t = 0; t < count; ++t)
					{
						const float v = (std::remainder(float(t) / Steps - center, 1.0f) / duration);
						if (1.0f <= std::abs(v))
						{
							continue;
						}
						for (int32 i = 0; i < Resolution; ++i)
						{
							const float u = ((flow.radius[i] - position) / width);
							const float w = std::max(0.0f, 1.0f - u * u - v * v);
							heat[t * Resolution + i] += (strength * amount * (w * w));
						}
					}
				}

				for (int32 p = 0; p < (count * Resolution); ++p)
				{
					fuel[p] = Smooth(0.66f, 1.27f, heat[p]);
					heat[p] = (0.232f + 0.882f * std::tanh(heat[p] * 1.25f));
				}
			}
		};

		struct Heat
		{
			Flow flow;
			const int32 count;
			std::unique_ptr<float[]> values;

			Heat(const FlameOptions& options, bool single)
				: Heat{ options, single, Field::MakeRNG(options.seed) } {}

			Heat(const FlameOptions& options, bool single, std::mt19937 rng)
				: flow{ rng, static_cast<float>(std::clamp(options.turbulence, 0.0, 1.0)) }
				, count{ (flow.strength == 0.0f) ? 1 : (single ? 4 : Steps) }
				, values{ std::make_unique_for_overwrite<float[]>(count * Area) }
			{
				const Burner burner{ flow, rng };
				const Field::Time time{ options.phase };
				Field::Dispatch([&]<class V>() { solve<V>(burner, time); });
			}

			[[nodiscard]] const float* frame(Field::Time time, int32 offset) const noexcept
			{
				const int32 index = ((count == Steps) ? time.at(offset) : ((count == 1) ? 0 : (offset + 1)));
				return (values.get() + index * Area);
			}

			template <class V>
			void solve(const Burner& burner, Field::Time time)
			{
				Plane fuel(Ring * Stride), heat(Ring * Stride);
				for (int32 y = 0; y < Resolution; ++y)
				{
					const float h = Height(y);
					const float v = ((h - 0.258f) * ((h < 0.258f) ? 4.79f : 13.3f));
					const float cooling = (1.08f + 1.61f * std::max(0.0f, h) + 2.74f * (h * h) + 1.77f * Smooth(0.70f, 0.97f, h));

					// To reach the four target frames from here, no path can take
					// more steps than the number of rows remaining above this one.
					const int32 times = ((count == 4) ? std::min(Steps, Resolution - y + 3) : count);
					for (int32 k = 0; k < times; ++k)
					{
						const int32 t = ((count == 4) ? time.at(2 - k) : k);
						const int32 prev = ((count == 1) ? 0 : (((t + Steps - 1) % Steps) * Resolution));
						const int32 dst = ((y % Ring) * Stride + t * Resolution);
						const Flow::Row line = flow.row(y, t);
						for (int32 x = 0; x < Resolution; x += Field::Lanes<V>)
						{
							V dx, dy, curl;
							flow.displacement(line, x, dx, dy, curl);
							const Lookup<V, true> sample{ Load<V>(&flow.index[x]) - dx, float(y) - dy };
							V gas = sample(fuel.data() + prev);
							const V burn = (gas * (4.65f / Steps));
							gas = (gas - burn);
							const V loss = ((cooling + Load<V>(&flow.cooling[x])) / float(Steps));
							V temp = Field::Max(0.0f, sample(heat.data() + prev) + 0.53f * burn - loss);
							if ((0.0f < h) && (h < 0.34f))
							{
								const V u = (Load<V>(&flow.radius[x]) * 0.818f - flow.strength * (0.036f * curl + 0.05f * flow.gust[t]));
								const V envelope = Smooth(1.18f, -0.045f, u * u + v * v);
								const int32 p = (t * Resolution + x);
								temp = Field::Max(temp, Load<V>(&burner.heat[p]) * envelope);
								gas = Field::Max(gas, Load<V>(&burner.fuel[p]) * envelope);
							}
							Store(&heat[dst + x], temp);
							Store(&fuel[dst + x], gas);
						}
					}

					for (int32 i = 0; i < count; ++i)
					{
						const int32 t = ((count == 4) ? time.at(i - 1) : i);
						const float* row = heat.data() + (y % Ring) * Stride + t * Resolution;
						std::copy_n(row, Resolution, values.get() + i * Area + y * Resolution);
					}
				}
			}
		};

		// The two displacement fields can double as the blur buffers after
		// interpolation. All three planes are reused on subsequent calls.
		struct FlamePainter
		{
			Plane horizontal = Plane(Area), vertical = Plane(Area), middle = Plane(Area);
			std::vector<Float4> pixels = std::vector<Float4>(Area);
			Field::Resampler resampler;

			template <class V>
			const float* interpolate(const Heat& heat, Field::Time time)
			{
				const float* a = heat.frame(time, 0);
				const float t = time.fraction;
				if ((t == 0.0f) || (heat.count == 1))
				{
					return a;
				}

				const Flow& flow = heat.flow;
				for (int32 y = 0; y < Resolution; ++y)
				{
					const auto line = flow.row(y, time.at(1));
					for (int32 x = 0; x < Resolution; x += Field::Lanes<V>)
					{
						V dx, dy, curl;
						flow.displacement(line, x, dx, dy, curl);
						Store(&horizontal[y * Resolution + x], dx);
						Store(&vertical[y * Resolution + x], dy);
					}
				}

				const float* b = heat.frame(time, 1);
				const float* before = heat.frame(time, -1);
				const float* after = heat.frame(time, 2);
				const float w0 = (-0.5f * t * (1 - t) * (1 - t));
				const float w1 = (1.0f + t * t * (-2.5f + 1.5f * t));
				const float w2 = (t * (0.5f + t * (2.0f - 1.5f * t)));
				const float w3 = (-0.5f * t * t * (1 - t));
				for (int32 y = 0; y < Resolution; ++y)
				{
					// Near the burner and at the top, blend back to a temporal
					// cubic because the heat there appears or vanishes in place.
					const float advect = (Smooth(0.16f, 0.34f, Height(y)) * Smooth(1.0f, 0.94f, float(y) / Resolution));
					for (int32 x = 0; x < Resolution; x += Field::Lanes<V>)
					{
						const int32 p = (y * Resolution + x);
						const V i = Load<V>(&flow.index[x]), j = float(y);
						const Lookup<V, false> end{ i + (1 - t) * Load<V>(&horizontal[p]), j + (1 - t) * Load<V>(&vertical[p]) };
						const V dx = end(horizontal.data()), dy = end(vertical.data());
						const V source = Lookup<V, false>{ i - t * dx, j - t * dy }(a);
						const V target = Lookup<V, false>{ i + (1 - t) * dx, j + (1 - t) * dy }(b);
						V value = Mix(source, target, t);
						if (advect < 1.0f)
						{
							const V cubic = ((w0 * Load<V>(before + p) + w1 * Load<V>(a + p))
								+ (w2 * Load<V>(b + p) + w3 * Load<V>(after + p)));
							value = Mix(Field::Max(0.0f, cubic), value, advect);
						}
						Store(&middle[p], value);
					}
				}
				return middle.data();
			}

			// Two separable nine-tap box passes simplify the silhouette as
			// stylization rises. The exterior of the field has zero heat.
			template <class V>
			void blur(const float* src)
			{
				for (int32 y = 0; y < Resolution; ++y)
				{
					const float* row = (src + y * Resolution);
					float* dst = &horizontal[y * Resolution];
					for (int32 i = 0; i < 8; ++i)
					{
						for (const int32 x : { i, Resolution - 1 - i })
						{
							float sum = 0.0f;
							for (int32 j = std::max(0, x - 4); j <= std::min(Resolution - 1, x + 4); ++j)
							{
								sum += row[j];
							}
							dst[x] = (sum / 9.0f);
						}
					}
					for (int32 x = 8; x < (Resolution - 8); x += Field::Lanes<V>)
					{
						const V a = (Load<V>(row + x - 4) + Load<V>(row + x - 3));
						const V b = (Load<V>(row + x - 2) + Load<V>(row + x - 1));
						const V c = (Load<V>(row + x) + Load<V>(row + x + 1));
						const V d = (Load<V>(row + x + 2) + Load<V>(row + x + 3));
						Store(dst + x, ((a + b) + (c + d) + Load<V>(row + x + 4)) / 9.0f);
					}
				}
				for (int32 x = 0; x < Resolution; x += Field::Lanes<V>)
				{
					V sum = 0.0f;
					for (int32 y = -4; y < Resolution; ++y)
					{
						if ((y + 4) < Resolution)
						{
							sum = (sum + Load<V>(&horizontal[(y + 4) * Resolution + x]));
						}
						if (4 < y)
						{
							sum = (sum - Load<V>(&horizontal[(y - 5) * Resolution + x]));
						}
						if (0 <= y)
						{
							Store(&vertical[y * Resolution + x], sum / 9.0f);
						}
					}
				}
			}

			static void Write(Float4* dst, float r, float g, float b, float alpha)
			{
				const float scale = (alpha / 255.0f);
				*dst = Float4{ r * scale, g * scale, b * scale, alpha };
			}

		# if SIV3D_PROCEDURAL_IMAGE_AVX2

			static void Write(Float4* dst, Field::Float8 r, Field::Float8 g, Field::Float8 b, Field::Float8 alpha)
			{
				const Field::Float8 scale = (alpha / 255.0f);
				const __m256 red = (r * scale).value, green = (g * scale).value, blue = (b * scale).value;
				const __m256 rg0 = _mm256_unpacklo_ps(red, green), rg1 = _mm256_unpackhi_ps(red, green);
				const __m256 ba0 = _mm256_unpacklo_ps(blue, alpha.value), ba1 = _mm256_unpackhi_ps(blue, alpha.value);
				const __m256 p0 = _mm256_shuffle_ps(rg0, ba0, 0x44), p1 = _mm256_shuffle_ps(rg0, ba0, 0xee);
				const __m256 p2 = _mm256_shuffle_ps(rg1, ba1, 0x44), p3 = _mm256_shuffle_ps(rg1, ba1, 0xee);
				const __m256 packed[] = { _mm256_permute2f128_ps(p0, p1, 0x20), _mm256_permute2f128_ps(p2, p3, 0x20),
					_mm256_permute2f128_ps(p0, p1, 0x31), _mm256_permute2f128_ps(p2, p3, 0x31) };
				std::memcpy(dst, packed, sizeof(packed));
			}

		# endif

			template <class V>
			void colorize(const float* heat, const float style, const ColorGradient* gradient)
			{
				const float s = style;
				const float low = Mix(0.025f, 0.165f, s), high = Mix(0.35f, 0.192f, s);
				const Float3 edgeColor = Float3{ 201, 21, 17 }.lerp(Float3{ 251, 59, 23 }, s);
				const Float3 red = Float3{ 255, 62, 8 }.lerp(Float3{ 251, 59, 23 }, s);
				const Float3 orange = Float3{ 255, 139, 9 }.lerp(Float3{ 255, 129, 10 }, s);
				const Float3 yellow = Float3{ 255, 211, 40 }.lerp(Float3{ 255, 211, 29 }, s);
				const Float3 white = Float3{ 255, 255, 213 }.lerp(Float3{ 255, 254, 170 }, s);

				for (int32 y = 0; y < Resolution; ++y)
				{
					const float h = Height(y);
					const float fade = Smooth(0.998f, 0.815f, h);
					const float dim = (1.0f - 0.215f * Smooth(0.27f, 0.82f, h));
					Float4* dst = &pixels[(Resolution - 1 - y) * Resolution];
					std::array<float, Resolution + 4> padded;
					const float* row = (heat + y * Resolution);
					std::copy_n(row, Resolution, padded.data() + 2);
					padded[0] = padded[1] = row[0];
					padded[Resolution + 2] = padded[Resolution + 3] = row[Resolution - 1];

					for (int32 x = 0; x < Resolution; x += Field::Lanes<V>)
					{
						const V e = Load<V>(row + x);
						const V m = (Mix(Load<V>(&vertical[y * Resolution + x]), e, 0.045f) + 0.021f * (h - 0.3f));
						const V q = ((s == 1.0f) ? m : Mix(e, m, s));
						const V alpha = (Smooth(low, high, q) * fade);
						const V delta = (Load<V>(&padded[x]) - Load<V>(&padded[x + 4]));
						const V g = (e * dim + 0.395f * Field::Min(e, Field::Max(delta, -delta)));
						const V t = ((s == 1.0f) ? m : Mix(g, m, s));
						const V r = Smooth(0.02f, 0.31f, t);
						const V o = Smooth(Mix(0.23f, 0.34f, s), Mix(0.60f, 0.37f, s), t);
						const V l = Smooth(Mix(0.48f, 0.568f, s), Mix(0.85f, 0.60f, s), t);
						const V w = Smooth(Mix(0.731f, 0.781f, s), Mix(1.02f, 0.811f, s), t);

						// Use the same bands for a custom gradient and the built-in palette.
						if constexpr (std::is_same_v<V, float>)
						{
							if (gradient)
							{
								const float intensity = Mix(Mix(Mix(Mix(0.24f * s, 0.24f, r), 0.52f, o), 0.74f, l), 1.0f, w);
								const ColorF color = (*gradient)(intensity);
								const float a = (alpha * static_cast<float>(color.a));
								dst[x] = Float4{ static_cast<float>(color.r) * a, static_cast<float>(color.g) * a, static_cast<float>(color.b) * a, a };
								continue;
							}
						}
						const auto channel = [&](float Float3::* c)
						{
							return Mix(Mix(Mix(Mix(V{ edgeColor.*c }, V{ red.*c }, r), V{ orange.*c }, o), V{ yellow.*c }, l), V{ white.*c }, w);
						};
						Write(dst + x, channel(&Float3::x), channel(&Float3::y), channel(&Float3::z), alpha);
					}
				}
			}

			void render(const Heat& heat, MutableImageView dst, const FlameOptions& options)
			{
				const float style = static_cast<float>(std::clamp(options.stylization, 0.0, 1.0));
				Field::Dispatch([&]<class V>()
				{
					const float* frame = interpolate<V>(heat, Field::Time{ options.phase });
					if (style > 0.0f)
					{
						blur<V>(frame);
						blur<V>(vertical.data());
					}
					if (options.gradient)
					{
						colorize<float>(frame, style, &*options.gradient);
					}
					else
					{
						colorize<V>(frame, style, nullptr);
					}
				});
				resampler.flame(pixels.data(), dst, std::min(1.0, options.width), std::clamp(options.bend, -1.0, 1.0));
			}
		};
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
			dst.fill(Color{ 0, 0 });
			return true;
		}
		const Heat heat{ options, true };
		FlamePainter{}.render(heat, dst, options);
		return true;
	}

	Image FlameSheet(const SpriteSheetLayout& layout, FlameOptions options)
	{
		return FlameGenerator{}.generateSheet(layout, std::move(options));
	}

	////////////////////////////////////////////////////////////////
	//
	//	FlameGenerator
	//
	////////////////////////////////////////////////////////////////

	class FlameGenerator::Detail
	{
	public:

		uint64 seed;
		double turbulence;
		Heat heat;
		FlamePainter painter;

		explicit Detail(const FlameOptions& options)
			: seed{ options.seed }
			, turbulence{ std::clamp(options.turbulence, 0.0, 1.0) }
			, heat{ options, false } {}
	};

	FlameGenerator::FlameGenerator() noexcept = default;

	FlameGenerator::FlameGenerator(FlameGenerator&&) noexcept = default;

	FlameGenerator::~FlameGenerator() = default;

	FlameGenerator& FlameGenerator::operator =(FlameGenerator&&) noexcept = default;

	void FlameGenerator::precompute(const FlameOptions& options)
	{
		if ((not pImpl) || (pImpl->seed != options.seed) || (pImpl->turbulence != std::clamp(options.turbulence, 0.0, 1.0)))
		{
			pImpl = std::make_unique<Detail>(options);
		}
	}

	Image FlameGenerator::generate(const int32 size, const FlameOptions& options)
	{
		Image image{ size };
		generate(image, options);
		return image;
	}

	bool FlameGenerator::generate(const MutableImageView dst, const FlameOptions& options)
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
		precompute(options);
		pImpl->painter.render(pImpl->heat, dst, options);
		return true;
	}

	Image FlameGenerator::generateSheet(const SpriteSheetLayout& layout, FlameOptions options)
	{
		return Field::MakeSheet(layout, options, [this](const MutableImageView cell, const FlameOptions& settings)
		{
			return generate(cell, settings);
		});
	}

	void FlameGenerator::release() noexcept
	{
		pImpl.reset();
	}
}
