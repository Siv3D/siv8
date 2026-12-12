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
# include "P2ChainData.hpp"
# include <box2d/constants.h>
# include <algorithm>

namespace s3d
{
	namespace
	{
		using detail::P2Geometry;
		using detail::P2Vector;

		[[nodiscard]]
		b2Segment Segment(const Line& line)
		{
			const b2Segment segment{ P2Vector(line.start), P2Vector(line.end) };
			if (b2DistanceSquared(segment.point1, segment.point2) <= (B2_LINEAR_SLOP * B2_LINEAR_SLOP))
			{
				throw Error{ "Physics2D: a segment must be longer than 0.005 m." };
			}
			return segment;
		}

		[[nodiscard]]
		P2Geometry::Value Capsule(const Line& line, const double radius)
		{
			const float r = static_cast<float>(radius);
			if (!(0 < r))
			{
				throw Error{ "Physics2D: a capsule requires a positive radius." };
			}
			if (line.start == line.end)
			{
				return b2Circle{ P2Vector(line.start), r };
			}
			const auto segment = Segment(line);
			return b2Capsule{ segment.point1, segment.point2, r };
		}

		[[nodiscard]]
		b2Polygon MakeBox(const RectF& rect, const double radius = 0)
		{
			const b2Vec2 center = P2Vector(rect.center());
			const float x = static_cast<float>(rect.w * 0.5 - radius);
			const float y = static_cast<float>(rect.h * 0.5 - radius);
			if (!((0 < x) && (0 < y))
				|| ((center.x - x) == (center.x + x)) || ((center.y - y) == (center.y + y)))
			{
				throw Error{ "Physics2D: a box must have positive width and height in local coordinates." };
			}
			return b2MakeOffsetRoundedBox(x, y, center, b2Rot_identity, static_cast<float>(radius));
		}

		[[nodiscard]]
		P2Geometry::Value RoundedBox(const RoundRect& rect)
		{
			const double limit = (std::min(rect.w, rect.h) * 0.5);
			if (!(0 < limit) || (rect.r < 0))
			{
				throw Error{ "Physics2D: expected positive dimensions and a non-negative corner radius." };
			}
			if (rect.r < limit)
			{
				return MakeBox(rect.rect, rect.r);
			}

			// The radius expands the core. At the limit the core is a line or a point.
			const Vec2 offset{ (rect.w * 0.5 - limit), (rect.h * 0.5 - limit) };
			return Capsule(Line{ (rect.center() - offset), (rect.center() + offset) }, limit);
		}

		[[nodiscard]]
		b2Polygon Convex(const std::span<const b2Vec2> points)
		{
			const auto hull = b2ComputeHull(points.data(), static_cast<int>(points.size()));
			if ((hull.count != static_cast<int>(points.size())) || !b2ValidateHull(&hull))
			{
				throw Error{ "Physics2D: the convex shape is degenerate or too thin." };
			}
			return b2MakePolygon(&hull, 0);
		}

		[[nodiscard]]
		Quad Clockwise(const Quad& q)
		{
			const double area2 = (q.p2 - q.p0).cross(q.p3 - q.p1);
			if (area2 == 0)
			{
				throw Error{ "Physics2D: a quad must have positive area." };
			}
			return ((area2 > 0) ? q : Quad{ q.p0, q.p3, q.p2, q.p1 });
		}

		[[nodiscard]]
		Vec2 Center(const Quad& quad)
		{
			const auto q = Clockwise(quad);
			// Signed areas handle either choice of the reflex vertex.
			const auto a = (q.p1 - q.p0);
			const auto b = (q.p2 - q.p0);
			const auto c = (q.p3 - q.p0);
			const double u = a.cross(b);
			const double v = b.cross(c);
			return (q.p0 + ((a * u + c * v) / (u + v) + b) / 3);
		}

		[[nodiscard]]
		Vec2 Center(const Circle& circle) noexcept
		{
			return circle.center;
		}

		[[nodiscard]]
		Vec2 Center(const Triangle& triangle) noexcept
		{
			return triangle.centroid();
		}

		[[nodiscard]]
		Vec2 Center(const P2Capsule& capsule) noexcept
		{
			return capsule.line.center();
		}

