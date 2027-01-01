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

# pragma once
# include <array>
# include <numbers>
# include <vector>
# include "ProceduralField.hpp"
# include "ProceduralFieldSIMD.hpp"

namespace s3d::ProceduralImage::inline v1::detail::smoke
{
	using Field::Resolution, Field::Steps, Field::Load, Field::Store, Field::Lanes;
	using Plane = std::vector<float>;

	inline constexpr int32 Area = (Resolution * Resolution);
	inline constexpr float Tau = (2.0f * std::numbers::pi_v<float>);

	[[nodiscard]]
	inline float Coord(int32 i) noexcept
	{
		return ((2.0f * i + 1.0f) / Resolution - 1.0f);
	}

	[[nodiscard]]
	inline float Random01(std::mt19937& rng) noexcept
	{
		return (static_cast<float>(rng() >> 8) * 0x1p-24f);
	}

	template <class V>
	[[nodiscard]] inline V Sq(V v) noexcept { return (v * v); }

	template <class V>
	[[nodiscard]] inline V Mix(V a, V b, V t) noexcept { return (a + t * (b - a)); }

	template <class V>
	[[nodiscard]] inline V Smooth(V x) noexcept { return (Sq(x) * (3.0f - 2.0f * x)); }

	template <class V>
	[[nodiscard]] inline V Ramp(float a, float b, V x) noexcept
	{
		return Smooth(Field::Min(1.0f, Field::Max(0.0f, (x - a) / (b - a))));
	}

	template <class V>
	[[nodiscard]] inline V Column(int32 x) noexcept
	{
		return static_cast<float>(x);
	}

	[[nodiscard]] inline bool AnyPositive(float v) noexcept { return (v > 0); }
	[[nodiscard]] inline float Root(float v) noexcept { return std::sqrt(v); }

	// A 2 x 2 neighborhood serves both the interpolant and the advection limiter.
	template <class V>
	struct Patch
	{
		V a, b, c, d, u, v;

		[[nodiscard]] V sample() const noexcept { return Mix(Mix(a, b, u), Mix(c, d, u), v); }
		[[nodiscard]] V lower() const noexcept { return Field::Min(Field::Min(a, b), Field::Min(c, d)); }
		[[nodiscard]] V upper() const noexcept { return Field::Max(Field::Max(a, b), Field::Max(c, d)); }
	};

	template <bool Noise>
	[[nodiscard]] inline Patch<float> Lookup(const float* src, float x, float y) noexcept
	{
		if constexpr (!Noise)
		{
			if ((x < 0) || (y < 0) || (Resolution - 1 <= x) || (Resolution - 1 <= y))
			{
				return {};
			}
		}
		const int32 i = static_cast<int32>(x), j = static_cast<int32>(y);
		const float* p = (src + j * Resolution + i);
		return { p[0], p[1], p[Resolution], p[Resolution + 1], x - i, y - j };
	}

# if SIV3D_PROCEDURAL_IMAGE_AVX2

	using Field::Float8;

	template <>
	[[nodiscard]] inline Float8 Column<Float8>(int32 x) noexcept
	{
		return (_mm256_setr_ps(0, 1, 2, 3, 4, 5, 6, 7) + Float8{ static_cast<float>(x) });
	}

	[[nodiscard]] inline bool AnyPositive(Float8 v) noexcept
	{
		return (_mm256_movemask_ps(_mm256_cmp_ps(v.value, _mm256_setzero_ps(), _CMP_GT_OQ)) != 0);
	}

	[[nodiscard]] inline Float8 Root(Float8 v) noexcept { return _mm256_sqrt_ps(v.value); }

	template <bool Noise>
	[[nodiscard]] inline Patch<Float8> Lookup(const float* src, Float8 x, Float8 y) noexcept
	{
		__m256 valid{};
		if constexpr (!Noise)
		{
			valid = _mm256_and_ps(
				_mm256_cmp_ps(_mm256_min_ps(x.value, y.value), _mm256_setzero_ps(), _CMP_GE_OQ),
				_mm256_cmp_ps(_mm256_max_ps(x.value, y.value), _mm256_set1_ps(Resolution - 1), _CMP_LT_OQ));
			x = _mm256_and_ps(x.value, valid);
			y = _mm256_and_ps(y.value, valid);
		}
		const __m256i i = _mm256_cvttps_epi32(x.value), j = _mm256_cvttps_epi32(y.value);
		const __m256i idx = _mm256_add_epi32(i, _mm256_mullo_epi32(j, _mm256_set1_epi32(Resolution)));
		const auto gather = [&](const float* p)
		{
			const __m256 data = _mm256_i32gather_ps(p, idx, sizeof(float));
			if constexpr (Noise)
			{
				return data;
			}
			else
			{
				return _mm256_and_ps(valid, data);
			}
		};
		return { gather(src), gather(src + 1), gather(src + Resolution), gather(src + Resolution + 1),
			x - _mm256_cvtepi32_ps(i), y - _mm256_cvtepi32_ps(j) };
	}

# endif

