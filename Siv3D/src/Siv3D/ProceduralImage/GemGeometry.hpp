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
# include <algorithm>
# include <cassert>
# include <cmath>
# include <utility>
# include <vector>
# include <Siv3D/ProceduralImageGem.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Random.hpp>

namespace s3d::ProceduralImage::inline v1::detail::gem
{
	// All distances are measured in the normalized cut, before scaling to
	// the target view. The camera looks down the negative Z axis.
	// Planes have outward unit normals. Their negative side faces the interior locally.
	struct Plane
	{
		Vec3 n;
		double h;
	};

	struct Hit
	{
		int32 id = -1;
		double t = 1e10;
	};

	inline Vec3 Lift(Vec2 p, double z)
	{
		return { p.x, p.y, z };
	}

	struct Fracture
	{
		std::vector<Vec2> rim, face, back;
		std::vector<uint8> diagonal;
		double depth, wall;
		Vec2 offset;
		std::vector<Vec3> breaks;
		std::vector<double> heights;
		Vec2 joint{ 0, 0 };
	};

	struct Triangle
	{
		Vec3 a, ab, ac;

		bool contains(Vec3 p) const
		{
			const Vec3 v = p - a;
			const Vec3 n = ab.cross(ac);
			const double u = v.cross(ac).dot(n), w = ab.cross(v).dot(n);
			return u >= -1e-12 && w >= -1e-12 && u + w <= n.dot(n) + 1e-12;
		}
	};

	struct Cut
	{
		std::vector<Plane> planes;
		std::vector<Vec2> outline;
		std::vector<Vec2> inward;
		double depth = 0;
		int32 mainGlint = -1;
		double lowX = 1, lowY = 1, highX = -1, highY = -1;
		// When present, each plane is clipped by the matching triangle.
		std::vector<Triangle> triangles;

		struct Edge
		{
			Vec2 a, b;
		};

		std::vector<Edge> border;
		int32 wallStart = -1;

		// Sweep the outline by the projected wall vector. Keep only exposed
		// segments: a deep notch can hide a short section of the back rim.
		void buildBorder(Vec2 offset)
		{
			const int32 n = static_cast<int32>(outline.size());
			const auto outer = [&](int32 i)
			{
				return (outline[(i + 1) % n] - outline[i]).cross(offset) < 0;
			};
			std::vector<Edge> candidates;
			candidates.reserve(2 * outline.size());
			for (int32 i = 0; i < n; ++i)
			{
				const Vec2 a = outline[i], b = outline[(i + 1) % n];
				const Vec2 shift = outer(i) ? offset : Vec2{ 0, 0 };
				candidates.push_back({ a + shift, b + shift });
				if (outer(i) != outer((i + 1) % n))
				{
					candidates.push_back({ b, b + offset });
				}
				lowX = std::min({ lowX, a.x, a.x + offset.x });
				highX = std::max({ highX, a.x, a.x + offset.x });
				lowY = std::min({ lowY, a.y, a.y + offset.y });
				highY = std::max({ highY, a.y, a.y + offset.y });
			}
			auto crosses = [&](Vec2 a, Vec2 d, Edge other)
			{
				const Vec2 e = other.b - other.a, delta = other.a - a;
				const double k = d.cross(e);
				if (std::abs(k) < 1e-14)
				{
					return -1.0;
				}
				const double s = delta.cross(d) / k;
				return (s >= 0 && s <= 1) ? delta.cross(e) / k : -1.0;
			};
			auto covered = [&](Vec2 p)
			{
				bool inside = false;
				Vec2 a = outline.back();
				for (Vec2 b : outline)
				{
					const double t = crosses(p, offset * (-1.0), { a, b });
					if (t >= 0 && t <= 1)
					{
						return true;
					}
					if ((a.y > p.y) != (b.y > p.y) && p.x < a.x + (b.x - a.x) * (p.y - a.y) / (b.y - a.y))
					{
						inside = not inside;
					}
					a = b;
				}
				return inside;
			};
			std::vector<double> knots;
			knots.reserve(candidates.size() + 2);
			for (const auto& e : candidates)
			{
				const Vec2 d = e.b - e.a;
				const Vec2 normal = Vec2{ d.y, -d.x }.normalized() * 1e-8;
				knots.assign({ 0, 1 });
				for (const auto& c : candidates)
				{
					const double t = crosses(e.a, d, c);
					if (t > 1e-10 && t < 1.0 - 1e-10)
					{
						knots.push_back(t);
					}
				}
				std::sort(knots.begin(), knots.end());
				for (size_t i = 1; i < knots.size(); ++i)
				{
					const Vec2 a = e.a + d * knots[i - 1], b = e.a + d * knots[i], mid = (a + b) * 0.5;
					if (a != b && covered(mid + normal) != covered(mid - normal))
					{
						border.push_back({ a, b });
					}
				}
			}
		}

