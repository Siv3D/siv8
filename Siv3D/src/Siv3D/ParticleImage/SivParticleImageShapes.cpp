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
# include <Siv3D/ParticleImageShapes.hpp>
# include <Siv3D/BezierCurves.hpp>
# include <Siv3D/Geometry2D/Jitter.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Random.hpp>
# include <Siv3D/ShapeMask.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d::ParticleImage
{
	namespace
	{
		constexpr double ShapeRadius = 0.42;

		// Work in a square of radius 1. Keep a margin for the outline and shadow.
		bool Mask(const MutableImageView dst, LineString& outline, const double roughness = 0, const uint64 seed = 0)
		{
			const Vec2 scale = (dst.size() * ShapeRadius);
			if (0 < roughness)
			{
				// Keep the frequency of the hand-drawn details independent of the image size.
				constexpr double radius = 128;
				outline.scaleFromOrigin(radius);
				outline = Geometry2D::JitterClosed(outline, {
					.seed = seed, .roughness = Min(roughness, 1.0), .segmentLength = 3,
					.noiseFrequency = 0.023, .normalScale = 9, .tangentScale = 1.5
				}, JitterEndpointSettings::Tapered(0.03));
				outline.scaleFromOrigin(scale / radius);
			}
			else
			{
				outline.scaleFromOrigin(scale);
			}
			return ImageProcessing::ShapeMask(outline, dst);
		}

		// Each segment owns its start point. The next segment supplies the shared end.
		void AppendCurve(LineString& outline, const auto& curve, const int32 segments)
		{
			for (int32 i = 0; i < segments; ++i)
			{
				outline << curve.pointAt(static_cast<double>(i) / segments);
			}
		}

		[[nodiscard]]
		int32 Detail(const MutableImageView dst)
		{
			return Max(12, static_cast<int32>(std::ceil(std::sqrt(2.0 * Max(dst.width(), dst.height())))));
		}

		// Trim each end of a quadratic independently. Projecting its control point onto
		// the symmetry axis gives a round cap tangent to both the edge and its reflection.
		[[nodiscard]]
		LineString StarSide(const StarOptions& options, const double angle, const int32 detail)
		{
			const double radius = Clamp(options.innerRadius, 0.05, 1.0);
			const Vec2 tip{ 0, -1 };
			const Vec2 axis = tip.rotated(angle);
			const Vec2 valley = (axis * radius);
			const Vec2 inward{ 0, -Min(0.95, (radius / -axis.y)) };
			const Vec2 outward = tip.rotated(angle * 0.62);
			const Vec2 control = tip.lerp(valley, 0.5).lerp((options.bulge < 0 ? inward : outward),
				Min(std::abs(options.bulge), 1.0));
			const Bezier2 edge{ tip, control, valley };
			const double a = (0.48 * Clamp(options.tipRoundness, 0.0, 1.0));
			const double b = (0.48 * Clamp(options.valleyRoundness, 0.0, 1.0));
			const Vec2 top = tip.lerp(control, a);
			const Vec2 bottom = valley.lerp(control, b);
			const Vec2 end = (axis * axis.dot(bottom));

			LineString side;
			side.reserve(detail * 2 + 1);
			if (0 < a)
			{
				AppendCurve(side, Bezier2{ { 0, top.y }, top, edge.pointAt(a) }, (detail / 2));
			}
			AppendCurve(side, edge.subcurve(a, (1 - b)), (options.bulge == 0 ? 1 : detail));
			if (0 < b)
			{
				AppendCurve(side, Bezier2{ edge.pointAt(1 - b), bottom, end }, (detail / 2));
			}
			side << end;
			return side;
		}

		// Both edges follow the same curved axis, so even a very thin leaf stays closed.
		void Bend(LineString& outline, const double width, const double bend)
		{
			const double amount = Clamp(bend, -1.0, 1.0);
			const double scale = (Min(width, 1.0) * (1 - 0.13 * std::abs(amount)));
			for (auto& p : outline)
			{
				p.x = (p.x * scale + amount * (0.48 * p.y * p.y - 0.13 * p.y - 0.13));
			}
		}

		void ReflectSide(LineString& outline)
		{
			for (size_t i = (outline.size() - 2); 0 < i; --i)
			{
				const Vec2 p = outline[i];
				outline << Vec2{ -p.x, p.y };
			}
		}

		bool BotanicalMask(const MutableImageView dst, LineString& outline, const auto& options)
		{
			Bend(outline, options.width, options.bend);
			// Reduce the normal displacement as the two sides approach each other.
			const double roughness = (Clamp(options.roughness, 0.0, 1.0) * Min(1.0, 4 * options.width));
			return Mask(dst, outline, roughness, options.seed);
		}

		// Map each slit into the vane along a curved barb. Increasing depth brings the
		// slit closer to the shaft without moving it across the neighbouring barbs.
		void FeatherSide(LineString& side, const int32 count, const int32 detail, DefaultRNG& rng)
		{
			side.reserve(detail * (2 + count) + count + 3);
			const auto point = [](const double u, const double depth)
			{
				const double t = (u + 0.79 * depth * u * (1 - u));
				const double vane = (t * (1 - t) * (1.9 + 4.0 * t));
				return Vec2{ vane * (1 - depth) + 0.065 * t, (1.62 * t - 1) };
			};
			double start = 0;
			const auto edge = [&](const double end)
			{
				const int32 n = static_cast<int32>(std::ceil((end - start) * detail * 2));
				for (int32 i = 0; i < n; ++i)
				{
					side << point(std::lerp(start, end, static_cast<double>(i) / n), 0);
				}
			};
			for (int32 i = 0; i < count; ++i)
			{
				const double u = (0.12 + (i + Random(0.25, 0.75, rng)) * 0.8 / count);
				const double gap = Random(0.07, 0.18, rng) / (count + 1);
				const double depth = Random(0.34, 0.9, rng);
				edge(u - gap);
				const int32 n = (detail / 2);
				for (int32 j = -n; j < n; ++j)
				{
					const double t = (static_cast<double>(j) / n);
					side << point((u + gap * t), (depth * (1 - std::abs(t))));
				}
				start = (u + gap);
			}
			edge(1);
			side << point(1, 0) << Vec2{ 0.035, 1 };
		}

		// Register each edge at its first covered subrow. Only edges still crossing
		// the scanline carry over to the next one. Winding keeps overlaps opaque.
		struct InkMask
		{
			static constexpr int32 Samples = 16;

			struct Edge
			{
				double x, slope;
				int32 end, winding, next;
			};

			Vec2 scale;
			Array<int32> heads;
			Array<Edge> edges;

			explicit InkMask(const Size size, const int32 spikes)
				: scale{ double(size.x), double(size.y * Samples) }
				, heads(size.y * Samples, -1)
			{
				edges.reserve(spikes * 128);
			}

			void add(const std::span<const Vec2> path)
			{
				const auto project = [&](const Vec2 p) { return ((Vec2{ 0.5, 0.5 } + p * ShapeRadius) * scale); };
				Vec2 a = project(path.back());
				for (const Vec2 p : path)
				{
					const Vec2 b = project(p);
					const int32 first = Max(0, static_cast<int32>(std::ceil(Min(a.y, b.y) - 0.5)));
					const int32 end = Min(static_cast<int32>(heads.size()), static_cast<int32>(std::ceil(Max(a.y, b.y) - 0.5)));
					if (first < end)
					{
						const double slope = ((b.x - a.x) / (b.y - a.y));
						const double x = (a.x + (first + 0.5 - a.y) * slope);
						edges.push_back({ x, slope, end, (a.y < b.y ? 1 : -1), heads[first] });
						heads[first] = static_cast<int32>(edges.size() - 1);
					}
					a = b;
				}
			}

			void write(const MutableImageView dst)
			{
				Array<double> delta(dst.width() + 2);
				Array<Edge*> active;
				active.reserve(32);
				for (int32 y = 0; y < dst.height(); ++y)
				{
					delta.fill(0);
					for (int32 sub = y * Samples; sub < (y + 1) * Samples; ++sub)
					{
						for (int32 i = heads[sub]; 0 <= i; i = edges[i].next)
						{
							active.push_back(&edges[i]);
						}

						std::sort(active.begin(), active.end(), [](const Edge* a, const Edge* b) { return (a->x < b->x); });
						int32 winding = 0;
						size_t keep = 0;
						for (Edge* edge : active)
						{
							// Split each span boundary across two adjacent differences.
							// Their prefix sum gives the exact horizontal coverage.
							const bool entering = (winding == 0);
							winding += edge->winding;
							if (entering || (winding == 0))
							{
								const double x = Clamp(edge->x, 0.0, scale.x);
								const int32 i = static_cast<int32>(x);
								const double sign = (entering ? 1.0 : -1.0);
								const double fraction = ((x - i) * sign);
								delta[i] += (sign - fraction);
								delta[i + 1] += fraction;
							}
							if (sub + 1 < edge->end)
							{
								edge->x += edge->slope;
								active[keep++] = edge;
							}
						}
						active.resize(keep);
					}

					Color* out = dst[y];
					double coverage = 0;
					for (int32 x = 0; x < dst.width(); ++x)
					{
						coverage += delta[x];
						const auto a = static_cast<uint8>(coverage * (255.0 / Samples) + 0.5);
						out[x] = Color{ a, a };
					}
				}
			}
		};

		template <size_t Count>
		[[nodiscard]]
		const std::array<Vec2, Count>& InkCircle() noexcept
		{
			static const auto points = []()
			{
				std::array<Vec2, Count> result;
				for (size_t i = 0; i < Count; ++i)
				{
					result[i] = Vec2{ 1, 0 }.rotated(Math::TwoPi * i / Count);
				}
				return result;
			}();
			return points;
		}

		// Each rim point combines ten harmonics. Expand about a nearby sample
		// with |t| < 2 pi / 512, keeping the cubic remainder below 1e-9.
		[[nodiscard]]
		double InkSin(const double angle) noexcept
		{
			constexpr int32 Period = 512;
			const int32 i = static_cast<int32>(angle * (Period / Math::TwoPi));
			const auto [c, s] = InkCircle<Period>()[i & (Period - 1)];
			const double t = (angle - i * (Math::TwoPi / Period));
			return (s + t * (c - t * (0.5 * s + t * (c / 6.0))));
		}

		struct InkJet
		{
			double speed, release, length;

			// Work in arc length and distance from the rim. A weak jet swells
			// gently; a faster one stretches to a neck and a rounded tip.
			void append(LineString& rim, const double left, const double right, const double spread, DefaultRNG& rng) const
			{
				const Vec2 a{ -left, 0 }, b{ right, 0 }, tip{ 0, length };
				const Vec2 from{ -(0.19 + 0.60 * rng.generateReal()) * left, 0 };
				const Vec2 to{ (0.21 + 0.62 * rng.generateReal()) * right, 0 };
				const double radius = (0.026 + 0.037 * rng.generateReal());
				if (speed < 0.44)
				{
					AppendCurve(rim, Bezier3{ a, from, { -left * 0.51, length }, tip }, 32);
					AppendCurve(rim, Bezier3{ tip, { right * 0.51, length }, to, b }, 32);
					return;
				}

				const double cap = (Min(radius, Min(0.33 * length, 0.96 * Min(left, right))) * (1 - 0.42 * release));
				const double neck = (length - 2.03 * cap);
				const double center = (length - cap);
				const double w = (Clamp(0.92 - 0.9 * spread * speed - 0.31 * release, 0.34, 0.98) * cap);
				const Vec2 l{ -w, neck }, r{ w, neck }, p{ -cap, center }, q{ cap, center };
				AppendCurve(rim, Bezier3{ a, from, { -w, neck * 0.54 }, l }, 28);
				AppendCurve(rim, Bezier3{ l, { -w, neck + 0.53 * cap }, { -cap, center - 0.56 * cap }, p }, 10);
				AppendCurve(rim, Bezier3{ p, { -cap, center + 0.552 * cap }, { -0.552 * cap, length }, tip }, 12);
				AppendCurve(rim, Bezier3{ tip, { 0.552 * cap, length }, { cap, center + 0.552 * cap }, q }, 12);
				AppendCurve(rim, Bezier3{ q, { cap, center - 0.56 * cap }, { w, neck + 0.53 * cap }, r }, 10);
				AppendCurve(rim, Bezier3{ r, { w, neck * 0.54 }, to, b }, 28);
			}

			// Launch droplets along the final part of the jet. Within one spray,
			// the farther droplets get smaller and fan out over a wider angle.
			void addDrops(InkMask& mask, const auto& map, const auto& warp, const double spread,
				const double scale, DefaultRNG& rng) const
			{
				const Vec2 tip = map({ 0, length });
				const Vec2 axis = (tip - map({ 0, length * 0.74 })).normalized();
				const int32 count = static_cast<int32>(0.25 + 0.95 * rng.generateReal() + 1.95 * speed + 0.88 * release);
				const double size = (scale * (0.023 + 0.068 * speed) * (0.46 + 0.66 * release));
				for (int32 j = 0; j < count; ++j)
				{
					const double t = ((j + 0.5 + 0.42 * rng.generateReal()) / count);
					const double r = (size * (1.15 - 0.74 * t) * (0.44 + 0.77 * rng.generateReal()));
					const double aspect = (1.0 + 0.52 * speed * rng.generateReal());
					const double scatter = ((rng.generateReal() - 0.5) * (0.18 + 1.34 * t));
					// Consume the same draws even at zero spread so the next jet stays put.
					if ((spread == 0) || ((speed < 0.38) && (release < 0.6)))
					{
						continue;
					}

					const Vec2 dir = axis.rotated(scatter);
					const double flight = (spread * (0.12 + 0.42 * speed) * (0.19 + 0.81 * t));
					const double limit = Max(0.002, 1.117 - tip.length() - aspect * r);
					const Vec2 pos = (tip + dir * (flight / std::sqrt(1 + Math::Square(flight / limit))));
					std::array<Vec2, 48> drop;
					const auto& circle = InkCircle<48>();
					for (size_t k = 0; k < drop.size(); ++k)
					{
						drop[k] = warp(pos + r * (dir * (aspect * circle[k].x) + dir.rotated90() * circle[k].y));
					}
					mask.add(drop);
				}
			}
		};

		// Integrate a soft grain profile (1 - t²) on each axis. Pixel centers
		// alone would miss grains smaller than a pixel or crossing a corner.
		[[nodiscard]]
		constexpr double GrainIntegral(const double position) noexcept
		{
			const double t = Clamp(position, -1.0, 1.0);
			return (t * (1 - t * t / 3));
		}

		void AddGrain(const MutableImageView dst, const Vec2 pos, const Vec2 axes, const double opacity, double& carry)
		{
			const Point start = (pos - axes).asPoint();
			const Vec2 end = (pos + axes);
			const Vec2 inv{ 1 / axes.x, 1 / axes.y };
			const double weight = (opacity * axes.x * axes.y);
			double top = GrainIntegral(-1);
			for (int32 y = start.y; y < end.y; ++y)
			{
				const double bottom = GrainIntegral((y + 1 - pos.y) * inv.y);
				const double rowWeight = (weight * (bottom - top));
				top = bottom;
				Color* row = dst[y];
				double left = GrainIntegral(-1);
				for (int32 x = start.x; x < end.x; ++x)
				{
					const double right = GrainIntegral((x + 1 - pos.x) * inv.x);
					const double alpha = (rowWeight * (right - left));
					left = right;
					// Carry fractional coverage across grains instead of rounding
					// each faint contribution to zero or allocating a float image.
					const double added = ((255 - row[x].a) * alpha + carry);
					const int32 whole = static_cast<int32>(added);
					carry = (added - whole);
					const auto a = static_cast<uint8>(row[x].a + whole);
					row[x] = Color{ a, a };
				}
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Star
	//
	////////////////////////////////////////////////////////////////

	Image Star(const int32 size, const StarOptions& options)
	{
		Image result{ size };
		Star(result, options);
		return result;
	}

	bool Star(const MutableImageView dst, const StarOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		const int32 points = Clamp(options.points, 3, 32);
		const double angle = (Math::Pi / points);
		const auto side = StarSide(options, angle, Detail(dst));
		const size_t segments = (side.size() - 1);
		LineString outline;
		outline.reserve(points * segments * 2);
		for (int32 i = 0; i < points; ++i)
		{
			const Vec2 x = Vec2{ 1, 0 }.rotated(2 * angle * i);
			const Vec2 y = x.rotated90();
			for (size_t j = segments; 0 < j; --j)
			{
				outline << (y * side[j].y - x * side[j].x);
			}
			for (size_t j = 0; j < segments; ++j)
			{
				outline << (y * side[j].y + x * side[j].x);
			}
		}
		return Mask(dst, outline, options.roughness, options.seed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Petal
	//
	////////////////////////////////////////////////////////////////

	Image Petal(const int32 size, const PetalOptions& options)
	{
		Image result{ size };
		Petal(result, options);
		return result;
	}

	bool Petal(const MutableImageView dst, const PetalOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		LineString outline;
		if (0 < options.width)
		{
			const double notch = Clamp(options.notch, 0.0, 1.0);
			const int32 detail = Detail(dst);
			outline.reserve(detail * 4);
			AppendCurve(outline, Bezier3{ { 0, -1 + 0.42 * notch }, { 0.56 - 0.46 * notch, -1 - 0.23 * notch },
				{ 1, -0.76 - 0.22 * notch }, { 1, -0.30 } }, detail);
			AppendCurve(outline, Bezier3{ { 1, -0.30 }, { 1, 0.30 }, { 0.34, 0.77 }, { 0, 1 } }, detail);
			outline << Vec2{ 0, 1 };
			ReflectSide(outline);
		}
		return BotanicalMask(dst, outline, options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Leaf
	//
	////////////////////////////////////////////////////////////////

	Image Leaf(const int32 size, const LeafOptions& options)
	{
		Image result{ size };
		Leaf(result, options);
		return result;
	}

	bool Leaf(const MutableImageView dst, const LeafOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		LineString outline;
		if (0 < options.width)
		{
			const int32 detail = Detail(dst);
			outline.reserve(detail * 4);
			AppendCurve(outline, Bezier3{ { 0, -1 }, { 0.83, -0.34 }, { 1.75, 0.34 }, { 0, 1 } }, (detail * 2));
			outline << Vec2{ 0, 1 };
			ReflectSide(outline);
		}
		return BotanicalMask(dst, outline, options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Feather
	//
	////////////////////////////////////////////////////////////////

	Image Feather(const int32 size, const FeatherOptions& options)
	{
		Image result{ size };
		Feather(result, options);
		return result;
	}

	bool Feather(const MutableImageView dst, const FeatherOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		LineString outline;
		if (0 < options.width)
		{
			DefaultRNG rng{ options.seed };
			const int32 splits = Clamp(options.splits, 0, 24);
			const int32 detail = Detail(dst);
			LineString other;
			FeatherSide(outline, (splits / 2), detail, rng);
			FeatherSide(other, ((splits + 1) / 2), detail, rng);
			outline.reserve(outline.size() + other.size());
			for (size_t j = (other.size() - 1); 0 < j; --j)
			{
				outline << Vec2{ -0.78 * other[j].x, other[j].y };
			}
			Bend(outline, options.width, options.bend);
		}
		return Mask(dst, outline);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Ink
	//
	////////////////////////////////////////////////////////////////

	Image Ink(const int32 size, const InkOptions& options)
	{
		Image result{ size };
		Ink(result, options);
		return result;
	}

	bool Ink(const MutableImageView dst, const InkOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		DefaultRNG rng{ options.seed };
		constexpr int32 MaxSpikes = 32;
		const int32 spikes = Clamp(options.spikes, 3, MaxSpikes);
		const double spread = Clamp(options.spread, 0.0, 1.0);
		const double heading = (Math::TwoPi * rng.generateReal());
		const bool negative = (rng.generateReal() < 0.5);
		const double secondary = ((1.7 + 1.2 * rng.generateReal()) * (negative ? -1 : 1));
		const double p2 = (6.28 * rng.generateReal()), p3 = (6.28 * rng.generateReal());
		const double p5 = (6.28 * rng.generateReal()), p9 = (6.28 * rng.generateReal());
		const double radius = (0.611 - 0.327 * spread);
		const Vec2 origin = Vec2{ -0.112 * spread, 0 }.rotated(heading);

		// Divide the rim into unequal arcs and concentrate them near the main jet.
		std::array<double, (MaxSpikes + 1)> edges{};
		for (int32 i = 0; i < spikes; ++i)
		{
			edges[i + 1] = (edges[i] + 0.45 + 1.55 * Math::Square(rng.generateReal()));
		}
		const double first = ((0.31 + 0.38 * rng.generateReal()) * edges[1]);
		const double step = (Math::TwoPi / edges[spikes]);
		for (int32 i = 0; i <= spikes; ++i)
		{
			const double a = (step * (edges[i] - first));
			edges[i] = (a - 0.28 * std::sin(a));
		}

		// Disturb the body and the drops in the same normalized coordinates.
		const auto warp = [&](const Vec2 p)
		{
			return p + Vec2{
				0.0052 * InkSin(29 * p.y + 18 * p.x + p2) + 0.0027 * InkSin(61 * p.y - 42 * p.x + p5),
				0.0043 * InkSin(25 * p.x - 19 * p.y + p3) + 0.0021 * InkSin(70 * p.x + 45 * p.y + p9) };
		};
		const double dropScale = (spread * Min(1.0, std::sqrt(16.0 / spikes)));
		InkMask mask{ dst.size(), spikes };
		LineString rim;
		rim.reserve(100 * spikes);
		for (int32 i = 0; i < spikes; ++i)
		{
			const double angle = (i ? std::lerp(edges[i], edges[i + 1], 0.28 + 0.44 * rng.generateReal()) : 0);
			const double bias = (0.55 * Math::Square(Math::Square(0.5 + 0.5 * std::cos(angle)))
				+ 0.21 * Math::Square(0.5 + 0.5 * std::cos(angle - secondary)));
			const double speed = (i ? Min(0.95, 0.12 + bias + 0.56 * Math::Square(rng.generateReal())) : 1.0);
			const double release = rng.generateReal();
			const double drift = ((rng.generateReal() - 0.5) * 0.34 - 0.30 * std::sin(angle));
			const double length = ((0.033 + 0.082 * speed + spread * (0.022 + 0.59 * Math::Square(speed))) * (1.04 - 0.21 * release));
			const auto map = [&](const Vec2 p)
			{
				const double a = (angle + (p.x + drift * p.y) / (radius + p.y));
				const double r = (radius * (1 + 0.105 * InkSin(2 * a + p2) + 0.075 * InkSin(3 * a + p3)
					+ 0.056 * InkSin(5 * a + p5) + 0.036 * InkSin(9 * a + p9)) + p.y);
				return (origin + r * Vec2{ InkSin(heading + a + Math::HalfPi), InkSin(heading + a) });
			};

			const InkJet jet{ speed, release, length };
			const size_t begin = rim.size();
			jet.append(rim, radius * (angle - edges[i]), radius * (edges[i + 1] - angle), spread, rng);
			for (size_t j = begin; j < rim.size(); ++j)
			{
				rim[j] = warp(map(rim[j]));
			}
			jet.addDrops(mask, map, warp, spread, dropScale, rng);
		}
		mask.add(rim);
		mask.write(dst);
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Blob
	//
	////////////////////////////////////////////////////////////////

	Image Blob(const int32 size, const BlobOptions& options)
	{
		Image result{ size };
		Blob(result, options);
		return result;
	}

	bool Blob(const MutableImageView dst, const BlobOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		DefaultRNG rng{ options.seed };
		const int32 lobes = Clamp(options.lobes, 2, 12);
		const double strength = Clamp(options.irregularity, 0.0, 1.0);
		const double depth = Min(0.35, (1.7 / lobes));
		const double oval = Random(Math::TwoPi, rng);
		const double skew = Random(Math::TwoPi, rng);
		const double start = Random(Math::TwoPi, rng);
		const double bias = Random(Math::TwoPi, rng);

		// Low harmonics reshape the body and vary both spacing and depth of
		// the smaller lobes. A positive periodic radius keeps a single smooth outline.
		const int32 samples = (16 * Detail(dst));
		LineString outline;
		outline.reserve(samples);
		for (int32 i = 0; i < samples; ++i)
		{
			const double angle = (Math::TwoPi * i / samples);
			const double wave = std::sin(2 * angle + oval);
			const double body = (0.14 + 0.09 * wave + 0.05 * std::cos(3 * angle + skew));
			const double valley = (0.5 + 0.5 * std::sin(lobes * angle + 0.68 * wave + start));
			const double inset = (depth * (0.7 + 0.3 * std::cos(angle + bias)) * valley * (0.6 + 0.4 * valley));
			const double radius = (1 - strength * (body + inset));
			outline << Vec2{ 0, -radius }.rotated(angle);
		}
		return Mask(dst, outline);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Dust
	//
	////////////////////////////////////////////////////////////////

	Image Dust(const int32 size, const DustOptions& options)
	{
		Image result{ size };
		Dust(result, options);
		return result;
	}

	bool Dust(const MutableImageView dst, const DustOptions& options)
	{
		if (not dst)
		{
			return false;
		}

		dst.fill(Color{ 0, 0 });
		const int32 count = Clamp(options.count, 0, 2048);
		if ((count == 0) || (options.grainSize <= 0))
		{
			return true;
		}

		DefaultRNG rng{ options.seed };
		const Vec2 center = (dst.size() * 0.5);
		// The entire footprint of every grain must be inside the view.
		constexpr double MaxGrainSize = 0.12;
		static_assert((ShapeRadius + MaxGrainSize * 0.5) < 0.5);
		const Vec2 extent = (dst.size() * (ShapeRadius * Clamp(options.spread, 0.0, 1.0)));
		const Vec2 maxAxes = (center * Min(options.grainSize, MaxGrainSize));
		double carry = 0.5;
		for (int32 i = 0; i < count; ++i)
		{
			// Smoothly taper the number of grains per unit area as (1 - r²)².
			const double radius = std::sqrt(1 - std::cbrt(rng.generateReal()));
			const double angle = Random(Math::TwoPi, rng);
			const Vec2 pos = (center + Vec2{ 0, -radius }.rotated(angle) * extent);
			const Vec2 axes = (maxAxes * Random(0.35, 1.0, rng));
			const double opacity = Random(0.4, 1.0, rng);
			AddGrain(dst, pos, axes, opacity, carry);
		}
		return true;
	}
}
