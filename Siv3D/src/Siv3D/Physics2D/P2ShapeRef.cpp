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
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/LineCap.hpp>
# include <Siv3D/Transformer2D.hpp>

namespace s3d
{
	P2ShapeRef::P2ShapeRef(const std::shared_ptr<detail::P2WorldState>& state, const P2ShapeID id) noexcept
		: m_state{ state }
		, m_id{ id } {}

	detail::P2WorldDetail& P2ShapeRef::world() const
	{
		if (!m_state || !m_state->world)
		{
			throw Error{ "P2ShapeRef: the world no longer exists." };
		}
		return *m_state->world;
	}

	bool P2ShapeRef::isValid() const noexcept
	{
		return (m_state && m_state->world && m_state->world->valid(m_id));
	}

	bool P2ShapeRef::isSensor() const
	{
		return world().part(m_id).isSensor;
	}

	size_t P2ShapeRef::numChildren() const
	{
		const auto& w = world();
		return w.children(w.part(m_id)).size();
	}

	double P2ShapeRef::getDensity() const
	{
		return (b2Shape_GetDensity(world().part(m_id).handle) * detail::P2SquareCentimetersPerSquareMeter);
	}

	void P2ShapeRef::setDensity(const double density)
	{
		auto& w = world();
		const auto& part = w.editablePart(m_id);
		if (density < 0)
		{
			throw Error{ "P2ShapeRef: density must be non-negative." };
		}
		if (((part.type == P2ShapeType::Line) || (part.type == P2ShapeType::Chain)) && (density != 0))
		{
			throw Error{ "P2ShapeRef: segments and chains cannot have mass." };
		}
		const float value = detail::P2Density(density);
		if (value == b2Shape_GetDensity(part.handle))
		{
			return;
		}

		const auto& body = w.bodies.data[detail::P2IDAccess::Index(part.ownerKey)];
		if ((value == 0) && (b2Body_GetType(body.handle) == b2_dynamicBody))
		{
			bool hasMass = false;
			for (uint32 i = body.first; i != detail::P2End; i = w.shapes.data[i].next)
			{
				if ((i != detail::P2IDAccess::Index(m_id)) && (0 < b2Shape_GetDensity(w.shapes.data[i].handle)))
				{
					hasMass = true;
					break;
				}
			}
			if (not hasMass)
			{
				throw Error{ "P2ShapeRef: a dynamic body requires positive mass." };
			}
		}

		const auto children = w.children(part);
		for (const auto child : children)
		{
			b2Shape_SetDensity(child, value, (children.size() == 1));
		}
		if (1 < children.size())
		{
			b2Body_UpdateMassFromShapes(body.handle);
		}
		b2Body_SetAwake(body.handle, true);
	}

	P2Filter P2ShapeRef::getFilter() const
	{
		const auto filter = b2Shape_GetFilter(world().part(m_id).handle);
		return{ filter.categoryBits, filter.maskBits, filter.groupIndex };
	}

	void P2ShapeRef::setFilter(const P2Filter filter)
	{
		auto& w = world();
		for (const auto child : w.children(w.editablePart(m_id)))
		{
			b2Shape_SetFilter(child, { filter.category, filter.mask, filter.group });
		}
	}

	namespace
	{
		using detail::P2ShapeSlot;
		using detail::P2WorldDetail;

		[[nodiscard]]
		const P2ShapeSlot& CheckedPart(const P2WorldDetail& world, const P2ShapeID id, const P2ShapeType type)
		{
			const auto& part = world.part(id);
			if (part.type != type)
			{
				throw Error{ "P2ShapeRef: the requested geometry does not match the part. Check getType()." };
			}
			return part;
		}

		// Share the same projection for individual getters and direct drawing.
		// A body needs only one transform, even when it has many parts.
		struct Pose
		{
			b2WorldTransform transform;

			explicit Pose(const b2BodyId body) noexcept
				: transform{ b2Body_GetTransform(body) } {}

			Pose(const P2WorldDetail& world, const P2ShapeSlot& part) noexcept
				: Pose{ world.bodies.data[detail::P2IDAccess::Index(part.ownerKey)].handle } {}

			[[nodiscard]]
			Vec2 position() const noexcept
			{
				return{ transform.p.x, transform.p.y };
			}

			[[nodiscard]]
			Vec2 project(const b2Vec2 point) const noexcept
			{
				const auto p = b2TransformWorldPoint(transform, point);
				return{ p.x, p.y };
			}

			[[nodiscard]]
			Mat3x2 matrix() const noexcept
			{
				const auto [c, s] = transform.q;
				return{ c, s, -s, c, transform.p.x, transform.p.y };
			}