		// The rough crown is the lower envelope of several oblique planes.
		// Its peak is decentered to keep the large light-facing facet legible.
		bool onWall(int32 id) const
		{
			return wallStart >= 0 && id >= wallStart && id < static_cast<int32>(triangles.size());
		}

		bool onCrown(int32 id) const
		{
			return wallStart >= 0 && id >= static_cast<int32>(triangles.size());
		}

		void addCrown(const Fracture& g)
		{
			const double level = 1.36;
			const auto facet = [&](double du, double dv, double lift)
			{
				Vec2 slope{ -du, -dv };
				// Preserve every rim point. Constrain tilts instead of trimming
				// the silhouette if the footprint is particularly asymmetric.
				double drop = 0;
				for (const Vec2 p : outline)
				{
					drop = std::max(drop, slope.dot(g.joint - p));
				}
				if (drop > level + lift - 0.056)
				{
					slope *= (level + lift - 0.056) / drop;
				}
				const double intercept = level + lift - slope.dot(g.joint);
				const Vec2 gradient = slope * g.depth;
				const Vec3 n = Vec3{ -gradient.x, -gradient.y, 1 }.normalized();
				planes.push_back({ n, g.depth * intercept * n.z });
			};
			for (const Vec3 face : g.breaks)
			{
				facet(face.x, face.y, face.z);
			}
		}

