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
# include <Siv3D/Format.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		constexpr const char32* Reason(const P2ErrorCode code) noexcept
		{
			switch (code)
			{
			case P2ErrorCode::Empty:
				return U"empty polygon";
			case P2ErrorCode::InvalidPolygon:
				return U"invalid outer ring";
			case P2ErrorCode::InvalidHole:
				return U"invalid hole";
			case P2ErrorCode::OverlappingIslands:
				return U"overlapping islands";
			case P2ErrorCode::PrecisionLoss:
				return U"loss of contour precision in local coordinates";
			case P2ErrorCode::TriangulationFailed:
				return U"triangulation failed";
			case P2ErrorCode::InvalidPartition:
				return U"partition does not preserve the boundary or area";
			case P2ErrorCode::Unrepresentable:
				return U"cannot represent the contour with convex shapes";
			case P2ErrorCode::TooManyVertices:
				return U"too many vertices in one island";
			case P2ErrorCode::TooManyPieces:
				return U"too many convex shapes";
			}
			return U"unknown error";
		}

		template <class Shape>
		[[nodiscard]]
		P2PreparedShape PrepareOrThrow(const Shape& shape, const Vec2 origin = { 0, 0 })
		{
			auto result = P2PreparedShape::Prepare(shape, origin);
			if (not result)
			{
				throw Error{ result.error().message() };
			}
			return std::move(*result);
		}

		void CheckHoles(const Polygon& polygon, const size_t island = 0)
		{
			// Polygon::centroid() uses the first point of each hole as its reference.
			const auto& holes = polygon.inners();
			for (size_t i = 0; i < holes.size(); ++i)
			{
				if (holes[i].empty())
				{
					throw Error{ P2Error{ P2ErrorCode::InvalidHole, island, (i + 1) }.message() };
				}
			}
		}

		void CheckHoles(const MultiPolygon& polygons)
		{
			for (size_t i = 0; i < polygons.size(); ++i)
			{
				CheckHoles(polygons[i], i);
			}
		}

		template <class Shape>
		[[nodiscard]]
		P2Body CreateAtCentroid(P2World& world, const P2BodyType type, const Shape& shape, const P2ShapeDef& def)
		{
			CheckHoles(shape);
			const Vec2 origin = shape.centroid().value_or(Vec2::Zero());
			return world.createBody({ .type = type, .pos = origin }, PrepareOrThrow(shape, origin), def);
		}
	}

	String P2Error::message() const
	{
		String result = Format(U"Physics2D: ", Reason(code), U" (island ", island);
		if (ring)
		{
			result += Format(U", ring ", *ring);
		}
		if (vertex)
		{
			result += Format(U", vertex ", *vertex);
		}
		result += U").";
		return result;
	}

	detail::P2Geometry::P2Geometry(const std::shared_ptr<const P2PreparedData>& data)
		: center{}
		, halfSize{}
		, circle{ false }
		, prepared{ &data }
	{
		if (not data)
		{
			throw Error{ "Physics2D: this prepared shape has been moved." };
		}
	}

	P2Body P2World::createStatic(const Polygon& polygon, const P2ShapeDef& def)
	{
		return CreateAtCentroid(*this, P2Static, polygon, def);
	}

	P2Body P2World::createStatic(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return CreateAtCentroid(*this, P2Static, polygons, def);
	}

	P2Body P2World::createKinematic(const Polygon& polygon, const P2ShapeDef& def)
	{
		return CreateAtCentroid(*this, P2Kinematic, polygon, def);
	}

	P2Body P2World::createKinematic(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return CreateAtCentroid(*this, P2Kinematic, polygons, def);
	}

	P2Body P2World::createDynamic(const Polygon& polygon, const P2ShapeDef& def)
	{
		return CreateAtCentroid(*this, P2Dynamic, polygon, def);
	}

	P2Body P2World::createDynamic(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return CreateAtCentroid(*this, P2Dynamic, polygons, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const Polygon& polygon, const P2ShapeDef& shape)
	{
		return createBody(body, PrepareOrThrow(polygon), shape);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const MultiPolygon& polygons, const P2ShapeDef& shape)
	{
		return createBody(body, PrepareOrThrow(polygons), shape);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const P2PreparedShape& prepared, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ prepared.m_data }, shape) };
	}

	P2ShapeID P2BodyRef::addShape(const Polygon& polygon, const P2ShapeDef& def)
	{
		return addShape(PrepareOrThrow(polygon), def);
	}

	P2ShapeID P2BodyRef::addShape(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return addShape(PrepareOrThrow(polygons), def);
	}

	P2ShapeID P2BodyRef::addShape(const P2PreparedShape& prepared, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ prepared.m_data }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const Polygon& polygon, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(polygon, def);
	}

	P2ShapeID P2BodyRef::addSensor(const MultiPolygon& polygons, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(polygons, def);
	}

	P2ShapeID P2BodyRef::addSensor(const P2PreparedShape& prepared, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(prepared, def);
	}
}