			[[nodiscard]]
			Circle circle(const b2ShapeId id) const
			{
				const auto c = b2Shape_GetCircle(id);
				return{ project(c.center), c.radius };
			}

			[[nodiscard]]
			Line line(const b2ShapeId id) const
			{
				const auto edge = b2Shape_GetSegment(id);
				return{ project(edge.point1), project(edge.point2) };
			}

			[[nodiscard]]
			Triangle triangle(const b2ShapeId id) const
			{
				const auto polygon = b2Shape_GetPolygon(id);
				const auto& v = polygon.vertices;
				return{ project(v[0]), project(v[1]), project(v[2]) };
			}

			[[nodiscard]]
			Quad quad(const b2ShapeId id) const
			{
				const auto polygon = b2Shape_GetPolygon(id);
				const auto& v = polygon.vertices;
				return{ project(v[0]), project(v[1]), project(v[2]), project(v[3]) };
			}
		};

		[[nodiscard]]
		RoundRect LocalRoundRect(const b2ShapeId id)
		{
			const auto box = b2Shape_GetPolygon(id);
			const auto& v = box.vertices;
			const double r = box.radius;
			return{ (v[0].x - r), (v[0].y - r), (v[2].x - v[0].x + 2 * r), (v[2].y - v[0].y + 2 * r), r };
		}
	}

	P2ShapeType P2ShapeRef::getType() const
	{
		return world().part(m_id).type;
	}

