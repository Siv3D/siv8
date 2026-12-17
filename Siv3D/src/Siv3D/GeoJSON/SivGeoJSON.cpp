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
// Original author: torin (yurkth)
//-----------------------------------------------

# include <Siv3D/GeoJSON.hpp>
# include <Siv3D/Geometry2D/IsClockwise.hpp>
# include <Siv3D/Polygon/PolygonDetail.hpp>
# include <Siv3D/Polygon/TriangleFan.hpp>
# include <algorithm>
# include <cmath>
# include <limits>

namespace s3d
{
	namespace
	{
		using Code = GeoJSONErrorCode;
		using Type = GeoJSONType;

		// 1 回の描画要求が D3D11VertexBufferManager2D::IndexBufferSize にも収まるようにする。
		constexpr size_t MaxIndexCount = ((detail::MaxPolygonVertexCount + 1) * 4);

		[[nodiscard]]
		size_t VertexCount(const PolygonData& polygon) noexcept
		{
			size_t count = polygon.outer.size();
			for (const auto& hole : polygon.inners)
			{
				count += hole.size();
			}
			return count;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSONError
	//
	////////////////////////////////////////////////////////////////

	String GeoJSONError::message() const
	{
		String result = U"GeoJSON";
		if (not path.isEmpty())
		{
			result += (U" [" + path + U"]");
		}
		if (not location.isEmpty())
		{
			result += (U" " + location);
		}
		result += (U": " + description);
		if (code == Code::TooManyIndices)
		{
			result += Format(U" (indices ", indexCount, U", limit ", limit, U")");
		}
		else if (code == Code::TooManyVertices)
		{
			result += Format(U" (vertices ", originalVertexCount, U" -> ", vertexCount, U", limit ", limit, U")");
		}
		return result;
	}

	void Formatter(FormatData& formatData, const GeoJSONError& error)
	{
		formatData.string += error.message();
	}

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSONConverter
	//
	////////////////////////////////////////////////////////////////

	struct detail::GeoJSONConverter
	{
		const GeoJSON2DOptions& options;

		[[nodiscard]]
		static GeoJSONError MakeError(const GeoJSONGeometry& geometry, const Code code, String description)
		{
			GeoJSONError error;
			error.code = code;
			error.description = std::move(description);
			if (geometry.m_path)
			{
				error.path = *geometry.m_path;
			}
			error.location = Unicode::FromUTF8(geometry.m_location);
			return error;
		}

		[[nodiscard]]
		Vec2 transform(const Vec2 point) const
		{
			const Vec2 p = ((point - options.origin) * options.scale);
			// Polygon では変換後の値を Float2 の描画用配列にも格納する。
			constexpr double Max = std::numeric_limits<float>::max();
			if (not ((std::abs(p.x) <= Max) && (std::abs(p.y) <= Max)))
			{
				throw GeoJSONError{ Code::InvalidCoordinates, U"Transformed coordinates are outside the drawing range", {}, {} };
			}
			return p;
		}

		void append(const GeoJSONGeometry& geometry, Array<Vec2>& dst) const
		{
			if ((geometry.m_type == Type::Point) || (geometry.m_type == Type::MultiPoint))
			{
				if (dst.isEmpty())
				{
					dst.reserve(geometry.m_coordinates.size());
				}
				for (const auto& point : geometry.m_coordinates)
				{
					dst.push_back(transform(point));
				}
			}
		}

		void append(const GeoJSONGeometry& geometry, Array<LineString>& dst) const
		{
			if ((geometry.m_type != Type::LineString) && (geometry.m_type != Type::MultiLineString))
			{
				return;
			}
			if (dst.isEmpty())
			{
				dst.reserve(geometry.m_parts.size());
			}
			for (const auto& part : geometry.m_parts)
			{
				LineString line;
				line.reserve(part.count);
				for (const auto& point : geometry.coordinates().subspan(part.offset, part.count))
				{
					line.push_back(transform(point));
				}
				if (0.0 < options.simplifyTolerance)
				{
					line = line.simplified(options.simplifyTolerance);
				}
				dst.push_back(std::move(line));
			}
		}

		void makeRing(Array<Vec2>& dst, const std::span<const Vec2> closed, const bool outer) const
		{
			// 閉じ点は読み込み時に検査済み。高度を除いた結果できる連続重複も取り除く。
			dst.reserve(closed.size() - 1);
			for (const auto& point : closed.first(closed.size() - 1))
			{
				const Vec2 p = transform(point);
				if (dst.isEmpty() || (p != dst.back()))
				{
					dst.push_back(p);
				}
			}
			if ((1 < dst.size()) && (dst.front() == dst.back()))
			{
				dst.pop_back();
			}
			if ((3 <= dst.size()) && (Geometry2D::IsClockwise(dst) != outer))
			{
				std::reverse((dst.begin() + 1), dst.end());
			}
		}

		void appendPolygon(const GeoJSONGeometry& geometry, const std::span<const GeoJSONPart> rings, MultiPolygon& dst) const
		{
			PolygonData polygon;
			polygon.inners.reserve(rings.size() - 1);
			for (const auto& ring : rings)
			{
				const bool outer = (ring.ringIndex == 0);
				auto& points = (outer ? polygon.outer : polygon.inners.emplace_back());
				makeRing(points, geometry.coordinates().subspan(ring.offset, ring.count), outer);
			}

			const size_t originalCount = VertexCount(polygon);
			const auto limitError = [&](const Code code, const char32* reason, const size_t count, const size_t limit)
			{
				GeoJSONError error;
				error.code = code;
				error.description = reason;
				error.originalVertexCount = originalCount;
				error.vertexCount = count;
				error.limit = limit;
				return error;
			};

			// 簡略化しない巨大面ではトポロジー検査も三角形分割も不要。
			const double tolerance = options.simplifyTolerance;
			if ((0.0 < tolerance) || (originalCount <= MaxPolygonVertexCount))
			{
				const auto failure = Polygon::Validate(polygon.outer, polygon.inners);
				if (failure != PolygonFailureType::Ok)
				{
					throw GeoJSONError{ Code::InvalidPolygon, Format(U"Invalid polygon: ", failure), {}, {} };
				}

				if (0.0 < tolerance)
				{
					if (auto simplified = SimplifyPolygonRings(polygon.outer, polygon.inners, tolerance))
					{
						polygon = std::move(*simplified);
					}
				}
			}

			if (not FitsPolygonVertexLimit(polygon.outer.size(), polygon.inners))
			{
				throw limitError(Code::TooManyVertices, U"Too many vertices in one polygon", VertexCount(polygon), MaxPolygonVertexCount);
			}

			const auto& shape = dst.emplace_back(polygon.outer, std::move(polygon.inners), SkipValidation::Yes);
			if (shape.isEmpty())
			{
				throw GeoJSONError{ Code::TriangulationFailed, U"Could not triangulate polygon", {}, {} };
			}
			if ((MaxIndexCount / 3) < shape.indices().size())
			{
				auto error = limitError(Code::TooManyIndices, U"Too many triangle indices in one polygon", shape.vertices().size(), MaxIndexCount);
				error.indexCount = (shape.indices().size() * 3);
				throw error;
			}
		}

		void append(const GeoJSONGeometry& geometry, MultiPolygon& dst) const
		{
			if (((geometry.m_type != Type::Polygon) && (geometry.m_type != Type::MultiPolygon)) || geometry.m_parts.isEmpty())
			{
				return;
			}
			auto remaining = geometry.parts();
			if (dst.isEmpty())
			{
				dst.reserve(remaining.back().polygonIndex + 1);
			}
			while (not remaining.empty())
			{
				size_t count = 1;
				while ((count < remaining.size()) && (remaining[count].ringIndex != 0))
				{
					++count;
				}
				try
				{
					appendPolygon(geometry, remaining.first(count), dst);
				}
				catch (GeoJSONError& error)
				{
					if (geometry.m_type == Type::MultiPolygon)
					{
						error.location = (U"/" + ToString(remaining.front().polygonIndex));
					}
					throw;
				}
				remaining = remaining.subspan(count);
			}
		}

		template <class Output>
		void collect(const GeoJSONGeometry& geometry, Output& dst) const
		{
			if (geometry.m_type == Type::GeometryCollection)
			{
				for (const auto& child : geometry.m_geometries)
				{
					collect(child, dst);
				}
				return;
			}
			try
			{
				append(geometry, dst);
			}
			catch (GeoJSONError& error)
			{
				if (geometry.m_path)
				{
					error.path = *geometry.m_path;
				}
				error.location = (Unicode::FromUTF8(geometry.m_location) + U"/coordinates" + error.location);
				throw;
			}
		}

		template <class Output>
		[[nodiscard]]
		Result<Output, GeoJSONError> convert(const GeoJSONGeometry& geometry) const
		{
			if ((not options.origin.isFinite()) || (not options.scale.isFinite())
				|| (options.scale.x == 0.0) || (options.scale.y == 0.0)
				|| (not std::isfinite(options.simplifyTolerance)) || (options.simplifyTolerance < 0.0))
			{
				return Err{ MakeError(geometry, Code::InvalidOptions, U"Invalid origin, scale or simplification tolerance") };
			}

			Output dst;
			try
			{
				collect(geometry, dst);
			}
			catch (GeoJSONError& error)
			{
				return Err{ std::move(error) };
			}
			return dst;
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSONGeometry
	//
	////////////////////////////////////////////////////////////////

	Result<Array<Vec2>, GeoJSONError> GeoJSONGeometry::toPoints(const GeoJSON2DOptions& options) const
	{
		return detail::GeoJSONConverter{ options }.convert<Array<Vec2>>(*this);
	}

	Result<Array<LineString>, GeoJSONError> GeoJSONGeometry::toLineStrings(const GeoJSON2DOptions& options) const
	{
		return detail::GeoJSONConverter{ options }.convert<Array<LineString>>(*this);
	}

	Result<MultiPolygon, GeoJSONError> GeoJSONGeometry::toMultiPolygon(const GeoJSON2DOptions& options) const
	{
		return detail::GeoJSONConverter{ options }.convert<MultiPolygon>(*this);
	}
}