		template <class Shape>
		[[nodiscard]]
		Vec2 Center(const Shape& shape) noexcept
		{
			return shape.center();
		}

		[[nodiscard]]
		P2Capsule Local(const P2Capsule& capsule, const Vec2 center) noexcept
		{
			return{ capsule.line.movedBy(-center), capsule.r };
		}

		template <class Shape>
		[[nodiscard]]
		Shape Local(const Shape& shape, const Vec2 center) noexcept
		{
			return shape.movedBy(-center);
		}

		template <class Shape>
		[[nodiscard]]
		P2Body AtCenter(P2World& world, const P2BodyType type, const Shape& shape, const P2ShapeDef& def)
		{
			const Vec2 center = Center(shape);
			return world.createBody({ .type = type, .pos = center }, Local(shape, center), def);
		}
	}

	namespace detail
	{
		b2Circle P2MakeCircle(const Circle& circle)
		{
			const float radius = static_cast<float>(circle.r);
			if (!(0 < radius))
			{
				throw Error{ "Physics2D: a circle must have a positive radius." };
			}
			return{ P2Vector(circle.center), radius };
		}

		P2Geometry::P2Geometry(const Circle& circle)
			: value{ P2MakeCircle(circle) } {}

		P2Geometry::P2Geometry(const RectF& rect)
			: value{ MakeBox(rect) } {}

		P2Geometry::P2Geometry(const RoundRect& rect)
			: value{ RoundedBox(rect) } {}

		P2Geometry::P2Geometry(const P2Capsule& capsule)
			: value{ Capsule(capsule.line, capsule.r) } {}

		P2Geometry::P2Geometry(const Line& line)
			: value{ Segment(line) } {}

		P2Geometry::P2Geometry(const Triangle& triangle)
		{
			const b2Vec2 points[]{ P2Vector(triangle.p0), P2Vector(triangle.p1), P2Vector(triangle.p2) };
			value = Convex(points);
		}

		P2Geometry::P2Geometry(const Quad& quad, const bool requireConvex)
		{
			const auto q = Clockwise(quad);
			if (q.isConvex())
			{
				const b2Vec2 points[]{ P2Vector(q.p0), P2Vector(q.p1), P2Vector(q.p2), P2Vector(q.p3) };
				value = Convex(points);
				return;
			}
			if (requireConvex)
			{
				throw Error{ "Physics2D: a query requires a convex quad." };
			}
			auto prepared = P2PreparedShape::Prepare(q.asPolygon());
			if (not prepared)
			{
				throw Error{ prepared.error().message() };
			}
			value = std::move(prepared->m_data);
		}

		P2Geometry::P2Geometry(const P2PreparedShape& shape)
			: value{ shape.m_data }
		{
			if (not shape.m_data)
			{
				throw Error{ "Physics2D: this prepared shape has been moved." };
			}
		}

		P2Geometry::P2Geometry(const P2Chain& chain)
			: value{ chain.m_data }
		{
			if (not chain.m_data)
			{
				throw Error{ "Physics2D: this chain has been moved." };
			}
		}

		size_t P2Geometry::numChildren() const noexcept
		{
			if (const auto* polygon = std::get_if<PolygonData>(&value))
			{
				return (*polygon)->pieces.size();
			}
			if (const auto* chain = std::get_if<ChainData>(&value))
			{
				return (*chain)->numChildren();
			}
			return 1;
		}

		b2ShapeId P2Geometry::create(const b2BodyId body, const b2ShapeDef& def, const uint32 child) const
		{
			return std::visit([&]<class T>(const T& shape) -> b2ShapeId
			{
				if constexpr (std::is_same_v<T, b2Circle>)
				{
					return b2CreateCircleShape(body, &def, &shape);
				}
				else if constexpr (std::is_same_v<T, b2Polygon>)
				{
					return b2CreatePolygonShape(body, &def, &shape);
				}
				else if constexpr (std::is_same_v<T, b2Capsule>)
				{
					return b2CreateCapsuleShape(body, &def, &shape);
				}
				else if constexpr (std::is_same_v<T, b2Segment>)
				{
					return b2CreateSegmentShape(body, &def, &shape);
				}
				else if constexpr (std::is_same_v<T, PolygonData>)
				{
					return b2CreatePolygonShape(body, &def, &shape->pieces[child]);
				}
				else
				{
					return shape->create(body, def, child);
				}
			}, value);
		}

