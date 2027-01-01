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
# include <cassert>
# include <cmath>
# include <utility>
# include <vector>
# include <Siv3D/ProceduralImageGem.hpp>
# include "GemGeometry.hpp"
# include "GemPalette.hpp"

namespace s3d::ProceduralImage::inline v1::detail::gem
{
	// A signed interval also models a fading light band (end < start).
	[[nodiscard]] inline double Ramp(double start, double end, double t)
	{
		const double u = Math::Saturate((t - start) / (end - start));
		return u * u * (3 - 2 * u);
	}

	[[nodiscard]] inline double Square(double x)
	{
		return x * x;
	}

	[[nodiscard]] inline Vec3 Mix(Vec3 a, Vec3 b, double t)
	{
		return a.lerp(b, Math::Saturate(t));
	}

	// A parallel bundle meeting one plane shares both directions and
	// the unpolarized Fresnel reflectance.
	struct Boundary
	{
		Vec3 reflected, transmitted;
		double reflectance;
		bool totalInternalReflection;
	};

	// n points into the incident medium. eta = incident IOR / transmitted IOR.
	[[nodiscard]]
	inline Boundary SplitLight(Vec3 d, Vec3 n, double eta)
	{
		const double ci = Math::Saturate(-d.dot(n));
		const Vec3 reflected = d + n * (2 * ci);
		const double k = 1 - eta * eta * (1 - ci * ci);
		if (k <= 0.0)
		{
			return { reflected, {}, 1.0, true };
		}
		const double ct = std::sqrt(k);
		const double rs = (eta * ci - ct) / (eta * ci + ct);
		const double rp = (ci - eta * ct) / (ci + eta * ct);
		return { reflected, d * eta + n * (eta * ci - ct), 0.5 * (rs * rs + rp * rp), false };
	}

	// A large studio strip plus a bright floor. Return a single light level,
	// so changing the pigment never introduces a complementary RGB fringe.
	inline double Studio(Vec3 p, Vec3 d)
	{
		const Vec3 r = (d + p * 0.42).normalized();
		const double bar = r.x * 0.79 + r.y * 0.52 - r.z * 0.32;
		return 0.08 + 0.51 * Ramp(0.27, 0.84, r.y) + 0.35 * Ramp(0.19, 0.74, -r.y) + 1.24 * Ramp(0.32, 0.10, std::abs(bar + 0.19)) +
			   0.78 * Ramp(0.15, 0.075, std::abs(bar - 0.57));
	}

	// Each 4 x 4 pixel tile contains up to 16 x 16 samples. Subdivision never changes
	// a ray's coordinates, evaluation order inside a path, or attenuation.
	constexpr int32 side = 16, capacity = side * side;
	// A fractured blank has at most 14 corners (7 initial, 3 truncations,
	// 4 chip vertices), 8 triangles per corner and at most 7 crown planes.
	// A convex hull of at most 26 vertices has at most 48 faces.
	constexpr int32 maxFaces = 8 * 14 + 7;
	constexpr int32 maxBounces = 5;
	constexpr double minWeight = 0.02;
	constexpr double glassIOR = 1.53;
	constexpr double reflectionContrast = 0.60;

	struct Box
	{
		Vec3 lo{ 1e20, 1e20, 1e20 }, hi{ -1e20, -1e20, -1e20 };

