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
# include <Siv3D/Geometry2D/BoundingRect.hpp>
# include <Siv3D/Geometry2D/Overlaps.hpp>
# include <Siv3D/Utility.hpp>
# include <algorithm>
# include <limits>
# include <numeric>

namespace s3d
{
	namespace
	{
		struct Contours
		{
			Array<Vec2> outer;
			Array<Array<Vec2>> holes;
		};

		[[nodiscard]]
		Result<void, P2Error> MakeLocalRing(std::span<const Vec2> vertices, const Vec2 origin,
			const size_t island, const size_t ring, Array<Vec2>& local, bool& needsRounding)
		{
			if ((2 < vertices.size()) && (vertices.front() == vertices.back()))
			{
				vertices = vertices.first(vertices.size() - 1);
			}

			local.reserve(vertices.size());
			for (size_t i = 0; i < vertices.size(); ++i)
			{
				const Vec2 previous = ((i == 0) ? vertices.back() : vertices[i - 1]);
				const Vec2 current = vertices[i];
				const Vec2 next = (((i + 1) == vertices.size()) ? vertices.front() : vertices[i + 1]);

				// Remove only points strictly between their neighbors. Keep folds and spikes for validation.
				const Vec2 in = (current - previous);
				const Vec2 out = (next - current);
				if ((in.cross(out) == 0) && (0 < in.dot(out)))
				{
					continue;
				}

				const Vec2 point = (current - origin);
				constexpr double MaxFloat = std::numeric_limits<float>::max();
				if (not ((std::abs(point.x) <= MaxFloat) && (std::abs(point.y) <= MaxFloat)))
				{
					return Err{ P2Error{ P2ErrorCode::PrecisionLoss, island, ring, local.size() } };
				}

				local.push_back(point);
				needsRounding = (needsRounding || (point != Vec2{ Float2{ point } }));
			}

			return{};
		}

		[[nodiscard]]
		bool IsSmallConvex(const Contours& contours) noexcept
		{
			const auto& points = contours.outer;
			if ((not contours.holes.empty()) || (points.size() < 3) || (B2_MAX_POLYGON_VERTICES < points.size()))
			{
				return false;
			}

			// Checking only consecutive turns would accept a self-intersecting star.
			// Every other vertex must lie strictly on the inside of every directed edge.
			for (size_t i = 0, prev = (points.size() - 1); i < points.size(); prev = i++)
			{
				const Vec2 edge = (points[i] - points[prev]);
				for (size_t j = 0; j < points.size(); ++j)
				{
					if ((j != prev) && (j != i) && (edge.cross(points[j] - points[prev]) <= 0))
					{
						return false;
					}
				}
			}
			return true;
		}

		[[nodiscard]]
		Optional<size_t> InvalidRing(const Contours& contours)
		{
			if (IsSmallConvex(contours) || (Polygon::Validate(contours.outer, contours.holes) == PolygonFailureType::Ok))
			{
				return none;
			}

			// Find the first invalid prefix only on the error path.
			size_t first = 0;
			size_t last = contours.holes.size();
			while (first < last)
			{
				const size_t mid = std::midpoint(first, last);
				if (Polygon::Validate(contours.outer, contours.holes.take(mid)) == PolygonFailureType::Ok)
				{
					first = (mid + 1);
				}
				else
				{
					last = mid;
				}
			}
			return first;
		}