		explicit Cut(const Fracture& g)
			: outline(g.rim)
		{
			const int32 n = static_cast<int32>(outline.size());
			border.reserve(outline.size());
			if (g.offset == Vec2{ 0, 0 })
			{
				for (int32 i = 0; i < n; ++i)
				{
					border.push_back({ outline[i], outline[(i + 1) % n] });
				}
			}
			else
			{
				buildBorder(g.offset);
			}
			const bool rough = not g.breaks.empty();
			const double height = g.depth;
			depth = g.wall;
			std::vector<Vec3> nodes;
			nodes.reserve(4 * n + 2);
			for (Vec2 a : outline)
			{
				lowX = std::min(lowX, a.x);
				highX = std::max(highX, a.x);
				lowY = std::min(lowY, a.y);
				highY = std::max(highY, a.y);
				nodes.push_back(Lift(a, g.heights.empty() ? 0 : g.heights[nodes.size()]));
			}
			const auto frontZ = [&](Vec2 p)
			{
				return height * (rough ? 2.04 : (1 + 0.24 * p.x - 0.14 * p.y));
			};
			const auto backZ = [this, height](Vec2 p)
			{
				return -depth - height * (1.37 + 1.06 * p.x - 0.72 * p.y);
			};
			for (Vec2 p : g.face)
			{
				nodes.push_back(Lift(p, frontZ(p)));
			}
			for (Vec2 p : g.back)
			{
				nodes.push_back(Lift(p + g.offset, backZ(p)));
			}
			nodes.push_back({ 0, 0, frontZ({ 0, 0 }) });
			nodes.push_back(Lift(g.offset, -depth - 1.37 * height));
			for (Vec2 a : outline)
			{
				nodes.push_back(Lift(a + g.offset, -depth));
			}
			triangles.reserve(8 * n);
			planes.reserve(8 * n + g.breaks.size());
			double glintScore = -10;
			auto triangle = [&](int32 a, int32 b, int32 c, [[maybe_unused]] bool front, bool bevel = false)
			{
				const Triangle t{ nodes[a], nodes[b] - nodes[a], nodes[c] - nodes[a] };
				const Vec3 area = t.ab.cross(t.ac);
				assert(wallStart >= 0 || (front ? area.z : -area.z) > 0);
				const Vec3 normal = area.normalized();
				if (bevel && not rough)
				{
					// Pick a small facet facing the studio light, not a fixed vertex.
					const auto mid = (nodes[a] + nodes[b] + nodes[c]) * (1.0 / 3.0);
					const double facing = normal.dot(Vec3{ -0.47, -0.46, 0.754 }.normalized());
					const double score = facing - 0.18 * (mid.x + mid.y) - 0.42 * std::abs(area.z - 0.098);
					if (score > glintScore)
					{
						glintScore = score;
						mainGlint = static_cast<int32>(triangles.size());
					}
				}
				planes.push_back({ normal, normal.dot(t.a) });
				triangles.push_back(t);
			};
			// The rim, table and back share rays from a common interior point.
			// Each angular sector closes without a cross-edge, even at a chip.
			for (int32 i = 0; i < n; ++i)
			{
				const int32 j = (i + 1) % n;
				const int32 a = i + n, b = j + n, u = a + n, v = b + n;
				if (g.diagonal[i])
				{
					triangle(i, j, b, true, true);
					triangle(i, b, a, true, true);
				}
				else
				{
					triangle(i, j, a, true, true);
					triangle(a, j, b, true, true);
				}
				triangle(3 * n, a, b, true);
				const int32 k = 3 * n + 2;
				triangle(j + k, i + k, u, false);
				triangle(j + k, u, v, false);
				triangle(3 * n + 1, v, u, false);
			}
			wallStart = static_cast<int32>(triangles.size());
			for (int32 i = 0; i < n; ++i)
			{
				const int32 j = (i + 1) % n, a = 3 * n + 2 + i, b = 3 * n + 2 + j;
				triangle(j, i, a, false);
				triangle(j, a, b, false);
			}
			if (rough)
			{
				addCrown(g);
				// The crown trims the bevel. Select a highlight using only
				// its exposed area, preserving a single compact white glint.
				glintScore = -10;
				for (int32 i = 0; i < wallStart; ++i)
				{
					if (i % 6 > 1)
					{
						continue;
					}
					const auto& t = triangles[i];
					const auto& nrm = planes[i].n;
					const double facing = nrm.dot(Vec3{ -0.47, -0.46, 0.754 }.normalized());
					if (facing < 0.25)
					{
						continue;
					}
					int32 visible = 0, samples = 0;
					Vec3 sum{};
					for (int32 x = 0; x < 9; ++x)
					{
						for (int32 y = 0; x + y < 9; ++y)
						{
							++samples;
							const Vec3 p = t.a + t.ab * ((x + 1.0 / 3) / 9.0) + t.ac * ((y + 1.0 / 3) / 9.0);
							bool clear = true;
							for (size_t j = triangles.size(); j < planes.size(); ++j)
							{
								if (planes[j].n.dot(p) > planes[j].h)
								{
									clear = false;
									break;
								}
							}
							if (clear)
							{
								sum = sum + p;
								++visible;
							}
						}
					}
					if (not visible)
					{
						continue;
					}
					const double area = 0.5 * t.ab.cross(t.ac).z * visible / samples;
					const Vec3 mid = sum * (1.0 / visible);
					const double sizeError = std::abs(std::log(area / 0.040));
					const double score = facing - 0.26 * (mid.x + 1.4 * mid.y) - 0.21 * sizeError;
					if (score > glintScore)
					{
						glintScore = score;
						mainGlint = i;
					}
				}
			}
		}

		double signedEdge(Vec2 p) const
		{
			bool inside = false;
			double d = 100;
			for (auto [a, b] : border)
			{
				const Vec2 e = b - a, ap = p - a;
				const Vec2 nearest = ap - e * Math::Saturate(ap.dot(e) / e.dot(e));
				d = std::min(d, nearest.dot(nearest));
				if ((a.y > p.y) != (b.y > p.y) && ap.x < e.x * ap.y / e.y)
				{
					inside = not inside;
				}
			}
			return (inside ? 1 : -1) * std::sqrt(d);
		}