		void add(Vec3 p)
		{
			lo = { std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z) };
			hi = { std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) };
		}

		static Box bounds(const Triangle& t)
		{
			Box b;
			b.add(t.a);
			b.add(t.a + t.ab);
			b.add(t.a + t.ac);
			// contains() permits an absolute slack in unnormalized barycentrics.
			const Vec3 area = t.ab.cross(t.ac);
			const Vec3 margin = (b.hi - b.lo) * (2.e-12 / area.dot(area)) + Vec3{ 1e-8, 1e-8, 1e-8 };
			b.lo = b.lo - margin;
			b.hi = b.hi + margin;
			return b;
		}
	};

	inline Vec3 AbsComponents(Vec3 p)
	{
		return { std::abs(p.x), std::abs(p.y), std::abs(p.z) };
	}

	struct Facet
	{
		Boundary boundary;
		double direction, spec;
	};

	struct Surface
	{
		Vec2 q, uv;
		double edge;
		Hit top;
	};

	struct Ray
	{
		Vec3 p;
		double weight, light;
		int32 next;

		void advance(const Vec3 direction, const double distance) noexcept
		{
			p += (direction * distance);
			weight *= std::exp(-0.13 * distance);
		}

		void exit(const Boundary& boundary) noexcept
		{
			if (not boundary.totalInternalReflection)
			{
				light += (weight * (1 - boundary.reflectance) * Studio(p, boundary.transmitted));
				weight *= boundary.reflectance;
			}
		}
	};

	struct Bundle
	{
		int32 head = -1;
		int32 count = 0;
	};

	// Linked lists share the sample storage. Each depth records just the
	// non-empty lists, so the next tile can reuse this work space.
	struct Work
	{
		Ray rays[capacity];
		Bundle buckets[maxBounces + 1][maxFaces];
		int32 ids[maxBounces + 1][maxFaces];
		int32 used[maxBounces + 1]{};

		void add(int32 layer, int32 id, int32 ray)
		{
			auto& b = buckets[layer][id];
			if (b.count == 0)
			{
				ids[layer][used[layer]++] = id;
			}
			++b.count;
			rays[ray].next = b.head;
			b.head = ray;
		}

		Bundle pop(int32 layer, int32& id)
		{
			id = ids[layer][--used[layer]];
			return std::exchange(buckets[layer][id], Bundle{});
		}
	};

	struct Candidate
	{
		int32 id;
		double den;
	};

	struct PieceData
	{
		const Piece& piece;
		const Cut& cut;
		Facet facets[maxFaces];
		Box bounds[maxFaces];
		Vec2 lo, hi;
		bool sharedEdge;
		int32 triangleCount, planeCount;

		explicit PieceData(const Piece& g)
			: piece(g)
			, cut(g.cut)
			, lo{ 10, 10 }
			, hi{ -10, -10 }
			, sharedEdge(true)
			, triangleCount(static_cast<int32>(cut.triangles.size()))
			, planeCount(static_cast<int32>(cut.planes.size()))
		{
			assert(planeCount <= maxFaces);
			for (int32 i = 0; i < planeCount; ++i)
			{
				const Vec3 n = cut.planes[i].n;
				if (n.z > 1e-12)
				{
					facets[i] = { SplitLight({ 0, 0, -1 }, n, 1.0 / glassIOR), n.dot(Vec3{ -0.68, -0.73, 0 }),
						std::pow(Math::Saturate(n.dot(Vec3{ -0.47, -0.46, 0.754 }.normalized())), 18.0) };
				}
				if (i < triangleCount)
				{
					bounds[i] = Box::bounds(cut.triangles[i]);
				}
			}
			if (triangleCount && cut.planes.size() == cut.triangles.size())
			{
				const auto& outline = cut.outline;
				sharedEdge = false;
				for (size_t i = 0; i < outline.size(); ++i)
				{
					const Vec2 a = outline[i];
					lo.x = std::min(lo.x, a.x);
					lo.y = std::min(lo.y, a.y);
					hi.x = std::max(hi.x, a.x);
					hi.y = std::max(hi.y, a.y);
				}
			}
		}

		// For convex stones all entry/exit depths are affine for a given
		// parallel bundle. Reject planes beyond the nearest upper bound.
		// For fractured stones discard only disjoint expanded triangle boxes.
		int32 camera(Vec2 minQ, Vec2 maxQ, Candidate* out) const
		{
			int32 count = 0;
			if (triangleCount)
			{
				for (int32 i = 0; i < triangleCount; ++i)
				{
					const auto& f = cut.planes[i];
					const auto& b = bounds[i];
					if (f.n.z > 1e-12 && b.lo.x <= maxQ.x && b.hi.x >= minQ.x && b.lo.y <= maxQ.y && b.hi.y >= minQ.y)
					{
						out[count++] = { i, -f.n.z };
					}
				}
				return count;
			}
			const Vec3 mid = Lift((minQ + maxQ) * 0.5, 0), half = Lift((maxQ - minQ) * 0.5, 0);
			double high = 1e30;
			for (int32 i = 0; i < planeCount; ++i)
			{
				const auto& f = cut.planes[i];
				if (f.n.z <= 1e-12)
				{
					continue;
				}
				const double c = f.h - f.n.dot(mid);
				const double h = AbsComponents(f.n).dot(half) + 1e-10;
				const double nearZ = (c - h) / f.n.z;
				if (nearZ > high)
				{
					continue;
				}
				high = std::min(high, (c + h) / f.n.z);
				out[count++] = { i, nearZ };
			}
			// A point inside a convex silhouette has its lower surface
			// strictly below the top except on the outline. Check that case
			// via the reference if necessary.
			int32 keep = 0;
			for (int32 j = 0; j < count; ++j)
			{
				if (out[j].den <= high)
				{
					out[keep++] = out[j];
				}
			}
			return keep;
		}

		Hit entry(Vec2 q, double distance, const Candidate* list, int32 count) const
		{
			Hit best;
			if (not triangleCount)
			{
				if (distance < 1e-8 || not count)
				{
					return cut.convexEntry(q.x, q.y);
				}
				for (int32 j = 0; j < count; ++j)
				{
					const int32 i = list[j].id;
					const auto& f = cut.planes[i];
					const double z = (f.h - (f.n.x * q.x + f.n.y * q.y)) / f.n.z;
					if (z < best.t)
					{
						best = { i, z };
					}
				}
				return best;
			}
			const Vec3 p = Lift(q, 2);
			for (int32 j = 0; j < count; ++j)
			{
				const int32 i = list[j].id;
				const auto& f = cut.planes[i];
				const double t = (f.h - f.n.dot(p)) / list[j].den;
				if (t <= 1.e-10 || t >= best.t)
				{
					continue;
				}
				if (cut.triangles[i].contains(Lift(q, 2 - t)))
				{
					best = { i, t };
				}
			}
			best.t = 2 - best.t;
			if (best.id >= 0 && best.t > 0)
			{
				for (int32 i = triangleCount; i < planeCount; ++i)
				{
					const auto& f = cut.planes[i];
					const double z = (f.h - f.n.x * q.x - f.n.y * q.y) / f.n.z;
					if (z < best.t)
					{
						best = { i, z };
					}
				}
			}
			return best;
		}

		// All origins of the next bundle lie in box. Bound distance to a
		// candidate plane by center +/- support radius, then bound its hit
		// points. This includes the space between samples on concave cuts.
		int32 filter(const Box& box, Vec3 dir, int32 skip, Candidate* out) const
		{
			const Vec3 center = (box.lo + box.hi) * 0.5, half = (box.hi - box.lo) * 0.5;
			const Vec3 spread = AbsComponents(dir);
			double upper = 1e30;
			int32 count = 0;
			double tmin[maxFaces];
			for (int32 i = 0; i < planeCount; ++i)
			{
				const auto& f = cut.planes[i];
				const double den = f.n.dot(dir);
				if (den <= 1e-12 || i == skip)
				{
					continue;
				}
				const double d = f.h - f.n.dot(center);
				const double radius = AbsComponents(f.n).dot(half) + 1e-10;
				if (triangleCount && d + radius <= 1e-10 * den)
				{
					continue;
				}
				if (d - radius > upper * den)
				{
					continue;
				}
				const double t = d / den;
				const double dt = radius / den;
				if (i < triangleCount)
				{
					const Box& b = bounds[i];
					const Vec3 m = center + dir * t, r = half + spread * dt;
					if (m.x + r.x < b.lo.x || m.x - r.x > b.hi.x || m.y + r.y < b.lo.y || m.y - r.y > b.hi.y ||
						m.z + r.z < b.lo.z || m.z - r.z > b.hi.z)
					{
						continue;
					}
				}
				else if (not triangleCount || d - radius > 1e-10 * den)
				{
					upper = std::min(upper, std::max(0.0, t + dt));
				}
				tmin[count] = t - dt;
				out[count++] = { i, den };
			}
			int32 keep = 0;
			for (int32 j = 0; j < count; ++j)
			{
				if (tmin[j] <= upper)
				{
					out[keep++] = out[j];
				}
			}
			return keep;
		}

		Hit intersect(Vec3 p, Vec3 dir, const Candidate* list, int32 count) const
		{
			Hit best;
			if (not triangleCount)
			{
				for (int32 j = 0; j < count; ++j)
				{
					const auto [id, den] = list[j];
					const auto& f = cut.planes[id];
					const double d = f.h - f.n.dot(p);
					if (d < best.t * den)
					{
						best = { id, std::max(0.0, d / den) };
					}
				}
				return best;
			}
			for (int32 j = 0; j < count; ++j)
			{
				const auto [id, den] = list[j];
				const auto& f = cut.planes[id];
				const double t = (f.h - f.n.dot(p)) / den;
				if (t <= 1e-10 || t >= best.t)
				{
					continue;
				}
				if (id >= triangleCount || cut.triangles[id].contains(p + dir * t))
				{
					best = { id, t };
				}
			}
			return best;
		}

		void trace(Work& w, Bundle group, Vec3 dir, int32 skip, int32 level) const
		{
			// For short lists, testing the faces directly costs less than
			// computing a bounding box and a shared candidate list.
			if (group.count < 6)
			{
				for (int32 u = group.head; u != -1; u = w.rays[u].next)
				{
					auto& ray = w.rays[u];
					int32 id = skip;
					Vec3 d = dir;
					for (int32 k = level; k < maxBounces && ray.weight > minWeight; ++k)
					{
						const auto h = cut.next(ray.p, d, id);
						if (h.id < 0)
						{
							break;
						}
						id = h.id;
						ray.advance(d, h.t);
						const auto b = SplitLight(d, -cut.planes[id].n, glassIOR);
						ray.exit(b);
						d = b.reflected;
					}
				}
				return;
			}
			Box box;
			for (int32 u = group.head; u != -1; u = w.rays[u].next)
			{
				box.add(w.rays[u].p);
			}
			Candidate list[maxFaces];
			const int32 count = filter(box, dir, skip, list);
			const int32 child = level + 1;
			for (int32 u = group.head; u != -1;)
			{
				auto& ray = w.rays[u];
				const int32 next = ray.next;
				const Hit h = intersect(ray.p, dir, list, count);
				if (h.id >= 0)
				{
					ray.advance(dir, h.t);
					w.add(child, h.id, u);
				}
				u = next;
			}
			while (w.used[child])
			{
				int32 id;
				const Bundle hits = w.pop(child, id);
				const auto b = SplitLight(dir, -cut.planes[id].n, glassIOR);
				Bundle survivors;
				for (int32 u = hits.head; u != -1;)
				{
					auto& ray = w.rays[u];
					const int32 next = ray.next;
					ray.exit(b);
					if (child < maxBounces && ray.weight > minWeight)
					{
						ray.next = survivors.head;
						survivors.head = u;
						++survivors.count;
					}
					u = next;
				}
				if (survivors.count)
				{
					trace(w, survivors, b.reflected, id, child);
				}
			}
		}

		Vec3 shade(const GemPalette& ramp, const Surface& s, double path) const
		{
			const Hit top = s.top;
			const Facet& face = facets[top.id];
			const Vec3 n = cut.planes[top.id].n;
			const Boundary& b = face.boundary;
			const Vec3 p = Lift(s.q, top.t);
			const bool solid = cut.wallStart >= 0;
			const bool crown = cut.onCrown(top.id);
			const double edge = s.edge;
			const Vec2 uv = s.uv;
			const double r = uv.length();
			const double rim = 1 - Ramp(0.014, 0.26, edge);
			const double direction = face.direction;
			const double key = -0.72 * uv.x - 0.695 * uv.y;
			const bool rough = (planeCount > triangleCount && triangleCount != 0);
			const bool window = solid ? (crown || (not cut.onWall(top.id) && top.id % 6 == 2)) : n.z > 0.985;
			const double inside = std::clamp((path - 0.46) * 1.6, -0.8, 1.0);
			if (cut.onWall(top.id))
			{
				// Front and back ridges catch light separately. Large planar side
				// faces stay darker than the crown so its depth reads at icon size.
				const double t = Math::Saturate(-p.z / cut.depth);
				const double shine = std::exp(-Square((t - 0.91) / 0.065));
				const double lower = Math::Saturate(0.5 + 0.55 * n.y - 0.30 * n.x);
				const double bounce = Studio(p, b.reflected);
				const double returnLight = std::exp(-Square((uv.x - 0.27) / 0.39) - Square((uv.y - 0.81) / 0.34));
				double tone = 0.091 + 0.191 * lower + 0.164 * inside * reflectionContrast + 0.10 * bounce;
				tone += 0.14 * t + 0.09 * std::exp(-Square(t / 0.12)) + 0.12 * shine * lower;
				tone += 0.315 * returnLight * t;
				return ramp(tone);
			}
			const double facet = direction > 0.43 ? 0.19 : direction > 0.02 ? 0.005 : direction > -0.39 ? -0.11 : -0.222;
			const double band = uv.y + 0.53 * uv.x;

			// Broad table over a darker bowl, with a tinted lower return.
			const double bowl = Ramp(0.33, 0.86, r);
			const double floorGlow = std::exp(-8 * Square(uv.x - 0.26) - 17 * Square(uv.y - 0.56));
			double v = 0.555 - 0.155 * uv.x - 0.068 * uv.y - 0.257 * bowl + 0.18 * floorGlow;
			if (not window)
			{
				v = 0.47 + facet + 0.08 * key + 0.10 * direction + 0.28 * floorGlow - 0.099 * rim;
			}
			v += inside * reflectionContrast * (window ? 0.109 : 0.28);
			v -= 0.078 * std::exp(-Square((uv.x - 0.69) / 0.24) - Square((uv.y + 0.045) / 0.39));
			v += 0.053 * Ramp(-0.26, -0.35, band) * Ramp(-1.24, -0.68, band);
			if (rough)
			{
				if (crown)
				{

					// A single directional key and a broad, coloured floor reflection.
					const double bounce = Studio(p, b.reflected);
					const double returnLight = Ramp(0.032, 0.41, n.y) * (0.127 + 0.07 * floorGlow);
					const double light = 0.482 - 0.055 * uv.x - 0.052 * uv.y - 0.087 * bowl + 0.072 * floorGlow +
										 0.463 * direction + 0.142 * inside * reflectionContrast + returnLight + 0.055 * bounce;
					v = light;
				}
				// Broad shadow through the deep side, with a narrow return along the heel.
				if (window)
				{
					v -= (crown ? 0.19 - 0.105 : 0.19) *
						 std::exp(-Square((uv.x - 0.257) / 0.38) - Square((uv.y + 0.65 * uv.x - 0.244) / 0.4));
				}
				v += (0.15 - 0.068 * rough) * std::exp(-Square((uv.x + 0.388) / 0.33) - Square((uv.y - 0.772) / 0.225));
			}
			// Light concentrated by the sloping lower bevel.
			const double lightSide = uv.y + 0.38 * uv.x;
			const double focus = std::exp(-Square((uv.x - 0.27) / 0.34) - Square((uv.y - 0.59) / 0.35));
			v += (0.36 - 0.154 * rough) * std::exp(-Square((edge - 0.128) / 0.13)) * Ramp(0.35, 0.86, lightSide);
			v += (0.20 - 0.048 * rough) * focus * std::exp(-Square((edge - 0.09) / 0.18));
			v += 0.201 * std::exp(-Square((edge - 0.064) / 0.05)) * Ramp(-0.3, 0.69, -key);
			const double edgeFlash = 0.22 * std::exp(-Square((edge - 0.055) / 0.026)) * Ramp(0.38, 0.86, key);
			Vec3 color = ramp(v + edgeFlash);
			const Vec3 white{ 1, 1, 1 };
			// Concentrate the white response on one upper facet.
			const double hot = std::exp(-12 * Square(uv.x + 0.48) - 10 * Square(uv.y + 0.47));
			const double spec = face.spec;
			const double selected = (top.id == cut.mainGlint ? 1.0 : 0.0);
			color = Mix(color, white, hot * 0.26 + spec * 0.42 * (0.40 + 0.6 * hot));
			color = Mix(color, white, selected * (0.19 + 0.88 * Ramp(0.09, 0.44, hot) + 0.11 * key));
			if (solid)
			{
				color = Mix(color, white, selected * (0.76 + 0.24 * Ramp(-0.67, -0.85, uv.y)));
			}
			// Slim glints across the polish, clipped at the shoulder.
			color = Mix(color, white, 0.69 * std::exp(-Square((edge - 0.046) / 0.018)) * Ramp(0.56, 0.93, key));
			// A second reflected strip narrows as it crosses the upper bevel.
			const double along = 0.82 * uv.x - 0.57 * uv.y;
			const double f = Ramp(0.04, 0.17, along) * Ramp(0.64, 0.52, along);
			const double taper = 0.041 * (1 - Ramp(0.11, 0.63, along));
			const double strip = Ramp(taper + 0.004, taper - 0.007, std::abs(edge - 0.069));
			const double whiteReflection = f * strip * Ramp(0.48, 0.85, key);
			color = Mix(color, white, 0.95 * whiteReflection);
			if (crown)
			{
				// A broken reflection across the faces. Only the facets that
				// reflect the narrow studio strip catch its rim.
				const double bright = Ramp(0.05, 0.38, direction);
				const double cross = 0.55 * b.reflected.x + 0.86 * b.reflected.y;
				const double projected = 0.55 * uv.x + 0.86 * uv.y;
				const double reflected = Ramp(0.064, 0.023, std::abs(cross + 0.54 * projected + 1.027));
				const double falloff = Ramp(-0.18, -0.52, projected) * std::exp(-Square((uv.x + 0.28) / 0.55));
				color = Mix(color, white, 0.71 * bright * reflected * falloff);
			}
			const double lowerGlint = std::exp(-Square((edge - 0.087) / 0.024)) * focus;
			color = Mix(color, ramp.colors[6], 0.69 * lowerGlint);
			return color;
		}

		// Test the final ink before tracing or computing glints. A side wall
		// can use different texture coordinates from the bevel above it.
		bool start(Vec2 q, double d, double ink, const GemPalette& palette, const Candidate* list, int32 count, Surface& surf,
			Vec3& result) const
		{
			Vec2 uv{ 2 * (q.x - cut.lowX) / (cut.highX - cut.lowX) - 1, 2 * (q.y - cut.lowY) / (cut.highY - cut.lowY) - 1 };
			auto outline = [&]()
			{
				const double key = -0.72 * uv.x - 0.695 * uv.y;
				result = Mix(palette.colors[0], palette.colors[1], 0.06 + 0.74 * Ramp(0.30, 0.97, key));
				return false;
			};
			if (d < ink && sharedEdge)
			{
				return outline();
			}
			const Hit top = entry(q, d, list, count);
			if (top.id < 0)
			{
				result = palette.colors[0];
				return false;
			}
			const bool front = triangleCount && not cut.onWall(top.id) && not sharedEdge;
			if (front)
			{
				uv = { 2 * (q.x - lo.x) / (hi.x - lo.x) - 1, 2 * (q.y - lo.y) / (hi.y - lo.y) - 1 };
			}
			if (d < ink)
			{
				return outline();
			}
			if (front)
			{
				double near2 = 100;
				Vec2 a = cut.outline.back();
				for (Vec2 v : cut.outline)
				{
					const Vec2 e = v - a, offset = q - a;
					const Vec2 delta = offset - e * Math::Saturate(offset.dot(e) / e.dot(e));
					near2 = std::min(near2, delta.dot(delta));
					a = v;
				}
				d = std::sqrt(near2);
			}
			surf = { q, uv, d, top };
			return true;
		}
	};

	struct Tile
	{
		Work work;
		Surface surface[capacity];
		Vec3 channels[capacity];
		int32 slot[capacity];
		static constexpr int32 column[] = { 1, 3, 0, 2 };
		// Refine when a single outlying probe could shift a four-point
		// average by more than 16 display codes in a channel.
		static constexpr double threshold = 4.0 * 16.0 / 255.0;

		static bool needsMore(const Vec3* c)
		{
			Vec3 lo = c[column[0]], hi = lo;
			for (int32 j = 1; j < 4; ++j)
			{
				const auto& v = c[4 * j + column[j]];
				lo = { std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z) };
				hi = { std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z) };
			}
			const Vec3 r = hi - lo;
			return std::max({ r.x, r.y, r.z }) > threshold;
		}

		uint8 weight[capacity];
		uint16 covered[capacity / 16];

		void paint(const PieceData& data, const GemPalette& palette, int32 x0, int32 y0, int32 w, int32 h, int32 nx, int32 ny,
			double pixel, bool fast)
		{
			const auto& g = data.piece;
			const auto& cut = data.cut;
			const double step = pixel / g.scale;
			const auto local = [&](double x, double y)
			{
				return (Vec2{ (x - w * 0.5) * (2.0 / w), (y - h * 0.5) * (2.0 / h) } - g.center) / g.scale;
			};
			const Vec2 low = local(x0, y0), high = local(x0 + nx, y0 + ny);
			if (low.x > cut.highX || low.y > cut.highY || high.x < cut.lowX || high.y < cut.lowY)
			{
				return;
			}
			Candidate list[maxFaces];
			const int32 candidateCount = data.camera(low, high, list);
			const double ink = std::min(0.19, std::max(0.032, step * 0.84));
			int32 n = 0, count = 0;
			int32 probed[capacity / 16];
			const auto offer = [&](int32 idx, Vec2 q, double d, int32 mult)
			{
				weight[idx] = uint8(mult);
				auto& s = surface[n];
				if (data.start(q, d, ink, palette, list, candidateCount, s, channels[idx]))
				{
					slot[n] = idx;
					work.rays[n] = { Lift(q, s.top.t), 1.0, 0.0, -1 };
					work.add(0, s.top.id, n++);
				}
			};
			for (int32 y = 0; y < ny; ++y)
			{
				for (int32 x = 0; x < nx; ++x)
				{
					const int32 cell = y * nx + x;
					if (covered[cell] == 65535)
					{
						continue;
					}
					const int32 px = x0 + x, py = y0 + y;
					if (fast && not covered[cell])
					{
						const Vec2 mid = local(px + 0.5, py + 0.5);
						const double radius = step * 0.375 * std::sqrt(2.0) + 1e-12;
						if (mid.x + radius < cut.lowX || mid.x - radius > cut.highX || mid.y + radius < cut.lowY ||
							mid.y - radius > cut.highY)
						{
							continue;
						}
						const double center = cut.edge(mid);
						// Distance to an outline is 1-Lipschitz. Only shade a
						// four-point grid when the full 4x4 grid is inside the stone.
						if (center < -radius)
						{
							continue;
						}
						if (center > radius && (center > ink + radius || center < ink - radius))
						{
							for (int32 j = 0; j < 4; ++j)
							{
								// One point in each row, column, and quadrant on
								// the original 4x4 lattice, with centroid at pixel center.
								const Vec2 q = local(px + (column[j] + 0.5) / 4, py + (j + 0.5) / 4);
								offer(cell * 16 + j * 4 + column[j], q, cut.edge(q), 4);
							}
							probed[count++] = cell;
							covered[cell] = 65535;
							continue;
						}
					}
					for (int32 sy = 0; sy < 4; ++sy)
					{
						for (int32 sx = 0; sx < 4; ++sx)
						{
							const int32 u = sy * 4 + sx;
							if (covered[cell] & (1u << u))
							{
								continue;
							}
							const Vec2 q = local(px + (sx + 0.5) / 4, py + (sy + 0.5) / 4);
							if (q.x < cut.lowX || q.x > cut.highX || q.y < cut.lowY || q.y > cut.highY)
							{
								continue;
							}
							const double d = cut.edge(q);
							if (d < 0)
							{
								continue;
							}
							covered[cell] |= uint16(1u << u);
							offer(cell * 16 + u, q, d, 1);
						}
					}
				}
			}
			const auto finish = [&]()
			{
				while (work.used[0])
				{
					int32 id;
					const auto group = work.pop(0, id);
					data.trace(work, group, data.facets[id].boundary.transmitted, id, 0);
				}
				for (int32 i = 0; i < n; ++i)
				{
					channels[slot[i]] = data.shade(palette, surface[i], work.rays[i].light);
				}
				n = 0;
			};
			finish();
			if (not fast)
			{
				return;
			}
			for (int32 k = 0; k < count; ++k)
			{
				const int32 cell = probed[k], base = cell * 16;
				if (not needsMore(channels + base))
				{
					continue;
				}
				const int32 px = x0 + cell % nx, py = y0 + cell / nx;
				for (int32 j = 0; j < 4; ++j)
				{
					for (int32 i = 0; i < 4; ++i)
					{
						const int32 index = base + j * 4 + i;
						if (i == column[j])
						{
							weight[index] = 1;
							continue;
						}
						const Vec2 q = local(px + (i + 0.5) / 4, py + (j + 0.5) / 4);
						offer(index, q, cut.edge(q), 1);
					}
				}
			}
			if (n)
			{
				finish();
			}
		}

		static constexpr int32 block = side / 4;

		void renderTile(MutableImageView dst, bool fast, const GemPalette& palette, const std::vector<PieceData>& prepared,
			double pixel, double gain, int32 x0, int32 y0)
		{
			const int32 w = dst.width(), h = dst.height();
			const int32 nx = std::min(block, w - x0), ny = std::min(block, h - y0);
			std::fill_n(covered, nx * ny, uint16{ 0 });
			std::fill_n(weight, nx * ny * 16, uint8{ 0 });
			for (const auto& data : prepared)
			{
				paint(data, palette, x0, y0, w, h, nx, ny, pixel, fast);
			}
			for (int32 y = 0; y < ny; ++y)
			{
				for (int32 x = 0; x < nx; ++x)
				{
					const int32 base = (y * nx + x) * 16;
					int32 count = 0;
					Vec3 sum{};
					for (int32 i = base; i < base + 16; ++i)
					{
						if (weight[i])
						{
							count += weight[i];
							sum = sum + channels[i] * weight[i];
						}
					}
					const Vec3 rgb = sum * gain;
					dst[y + y0][x + x0] = Color{ Color::ToUint8(rgb.x), Color::ToUint8(rgb.y), Color::ToUint8(rgb.z),
						Color::ToUint8(double(count) * gain) };
				}
			}
		}
	};

	void Render(const MutableImageView dst, const GemOptions& options)
	{
		const auto pieces = MakePieces(options);
		const GemPalette palette{ options.color };
		const double pixel = 2.0 / std::min(dst.width(), dst.height());
		const double gain = Math::Saturate(options.color.a) / 16;
		std::vector<PieceData> prepared;
		prepared.reserve(pieces.size());
		// Test the topmost chips first. Each subpixel belongs to one piece.
		for (auto it = pieces.rbegin(); it != pieces.rend(); ++it)
		{
			prepared.emplace_back(*it);
		}
		Tile tile;
		for (int32 y = 0; y < dst.height(); y += Tile::block)
		{
			for (int32 x = 0; x < dst.width(); x += Tile::block)
			{
				tile.renderTile(dst, options.quality == GemQuality::Fast, palette, prepared, pixel, gain, x, y);
			}
		}
	}
}

namespace s3d::ProceduralImage::inline v1
{
	Image Gem(const int32 size, const GemOptions& options)
	{
		Image image{ size };
		Gem(image, options);
		return image;
	}

	bool Gem(const MutableImageView dst, const GemOptions& options)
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
		detail::gem::Render(dst, options);
		return true;
	}
}
