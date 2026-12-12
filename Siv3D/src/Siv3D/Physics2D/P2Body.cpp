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

# include "P2WorldDetail.hpp"

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		Vec2 ToVec2(const b2Vec2 v) noexcept
		{
			return{ v.x, v.y };
		}

		void Teleport(const b2BodyId body, const Vec2 pos, const b2Rot rotation)
		{
			b2Body_WakeTouching(body);
			b2Body_SetAwake(body, true);
			b2Body_SetTransform(body, detail::P2Vector(pos), rotation);
		}
	}

	P2Shape::P2Shape(const std::shared_ptr<detail::P2WorldState>& state, const P2ShapeID id) noexcept
		: m_state{ state }
		, m_id{ id } {}

	detail::P2WorldDetail& P2Shape::world() const
	{
		if (!m_state || !m_state->world)
		{
			throw Error{ "P2Shape: the world no longer exists." };
		}
		return *m_state->world;
	}

	P2ShapeID P2Shape::id() const noexcept
	{
		return m_id;
	}

	bool P2Shape::isValid() const noexcept
	{
		return (m_state && m_state->world && m_state->world->valid(m_id));
	}

	bool P2Shape::isSensor() const
	{
		return b2Shape_IsSensor(world().native(m_id));
	}

	P2Filter P2Shape::getFilter() const
	{
		const auto filter = b2Shape_GetFilter(world().native(m_id));
		return{ filter.categoryBits, filter.maskBits, filter.groupIndex };
	}

	void P2Shape::setFilter(const P2Filter filter)
	{
		b2Shape_SetFilter(world().native(m_id), { filter.category, filter.mask, filter.group });
	}

	P2BodyRef::P2BodyRef(const std::shared_ptr<detail::P2WorldState>& state, const P2BodyID id) noexcept
		: m_state{ state }
		, m_id{ id } {}

	detail::P2WorldDetail& P2BodyRef::world() const
	{
		if (!m_state || !m_state->world)
		{
			throw Error{ "P2Body: the handle is empty or the world no longer exists." };
		}
		return *m_state->world;
	}

	P2BodyID P2BodyRef::id() const noexcept
	{
		return m_id;
	}

	bool P2BodyRef::isValid() const noexcept
	{
		return (m_state && m_state->world && m_state->world->valid(m_id));
	}

	P2BodyType P2BodyRef::getType() const
	{
		switch (b2Body_GetType(world().native(m_id)))
		{
		case b2_dynamicBody:
			return P2Dynamic;
		case b2_kinematicBody:
			return P2Kinematic;
		default:
			return P2Static;
		}
	}

	Vec2 P2BodyRef::getPos() const
	{
		return ToVec2(b2Body_GetPosition(world().native(m_id)));
	}

	void P2BodyRef::setPos(const Vec2 pos)
	{
		const auto body = world().native(m_id);
		Teleport(body, pos, b2Body_GetRotation(body));
	}

	double P2BodyRef::getAngle() const
	{
		const auto rotation = b2Body_GetRotation(world().native(m_id));
		return std::atan2(static_cast<double>(rotation.s), static_cast<double>(rotation.c));
	}

	void P2BodyRef::setTransform(const Vec2 pos, const double angle)
	{
		Teleport(world().native(m_id), pos, detail::P2Rotation(angle));
	}

	Vec2 P2BodyRef::getWorldCenter() const
	{
		return ToVec2(b2Body_GetWorldCenter(world().native(m_id)));
	}

	Vec2 P2BodyRef::getLocalCenter() const
	{
		return ToVec2(b2Body_GetLocalCenter(world().native(m_id)));
	}

	Vec2 P2BodyRef::getWorldPoint(const Vec2 localPoint) const
	{
		return ToVec2(b2Body_GetWorldPoint(world().native(m_id), detail::P2Vector(localPoint)));
	}

	Vec2 P2BodyRef::getLocalPoint(const Vec2 worldPoint) const
	{
		return ToVec2(b2Body_GetLocalPoint(world().native(m_id), detail::P2Vector(worldPoint)));
	}

	Vec2 P2BodyRef::getVelocity() const
	{
		return ToVec2(b2Body_GetLinearVelocity(world().native(m_id)));
	}

	void P2BodyRef::setVelocity(const Vec2 velocity)
	{
		b2Body_SetLinearVelocity(world().native(m_id), detail::P2Vector(velocity));
	}

	Vec2 P2BodyRef::getVelocityAt(const Vec2 worldPoint) const
	{
		return ToVec2(b2Body_GetWorldPointVelocity(world().native(m_id), detail::P2Vector(worldPoint)));
	}

	double P2BodyRef::getAngularVelocity() const
	{
		return b2Body_GetAngularVelocity(world().native(m_id));
	}

	void P2BodyRef::setAngularVelocity(const double angularVelocity)
	{
		b2Body_SetAngularVelocity(world().native(m_id), static_cast<float>(angularVelocity));
	}

	double P2BodyRef::getMass() const
	{
		return b2Body_GetMass(world().native(m_id));
	}

	double P2BodyRef::getInertia() const
	{
		return b2Body_GetRotationalInertia(world().native(m_id));
	}

	void P2BodyRef::applyForce(const Vec2 force)
	{
		b2Body_ApplyForceToCenter(world().native(m_id), detail::P2Vector(force), true);
	}

	void P2BodyRef::applyForceAt(const Vec2 force, const Vec2 point)
	{
		b2Body_ApplyForce(world().native(m_id), detail::P2Vector(force), detail::P2Vector(point), true);
	}

	void P2BodyRef::applyTorque(const double torque)
	{
		b2Body_ApplyTorque(world().native(m_id), static_cast<float>(torque), true);
	}

	void P2BodyRef::applyLinearImpulse(const Vec2 impulse)
	{
		b2Body_ApplyLinearImpulseToCenter(world().native(m_id), detail::P2Vector(impulse), true);
	}

	void P2BodyRef::applyLinearImpulseAt(const Vec2 impulse, const Vec2 point)
	{
		b2Body_ApplyLinearImpulse(world().native(m_id), detail::P2Vector(impulse), detail::P2Vector(point), true);
	}

	void P2BodyRef::applyAngularImpulse(const double impulse)
	{
		b2Body_ApplyAngularImpulse(world().native(m_id), static_cast<float>(impulse), true);
	}

	bool P2BodyRef::isAwake() const
	{
		return b2Body_IsAwake(world().native(m_id));
	}

	void P2BodyRef::setAwake(const bool awake)
	{
		b2Body_SetAwake(world().native(m_id), awake);
	}

	bool P2BodyRef::isEnabled() const
	{
		return b2Body_IsEnabled(world().native(m_id));
	}

	void P2BodyRef::setEnabled(const bool enabled)
	{
		const auto body = world().native(m_id);
		if (enabled)
		{
			b2Body_Enable(body);
		}
		else
		{
			b2Body_Disable(body);
		}
	}

	P2Shape P2BodyRef::shape() const
	{
		const auto& w = world();
		if (not w.valid(m_id))
		{
			throw Error{ "P2Body::shape(): invalid body." };
		}
		const auto first = w.bodies.data[m_id.index].first;
		if (first == detail::P2End)
		{
			throw Error{ "P2Body::shape(): the body has no shapes." };
		}
		return P2Shape{ m_state, { w.epoch, first, w.shapes.data[first].generation } };
	}

	P2Shape P2BodyRef::shape(const P2ShapeID id) const
	{
		const auto& w = world();
		if (!w.valid(id) || (w.shapes.data[id.index].owner != m_id))
		{
			throw Error{ "P2Body::shape(): the shape does not belong to this body." };
		}
		return P2Shape{ m_state, id };
	}

	P2ShapeID P2BodyRef::addShape(const Circle& circle, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ circle }, def);
	}

	P2ShapeID P2BodyRef::addShape(const RectF& rect, const P2ShapeDef& def)
	{
		return world().addShape(m_id, detail::P2Geometry{ rect }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const Circle& circle, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(circle, def);
	}

	P2ShapeID P2BodyRef::addSensor(const RectF& rect, P2ShapeDef def)
	{
		def.isSensor = true;
		return addShape(rect, def);
	}

	void P2BodyRef::drawShapes(const double thickness, const ColorF& color) const
	{
		const auto& w = world();
		const auto transform = b2Body_GetTransform(w.native(m_id));
		const auto project = [transform](const b2Vec2 local)
		{
			return ToVec2(b2TransformWorldPoint(transform, local));
		};

		for (uint32 i = w.bodies.data[m_id.index].first; i != detail::P2End; i = w.shapes.data[i].next)
		{
			const auto part = w.shapes.data[i].handle;
			if (b2Shape_IsSensor(part))
			{
				continue;
			}

			if (b2Shape_GetType(part) == b2_circleShape)
			{
				const auto c = b2Shape_GetCircle(part);
				const Circle circle{ project(c.center), c.radius };
				if (thickness == 0)
				{
					circle.draw(color);
				}
				else
				{
					circle.drawFrame(thickness, color);
				}
			}
			else
			{
				const auto box = b2Shape_GetPolygon(part);
				const auto& v = box.vertices;
				const Quad quad{ project(v[0]), project(v[1]), project(v[2]), project(v[3]) };
				if (thickness == 0)
				{
					quad.draw(color);
				}
				else
				{
					quad.drawFrame(thickness, color);
				}
			}
		}
	}

	void P2BodyRef::draw(const ColorF& color) const
	{
		drawShapes(0.0, color);
	}

	void P2BodyRef::drawFrame(const double thickness, const ColorF& color) const
	{
		if (0 < thickness)
		{
			drawShapes(thickness, color);
		}
	}

	P2Body::P2Body(const std::shared_ptr<detail::P2WorldState>& state, const P2BodyID id) noexcept
		: P2BodyRef{ state, id } {}

	P2Body::P2Body(P2Body&& other) noexcept
	{
		m_state = std::move(other.m_state);
		m_id = std::exchange(other.m_id, {});
	}

	P2Body& P2Body::operator =(P2Body&& other) noexcept
	{
		if (this != &other)
		{
			reset();
			m_state = std::move(other.m_state);
			m_id = std::exchange(other.m_id, {});
		}
		return *this;
	}

	P2Body::~P2Body()
	{
		reset();
	}

	void P2Body::reset() noexcept
	{
		if (isValid())
		{
			m_state->world->destroy(m_id);
		}
		m_state.reset();
		m_id = {};
	}
}