	// Round smoke. A central puff, paired lobes and small interior pockets
	// move on periodic paths. The outer envelope remains nearly circular.
	class Puff
	{
	public:

		explicit Puff(uint64 seed)
		{
			auto rng = Field::MakeRNG(seed);
			const auto rand01 = [&] { return Random01(rng); };
			for (int32 i = 0; i < 8; ++i)
			{
				m_sites[i] = { Tau * (i + 0.33f * (rand01() - 0.5f)) / 8, 0.411f + 0.071f * rand01(),
					0.269f + 0.094f * rand01(), Tau * rand01(), Tau * rand01() };
			}
			for (float& value : m_noise)
			{
				value = (2 * rand01() - 1);
			}
		}

		void render(int32 tick, float roughness, float* dst)
		{
			const float t = (static_cast<float>(tick) / Steps * Tau);
			const float cx = std::cos(t), cy = std::sin(t);
			m_blobs[0] = Blob{ 0, 0, 0.854f, 0.78f };
			for (int32 i = 0; i < 8; ++i)
			{
				const auto& site = m_sites[i];
				const float pulse = std::sin(t + site.pulse), roll = std::sin(t + site.roll);
				const float angle = (site.angle + 0.103f * pulse);
				const float x = std::cos(angle), y = std::sin(angle);
				const float r = (site.reach + 0.034f * roll);
				const float size = (site.size + 0.026f * std::cos(t + site.roll));
				const float d = (r + 0.111f + 0.038f * std::cos(t + site.pulse)), u = (0.105f + 0.073f * roll);
				m_blobs[i * 2 + 1] = Blob{ x * r, y * r, size, 0.65f + 0.16f * pulse };
				m_blobs[i * 2 + 2] = Blob{ d * x - u * y, d * y + u * x, 0.683f * size, 0.29f + 0.1f * pulse };
				const float speed = (1.18f + 0.71f * (cx * std::cos(site.roll) + cy * std::sin(site.roll)));
				m_twists[i] = { x * r * 0.99f, y * r * 0.99f, 1.0f / Sq(size), ((i & 1) ? -speed : speed) };
			}
			for (int32 i = 0; i < 4; ++i)
			{
				const float a = ((i + 0.2f) * Tau / 4 + 0.24f * std::cos(t + m_sites[i].pulse));
				const float r = (0.237f + 0.082f * std::sin(t + m_sites[i].roll));
				m_blobs[17 + i] = Blob{ r * std::cos(a), r * std::sin(a), 0.318f, 0.40f };
			}

			Field::Dispatch([&]<class V>()
			{
				for (int32 y = 0; y < Resolution; ++y)
				{
					for (int32 x = 0; x < Resolution; x += Lanes<V>)
					{
						const V u = ((Column<V>(x) + 0.5f) * (2.0f / Resolution) - 1.0f);
						Store(dst + y * Resolution + x, depth<V>(u, Coord(y), cx, cy, roughness));
					}
				}
			});
			for (int32 i = 0; i < Area; ++i)
			{
				const float r2 = (Sq(Coord(i % Resolution)) + Sq(Coord(i / Resolution)));
				dst[i] = ((1 - std::exp(-0.891f * dst[i])) * Ramp(0.9604f, 0.74f, r2));
			}
		}

	private:

		struct Site { float angle, reach, size, pulse, roll; };
		struct Twist { float x, y, inverseRadiusSq, speed; };

		struct Blob
		{
			float x, y, inverseRadiusSq, mass;

			Blob() = default;
			Blob(float u, float v, float r, float a) : x{ u }, y{ v }, inverseRadiusSq{ 1.0f / Sq(r) }, mass{ a } {}
		};

		std::array<Site, 8> m_sites;
		std::array<Twist, 8> m_twists;
		std::array<Blob, 21> m_blobs;
		Plane m_noise = Plane(Area);

		template <class V>
		[[nodiscard]] V noise(V x, V y) const noexcept
		{
			// Offsets and octaves below stay within ±64 cells of the center.
			auto patch = Lookup<true>(m_noise.data(), x + 128.0f, y + 128.0f);
			patch.u = Smooth(patch.u);
			patch.v = Smooth(patch.v);
			return patch.sample();
		}