		Cut(std::vector<Vec2> boundary, double table, double height, bool round, bool tiny, Vec2 offset)
			: outline(std::move(boundary))
			, depth(height)
		{
			// Each outline runs clockwise in screen space. Table tilt keeps
			// the front window planar while changing the light on the rim.
			std::vector<Vec3> points;
			const size_t count = outline.size();
			points.reserve(2 * count + 2);
			inward.reserve(count);
			auto addTable = [&](Vec2 q)
			{
				points.push_back(Lift(q, height * (1 + 0.115 * q.x - 0.086 * q.y)));
			};
			for (size_t i = 0; i < count; ++i)
			{
				const Vec2 a = outline[i], b = outline[(i + 1) % count];
				const Vec2 normal = Vec2{ a.y - b.y, b.x - a.x }.normalized();
				inward.push_back(normal);

				lowX = std::min(lowX, a.x);
				highX = std::max(highX, a.x);
				lowY = std::min(lowY, a.y);
				highY = std::max(highY, a.y);
				points.push_back(Lift(a, 0));
				if (round)
				{
					if (i % 2 == 0)
					{
						addTable((a * 0.54 + b * 0.46) * table + offset);
					}
				}
				else
				{
					addTable((a * 0.84 + b * 0.16) * table + offset);
				}
			}
			// Off-axis pavilion, with an optional short keel.
			points.push_back({ -0.065, 0.215, -height * 2.21 });
			if (not tiny)
			{
				points.push_back({ 0.188, -0.202, -height * 2.05 });
			}
			// For this small point set a supporting plane search also handles coplanar faces.
			planes.reserve(96);
			for (size_t i = 0; i < points.size(); ++i)
			{
				for (size_t j = 0; j < i; ++j)
				{
					for (size_t k = 0; k < j; ++k)
					{
						Vec3 n = (points[j] - points[i]).cross(points[k] - points[i]);
						if (n.dot(n) < 1e-20)
						{
							continue;
						}
						n = n.normalized();
						if (n.dot(points[i]) < 0)
						{
							n = n * (-1);
						}
						const double h = n.dot(points[i]);
						bool supporting = true;
						for (Vec3 v : points)
						{
							if (n.dot(v) > h + 1e-9)
							{
								supporting = false;
								break;
							}
						}
						if (not supporting)
						{
							continue;
						}
						for (const auto& p : planes)
						{
							if (n.dot(p.n) > 1 - 1e-12)
							{
								supporting = false;
								break;
							}
						}
						if (supporting)
						{
							planes.push_back({ n, h });
						}
					}
				}
			}

			double best = -2;
			for (int32 i = 0; i < static_cast<int32>(planes.size()); ++i)
			{
				const Vec3 n = planes[i].n;
				if (n.z < 0.25 || n.z > 0.975)
				{
					continue;
				}
				const double amount = n.dot(Vec3{ -0.47, -0.46, 0.754 }.normalized());
				if (amount > best)
				{
					mainGlint = i;
					best = amount;
				}
			}
		}

		double edge(Vec2 p) const
		{
			if (not triangles.empty())
			{
				return signedEdge(p);
			}
			double d = 100;
			for (size_t i = 0; i < outline.size(); ++i)
			{
				d = std::min(d, inward[i].dot(p - outline[i]));
				if (d < 0)
				{
					break;
				}
			}
			return d;
		}

		Hit convexEntry(double x, double y) const
		{
			Hit h;
			double low = -1e10, high = 1e10;
			for (int32 i = 0; i < static_cast<int32>(planes.size()); ++i)
			{
				const auto& f = planes[i];
				const double q = f.h - (f.n.x * x + f.n.y * y);
				if (f.n.z > 1e-12)
				{
					const double z = q / f.n.z;
					if (z < high)
					{
						high = z;
						h.id = i;
					}
				}
				else if (f.n.z < -1e-12)
				{
					low = std::max(low, q / f.n.z);
				}
				else if (q < 0)
				{
					return {};
				}
				if (low >= high)
				{
					return {};
				}
			}
			h.t = high;
			return h;
		}

		// Individual exit test for small ray bundles. For a fractured solid, take
		// the first exit through either the mesh or a clipping plane.
		Hit next(Vec3 p, Vec3 dir, int32 skip) const
		{

			Hit h;
			for (int32 i = 0; i < static_cast<int32>(planes.size()); ++i)
			{
				const auto& f = planes[i];
				const double d = f.n.dot(dir);
				if (d <= 1e-12 || i == skip)
				{
					continue;
				}
				const double dist = f.h - f.n.dot(p);
				if (triangles.empty())
				{
					if (dist < h.t * d)
					{
						h = { i, std::max(0.0, dist / d) };
					}
				}
				else
				{
					const double t = dist / d;
					if (t <= 1e-10 || t >= h.t)
					{
						continue;
					}
					if (i >= static_cast<int32>(triangles.size()) || triangles[i].contains(p + dir * t))
					{
						h = { i, t };
					}
				}
			}
			return h;
		}
	};

