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

# include "P2PreparedData.hpp"
# include <Siv3D/Polygon/Triangulate.hpp>
# include <algorithm>
# include <cassert>
# include <cmath>
# include <limits>

namespace s3d::detail
{
	namespace
	{
		using Index = uint32;

		struct Face
		{
			Index vertices[B2_MAX_POLYGON_VERTICES]{};
			Index count = 0;
			b2Hull hull{};

			// Append the path starting just after the shared side, excluding the side itself.
			void appendPath(const Face& source, const Index from)
			{
				Index i = 0;
				while (((i + 1) < source.count) && (source.vertices[i] != from))
				{
					++i;
				}
				assert(source.vertices[i] == from);
				for (Index j = 1; j < source.count; ++j)
				{
					vertices[count++] = source.vertices[(i + j) % source.count];
				}
			}
		};

		[[nodiscard]]
		bool Same(const b2Vec2 a, const b2Vec2 b) noexcept
		{
			return ((a.x == b.x) && (a.y == b.y));
		}

		[[nodiscard]]
		bool MakeHull(Face& face, const std::span<const b2Vec2> points)
		{
			b2Vec2 input[B2_MAX_POLYGON_VERTICES];
			for (Index i = 0; i < face.count; ++i)
			{
				input[i] = points[face.vertices[i]];
			}

			// QuickHull can weld points or drop a nearly straight corner. Accept only
			// a cyclic shift of this boundary, never its approximation or convex envelope.
			const b2Hull hull = b2ComputeHull(input, static_cast<int>(face.count));
			if (hull.count != static_cast<int>(face.count))
			{
				return false;
			}
			Index start = 0;
			while ((start < face.count) && not Same(input[0], hull.points[start]))
			{
				++start;
			}
			if (start == face.count)
			{
				return false;
			}
			for (Index i = 1; i < face.count; ++i)
			{
				if (not Same(input[i], hull.points[(start + i) % face.count]))
				{
					return false;
				}
			}
			if (not b2ValidateHull(&hull))
			{
				return false;
			}
			face.hull = hull;
			return true;
		}

		[[nodiscard]]
		constexpr uint64 Side(const Index a, const Index b) noexcept
		{
			return ((static_cast<uint64>(a) << 32) | b);
		}

		// Adding the reversed contours makes every side, including a hole boundary,
		// occur once in each direction. A merge cancels such a pair and a flip
		// swaps one pair for another. MakeHull preserves the remaining sides exactly.
		struct Partition
		{
			std::span<const b2Vec2> points;
			Array<Face> faces{};
			HashMap<uint64, Index> owners{};
			Array<uint64> diagonals{};

			[[nodiscard]]
			bool initialize(const std::span<const TriangleIndex> triangles, const size_t outerCount, const Array<Array<Vec2>>& holes)
			{
				if (triangles.size() != (points.size() + 2 * holes.size() - 2))
				{
					return false;
				}
				owners.reserve(triangles.size() * 3 + points.size());
				Index offset = 0;
				for (size_t ring = 0; ring <= holes.size(); ++ring)
				{
					const Index n = static_cast<Index>(ring ? holes[ring - 1].size() : outerCount);
					for (Index i = 0; i < n; ++i)
					{
						owners.emplace(Side(offset + (i + 1) % n, offset + i), P2End);
					}
					offset += n;
				}

				faces.reserve(triangles.size());
				for (const auto [a, b, c] : triangles)
				{
					const auto owner = static_cast<Index>(faces.size());
					if ((a >= points.size()) || (b >= points.size()) || (c >= points.size())
						|| (a == b) || (b == c) || (c == a)
						|| not owners.emplace(Side(a, b), owner).second
						|| not owners.emplace(Side(b, c), owner).second
						|| not owners.emplace(Side(c, a), owner).second)
					{
						return false;
					}
					auto& face = faces.emplace_back(Face{ { a, b, c }, 3 });
					(void)MakeHull(face, points);
				}

				diagonals.reserve(triangles.size() + holes.size());
				for (const auto& [side, owner] : owners)
				{
					const auto a = static_cast<Index>(side >> 32);
					const auto b = static_cast<Index>(side);
					const auto reverse = owners.find(Side(b, a));
					if (reverse == owners.end())
					{
						return false;
					}
					if ((a < b) && (owner != P2End) && (reverse->second != P2End))
					{
						diagonals.push_back(side);
					}
				}
				std::sort(diagonals.begin(), diagonals.end());
				return true;
			}

			void replace(const Index index, const Face& face)
			{
				faces[index] = face;
				for (Index i = 0; i < face.count; ++i)
				{
					owners[Side(face.vertices[i], face.vertices[(i + 1) % face.count])] = index;
				}
			}