		[[nodiscard]]
		Result<void, P2Error> RoundContours(Contours& contours, const size_t island)
		{
			for (size_t ring = 0; ring <= contours.holes.size(); ++ring)
			{
				auto& points = ((ring == 0) ? contours.outer : contours.holes[ring - 1]);
				const Vec2 first = points.front();
				Vec2 previous = points.back();
				for (size_t i = 0; i < points.size(); ++i)
				{
					const Vec2 current = points[i];
					const Vec2 next = (((i + 1) == points.size()) ? first : points[i + 1]);
					const Vec2 a{ Float2{ previous } };
					const Vec2 b{ Float2{ current } };
					const Vec2 c{ Float2{ next } };
					const double before = (current - previous).cross(next - current);
					const double after = (b - a).cross(c - b);
					if ((after == 0) || ((before < 0) != (after < 0)))
					{
						return Err{ P2Error{ P2ErrorCode::PrecisionLoss, island, ring, i } };
					}
					points[i] = b;
					previous = current;
				}
			}

			if (const auto ring = InvalidRing(contours))
			{
				return Err{ P2Error{ P2ErrorCode::PrecisionLoss, island, ring } };
			}
			return{};
		}

		[[nodiscard]]
		Result<void, P2Error> PrepareIsland(const Polygon& source, const Vec2 origin,
			const size_t island, MultiPolygon& drawing, Optional<Polygon>* rounded)
		{
			if (source.isEmpty())
			{
				return Err{ P2Error{ P2ErrorCode::Empty, island } };
			}

			Contours contours;
			contours.holes.resize(source.inners().size());
			bool needsRounding = false;
			size_t vertexCount = 0;
			for (size_t ring = 0; ring <= source.inners().size(); ++ring)
			{
				const auto& vertices = ((ring == 0) ? source.outer() : source.inners()[ring - 1]);
				auto& local = ((ring == 0) ? contours.outer : contours.holes[ring - 1]);
				if (const auto result = MakeLocalRing(vertices, origin, island, ring, local, needsRounding); not result)
				{
					return result;
				}

				vertexCount += local.size();
				constexpr size_t MaxVertices = (std::numeric_limits<TriangleIndex::value_type>::max() + size_t{ 1 });
				if (MaxVertices < vertexCount)
				{
					return Err{ P2Error{ P2ErrorCode::TooManyVertices, island, ring } };
				}
			}

			if (const auto ring = InvalidRing(contours))
			{
				const auto code = ((*ring == 0) ? P2ErrorCode::InvalidPolygon : P2ErrorCode::InvalidHole);
				return Err{ P2Error{ code, island, ring } };
			}

			// Rebuild the mesh from local contours. The caller's mesh may be reordered or have lost precision.
			const auto& polygon = drawing.emplace_back(contours.outer, std::move(contours.holes), SkipValidation::Yes);
			if (polygon.isEmpty())
			{
				return Err{ P2Error{ P2ErrorCode::TriangulationFailed, island } };
			}

			if (needsRounding)
			{
				contours.holes = polygon.inners();
				if (const auto result = RoundContours(contours, island); not result)
				{
					return result;
				}

				if (rounded)
				{
					rounded->emplace(contours.outer, std::move(contours.holes), polygon.vertices(),
						polygon.indices(), Geometry2D::BoundingRect(contours.outer), SkipValidation::Yes);
				}
			}
			return{};
		}

		[[nodiscard]]
		Result<void, P2Error> CheckIslands(const MultiPolygon& drawing, const Array<Optional<Polygon>>& rounded)
		{
			// Rounding cannot turn disjoint projections into overlapping intervals.
			const RectF total = drawing.boundingRect();
			const bool horizontal = (total.h <= total.w);
			const auto start = [&](const size_t island)
			{
				const RectF bounds = drawing[island].boundingRect();
				return (horizontal ? bounds.x : bounds.y);
			};
			Array<size_t> order(drawing.size());
			std::iota(order.begin(), order.end(), size_t{ 0 });
			std::sort(order.begin(), order.end(), [&](const size_t a, const size_t b)
				{
					return (start(a) < start(b));
				});

			for (size_t i = 0; i < order.size(); ++i)
			{
				const size_t a = order[i];
				const RectF bounds = drawing[a].boundingRect();
				const double end = (horizontal ? (bounds.x + bounds.w) : (bounds.y + bounds.h));
				for (size_t j = (i + 1); j < order.size(); ++j)
				{
					const size_t b = order[j];
					if (end <= start(b))
					{
						break;
					}

					if (Geometry2D::Overlaps(drawing[a], drawing[b]))
					{
						return Err{ P2Error{ P2ErrorCode::OverlappingIslands, Max(a, b) } };
					}
					if ((rounded[a] || rounded[b]) && Geometry2D::Overlaps(
						(rounded[a] ? *rounded[a] : drawing[a]), (rounded[b] ? *rounded[b] : drawing[b])))
					{
						return Err{ P2Error{ P2ErrorCode::PrecisionLoss, Max(a, b) } };
					}
				}
			}
			return{};
		}

