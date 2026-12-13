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
	namespace
	{
		[[nodiscard]]
		Vec2 ToVec2(const b2Vec2 v) noexcept
		{
			return{ v.x, v.y };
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
		return b2Shape_IsSensor(world().part(m_id).handle);
	}

	size_t P2Shape::numChildren() const
	{
		const auto& w = world();
		return w.children(w.part(m_id)).size();
	}

	double P2Shape::getDensity() const
	{
		return (b2Shape_GetDensity(world().part(m_id).handle) * detail::P2SquareCentimetersPerSquareMeter);
	}

	void P2Shape::setDensity(const double density)
	{
		auto& w = world();
		const auto& part = w.editablePart(m_id);
		if (density < 0)
		{
			throw Error{ "P2Shape: density must be non-negative." };
		}
		if (part.isLine && (density != 0))
		{
			throw Error{ "P2Shape: segments and chains cannot have mass." };
		}
		const float value = detail::P2Density(density);
		if (value == b2Shape_GetDensity(part.handle))
		{
			return;
		}

		const auto& body = w.bodies.data[part.owner.index];
		if ((value == 0) && (b2Body_GetType(body.handle) == b2_dynamicBody))
		{
			bool hasMass = false;
			for (uint32 i = body.first; i != detail::P2End; i = w.shapes.data[i].next)
			{
				if ((i != m_id.index) && (0 < b2Shape_GetDensity(w.shapes.data[i].handle)))
				{
					hasMass = true;
					break;
				}
			}
			if (not hasMass)
			{
				throw Error{ "P2Shape: a dynamic body requires positive mass." };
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

	P2Filter P2Shape::getFilter() const
	{
		const auto filter = b2Shape_GetFilter(world().part(m_id).handle);
		return{ filter.categoryBits, filter.maskBits, filter.groupIndex };
	}

	void P2Shape::setFilter(const P2Filter filter)
	{
		auto& w = world();
		for (const auto child : w.children(w.editablePart(m_id)))
		{
			b2Shape_SetFilter(child, { filter.category, filter.mask, filter.group });
		}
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

	void P2BodyRef::setPosImpl(const Vec2 pos)
	{
		auto& w = world();
		const auto body = w.takeControl(m_id);
		w.teleport(body, detail::P2Vector(pos), b2Body_GetRotation(body));
	}

	double P2BodyRef::getAngle() const
	{
		const auto rotation = b2Body_GetRotation(world().native(m_id));
		return std::atan2(static_cast<double>(rotation.s), static_cast<double>(rotation.c));
	}

	void P2BodyRef::setAngleImpl(const double angle)
	{
		auto& w = world();
		const auto body = w.takeControl(m_id);
		w.teleport(body, b2Body_GetPosition(body), detail::P2Rotation(angle));
	}

	void P2BodyRef::setTransformImpl(const Vec2 pos, const double angle)
	{
		auto& w = world();
		w.teleport(w.takeControl(m_id), detail::P2Vector(pos), detail::P2Rotation(angle));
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

	void P2BodyRef::setVelocityImpl(const Vec2 velocity)
	{
		b2Body_SetLinearVelocity(world().takeControl(m_id), detail::P2Vector(velocity));
	}

	Vec2 P2BodyRef::getVelocityAt(const Vec2 worldPoint) const
	{
		return ToVec2(b2Body_GetWorldPointVelocity(world().native(m_id), detail::P2Vector(worldPoint)));
	}

	double P2BodyRef::getAngularVelocity() const
	{
		return b2Body_GetAngularVelocity(world().native(m_id));
	}

	void P2BodyRef::setAngularVelocityImpl(const double angularVelocity)
	{
		b2Body_SetAngularVelocity(world().takeControl(m_id), static_cast<float>(angularVelocity));
	}

	double P2BodyRef::getLinearDamping() const
	{
		return b2Body_GetLinearDamping(world().native(m_id));
	}

	void P2BodyRef::setLinearDampingImpl(const double damping)
	{
		const auto body = world().editable(m_id);
		if (damping < 0)
		{
			throw Error{ "P2Body::setLinearDamping(): damping must be non-negative." };
		}
		b2Body_SetLinearDamping(body, static_cast<float>(damping));
	}

	double P2BodyRef::getAngularDamping() const
	{
		return b2Body_GetAngularDamping(world().native(m_id));
	}

	void P2BodyRef::setAngularDampingImpl(const double damping)
	{
		const auto body = world().editable(m_id);
		if (damping < 0)
		{
			throw Error{ "P2Body::setAngularDamping(): damping must be non-negative." };
		}
		b2Body_SetAngularDamping(body, static_cast<float>(damping));
	}

	bool P2BodyRef::isFixedRotation() const
	{
		return b2Body_GetMotionLocks(world().native(m_id)).angularZ;
	}

	void P2BodyRef::setFixedRotationImpl(const bool fixed)
	{
		const auto body = world().editable(m_id);
		auto locks = b2Body_GetMotionLocks(body);
		if (locks.angularZ == fixed)
		{
			return;
		}

		locks.angularZ = fixed;
		b2Body_SetMotionLocks(body, locks);
		// A sleeping kinematic body may now be able to reach its existing target.
		b2Body_SetAwake(body, true);
	}

	double P2BodyRef::getMass() const
	{
		return b2Body_GetMass(world().native(m_id));
	}

	double P2BodyRef::getInertia() const
	{
		return b2Body_GetRotationalInertia(world().native(m_id));
	}

	void P2BodyRef::applyForceImpl(const Vec2 force)
	{
		b2Body_ApplyForceToCenter(world().editable(m_id), detail::P2Vector(force), true);
	}

	void P2BodyRef::applyForceAtImpl(const Vec2 force, const Vec2 point)
	{
		b2Body_ApplyForce(world().editable(m_id), detail::P2Vector(force), detail::P2Vector(point), true);
	}

	void P2BodyRef::applyTorqueImpl(const double torque)
	{
		b2Body_ApplyTorque(world().editable(m_id), static_cast<float>(torque), true);
	}

	void P2BodyRef::applyLinearImpulseImpl(const Vec2 impulse)
	{
		b2Body_ApplyLinearImpulseToCenter(world().editable(m_id), detail::P2Vector(impulse), true);
	}

	void P2BodyRef::applyLinearImpulseAtImpl(const Vec2 impulse, const Vec2 point)
	{
		b2Body_ApplyLinearImpulse(world().editable(m_id), detail::P2Vector(impulse), detail::P2Vector(point), true);
	}

	void P2BodyRef::applyAngularImpulseImpl(const double impulse)
	{
		b2Body_ApplyAngularImpulse(world().editable(m_id), static_cast<float>(impulse), true);
	}

	bool P2BodyRef::isAwake() const
	{
		return b2Body_IsAwake(world().native(m_id));
	}

	void P2BodyRef::setAwakeImpl(const bool awake)
	{
		b2Body_SetAwake(world().editable(m_id), awake);
	}

	bool P2BodyRef::isEnabled() const
	{
		return b2Body_IsEnabled(world().native(m_id));
	}

	void P2BodyRef::setEnabledImpl(const bool enabled)
	{
		auto& w = world();
		if (enabled)
		{
			b2Body_Enable(w.editable(m_id));
		}
		else
		{
			b2Body_Disable(w.takeControl(m_id));
		}
	}

	size_t P2BodyRef::numShapes() const
	{
		const auto& w = world();
		(void)w.native(m_id);
		return w.bodies.data[m_id.index].shapeCount;
	}

	P2Shape P2BodyRef::shape(const size_t index) const
	{
		const auto& w = world();
		(void)w.native(m_id);
		const auto& body = w.bodies.data[m_id.index];
		if (body.shapeCount <= index)
		{
			throw Error{ "P2Body::shape(): shape index out of range." };
		}
		auto part = body.first;
		for (size_t i = 0; i < index; ++i)
		{
			part = w.shapes.data[part].next;
		}
		return P2Shape{ m_state, { w.epoch, part, w.shapes.data[part].generation } };
	}

	P2Shape P2BodyRef::shape() const
	{
		return shape(0);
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

	P2ShapeID P2BodyRef::addShape(const Circle& circle, const P2ShapeDef& def) &
	{
		return world().addShape(m_id, detail::P2Geometry{ circle }, def);
	}

	P2ShapeID P2BodyRef::addShape(const RectF& rect, const P2ShapeDef& def) &
	{
		return world().addShape(m_id, detail::P2Geometry{ rect }, def);
	}

	P2ShapeID P2BodyRef::addSensor(const Circle& circle, P2ShapeDef def) &
	{
		def.isSensor = true;
		return addShape(circle, def);
	}

	P2ShapeID P2BodyRef::addSensor(const RectF& rect, P2ShapeDef def) &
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

		const auto drawPart = [&](const auto& shape)
		{
			if (thickness == 0)
			{
				shape.draw(color);
			}
			else
			{
				shape.drawFrame(thickness, color);
			}
		};
		const auto drawTransform = [&]()
		{
			const auto q = transform.q;
			return Transformer2D{ Mat3x2{ q.c, q.s, -q.s, q.c, transform.p.x, transform.p.y } };
		};

		for (uint32 i = w.bodies.data[m_id.index].first; i != detail::P2End; i = w.shapes.data[i].next)
		{
			const auto& slot = w.shapes.data[i];
			const auto part = slot.handle;
			if (b2Shape_IsSensor(part))
			{
				continue;
			}

			if (slot.isLine)
			{
				double width = thickness;
				if (width == 0)
				{
					const double scale = Graphics2D::GetRMSScaling();
					if (scale == 0)
					{
						continue;
					}
					width = (1.0 / scale);
				}
				if (slot.composite == detail::P2End)
				{
					const auto s = b2Shape_GetSegment(part);
					Line{ project(s.point1), project(s.point2) }.draw(LineCap::Flat, LineCap::Flat, width, color);
				}
				else
				{
					const auto& chain = *w.composites[slot.composite].chain;
					const auto local = drawTransform();
					if (chain.closed)
					{
						chain.points.drawClosed(width, color);
					}
					else
					{
						chain.points.draw(LineCap::Flat, width, color);
					}
				}
				continue;
			}
			if (slot.composite != detail::P2End)
			{
				const auto& drawing = w.composites[slot.composite].polygon->drawing;
				if (thickness == 0)
				{
					drawing.drawTransformed(transform.q.s, transform.q.c, ToVec2(transform.p), color);
				}
				else
				{
					const auto local = drawTransform();
					drawing.drawFrame(thickness, color);
				}
				continue;
			}

			switch (b2Shape_GetType(part))
			{
			case b2_circleShape:
				{
					const auto c = b2Shape_GetCircle(part);
					drawPart(Circle{ project(c.center), c.radius });
					break;
				}
			case b2_capsuleShape:
				{
					const auto c = b2Shape_GetCapsule(part);
					const Vec2 a = project(c.center1);
					const Vec2 b = project(c.center2);
					if (thickness == 0)
					{
						Line{ a, b }.draw(LineCap::Round, LineCap::Round, (2.0 * c.radius), color);
					}
					else
					{
						const auto axis = b2Sub(c.center2, c.center1);
						const float length = b2Length(axis);
						const auto dir = b2RotateVector(transform.q, b2MulSV((1.0f / length), axis));
						const Transformer2D local{ Mat3x2{ dir.x, dir.y, -dir.y, dir.x, static_cast<float>(a.x), static_cast<float>(a.y) } };
						RoundRect{ -c.radius, -c.radius, (length + 2 * c.radius), (2 * c.radius), c.radius }.drawFrame(thickness, color);
					}
					break;
				}
			case b2_polygonShape:
				{
					const auto polygon = b2Shape_GetPolygon(part);
					const auto& v = polygon.vertices;
					if (0 < polygon.radius)
					{
						const auto local = drawTransform();
						const double r = polygon.radius;
						drawPart(RoundRect{ (v[0].x - r), (v[0].y - r), (v[2].x - v[0].x + 2 * r), (v[2].y - v[0].y + 2 * r), r });
					}
					else if (polygon.count == 3)
					{
						drawPart(Triangle{ project(v[0]), project(v[1]), project(v[2]) });
					}
					else
					{
						drawPart(Quad{ project(v[0]), project(v[1]), project(v[2]), project(v[3]) });
					}
					break;
				}
			default:
				break;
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