			void merge(const bool repair)
			{
				for (const uint64 side : diagonals)
				{
					const auto a = static_cast<Index>(side >> 32);
					const auto b = static_cast<Index>(side);
					const Index l = owners.at(side);
					const Index r = owners.at(Side(b, a));
					if (l == r)
					{
						continue;
					}

					const auto& left = faces[l];
					const auto& right = faces[r];
					if (repair != ((left.hull.count == 0) || (right.hull.count == 0)))
					{
						continue;
					}
					if ((left.count + right.count - 2) > B2_MAX_POLYGON_VERTICES)
					{
						continue;
					}

					Face joined;
					joined.appendPath(left, a);
					joined.appendPath(right, b);
					if (MakeHull(joined, points))
					{
						replace(l, joined);
						faces[r].count = 0;
					}
					else if (repair && (joined.count == 4))
					{
						// A shallow corner can disappear in a quad but survive on the
						// new diagonal. Both triangles must retain positive winding.
						const auto& v = joined.vertices;
						Face first{ { v[0], v[1], v[3] }, 3 };
						Face second{ { v[1], v[2], v[3] }, 3 };
						if (not MakeHull(first, points) || not MakeHull(second, points))
						{
							continue;
						}
						replace(l, first);
						replace(r, second);
					}
					else
					{
						continue;
					}
					// Matching owners mark this diagonal as retired for the next pass.
					owners.at(Side(b, a)) = l;
				}
			}
		};

		// For large convex contours, try partitioning directly from vertex 0.
		// Distribute the triangles evenly so the final piece is not a thin ear.
		[[nodiscard]]
		bool BoundaryFan(const std::span<const b2Vec2> points, Array<b2Polygon>& pieces)
		{
			constexpr Index Capacity = (B2_MAX_POLYGON_VERTICES - 2);
			const auto n = static_cast<Index>(points.size() - 2);
			const Index groups = ((n + Capacity - 1) / Capacity);
			Index first = 1;
			for (Index group = 1; group <= groups; ++group)
			{
				const Index last = (1 + group * n / groups);
				Face face{ { 0 }, 1 };
				for (Index i = first; i <= last; ++i)
				{
					face.vertices[face.count++] = i;
				}
				if (not MakeHull(face, points))
				{
					return false;
				}
				pieces.push_back(b2MakePolygon(&face.hull, 0));
				first = last;
			}
			return true;
		}

		// An internal vertex avoids putting three nearly collinear boundary
		// points into one hull. A star-shaped contour also works if the mean
		// is inside every edge: a reversed fan triangle fails MakeHull.
		[[nodiscard]]
		bool InteriorFan(Array<b2Vec2>& points, Array<b2Polygon>& pieces)
		{
			const auto n = static_cast<Index>(points.size());
			Vec2 sum{ 0, 0 };
			for (const b2Vec2 point : points)
			{
				sum += Vec2{ point.x, point.y };
			}
			points.push_back(P2Vector(sum / n));
			for (Index i = 0; i < n; ++i)
			{
				Face face{ { i, (i + 1) % n, n }, 3 };
				if (not MakeHull(face, points))
				{
					return false;
				}
				pieces.push_back(b2MakePolygon(&face.hull, 0));
			}
			return true;
		}

		[[nodiscard]]
		Result<void, P2Error> Decompose(const std::span<const b2Vec2> points, const size_t outerCount,
			const Array<Array<Vec2>>& holes, const std::span<const TriangleIndex> triangles,
			const size_t island, Array<b2Polygon>& pieces)
		{
			Partition mesh{ points };
			if (not mesh.initialize(triangles, outerCount, holes))
			{
				return Err{ P2Error{ P2ErrorCode::InvalidPartition, island } };
			}

			// Resolve slivers before ordinary merges consume their neighbours.
			mesh.merge(true);
			mesh.merge(false);
			for (const auto& face : mesh.faces)
			{
				if (face.count == 0)
				{
					continue;
				}
				if (face.hull.count == 0)
				{
					// Only unmerged triangles can fail here. Report the vertex
					// with the smallest altitude above its opposite edge.
					size_t vertex = 0;
					float longest = -1.0f;
					for (Index i = 0; i < 3; ++i)
					{
						const float lengthSq = b2DistanceSquared(points[face.vertices[i]], points[face.vertices[(i + 1) % 3]]);
						if (longest < lengthSq)
						{
							longest = lengthSq;
							vertex = face.vertices[(i + 2) % 3];
						}
					}
					size_t ring = 0;
					if (outerCount <= vertex)
					{
						vertex -= outerCount;
						while (holes[ring].size() <= vertex)
						{
							vertex -= holes[ring++].size();
						}
						++ring;
					}
					return Err{ P2Error{ P2ErrorCode::Unrepresentable, island, ring, vertex } };
				}
				pieces.push_back(b2MakePolygon(&face.hull, 0));
			}
			return{};
		}