		template <class V>
		[[nodiscard]] V depth(V x, V y, float cx, float cy, float roughness) const noexcept
		{
			const V radius = (Sq(x) + Sq(y));
			if (!AnyPositive(0.9604f - radius))
			{
				return 0.0f;
			}
			const V u = (3.6f * x + 0.51f * cx), v = (3.6f * y + 0.51f * cy);
			const V g = noise(u, v), h = noise(u + 26.0f, v - 45.0f);
			const V q = (2.38f * u + 0.64f * g - 0.8f * cx), r = (2.38f * v + 0.64f * h - 0.8f * cy);
			const V f = noise(q, r), k = noise(q + 47.0f, r + 24.0f);
			V px = (x + (0.043f * roughness) * g + (0.027f * roughness) * f + (0.013f * roughness) * noise(q * 2.1f + k, r * 2.1f + f));
			V py = (y + (0.043f * roughness) * h + (0.027f * roughness) * k + (0.013f * roughness) * noise(q * 2.1f - k + 24.0f, r * 2.1f - f));
			for (const auto& twist : m_twists)
			{
				const V dx = (px - twist.x), dy = (py - twist.y);
				const V weight = (1.0f - (Sq(dx) + Sq(dy)) * twist.inverseRadiusSq);
				if (!AnyPositive(weight))
				{
					continue;
				}
				// Simultaneous Taylor series for sin(a) and cos(a) - 1, |a| <= 1.89.
				const V a = (twist.speed * Sq(Field::Max(0.0f, weight)));
				const V a2 = Sq(a);
				V s = (1.0f / 6227020800.0f);
				V c = (1.0f / 479001600.0f);
				s = (s * a2 - 1.0f / 39916800.0f);
				c = (c * a2 - 1.0f / 3628800.0f);
				s = (s * a2 + 1.0f / 362880.0f);
				c = (c * a2 + 1.0f / 40320.0f);
				s = (s * a2 - 1.0f / 5040.0f);
				c = (c * a2 - 1.0f / 720.0f);
				s = (s * a2 + 1.0f / 120.0f);
				c = (c * a2 + 1.0f / 24.0f);
				s = ((s * a2 - 1.0f / 6.0f) * a2 + 1.0f) * a;
				c = (c * a2 - 0.5f) * a2;
				px = (px + (c * dx - s * dy));
				py = (py + (s * dx + c * dy));
			}

			V sum = 0.0f;
			for (const auto& blob : m_blobs)
			{
				const V d = Field::Max(0.0f, 1.0f - (Sq(px - blob.x) + Sq(py - blob.y)) * blob.inverseRadiusSq);
				sum = (sum + d * Root(d) * blob.mass);
			}
			const V grain = (0.42f * noise(6.1f * px + 11.0f + h * 0.40f + cx * 0.44f, 6.1f * py + f * 0.40f + cy * 0.44f)
				+ 0.155f * noise(14.7f * px + h * 0.35f, 14.7f * py + g * 0.35f) + 0.044f * noise(32.0f * px, 32.0f * py));
			const V b = Field::Max(0.0f, 1.0f - (Sq(x + roughness * (0.015f * f + 0.012f * g))
				+ Sq(y + roughness * (0.015f * k + 0.012f * h))) / Sq(0.842f));
			return Mix(sum * (1.0f + roughness * grain), 1.41f * b * Root(b), 0.437f * Ramp(0.157f, 0.563f, radius));
		}
	};

	// Two layers are driven by a curl field, seven local vortices and radial expansion.
	// For each temporal harmonic, cache the spatial sine and cosine coefficients.
	class Vortex
	{
	public:

		Vortex(uint64 seed, float roughness)
			: m_roughness{ roughness }
		{
			auto rng = Field::MakeRNG(seed);
			const auto rand01 = [&] { return Random01(rng); };
			for (int32 k = 0; k < 64; ++k)
			{
				const int32 g = (k % 4);
				const float scale = std::exp2(k / 16.0f);
				const float freq = ((1.12f + 0.88f * rand01()) * scale);
				const float angle = (Tau * rand01()), dx = std::cos(angle), dy = std::sin(angle);
				const float phase = (Tau * rand01()), amplitude = (0.269f / std::pow(scale, 0.795f));
				std::array<float, Resolution> cosX, sinX;
				for (int32 i = 0; i < Resolution; ++i)
				{
					const float h = (phase + freq * Tau * (Coord(i) * dx));
					cosX[i] = std::cos(h);
					sinX[i] = std::sin(h);
				}
				for (int32 j = 0; j < Resolution; ++j)
				{
					const float d = (freq * Tau * Coord(j) * dy);
					const float cosY = std::cos(d), sinY = std::sin(d);
					for (int32 i = 0; i < Resolution; ++i)
					{
						const float c = ((cosY * cosX[i] - sinY * sinX[i]) * amplitude);
						const float s = ((sinY * cosX[i] + cosY * sinX[i]) * amplitude);
						auto& wave = m_waves[(j * Resolution + i) / BlockSize][g];
						wave.cx[i % BlockSize] += (c * dy);
						wave.cy[i % BlockSize] -= (c * dx);
						wave.sx[i % BlockSize] += (s * dy);
						wave.sy[i % BlockSize] -= (s * dx);
					}
				}
			}
			for (auto& layer : m_layers)
			{
				for (int32 k = 0; k < static_cast<int32>(layer.sources.size()); ++k)
				{
					const float a = (Tau * (k * 0.381966f + 0.14f * rand01()));
					const float r = (0.144f + 0.35f * rand01());
					layer.sources[k] = { std::cos(a) * r, std::sin(a) * r, 0.092f + 0.185f * rand01(),
						(k + rand01()) / static_cast<float>(layer.sources.size()), 0.08f + 0.13f * rand01(), 0.070f + 0.08f * rand01() };
				}
			}
			for (int32 i = 0; i < Area; ++i)
			{
				const float r = std::sqrt(Sq(Coord(i % Resolution)) + Sq(Coord(i / Resolution)));
				m_loss[i] = (0.956f - 0.077f * Ramp(0.52f, 0.94f, r));
				m_base[i] = (0.0017f * Sq(std::max(0.0f, 1.0f - Sq(r / 0.54f))));
				m_edge[i] = Ramp(0.98f, 0.71f, r);
			}
		}

		void step(int32 tick)
		{
			tick = ((tick % Steps + Steps) % Steps);
			const float time = (static_cast<float>(tick) / Steps);
			for (int32 z = 0; z < 2; ++z)
			{
				auto& layer = m_layers[z];
				std::fill(m_amount.begin(), m_amount.end(), 0.0f);
				for (const auto& src : layer.sources)
				{
					const float age = (std::remainder(time - src.time, 1.0f) / src.life);
					if (std::abs(age) < 1.0f)
					{
						const float strength = (Sq(1.0f - Sq(age)) * src.strength);
						const float expansion = (1.0f + 0.145f * age);
						forDisk(src.x * expansion, src.y * expansion, src.radius,
							[&](int32 i, float, float, float weight) { m_amount[i] += (strength * weight); });
					}
				}

				// Alternate the sense of rotation around the expanding core.
				std::fill(m_spinX.begin(), m_spinX.end(), 0.0f);
				std::fill(m_spinY.begin(), m_spinY.end(), 0.0f);
				const float phase = (tick * Tau / Steps + 0.42f * z);
				for (int32 k = 0; k < 7; ++k)
				{
					const float a = (k * Tau / 7 + 0.208f * std::sin(phase + 3.6f * k) + 0.104f * std::cos(2.8f * k) + 0.084f * z);
					const float r = (0.435f + 0.105f * std::sin(phase + 2.24f * k) + 0.061f * std::sin(5.0f * k));
					const float radius = (0.31f + 0.061f * std::cos(1.53f * k + 0.5f));
					const float amplitude = (((k & 1) ? 1.0f : -1.0f) * (3.18f + 2.02f * std::sin(phase + 1.78f * k)));
					forDisk(r * std::cos(a), r * std::sin(a), radius, [&](int32 i, float x, float y, float weight)
					{
						m_spinX[i] -= (y * (amplitude * weight));
						m_spinY[i] += (x * (amplitude * weight));
					});
				}

				Field::Dispatch([&]<class V>() { advect<V>(layer.density.data(), time, z); });
				m_amount.swap(layer.density);
			}
		}

		void render(float* dst) const
		{
			constexpr int32 k = (Resolution / 128);
			std::fill_n(dst, Area, 0.0f);
			for (int32 i = k * Resolution; i < (Area - k * Resolution); ++i)
			{
				if (m_edge[i] == 0.0f)
				{
					continue;
				}
				float depth = 0.0f;
				for (const auto& layer : m_layers)
				{
					const auto& d = layer.density;
					const float ridge = std::sqrt(Sq(d[i - k] - d[i + k]) + Sq(d[i - k * Resolution] - d[i + k * Resolution]));
					depth += (0.675f * d[i] + 0.89f * m_roughness * std::min(1.66f * d[i], ridge));
				}
				dst[i] = (1.0f - std::exp(-0.871f * (depth * m_edge[i])));
			}
		}