		[[nodiscard]]
		Result<void, P2Error> PrepareData(const std::span<const Polygon> polygons, const Vec2 origin, detail::P2PreparedData& data)
		{
			if (polygons.empty())
			{
				return Err{ P2Error{ P2ErrorCode::Empty } };
			}

			data.drawing.reserve(polygons.size());
			Array<Optional<Polygon>> rounded((1 < polygons.size()) ? polygons.size() : 0);
			for (size_t i = 0; i < polygons.size(); ++i)
			{
				auto* target = (rounded.empty() ? nullptr : &rounded[i]);
				if (const auto result = PrepareIsland(polygons[i], origin, i, data.drawing, target); not result)
				{
					return result;
				}
			}

			if (not rounded.empty())
			{
				if (const auto result = CheckIslands(data.drawing, rounded); not result)
				{
					return result;
				}
			}

			data.pieces.reserve(polygons.size());
			data.islandOffsets.reserve(polygons.size() + 1);
			data.islandOffsets.push_back(0);
			for (size_t i = 0; i < data.drawing.size(); ++i)
			{
				const auto& polygon = data.drawing[i];
				if (const auto result = detail::P2Partition(polygon.outer(), polygon.inners(), polygon.indices(), i, data.pieces); not result)
				{
					return result;
				}

				if (std::numeric_limits<uint32>::max() < data.pieces.size())
				{
					return Err{ P2Error{ P2ErrorCode::TooManyPieces, i } };
				}
				data.islandOffsets.push_back(static_cast<uint32>(data.pieces.size()));
			}
			return{};
		}
	}

	P2PreparedShape::P2PreparedShape(std::shared_ptr<const detail::P2PreparedData> data) noexcept
		: m_data{ std::move(data) } {}

	Result<P2PreparedShape, P2Error> P2PreparedShape::Prepare(const Polygon& polygon, const Vec2 origin)
	{
		auto data = std::make_shared<detail::P2PreparedData>();
		if (const auto result = PrepareData({ &polygon, 1 }, origin, *data); not result)
		{
			return Err{ result.error() };
		}
		return P2PreparedShape{ std::move(data) };
	}

	Result<P2PreparedShape, P2Error> P2PreparedShape::Prepare(const MultiPolygon& polygons, const Vec2 origin)
	{
		auto data = std::make_shared<detail::P2PreparedData>();
		if (const auto result = PrepareData(polygons.asArray(), origin, *data); not result)
		{
			return Err{ result.error() };
		}
		return P2PreparedShape{ std::move(data) };
	}

	size_t P2PreparedShape::numChildren() const noexcept
	{
		return (m_data ? m_data->pieces.size() : 0);
	}

	size_t P2PreparedShape::numIslands() const noexcept
	{
		return (m_data ? m_data->drawing.size() : 0);
	}

	size_t P2PreparedShape::islandIndex(const size_t child) const
	{
		if (numChildren() <= child)
		{
			throw Error{ "P2PreparedShape::islandIndex(): child index out of range." };
		}

		const auto& offsets = m_data->islandOffsets;
		return static_cast<size_t>(std::upper_bound(offsets.begin(), offsets.end(), child) - offsets.begin() - 1);
	}
}