		b2ShapeProxy P2MakeQueryProxy(const P2QueryShape& shape, b2Pos& origin)
		{
			// Give Box2D a local proxy and a separate world position, just as for body creation.
			const P2Geometry geometry = std::visit([&]<class Shape>(const Shape& input)
			{
				const Vec2 center = Center(input);
				origin = P2Vector(center);
				if constexpr (std::is_same_v<Shape, Quad>)
				{
					return P2Geometry{ Local(input, center), true };
				}
				else
				{
					return P2Geometry{ Local(input, center) };
				}
			}, shape);

			if (const auto* box = std::get_if<b2Polygon>(&geometry.value))
			{
				return b2MakeProxy(box->vertices, box->count, box->radius);
			}
			if (const auto* capsule = std::get_if<b2Capsule>(&geometry.value))
			{
				return{ { capsule->center1, capsule->center2 }, 2, capsule->radius };
			}
			if (const auto* line = std::get_if<b2Segment>(&geometry.value))
			{
				return{ { line->point1, line->point2 }, 2, 0 };
			}
			if (const auto* circle = std::get_if<b2Circle>(&geometry.value))
			{
				return{ { circle->center }, 1, circle->radius };
			}
			throw Error{ "Physics2D: a query requires a convex shape." };
		}
	}

	P2Body P2World::createStatic(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Static, capsule, def);
	}

	P2Body P2World::createStatic(const RoundRect& rect, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Static, rect, def);
	}

	P2Body P2World::createStatic(const Triangle& triangle, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Static, triangle, def);
	}

	P2Body P2World::createStatic(const Quad& quad, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Static, quad, def);
	}

	P2Body P2World::createStatic(const Line& line, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Static, line, def);
	}

	P2Body P2World::createStatic(const P2Chain& chain, const P2ShapeDef& def)
	{
		return createBody({ .type = P2Static }, chain, def);
	}

	P2Body P2World::createKinematic(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Kinematic, capsule, def);
	}

	P2Body P2World::createKinematic(const RoundRect& rect, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Kinematic, rect, def);
	}

	P2Body P2World::createKinematic(const Triangle& triangle, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Kinematic, triangle, def);
	}

	P2Body P2World::createKinematic(const Quad& quad, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Kinematic, quad, def);
	}

	P2Body P2World::createKinematic(const Line& line, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Kinematic, line, def);
	}

	P2Body P2World::createKinematic(const P2Chain& chain, const P2ShapeDef& def)
	{
		return createBody({ .type = P2Kinematic }, chain, def);
	}

	P2Body P2World::createDynamic(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Dynamic, capsule, def);
	}

	P2Body P2World::createDynamic(const RoundRect& rect, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Dynamic, rect, def);
	}

	P2Body P2World::createDynamic(const Triangle& triangle, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Dynamic, triangle, def);
	}

	P2Body P2World::createDynamic(const Quad& quad, const P2ShapeDef& def)
	{
		return AtCenter(*this, P2Dynamic, quad, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const P2Capsule& capsule, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ capsule }, shape) };
	}

	P2ShapeID P2BodyRef::addShape(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ capsule }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const P2Capsule& capsule, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(capsule, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const RoundRect& rect, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ rect }, shape) };
	}

	P2ShapeID P2BodyRef::addShape(const RoundRect& rect, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ rect }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const RoundRect& rect, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(rect, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const Triangle& triangle, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ triangle }, shape) };
	}

	P2ShapeID P2BodyRef::addShape(const Triangle& triangle, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ triangle }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const Triangle& triangle, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(triangle, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const Quad& quad, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ quad }, shape) };
	}

	P2ShapeID P2BodyRef::addShape(const Quad& quad, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ quad }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const Quad& quad, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(quad, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const Line& line, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ line }, shape) };
	}

	P2ShapeID P2BodyRef::addShape(const Line& line, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ line }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const Line& line, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(line, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const P2Chain& chain, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ chain }, shape) };
	}

	P2ShapeID P2BodyRef::addShape(const P2Chain& chain, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ chain }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const P2Chain& chain, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(chain, def);
	}
}