	private:

		struct Source { float x, y, radius, time, life, strength; };

		struct Layer
		{
			Plane density = Plane(Area);
			std::array<Source, 34> sources;
		};

		static constexpr int32 BlockSize = 8;
		struct Wave
		{
			float cx[BlockSize], cy[BlockSize], sx[BlockSize], sy[BlockSize];
		};

		std::vector<std::array<Wave, 4>> m_waves = std::vector<std::array<Wave, 4>>(Area / BlockSize);
		std::array<Layer, 2> m_layers;
		Plane m_spinX = Plane(Area), m_spinY = Plane(Area), m_loss = Plane(Area), m_base = Plane(Area), m_edge = Plane(Area);
		Plane m_returnX = Plane(Area), m_returnY = Plane(Area), m_low = Plane(Area), m_high = Plane(Area);
		Plane m_next = Plane(Area), m_amount = Plane(Area);
		float m_roughness;

		template <class F>
		static void forDisk(float x, float y, float radius, F add)
		{
			const auto position = [](float v) { return static_cast<int32>((v + 1) * (Resolution * 0.5f)); };
			const int32 x0 = std::max(0, position(x - radius)), x1 = std::min(Resolution, position(x + radius) + 1);
			const int32 y0 = std::max(0, position(y - radius)), y1 = std::min(Resolution, position(y + radius) + 1);
			for (int32 j = y0; j < y1; ++j)
			{
				const float dy = ((Coord(j) - y) / radius);
				for (int32 i = x0; i < x1; ++i)
				{
					const float dx = ((Coord(i) - x) / radius);
					add(j * Resolution + i, dx, dy, Sq(std::max(0.0f, 1.0f - (Sq(dx) + Sq(dy)))));
				}
			}
		}

		template <class V>
		void advect(const float* prev, float time, int32 z)
		{
			V c[4], s[4];
			for (int32 g = 0; g < 4; ++g)
			{
				const float a = (Tau * (g + 1) * time + 0.53f * z * (g + 1));
				c[g] = std::cos(a);
				s[g] = std::sin(a);
			}
			constexpr float stride = (Resolution * 0.5f / Steps);
			for (int32 j = 0; j < Resolution; ++j)
			{
				for (int32 i = 0; i < Resolution; i += Lanes<V>)
				{
					const int32 p = (j * Resolution + i), lane = (i % BlockSize);
					V vx = 0.0f, vy = 0.0f;
					for (int32 g = 0; g < 4; ++g)
					{
						const auto& w = m_waves[p / BlockSize][g];
						vx = (vx + (Load<V>(w.cx + lane) * c[g] + Load<V>(w.sx + lane) * s[g]));
						vy = (vy + (Load<V>(w.cy + lane) * c[g] + Load<V>(w.sy + lane) * s[g]));
					}
					const V x = Column<V>(i), y = static_cast<float>(j);
					const V u = ((x + 0.5f) * (2.0f / Resolution) - 1.0f);
					const V dx = (stride * ((1.235f * u + m_roughness * vx) + Load<V>(&m_spinX[p])));
					const V dy = (stride * ((1.235f * Coord(j) + m_roughness * vy) + Load<V>(&m_spinY[p])));
					Store(&m_returnX[p], x + dx);
					Store(&m_returnY[p], y + dy);
					const auto patch = Lookup<false>(prev, x - dx, y - dy);
					Store(&m_low[p], patch.lower());
					Store(&m_high[p], patch.upper());
					Store(&m_next[p], patch.sample());
				}
			}

			// MacCormack correction with a limiter from the departure cell.
			// Keep a little diffusion to avoid sharpening old filaments indefinitely.
			for (int32 p = 0; p < Area; p += Lanes<V>)
			{
				const V returned = Lookup<false>(m_next.data(), Load<V>(&m_returnX[p]), Load<V>(&m_returnY[p])).sample();
				const V corrected = (Load<V>(&m_next[p]) + 0.46f * (Load<V>(prev + p) - returned));
				const V density = Field::Min(Load<V>(&m_high[p]), Field::Max(Load<V>(&m_low[p]), corrected));
				const V emission = (Load<V>(&m_base[p]) + Load<V>(&m_amount[p]));
				Store(&m_amount[p], density * Load<V>(&m_loss[p]) + emission);
			}
		}
	};
}