		// Earcut may collapse collinear points where it bridges aligned holes.
		// Change the sweep direction, then use the original vertex indices.
		[[nodiscard]]
		bool Retriangulate(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes,
			const double tilt, Array<TriangleIndex>& retry)
		{
			const auto rotate = [tilt](const std::span<const Vec2> ring)
			{
				Array<Vec2> rotated;
				rotated.reserve(ring.size());
				for (const Vec2 point : ring)
				{
					const Float2 v{ point };
					rotated.emplace_back((v.x + tilt * v.y), (v.y - tilt * v.x));
				}
				return rotated;
			};
			Array<Array<Vec2>> rotatedHoles;
			rotatedHoles.reserve(holes.size());
			for (const auto& hole : holes)
			{
				rotatedHoles.push_back(rotate(hole));
			}
			return Triangulate(rotate(outer), rotatedHoles, retry);
		}

		[[nodiscard]]
		Result<void, P2Error> BuildPieces(Array<b2Vec2>& points, const std::span<const Vec2> outer,
			const Array<Array<Vec2>>& holes, const std::span<const TriangleIndex> triangles,
			const size_t island, Array<b2Polygon>& pieces)
		{
			const size_t first = pieces.size();
			if (holes.isEmpty() && (B2_MAX_POLYGON_VERTICES < outer.size()))
			{
				if (BoundaryFan(points, pieces))
				{
					return{};
				}
				pieces.resize(first);
			}

			auto result = Decompose(points, outer.size(), holes, triangles, island, pieces);
			if (result)
			{
				return{};
			}
			pieces.resize(first);
			if (holes.isEmpty())
			{
				if ((3 < outer.size()) && InteriorFan(points, pieces))
				{
					return{};
				}
				return result;
			}

			Array<TriangleIndex> retry;
			for (const double tilt : { 0.5, -0.5 })
			{
				if (not Retriangulate(outer, holes, tilt, retry))
				{
					continue;
				}
				const auto next = Decompose(points, outer.size(), holes, retry, island, pieces);
				if (next)
				{
					return{};
				}
				pieces.resize(first);
				if (result.error().code == P2ErrorCode::InvalidPartition)
				{
					result = next;
				}
			}
			return result;
		}

		[[nodiscard]]
		bool PreservesArea(const std::span<const b2Vec2> points, const size_t outerCount,
			const Array<Array<Vec2>>& holes, const std::span<const b2Polygon> pieces)
		{
			// Opposite directed edges have equal and opposite terms. Allow only
			// rounding from accumulating those terms in a different order.
			double magnitude = 0;
			size_t terms = 0;
			const auto twiceArea = [&](const std::span<const b2Vec2> ring)
			{
				double sum = 0;
				b2Vec2 a = ring.back();
				for (const b2Vec2 b : ring)
				{
					const double term = (static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y);
					sum += term;
					magnitude += std::abs(term);
					a = b;
				}
				terms += ring.size();
				return sum;
			};

			double expected = twiceArea(points.first(outerCount));
			size_t offset = outerCount;
			for (const auto& hole : holes)
			{
				expected += twiceArea(points.subspan(offset, hole.size()));
				offset += hole.size();
			}
			double actual = 0;
			for (const auto& piece : pieces)
			{
				actual += twiceArea({ piece.vertices, static_cast<size_t>(piece.count) });
			}
			const double tolerance = (std::numeric_limits<double>::epsilon() * static_cast<double>(terms) * magnitude);
			return ((0 < expected) && (0 < actual) && (std::abs(expected - actual) <= tolerance));
		}
	}

	Result<void, P2Error> P2Partition(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes,
		const std::span<const TriangleIndex> triangles, const size_t island, Array<b2Polygon>& pieces)
	{
		if (outer.size() < 3)
		{
			return Err{ P2Error{ P2ErrorCode::InvalidPartition, island, 0 } };
		}
		if (holes.isEmpty() && (outer.size() <= B2_MAX_POLYGON_VERTICES))
		{
			Face face;
			b2Vec2 points[B2_MAX_POLYGON_VERTICES];
			for (const Vec2 point : outer)
			{
				const Index i = face.count++;
				points[i] = P2Vector(point);
				face.vertices[i] = i;
			}
			if (MakeHull(face, points))
			{
				pieces.push_back(b2MakePolygon(&face.hull, 0));
				return{};
			}
		}

		Array<b2Vec2> points;
		size_t count = outer.size();
		for (const auto& hole : holes)
		{
			count += hole.size();
		}
		points.reserve(count + 1);
		for (const Vec2 point : outer)
		{
			points.push_back(P2Vector(point));
		}
		for (const auto& hole : holes)
		{
			for (const Vec2 point : hole)
			{
				points.push_back(P2Vector(point));
			}
		}

		const size_t first = pieces.size();
		if (const auto result = BuildPieces(points, outer, holes, triangles, island, pieces); not result)
		{
			return result;
		}

		if (not PreservesArea(points, outer.size(), holes, std::span{ pieces }.subspan(first)))
		{
			return Err{ P2Error{ P2ErrorCode::InvalidPartition, island } };
		}
		return{};
	}
}
