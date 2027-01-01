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
# include <span>
# include <Siv3D/ProceduralImageLight.hpp>
# include <Siv3D/Grid.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/PRNG.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d::ProceduralImage::inline v1
{
	namespace
	{
		struct Noise
		{
			PRNG::SplitMix64 rng;

			explicit Noise(const uint64 seed) noexcept : rng{ seed } {}

			double operator ()(const double low = 0.0, const double high = 1.0) noexcept
			{
				return (low + (high - low) * XoshiroCpp::DoubleFromBits(rng()));
			}
		};

		struct Node
		{
			Vec2 pos;
			double t;
		};

		// Endpoints are already in place. Move each new point along its parent's
		// normal, with smaller offsets and higher frequencies at finer scales.
		void Subdivide(Node* path, const int32 levels, const double amplitude, const double phase, Noise& noise)
		{
			const int32 mid = (1 << (levels - 1));
			const auto& a = path[0];
			const auto& b = path[mid * 2];
			const double s = noise(0.35, 0.65);
			const double t = (a.t + s * (b.t - a.t));
			const double angle = ((phase * (5 - levels) - t * 0.65 + noise()) * Math::TwoPi);
			const double offset = (amplitude * (noise(-1, 1) + 0.44 * std::sin(angle) + 0.13 * std::sin(angle + Math::TwoPi * phase * 2)));
			const Vec2 delta = (b.pos - a.pos);
			const Vec2 p = (a.pos + delta * s + delta.rotated90().normalized() * offset);
			path[mid] = { { Clamp(p.x, 0.045, 0.955), Clamp(p.y, 0.06, 0.94) }, t };
			if (1 < levels)
			{
				Subdivide(path, levels - 1, amplitude * 0.53, phase, noise);
				Subdivide(path + mid, levels - 1, amplitude * 0.53, phase, noise);
			}
		}

		constexpr int32 Steps = 16;
		constexpr int32 Segments = (7 * Steps);
		using Trunk = std::array<Node, Segments + 1>;

		void Trace(Trunk& path, const uint64 seed, const double phase, const double roughness)
		{
			// Coarse turning points supply long runs and short reversals. The seed
			// also selects the mirror image, drift and individual displacements.
			constexpr double Bends[][8] = {
				{ 0,  0.030, 0.195, -0.072,  0.105, -0.129, -0.065, 0 },
				{ 0, -0.087, 0.041, -0.159,  0.032,  0.187, -0.068, 0 },
				{ 0,  0.134, 0.004,  0.176, -0.075, -0.153,  0.065, 0 },
				{ 0, -0.130, 0.159,  0.014,  0.202,  0.025, -0.086, 0 },
			};
			constexpr double Along[] = { 0, 0.145, 0.303, 0.408, 0.49, 0.701, 0.845, 1 };
			Noise noise{ seed + 0xA3772A94B3ULL };
			const double side = ((0.5 < noise()) ? 1.0 : -1.0);
			const double drift = noise(-0.085, 0.085);
			const auto& bend = Bends[static_cast<int32>(noise() * std::size(Bends))];
			path[0] = { { 0.5, 0.06 }, 0 };
			path[Segments] = { { 0.5, 0.94 }, 1 };
			for (int32 i = 1; i <= 7; ++i)
			{
				Node* edge = &path[(i - 1) * Steps];
				if (i < 7)
				{
					const double t = (Along[i] + noise(-0.031, 0.031));
					const double delay = noise();
					const double scale = noise(0.78, 1.23);
					const double dx = (bend[i] * scale + noise(-0.061, 0.061));
					const double x = (0.5 + roughness * (side * dx + drift * std::sin(t * Math::Pi)
						+ 0.051 * std::sin(Math::TwoPi * (phase + delay)) + 0.012 * std::sin(Math::TwoPi * (2 * phase - t))));
					edge[Steps] = { { x, 0.06 + 0.88 * t }, t };
				}
				const double length = (edge[Steps].pos - edge[0].pos).length();
				Subdivide(edge, 4, roughness * Clamp(length * 0.22, 0.024, 0.055), phase, noise);
			}
		}

		struct Fork
		{
			int32 index;
			double side;
		};

		// Score roots in the rest pose only, so a moving corner cannot make a
		// branch jump to a different node. Prefer the open side of each turn.
		[[nodiscard]]
		Fork SelectFork(const Trunk& rest, const int32 branch, const int32 count, const double previous)
		{
			const int32 mid = static_cast<int32>((0.08 + 0.74 * (branch + 0.5) / count) * Segments);
			const int32 reach = Min(10, 39 / count);
			Fork result{};
			double best = -1.0;
			for (int32 k = Max(6, mid - reach); k <= Min(Segments - 6, mid + reach); ++k)
			{
				const double x = rest[k].pos.x;
				const double corner = (x - 0.5 * (rest[k - 6].pos.x + rest[k + 6].pos.x));
				for (const double side : { -1.0, 1.0 })
				{
					double space = 0;
					for (int32 i = 1; i <= 24; ++i)
					{
						const double dx = (rest[Min(Segments, k + i)].pos.x - x);
						space += Clamp(-side * dx, -0.24, 0.13);
					}
					const double score = (0.68 * side * corner + (0.6 / 24) * space - 0.0026 * std::abs(k - mid)
						- 0.048 * side * previous - 0.45 * Max(0.0, side * (x - 0.5) - 0.13));
					if (best < score)
					{
						best = score;
						result = { k, side };
					}
				}
			}
			return result;
		}

		// A grid step tracks the channel radius. The same separable Gaussian
		// kernels therefore work at any resolution, width and subpixel position.
		constexpr double Pitch = 1.1;
		constexpr int32 Padding = 24;

		template <int32 N>
		struct Kernel
		{
			static_assert(N <= 2 * Padding);
			static constexpr int32 Phases = 64;
			using Weights = std::array<float, N>;
			std::array<Weights, Phases> table;
			double gain;

			Kernel(const double spread, const double strength)
				: gain{ strength / (spread * std::sqrt(Math::TwoPi)) }
			{
				for (int32 i = 0; i < Phases; ++i)
				{
					const double center = (N / 2 - 1 + (i + 0.5) / Phases);
					for (int32 k = 0; k < N; ++k)
					{
						const double d = ((k - center) * Pitch / spread);
						table[i][k] = static_cast<float>(std::exp(-0.5 * d * d));
					}
				}
			}

			void add(Grid<float>& glow, const Vec2 p, const double power) const
			{
				const int32 x = static_cast<int32>(p.x), y = static_cast<int32>(p.y);
				const auto& u = table[static_cast<int32>((p.x - x) * Phases)];
				const auto& v = table[static_cast<int32>((p.y - y) * Phases)];
				const float scale = static_cast<float>(gain * power);
				constexpr int32 Offset = (Padding - N / 2 + 1);
				for (int32 j = 0; j < N; ++j)
				{
					float* row = (glow[y + Offset + j] + x + Offset);
					const float factor = (scale * v[j]);
					for (int32 i = 0; i < N; ++i)
					{
						row[i] += (u[i] * factor);
					}
				}
			}
		};

		struct Halo
		{
			Kernel<16> inner;
			Kernel<48> outer;
		};

		struct Source
		{
			Vec2 pos;
			double width, power;
		};

		struct Bolt
		{
			const Size size;
			const double phase, radius, pitch, coreScale;
			Grid<uint8> core;
			Grid<float> glow;

			Bolt(const Size resolution, const double time, const double r, const double coreRadius)
				: size{ resolution }
				, phase{ time }
				, radius{ r }
				, pitch{ r * Pitch }
				, coreScale{ coreRadius / r }
				, core{ size, uint8{ 0 } }
				, glow{ Size{ static_cast<int32>(size.x / pitch), static_cast<int32>(size.y / pitch) } + Size{ 2 * Padding + 1, 2 * Padding + 1 }, 0.0f } {}

			void drawCore(const Source& a, const Source& b, const double scale)
			{
				const Vec2 axis = (b.pos - a.pos);
				const Vec2 projection = (axis / axis.lengthSq());
				const double reach = (Max(a.width, b.width) * scale * 1.64);
				const int32 x0 = Max(0, static_cast<int32>(Min(a.pos.x, b.pos.x) - reach));
				const int32 x1 = Min(size.x, static_cast<int32>(Max(a.pos.x, b.pos.x) + reach) + 1);
				const int32 y0 = Max(0, static_cast<int32>(Min(a.pos.y, b.pos.y) - reach));
				const int32 y1 = Min(size.y, static_cast<int32>(Max(a.pos.y, b.pos.y) + reach) + 1);
				for (int32 y = y0; y < y1; ++y)
				{
					uint8* row = core[y];
					for (int32 x = x0; x < x1; ++x)
					{
						const Vec2 v = (Vec2{ x + 0.5, y + 0.5 } - a.pos);
						const double f = Math::Saturate(v.dot(projection));
						const double width = ((a.width + (b.width - a.width) * f) * scale);
						const double d = ((v - axis * f).lengthSq() / (width * width));
						const double power = (a.power + (b.power - a.power) * f);
						const double light = (power * (1.0 - Math::Smoothstep(0.12, 2.65, d)));
						row[x] = Max(row[x], Color::ToUint8(light));
					}
				}
			}

			void channel(const std::span<const Node> path, const double scale, const double delay, const double strength, const bool trunk)
			{
				static const Halo Main{ { 2.6 * 0.88, 0.88 }, { 7.7 * 0.82, 0.215 } };
				static const Halo Branch{ { 2.6, 0.88 }, { 7.7, 0.215 } };
				const auto& halo = (trunk ? Main : Branch);
				const auto source = [&](const Node& node)
				{
					const double rise = (0.5 + 0.5 * std::cos(Math::TwoPi * (2 * phase - delay - 0.57 * node.t)));
					const double flash = (rise * rise * rise * rise);
					const double power = (strength * (trunk ? (0.96 + 0.23 * flash) : (0.81 + 0.34 * flash)));
					const double taper = (trunk ? 1.0 : (1.0 - 0.77 * node.t));
					return Source{ node.pos * Vec2{ size }, radius * scale * taper * (0.78 + 0.22 * power), power };
				};

				Source a = source(path.front());
				for (const Node& node : path.subspan(1))
				{
					const Source b = source(node);
					const Vec2 axis = (b.pos - a.pos);
					const double length = axis.length();
					if (0 < length)
					{
						drawCore(a, b, coreScale * (trunk ? 0.88 : 1.0));
						// Weight by represented length, not vertex count, so short
						// segments and junctions do not acquire a string of hot spots.
						const auto emit = [&](const auto& kernel, const double spacing)
						{
							const int32 count = static_cast<int32>(std::ceil(length / (spacing * radius)));
							const double weight = (length * Min(1.0, coreScale) / (count * radius * radius));
							for (int32 i = 0; i < count; ++i)
							{
								const double u = ((i + 0.5) / count);
								const double power = (a.power + (b.power - a.power) * u);
								const double light = (weight * power * (a.width + (b.width - a.width) * u));
								kernel.add(glow, (a.pos + axis * u) / pitch, light);
							}
						};
						emit(halo.inner, 1.5);
						emit(halo.outer, 4.5);
					}
					a = b;
				}
			}
		};

		void DrawBranches(Bolt& bolt, const Trunk& path, const Trunk& rest, const uint64 seed, const double roughness, const int32 count)
		{
			double previous = 0;
			for (int32 i = 0; i < count; ++i)
			{
				const auto [index, side] = SelectFork(rest, i, count, previous);
				previous = side;
				Noise noise{ seed + 0xBAD215EECULL * (i + 1) };
				const Vec2 start = path[index].pos;
				const double delay = noise();
				const double wave = std::sin(Math::TwoPi * (bolt.phase + delay));
				const double length = (noise(0.202, 0.336) * (i == 0 ? 1.08 : 1.0));
				const double dx = (side * (length + 0.021 * roughness * wave));
				const double dy = (noise(0.10, 0.265) + 0.033 * roughness * std::cos(Math::TwoPi * (2 * bolt.phase + delay)));
				const Vec2 end{ Clamp(start.x + dx, 0.055, 0.945), Min(0.936, start.y + dy) };
				const Vec2 elbow = (start.lerp(end, 0.46) + Vec2{ 0.028 * side, -0.053 } * roughness);
				std::array<Node, 17> branch;
				branch[0] = { start, 0 };
				branch[8] = { elbow, 0.46 };
				branch[16] = { end, 1 };
				Subdivide(branch.data(), 3, 0.046 * roughness, bolt.phase, noise);
				Subdivide(branch.data() + 8, 3, 0.044 * roughness, bolt.phase, noise);
				const double scale = noise(0.55, 0.72);
				bolt.channel(branch, scale, delay, 1.0, false);

				if (roughness == 0)
				{
					continue;
				}
				for (int32 j = 0; j < (i % 2 ? 1 : 2); ++j)
				{
					const Vec2 root = branch[(j ? 10 : 4) + static_cast<int32>(noise() * 3)].pos;
					const Vec2 tip = (root + roughness * Vec2{ side * noise(0.048, 0.126), j ? noise(-0.09, -0.033) : noise(0.08, 0.156) });
					std::array<Node, 9> twig;
					twig[0] = { root, 0 };
					twig[8] = { { Clamp(tip.x, 0.033, 0.967), Clamp(tip.y, 0.048, 0.952) }, 1 };
					Subdivide(twig.data(), 3, 0.026 * roughness, bolt.phase, noise);
					bolt.channel(twig, 0.49 * scale, delay + 0.16, 0.89, false);
				}
			}
		}

		struct Coordinate
		{
			int32 index;
			float fraction;

			explicit Coordinate(const double x)
				: index{ static_cast<int32>(x) + Padding }
				, fraction{ static_cast<float>(x - static_cast<int32>(x)) } {}

			[[nodiscard]]
			float sample(const float* row) const noexcept
			{
				return (row[index] + (row[index + 1] - row[index]) * fraction);
			}
		};

		// The halo varies slowly across four adjacent core samples. Compose
		// in premultiplied space, keeping only the total alpha and white part.
		void Resolve(const MutableImageView dst, const Bolt& bolt, const ColorF& color, const int32 samples, const double opacity)
		{
			const int32 n = (samples / 2);
			const double step = (2.0 / bolt.pitch);
			const double lift = (0.54 * (1.0 - Math::Smoothstep(10.0, 44.0, static_cast<double>(Min(dst.width(), dst.height())))));
			const Float3 complement{ Vec3::One() - Math::Saturate(color.rgb()) };
			const float scale = (1.0f / (n * n));
			Array<Coordinate> cols;
			cols.reserve(dst.width() * n);
			for (int32 x = 0; x < dst.width() * n; ++x)
			{
				cols.emplace_back((x + 0.5) * step);
			}
			Array<Float2> sum(dst.width());
			for (int32 y = 0; y < dst.height(); ++y)
			{
				sum.fill(Float2::Zero());
				for (int32 j = 0; j < n; ++j)
				{
					const int32 v = (y * n + j);
					const Coordinate row{ (v + 0.5) * step };
					const float* top = bolt.glow[row.index];
					const float* bottom = bolt.glow[row.index + 1];
					const uint8* a = bolt.core[2 * v];
					const uint8* b = bolt.core[2 * v + 1];
					for (int32 x = 0; x < dst.width(); ++x)
					{
						for (int32 k = x * n; k < (x + 1) * n; ++k)
						{
							const Coordinate col = cols[k];
							const float g0 = col.sample(top);
							const float glow = (g0 + row.fraction * (col.sample(bottom) - g0));
							if (glow < 0.0001f)
							{
								continue;
							}
							const float core = ((0.25f / 255) * (a[2 * k] + a[2 * k + 1] + b[2 * k] + b[2 * k + 1]));
							// [3/3] Pade approximation of exp(-glow).
							const float even = (1.0f + glow * glow * 0.1f);
							const float odd = (glow * (0.5f + glow * glow * (1.0f / 120)));
							const float alpha = (1 - (1 - core) * Max(0.0f, (even - odd) / (even + odd)));
							sum[x] += Float2{ alpha, Min(alpha, core + 0.082f * glow) };
						}
					}
				}
				Color* out = dst[y];
				for (int32 x = 0; x < dst.width(); ++x)
				{
					if (sum[x].x == 0)
					{
						out[x] = Color{ 0, 0 };
						continue;
					}
					const float alpha = (sum[x].x * scale);
					const float white = (sum[x].y * scale);
					const float gain = static_cast<float>(255 * opacity * (1.0 + lift * (1.0 - alpha)));
					const float a = (alpha * gain + 0.5f);
					const float halo = ((alpha - white) * gain);
					out[x] = Color{ static_cast<uint32>(a - halo * complement.x),
						static_cast<uint32>(a - halo * complement.y),
						static_cast<uint32>(a - halo * complement.z), static_cast<uint32>(a) };
				}
			}
		}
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

		const int32 side = Min(dst.width(), dst.height());
		const double width = Clamp(options.coreWidthScale, 0.0, 3.0);
		if ((width == 0) || (options.color.a <= 0))
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}

		// Keep at least one sample per core radius for thin strokes, within
		// a fixed sampling budget. Use the area so wide views also fit.
		const int32 normal = ((side <= 16) ? 16 : (side <= 32) ? 8 : (side <= 64) ? 6 : (side <= 128) ? 4 : 2);
		const int32 fine = (2 * static_cast<int32>(std::ceil(80.0 / Max(10.0, side * width))));
		const double extent = std::sqrt(static_cast<double>(dst.pixelCount()));
		const int32 budget = (2 * Max(1, static_cast<int32>(1024 / extent)));
		const int32 samples = Min(budget, Max(normal, fine));
		const double phase = (options.phase - std::floor(options.phase));
		const double roughness = Math::Saturate(options.roughness);

		// Keep the minimum footprint continuous when the sample count changes.
		// The glow stops widening at twice the default width.
		const double base = (side * samples / 160.0);
		const double requested = (base * width);
		const double minimum = (Clamp(extent / 1024, 1.0 / 16, 0.5) * samples / Pitch);
		const double radius = Max(minimum, requested);
		const double halo = Max(extent * samples / (2048.0 * Pitch), Max(minimum, Min(requested, 2 * base)));
		Bolt bolt{ dst.size() * samples, phase, halo, radius };
		Trunk path;
		Trace(path, options.seed, phase, roughness);
		bolt.channel(path, 1.0, 0.0, 1.0, true);
		const int32 count = Clamp(options.branches, 0, 8);
		if (count)
		{
			Trunk rest;
			Trace(rest, options.seed, 0, roughness);
			DrawBranches(bolt, path, rest, options.seed, roughness, count);
		}
		Resolve(dst, bolt, options.color, samples, Math::Saturate(options.color.a) * (requested / radius));
		return true;
	}
}
