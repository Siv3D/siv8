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
# include <Siv3D/Interpolation.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		Vec2 ToVec2(const b2Vec2 v) noexcept
		{
			return{ v.x, v.y };
		}

		void EditVelocity(detail::P2WorldDetail& world, const P2BodyID id, auto edit)
		{
			const auto body = world.editable(id);
			// Cancelling a kinematic target clears both components, so read them first.
			Vec2 velocity = ToVec2(b2Body_GetLinearVelocity(body));
			edit(velocity);
			world.cancelTargetIfPresent(id);
			b2Body_SetLinearVelocity(body, detail::P2Vector(velocity));
		}

		void ApproachVelocity(detail::P2WorldDetail& world, const P2BodyID id, const double maxAcceleration, auto approach)
		{
			if (maxAcceleration <= 0)
			{
				(void)world.editable(id);
				return;
			}
			EditVelocity(world, id, [&](Vec2& velocity)
			{
				approach(velocity, (maxAcceleration / world.settings.frequency.count()));
			});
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

	void P2BodyRef::setVelocityXImpl(const double x)
	{
		EditVelocity(world(), m_id, [x](Vec2& v) { v.x = x; });
	}

	void P2BodyRef::setVelocityYImpl(const double y)
	{
		EditVelocity(world(), m_id, [y](Vec2& v) { v.y = y; });
	}

	void P2BodyRef::approachVelocityImpl(const Vec2 target, const double maxAcceleration)
	{
		ApproachVelocity(world(), m_id, maxAcceleration, [target](Vec2& v, const double delta)
		{
			v = Math::MoveTowards(v, target, delta);
		});
	}

	void P2BodyRef::approachVelocityXImpl(const double target, const double maxAcceleration)
	{
		ApproachVelocity(world(), m_id, maxAcceleration, [target](Vec2& v, const double delta)
		{
			v.x = Math::MoveTowards(v.x, target, delta);
		});
	}

	void P2BodyRef::approachVelocityYImpl(const double target, const double maxAcceleration)
	{
		ApproachVelocity(world(), m_id, maxAcceleration, [target](Vec2& v, const double delta)
		{
			v.y = Math::MoveTowards(v.y, target, delta);
		});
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
		if (fixed)
		{
			s3d_P2ClearFixedJointTorques(body);
		}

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

	void P2BodyRef::applyAccelerationImpl(const Vec2 acceleration)
	{
		const auto body = world().editable(m_id);
		if (not acceleration.isZero())
		{
			b2Body_ApplyForceToCenter(body, detail::P2Vector(acceleration * b2Body_GetMass(body)), true);
		}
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

	void P2BodyRef::applyVelocityChangeImpl(const Vec2 deltaVelocity)
	{
		const auto body = world().editable(m_id);
		if (not deltaVelocity.isZero())
		{
			b2Body_ApplyLinearImpulseToCenter(body, detail::P2Vector(deltaVelocity * b2Body_GetMass(body)), true);
		}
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
		return w.bodies.data[detail::P2IDAccess::Index(m_id)].shapeCount;
	}

	P2ShapeRange P2BodyRef::shapes() const
	{
		const auto& w = world();
		(void)w.native(m_id);
		const auto& body = w.bodies.data[detail::P2IDAccess::Index(m_id)];
		const auto first = (body.shapeCount ? w.shapes.id(w.epoch, body.first) : P2ShapeID{});
		return{ detail::P2ShapeIterator{ P2ShapeRef{ m_state, first }, body.shapeCount }, std::default_sentinel };
	}

	detail::P2ShapeIterator& detail::P2ShapeIterator::operator ++() noexcept
	{
		// The body can disappear or acquire more parts during iteration. Never retain slot addresses.
		if (--m_remaining && m_shape.isValid())
		{
			const auto& w = *m_shape.m_state->world;
			const auto next = w.shapes.data[P2IDAccess::Index(m_shape.m_id)].next;
			m_shape.m_id = w.shapes.id(w.epoch, next);
		}
		return *this;
	}

	P2ShapeRef P2BodyRef::shape(const size_t index) const
	{
		const auto& w = world();
		(void)w.native(m_id);
		const auto& body = w.bodies.data[detail::P2IDAccess::Index(m_id)];
		if (body.shapeCount <= index)
		{
			throw Error{ "P2Body::shape(): shape index out of range." };
		}
		auto part = body.first;
		for (size_t i = 0; i < index; ++i)
		{
			part = w.shapes.data[part].next;
		}
		return P2ShapeRef{ m_state, w.shapes.id(w.epoch, part) };
	}

	P2ShapeRef P2BodyRef::shape() const
	{
		return shape(0);
	}

	P2ShapeRef P2BodyRef::shape(const P2ShapeID id) const
	{
		const auto& w = world();
		if (!w.valid(id) || (w.shapes.data[detail::P2IDAccess::Index(id)].ownerKey != detail::P2IDAccess::Key(m_id)))
		{
			throw Error{ "P2Body::shape(): the shape does not belong to this body." };
		}
		return P2ShapeRef{ m_state, id };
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
			m_state->world->destroyBody(detail::P2IDAccess::Index(m_id));
		}
		m_state.reset();
		m_id = {};
	}
}