	struct BrokenStone
	{
		Fracture solid;
		Vec2 center;
		double scale;
	};

	inline BrokenStone Cleave(uint64 seed, bool thin)
	{
		DefaultRNG rng{ seed };
		auto between = [&](double lo, double hi)
		{
			return lo + (hi - lo) * rng.generateReal();
		};
		auto index = [&](int32 n)
		{
			return int32(rng.generateReal() * n);
		};
		std::vector<Vec2> blank;
		const double tilt = thin ? between(-0.70, 0.70) : between(-1.33, 1.33);
		if (thin)
		{
			// Vary the two ends independently. One may be truncated.
			const double w = between(0.28, 0.44);
			const double left = between(-0.54, 0.06), right = between(-0.46, 0.27);
			blank = { { between(-0.51, 0.51) * w, -1 }, { w, right }, { between(0.48, 0.95) * w, between(0.45, 0.69) },
				{ between(-0.46, 0.35) * w, 1 }, { -w, between(0.23, 0.64) }, { -w, left } };
		}
		else
		{
			const int32 sides = 4 + index(4);
			const double w = between(0.64, 1.04), phase = between(0, 1);
			for (int32 i = 0; i < sides; ++i)
			{
				const double t = (i + phase + between(-0.218, 0.218)) * (2 * Math::Pi / sides);
				blank.push_back({ w * std::sin(t), -std::cos(t) });
			}
		}
		const int32 n = static_cast<int32>(blank.size());
		// A plane crossing two sides removes a corner. Fractions < 1/2
		// leave a positive edge even if both neighbours are truncated.
		const int32 first = thin ? (index(2) ? 0 : 3) : index(n);
		const int32 second = (not thin && index(2)) ? (first + 2 + index(n - 3)) % n : -1;
		std::vector<Vec2> corners;
		corners.reserve(blank.size() + 3);
		for (int32 i = 0; i < n; ++i)
		{
			const Vec2 p = blank[i];
			if (i == first || i == second)
			{
				const Vec2 a = blank[(i + n - 1) % n], b = blank[(i + 1) % n];
				corners.push_back(p + (a - p) * between(0.19, 0.43));
				corners.push_back(p + (b - p) * between(0.14, 0.46));
			}
			else
			{
				corners.push_back(p);
			}
		}
		// Give isolated peaks on bulky stones a sawn crown. Keep splinters sharp.
		// Project onto a shallow oblique cutting direction in screen space.
		if (not thin)
		{
			const Vec2 direction = Vec2{ 0.19, 1 }.rotated(-tilt);
			auto h = [&](Vec2 p)
			{
				return p.dot(direction);
			};
			const auto [low, high] =
				std::minmax_element(corners.begin(), corners.end(), [&](Vec2 a, Vec2 b) { return h(a) < h(b); });
			const size_t k = low - corners.begin(), m = corners.size();
			const Vec2 a = corners[(k + m - 1) % m], b = corners[k], c = corners[(k + 1) % m];
			const double prev = h(a) - h(b), next = h(c) - h(b);
			const double drop = std::min(prev, next);
			if (drop > 0.17 * (h(*high) - h(b)))
			{
				corners[k] = b + (a - b) * (0.60 * drop / prev);
				corners.insert(corners.begin() + k + 1, b + (c - b) * (0.60 * drop / next));
			}
		}
		// Use the area centroid of the cut blank as an interior point.
		Vec2 center{ 0, 0 };
		double twiceArea = 0;
		for (size_t i = 0; i < corners.size(); ++i)
		{
			const Vec2 a = corners[i], b = corners[(i + 1) % corners.size()];
			const double cross = a.cross(b);
			center += (a + b) * cross;
			twiceArea += cross;
		}
		center /= 3 * twiceArea;
		Vec2 lo{ 10, 10 }, hi{ -10, -10 };
		for (Vec2& a : corners)
		{
			a = (a - center).rotated(tilt);
			lo.x = std::min(lo.x, a.x);
			lo.y = std::min(lo.y, a.y);
			hi.x = std::max(hi.x, a.x);
			hi.y = std::max(hi.y, a.y);
		}
		const double scale = 1.856 / std::max(hi.x - lo.x, hi.y - lo.y);
		for (Vec2& a : corners)
		{
			a *= scale;
		}
		const Vec2 shift = (lo + hi) * (-0.5 * scale);
		// Broad edges admit a visible chip. Radial recession preserves the
		// polar order, so each cell can be triangulated independently.
		const int32 count = static_cast<int32>(corners.size());
		std::vector<int32> edges;
		edges.reserve(corners.size());
		for (int32 i = 0; i < count; ++i)
		{
			if (corners[(i + 1) % count].distanceFrom(corners[i]) > 0.59)
			{
				edges.push_back(i);
			}
		}
		const int32 split = (not edges.empty() && (not thin || index(3))) ? edges[index(static_cast<int32>(edges.size()))] : -1;
		const int32 extra = (not thin && edges.size() > 2 && index(3) == 0) ? edges[index(static_cast<int32>(edges.size()))] : -1;
		Fracture stone;
		// At most two chips add two vertices each at corresponding positions
		// on the rim, front and back.
		const size_t capacity = (corners.size() + 4);
		stone.rim.reserve(capacity);
		stone.face.reserve(capacity);
		stone.back.reserve(capacity);
		stone.diagonal.reserve(capacity);
		// Physical separation and lateral offset create sloped side faces.
		// The span of the blank's larger screen dimension is 1.856.
		stone.depth = thin ? 0.087 : (0.241 * 1.24);
		stone.wall = thin ? 0.064 : (0.548 * 0.52);
		stone.offset = thin ? Vec2{ 0.046, 0.028 }.rotated(tilt * 0.76) : Vec2::Zero();
		const auto vertex = [&](Vec2 a, double retention)
		{
			stone.rim.push_back(a * retention);
			stone.face.push_back(
				a * std::min(retention * (thin ? 0.926 : 0.83), thin ? between(0.728, 0.865) : between(0.57, 0.77)));
			stone.back.push_back(a * between(0.18, 0.43));
			stone.diagonal.push_back(uint8(index(2)));
		};
		for (int32 i = 0; i < count; ++i)
		{
			const Vec2 a = corners[i], b = corners[(i + 1) % count];
			vertex(a, 1.0);
			if (i != split && i != extra)
			{
				continue;
			}
			const double u = between(0.28, 0.48);
			const Vec2 p = a + (b - a) * u;
			const double retreat = between(0.13, 0.28);
			const int32 style = index(3);
			if (style == 0)
			{
				vertex(p, 1.0 - retreat);
			}
			else
			{
				const Vec2 q = a + (b - a) * (u + between(0.12, 0.26));
				vertex(p, style == 1 ? 1.0 - retreat : 1.0);
				vertex(q, style == 1 ? 1.0 : 1.0 - retreat);
			}
		}
		if (not thin)
		{
			stone.joint = { between(-0.145, 0.145), between(-0.14, 0.14) };
			const int32 faces = 5 + index(3);
			stone.breaks.reserve(faces);
			stone.heights.reserve(stone.rim.size());
			const double phase = between(0, 2 * Math::Pi);
			for (int32 i = 0; i < faces; ++i)
			{
				const double azimuth = phase + (i + between(-0.268, 0.268)) * (2 * Math::Pi / faces);
				const double slope = between(1.12, 2.11);
				const double lift = between(0.01, 0.56);
				stone.breaks.push_back({ slope * std::cos(azimuth), slope * std::sin(azimuth), lift });
			}
			for (size_t i = 0; i < stone.rim.size(); ++i)
			{
				stone.heights.push_back(-between(0.01, 0.61) * stone.depth);
			}
		}
		const Vec2 projected = (hi - lo) * scale + Vec2{ std::abs(stone.offset.x), std::abs(stone.offset.y) };
		const double fit = 1.856 / std::max(projected.x, projected.y);
		const Vec2 origin = (shift - stone.offset * 0.5) * fit;
		return { std::move(stone), origin, fit };
	}