	Circle P2ShapeRef::getCircle() const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Circle);
		return Pose{ w, part }.circle(part.handle);
	}

	P2Capsule P2ShapeRef::getCapsule() const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Capsule);
		const Pose pose{ w, part };
		const auto c = b2Shape_GetCapsule(part.handle);
		return{ Line{ pose.project(c.center1), pose.project(c.center2) }, c.radius };
	}

	Line P2ShapeRef::getLine() const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Line);
		return Pose{ w, part }.line(part.handle);
	}

	P2ChainGeometry P2ShapeRef::getChain() const
	{
		P2ChainGeometry result;
		getChain(result);
		return result;
	}

	void P2ShapeRef::getChain(P2ChainGeometry& dst) const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Chain);
		const auto& chain = *w.composites[part.composite].chain;
		const Pose pose{ w, part };
		const auto q = pose.transform.q;
		const Vec2 pos = pose.position();
		dst.points.clear();
		dst.points.reserve(chain.points.size());
		for (const Vec2 p : chain.points)
		{
			dst.points.emplace_back((p.x * q.c - p.y * q.s + pos.x), (p.x * q.s + p.y * q.c + pos.y));
		}
		dst.closed = chain.closed;
		dst.oneSided = chain.oneSided;
	}

	Triangle P2ShapeRef::getTriangle() const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Triangle);
		return Pose{ w, part }.triangle(part.handle);
	}

	Quad P2ShapeRef::getQuad() const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Quad);
		return Pose{ w, part }.quad(part.handle);
	}

	P2OrientedRoundRect P2ShapeRef::getRoundRect() const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::RoundRect);
		const Pose pose{ w, part };
		const auto q = pose.transform.q;
		const auto rect = LocalRoundRect(part.handle);
		const Vec2 center = pose.project(detail::P2Vector(rect.center()));
		return{ rect.movedBy(center - rect.center()), std::atan2(static_cast<double>(q.s), static_cast<double>(q.c)) };
	}

	size_t P2ShapeRef::numPolygons() const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Polygon);
		return w.composites[part.composite].polygon->drawing.size();
	}

	Polygon P2ShapeRef::getPolygon(const size_t index) const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Polygon);
		const auto& polygons = w.composites[part.composite].polygon->drawing;
		if (polygons.size() <= index)
		{
			throw Error{ "P2ShapeRef::getPolygon(): island index out of range." };
		}
		const Pose pose{ w, part };
		return polygons[index].transformed(pose.transform.q.s, pose.transform.q.c, pose.position());
	}

	MultiPolygon P2ShapeRef::getMultiPolygon() const
	{
		MultiPolygon result;
		getMultiPolygon(result);
		return result;
	}

	void P2ShapeRef::getMultiPolygon(MultiPolygon& dst) const
	{
		const auto& w = world();
		const auto& part = CheckedPart(w, m_id, P2ShapeType::Polygon);
		const Pose pose{ w, part };
		dst = w.composites[part.composite].polygon->drawing;
		dst.transform(pose.transform.q.s, pose.transform.q.c, pose.position());
	}

	namespace
	{
		// A width of zero denotes a fill. Outline entry points skip non-positive
		// widths before reaching the body traversal.
		struct Paint
		{
			double thickness;
			const ColorF& color;
			const ColorF* radiusColor;

			void draw(const auto& shape) const
			{
				if (thickness == 0)
				{
					shape.draw(color);
				}
				else
				{
					shape.drawFrame(thickness, color);
				}
			}

			void drawCircle(const Circle& circle, const b2Rot rotation) const
			{
				draw(circle);
				if (radiusColor)
				{
					const double length = (circle.r - thickness * 0.5);
					if (0 < length)
					{
						const Vec2 axis{ rotation.c, rotation.s };
						Line{ circle.center, (circle.center + axis * length) }.draw(LineCap::Flat, LineCap::Flat, thickness, *radiusColor);
					}
				}
			}

			void drawCapsule(const Pose& pose, const b2Capsule& capsule) const
			{
				const Vec2 a = pose.project(capsule.center1);
				if (thickness == 0)
				{
					Line{ a, pose.project(capsule.center2) }.draw(LineCap::Round, LineCap::Round, (2.0 * capsule.radius), color);
					return;
				}
				const auto axis = b2Sub(capsule.center2, capsule.center1);
				const float length = b2Length(axis);
				const auto dir = b2RotateVector(pose.transform.q, b2MulSV((1.0f / length), axis));
				const Transformer2D local{ Mat3x2{ dir.x, dir.y, -dir.y, dir.x, static_cast<float>(a.x), static_cast<float>(a.y) } };
				const double r = capsule.radius;
				RoundRect{ -r, -r, (length + 2 * r), (2 * r), r }.drawFrame(thickness, color);
			}

			void drawLines(const P2WorldDetail& w, const P2ShapeSlot& part, const Pose& pose) const
			{
				double width = thickness;
				if (width == 0)
				{
					const double scale = Graphics2D::GetRMSScaling();
					if (scale == 0)
					{
						return;
					}
					width = (1.0 / scale);
				}
				if (part.type == P2ShapeType::Line)
				{
					pose.line(part.handle).draw(LineCap::Flat, LineCap::Flat, width, color);
					return;
				}

				const auto& chain = *w.composites[part.composite].chain;
				const Transformer2D local{ pose.matrix() };
				if (chain.closed)
				{
					chain.points.drawClosed(width, color);
				}
				else
				{
					chain.points.draw(LineCap::Flat, width, color);
				}
			}

			void drawPart(const P2WorldDetail& w, const P2ShapeSlot& part, const Pose& pose) const
			{
				switch (part.type)
				{
				case P2ShapeType::Circle:
					drawCircle(pose.circle(part.handle), pose.transform.q);
					break;
				case P2ShapeType::Capsule:
					drawCapsule(pose, b2Shape_GetCapsule(part.handle));
					break;
				case P2ShapeType::Line:
				case P2ShapeType::Chain:
					drawLines(w, part, pose);
					break;
				case P2ShapeType::Triangle:
					draw(pose.triangle(part.handle));
					break;
				case P2ShapeType::Quad:
					draw(pose.quad(part.handle));
					break;
				case P2ShapeType::RoundRect:
					{
						const Transformer2D local{ pose.matrix() };
						draw(LocalRoundRect(part.handle));
						break;
					}
				case P2ShapeType::Polygon:
					{
						const auto& drawing = w.composites[part.composite].polygon->drawing;
						if (thickness == 0)
						{
							drawing.drawTransformed(pose.transform.q.s, pose.transform.q.c, pose.position(), color);
						}
						else
						{
							const Transformer2D local{ pose.matrix() };
							drawing.drawFrame(thickness, color);
						}
						break;
					}
				}
			}
		};
	}

	void P2ShapeRef::drawShape(const double thickness, const ColorF& color, const ColorF* const radiusColor) const
	{
		const auto& w = world();
		const auto& part = w.part(m_id);
		Paint{ thickness, color, radiusColor }.drawPart(w, part, Pose{ w, part });
	}

	void P2BodyRef::drawShapes(const double thickness, const ColorF& color, const ColorF* const radiusColor) const
	{
		const auto& w = world();
		const Pose pose{ w.native(m_id) };
		const Paint paint{ thickness, color, radiusColor };
		for (uint32 i = w.bodies.data[detail::P2IDAccess::Index(m_id)].first; i != detail::P2End; i = w.shapes.data[i].next)
		{
			const auto& part = w.shapes.data[i];
			if (not part.isSensor)
			{
				paint.drawPart(w, part, pose);
			}
		}
	}
}
