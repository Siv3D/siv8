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
# include <cmath>
# include <Siv3D/ParticleImageShapes.hpp>
# include <Siv3D/BezierCurves.hpp>
# include <Siv3D/Ellipse.hpp>
# include <Siv3D/Geometry2D/Jitter.hpp>
# include <Siv3D/ImageMask.hpp>
# include <Siv3D/Random.hpp>
# include <Siv3D/ShapeMask.hpp>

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
					.seed = seed, .roughness = std::min(roughness, 1.0), .segmentLength = 3,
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
			return std::max(12, static_cast<int32>(std::ceil(std::sqrt(2.0 * std::max(dst.width(), dst.height())))));
		}

		// Trim each end of a quadratic independently. Projecting its control point onto
		// the symmetry axis gives a round cap tangent to both the edge and its reflection.
		[[nodiscard]]
		LineString StarSide(const StarOptions& options, const double angle, const int32 detail)
		{
			const double radius = std::clamp(options.innerRadius, 0.05, 1.0);
			const Vec2 tip{ 0, -1 };
			const Vec2 axis = tip.rotated(angle);
			const Vec2 valley = (axis * radius);
			const Vec2 inward{ 0, -std::min(0.95, (radius / -axis.y)) };
			const Vec2 outward = tip.rotated(angle * 0.62);
			const Vec2 control = tip.lerp(valley, 0.5).lerp((options.bulge < 0 ? inward : outward),
				std::min(std::abs(options.bulge), 1.0));
			const Bezier2 edge{ tip, control, valley };
			const double a = (0.48 * std::clamp(options.tipRoundness, 0.0, 1.0));
			const double b = (0.48 * std::clamp(options.valleyRoundness, 0.0, 1.0));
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
			const double amount = std::clamp(bend, -1.0, 1.0);
			const double scale = (std::min(width, 1.0) * (1 - 0.13 * std::abs(amount)));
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
			const double roughness = (std::clamp(options.roughness, 0.0, 1.0) * std::min(1.0, 4 * options.width));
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

		// Reuse a small transparent tile so compositing the drops preserves the
		// antialiased edges of both the main splash and the surrounding droplets.
		void AddDrops(const MutableImageView dst, const int32 spikes, const double start, const double spread, DefaultRNG& rng)
		{
			const Vec2 scale = (dst.size() * ShapeRadius);
			const Vec2 center = (dst.size() * 0.5);
			const Vec2 maxAxes = (scale * (0.075 * spread));
			const Point margin = (maxAxes.asPoint() + Point{ 2, 2 });
			Image tile{ margin * 2 };
			const double step = (Math::TwoPi / spikes);
			for (int32 i = 0; i < spikes; ++i)
			{
				if ((i % 2) && (rng.generateReal() < 0.65))
				{
					continue;
				}
				const double direction = (start + (i + Random(-0.18, 0.18, rng)) * step);
				const Vec2 pos = (center + Vec2{ 0, -Random(0.69, 1.02, rng) }.rotated(direction) * scale);
				const Point origin = (pos.asPoint() - margin);
				tile.fill(Color{ 0, 0 });
				Ellipse{ pos - origin, maxAxes * Random(0.25, 1.0, rng) }.overwrite(tile, Palette::White);
				ImageProcessing::SourceOver(tile, dst, origin);
			}
		}

		// Integrate a soft grain profile (1 - t²) on each axis. Pixel centers
		// alone would miss grains smaller than a pixel or crossing a corner.
		[[nodiscard]]
		constexpr double GrainIntegral(const double position) noexcept
		{
			const double t = std::clamp(position, -1.0, 1.0);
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

		const int32 points = std::clamp(options.points, 3, 32);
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
			const double notch = std::clamp(options.notch, 0.0, 1.0);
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
			const int32 splits = std::clamp(options.splits, 0, 24);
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
		const int32 spikes = std::clamp(options.spikes, 3, 32);
		const double spread = std::clamp(options.spread, 0.0, 1.0);
		const double angle = (Math::TwoPi / spikes);
		const double base = (0.61 - 0.27 * spread);
		const double start = Random(0.0, angle, rng);
		const int32 detail = Detail(dst);
		LineString outline;
		outline.reserve(3 * detail * spikes);
		const Vec2 first = Vec2{ 0, -base }.rotated(start);
		Vec2 left = first;
		double from = start;
		for (int32 i = 0; i < spikes; ++i)
		{
			const bool last = (i + 1 == spikes);
			const double to = (last ? start + Math::TwoPi : start + (i + 1 + Random(-0.22, 0.22, rng)) * angle);
			const Vec2 right = (last ? first : Vec2{ 0, -base * Random(0.74, 1.23, rng) }.rotated(to));
			const Vec2 axis = Vec2{ 0, -1 }.rotated(std::lerp(from, to, Random(0.32, 0.68, rng)));
			const double length = (base + 0.16 + spread * Random(-0.03, 0.50, rng));
			const double radius = (std::min(0.09, ((to - from) * 0.12)) * Random(0.5, 1.0, rng) * (1 - 0.32 * spread));
			const Vec2 neck = (axis * (length - radius * 1.38));
			const Vec2 bulb = (axis * radius);
			const Vec2 tangent = bulb.rotated90();
			const Vec2 a = (neck - 0.46 * tangent);
			const Vec2 b = (neck + 0.46 * tangent);
			const double reach = ((to - from) * (0.18 + 0.22 * spread));
			AppendCurve(outline, Bezier3{ left, left + left.rotated90() * reach,
				neck - 0.8 * bulb, a }, detail);
			AppendCurve(outline, Bezier3{ a, neck - tangent * 1.52 + bulb * 1.84,
				neck + tangent * 1.52 + bulb * 1.84, b }, detail);
			AppendCurve(outline, Bezier3{ b, neck - 0.8 * bulb,
				right - right.rotated90() * reach, right }, detail);
			left = right;
			from = to;
		}
		Mask(dst, outline);
		if (0 < spread)
		{
			AddDrops(dst, spikes, start, spread, rng);
		}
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
		const int32 lobes = std::clamp(options.lobes, 2, 12);
		const double strength = std::clamp(options.irregularity, 0.0, 1.0);
		const double depth = std::min(0.35, (1.7 / lobes));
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
		const int32 count = std::clamp(options.count, 0, 2048);
		if ((count == 0) || (options.grainSize <= 0))
		{
			return true;
		}

		DefaultRNG rng{ options.seed };
		const Vec2 center = (dst.size() * 0.5);
		// The entire footprint of every grain must be inside the view.
		constexpr double MaxGrainSize = 0.12;
		static_assert((ShapeRadius + MaxGrainSize * 0.5) < 0.5);
		const Vec2 extent = (dst.size() * (ShapeRadius * std::clamp(options.spread, 0.0, 1.0)));
		const Vec2 maxAxes = (center * std::min(options.grainSize, MaxGrainSize));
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