	struct Piece
	{
		Cut cut;
		Vec2 center;
		double scale;

		explicit Piece(const BrokenStone& f)
			: cut(f.solid)
			, center(f.center)
			, scale(f.scale)
		{
		}

		Piece(std::vector<Vec2> v, Vec2 origin, double size, double table, double height, bool round, Vec2 offset)
			: cut(std::move(v), table, height, round, size < 0.5, offset)
			, center(origin)
			, scale(size)
		{
		}
	};

	inline std::vector<Piece> MakePieces(const GemOptions& opt)
	{
		std::vector<Piece> pieces;
		pieces.reserve(opt.shape == GemShape::Chips ? 7 : 1);
		DefaultRNG rng{ opt.seed };
		auto rnd = [&]()
		{
			return 2 * rng.generateReal() - 1;
		};
		auto polygon = [&](int32 n, double rx, double ry, double tilt, double phase, double variance)
		{
			std::vector<Vec2> v;
			v.reserve(n);
			for (int32 i = 0; i < n; ++i)
			{
				const double t = 2 * Math::Pi * (i + phase + variance * rnd()) / n;
				v.push_back(Vec2{ rx * std::sin(t), -ry * std::cos(t) }.rotated(tilt));
			}
			return v;
		};
		auto grain = [&](Vec2 p, double r, double a, int32 n, double flatness)
		{
			pieces.emplace_back(polygon(n, 0.94, flatness, a, 0.31, 0.235), p, r, 0.55, 0.29, false, Vec2{ -0.015, -0.03 });
		};
		const double jitter = opt.seed ? 0.06 * rnd() : 0;
		switch (opt.shape)
		{
		case GemShape::Rough:
		case GemShape::Sliver:
			pieces.emplace_back(Cleave(opt.seed, opt.shape == GemShape::Sliver));
			break;
		case GemShape::Oval:
			pieces.emplace_back(polygon(16, 0.686, 0.961, 0.47 + jitter, 0.16, 0.086),
				Vec2::Zero(), 1.0, 0.718, 0.275, true, Vec2{ -0.038, -0.041 });
			break;
		case GemShape::Round:
			pieces.emplace_back(polygon(16, 0.882, 0.882, 0.06 + jitter, 0.195, 0.035),
				Vec2::Zero(), 1.0, 0.715, 0.33, true, Vec2{ -0.019, -0.03 });
			break;

		case GemShape::Chips:
		{
			const int32 n = 3 + int32(rng.generateReal() * 4);
			const double phase = Math::Pi * rnd();
			const Vec2 origin = Vec2{ 0.106, 0 }.rotated(phase);
			const double rotation = rnd();
			const double large = 0.47 + 0.047 * rnd();
			grain(origin, large, rotation, 6, 0.785);
			for (int32 i = 0; i < n; ++i)
			{
				const double angle = phase + Math::Pi + 2 * Math::Pi * (i + 0.119 * rnd()) / n;
				const double size = i ? 0.146 + 0.062 * rnd() : 0.251;
				const double distance = std::min(0.916 - size, 0.726 + 0.055 * rnd());
				const Vec2 c = Vec2{ distance, 0 }.rotated(angle);
				const double radius = std::min(size, (c.distanceFrom(origin) - large * 0.94 - 0.029) / 0.94);
				const int32 edges = 4 + int32(3 * rng.generateReal());
				const double tilt = Math::Pi * rnd();
				grain(c, radius, tilt, edges, 0.72 + 0.132 * rnd());
			}
			break;
		}
		case GemShape::Grain:
		{
			if (not opt.seed)
			{
				grain({ 0, 0 }, 0.94, -0.37, 5, 0.797);
				break;
			}

			// Vary the silhouette without rotating the painted lighting.
			// Each group of eight forms a small, balanced particle sheet.
			struct Profile
			{
				int32 sides;
				double tilt, height;
			};

			constexpr Profile profiles[] = { { 6, -0.37, 0.797 }, { 5, 0.68, 0.552 }, { 4, -0.10, 0.756 }, { 7, 0.29, 0.937 },
				{ 5, -0.95, 0.658 }, { 4, 0.73, 0.692 }, { 5, -0.18, 0.899 }, { 8, -0.58, 0.650 } };
			const auto& profile = profiles[(opt.seed - 1) % 8];
			grain({ 0, 0 }, 0.94, profile.tilt + jitter, profile.sides, profile.height);
			break;
		}
		}
		return pieces;
	}
}
