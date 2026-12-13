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

namespace s3d
{
	inline P2BodyID P2BodyRef::id() const noexcept
	{
		return m_id;
	}

	inline uint64 P2BodyRef::localID() const noexcept
	{
		return m_id.localID();
	}

	inline P2BodyRef::operator bool() const noexcept
	{
		return isValid();
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setPos(this Self& self, const Vec2 pos)
	{
		self.setPosImpl(pos);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setPos(this Self&& self, const Vec2 pos)
	{
		self.setPos(pos);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setPos(this Self& self, const double x, const double y)
	{
		return self.setPos(Vec2{ x, y });
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setPos(this Self&& self, const double x, const double y)
	{
		self.setPos(x, y);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setAngle(this Self& self, const double angle)
	{
		self.setAngleImpl(angle);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setAngle(this Self&& self, const double angle)
	{
		self.setAngle(angle);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setTransform(this Self& self, const Vec2 pos, const double angle)
	{
		self.setTransformImpl(pos, angle);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setTransform(this Self&& self, const Vec2 pos, const double angle)
	{
		self.setTransform(pos, angle);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setTransform(this Self& self, const double x, const double y, const double angle)
	{
		return self.setTransform(Vec2{ x, y }, angle);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setTransform(this Self&& self, const double x, const double y, const double angle)
	{
		self.setTransform(x, y, angle);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setTargetTransform(this Self& self, const Vec2 pos, const double angle)
	{
		self.setTargetTransformImpl(pos, angle);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setTargetTransform(this Self&& self, const Vec2 pos, const double angle)
	{
		self.setTargetTransform(pos, angle);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::stopTarget(this Self& self)
	{
		self.stopTargetImpl();
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::stopTarget(this Self&& self)
	{
		self.stopTarget();
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setVelocity(this Self& self, const Vec2 velocity)
	{
		self.setVelocityImpl(velocity);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setVelocity(this Self&& self, const Vec2 velocity)
	{
		self.setVelocity(velocity);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setVelocityX(this Self& self, const double x)
	{
		self.setVelocityXImpl(x);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setVelocityX(this Self&& self, const double x)
	{
		self.setVelocityX(x);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setVelocityY(this Self& self, const double y)
	{
		self.setVelocityYImpl(y);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setVelocityY(this Self&& self, const double y)
	{
		self.setVelocityY(y);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::approachVelocity(this Self& self, const Vec2 target, const double maxAcceleration)
	{
		self.approachVelocityImpl(target, maxAcceleration);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::approachVelocity(this Self&& self, const Vec2 target, const double maxAcceleration)
	{
		self.approachVelocity(target, maxAcceleration);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::approachVelocityX(this Self& self, const double target, const double maxAcceleration)
	{
		self.approachVelocityXImpl(target, maxAcceleration);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::approachVelocityX(this Self&& self, const double target, const double maxAcceleration)
	{
		self.approachVelocityX(target, maxAcceleration);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::approachVelocityY(this Self& self, const double target, const double maxAcceleration)
	{
		self.approachVelocityYImpl(target, maxAcceleration);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::approachVelocityY(this Self&& self, const double target, const double maxAcceleration)
	{
		self.approachVelocityY(target, maxAcceleration);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setAngularVelocity(this Self& self, const double angularVelocity)
	{
		self.setAngularVelocityImpl(angularVelocity);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setAngularVelocity(this Self&& self, const double angularVelocity)
	{
		self.setAngularVelocity(angularVelocity);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setLinearDamping(this Self& self, const double damping)
	{
		self.setLinearDampingImpl(damping);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setLinearDamping(this Self&& self, const double damping)
	{
		self.setLinearDamping(damping);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setAngularDamping(this Self& self, const double damping)
	{
		self.setAngularDampingImpl(damping);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setAngularDamping(this Self&& self, const double damping)
	{
		self.setAngularDamping(damping);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setFixedRotation(this Self& self, const bool fixed)
	{
		self.setFixedRotationImpl(fixed);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setFixedRotation(this Self&& self, const bool fixed)
	{
		self.setFixedRotation(fixed);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::applyForce(this Self& self, const Vec2 force)
	{
		self.applyForceImpl(force);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::applyForce(this Self&& self, const Vec2 force)
	{
		self.applyForce(force);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::applyAcceleration(this Self& self, const Vec2 acceleration)
	{
		self.applyAccelerationImpl(acceleration);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::applyAcceleration(this Self&& self, const Vec2 acceleration)
	{
		self.applyAcceleration(acceleration);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::applyForceAt(this Self& self, const Vec2 force, const Vec2 point)
	{
		self.applyForceAtImpl(force, point);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::applyForceAt(this Self&& self, const Vec2 force, const Vec2 point)
	{
		self.applyForceAt(force, point);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::applyTorque(this Self& self, const double torque)
	{
		self.applyTorqueImpl(torque);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::applyTorque(this Self&& self, const double torque)
	{
		self.applyTorque(torque);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::applyLinearImpulse(this Self& self, const Vec2 impulse)
	{
		self.applyLinearImpulseImpl(impulse);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::applyLinearImpulse(this Self&& self, const Vec2 impulse)
	{
		self.applyLinearImpulse(impulse);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::applyVelocityChange(this Self& self, const Vec2 deltaVelocity)
	{
		self.applyVelocityChangeImpl(deltaVelocity);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::applyVelocityChange(this Self&& self, const Vec2 deltaVelocity)
	{
		self.applyVelocityChange(deltaVelocity);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::applyLinearImpulseAt(this Self& self, const Vec2 impulse, const Vec2 point)
	{
		self.applyLinearImpulseAtImpl(impulse, point);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::applyLinearImpulseAt(this Self&& self, const Vec2 impulse, const Vec2 point)
	{
		self.applyLinearImpulseAt(impulse, point);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::applyAngularImpulse(this Self& self, const double impulse)
	{
		self.applyAngularImpulseImpl(impulse);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::applyAngularImpulse(this Self&& self, const double impulse)
	{
		self.applyAngularImpulse(impulse);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setAwake(this Self& self, const bool awake)
	{
		self.setAwakeImpl(awake);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setAwake(this Self&& self, const bool awake)
	{
		self.setAwake(awake);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::setEnabled(this Self& self, const bool enabled)
	{
		self.setEnabledImpl(enabled);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::setEnabled(this Self&& self, const bool enabled)
	{
		self.setEnabled(enabled);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline const Self& P2BodyRef::draw(this const Self& self, const ColorF& color)
	{
		self.drawShapes(0.0, color, nullptr);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::draw(this Self&& self, const ColorF& color)
	{
		self.draw(color);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline const Self& P2BodyRef::drawFrame(this const Self& self, const double thickness, const ColorF& color)
	{
		if (0 < thickness)
		{
			self.drawShapes(thickness, color, nullptr);
		}
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::drawFrame(this Self&& self, const double thickness, const ColorF& color)
	{
		self.drawFrame(thickness, color);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline const Self& P2BodyRef::drawWireframe(this const Self& self, const double thickness, const ColorF& color)
	{
		if (0 < thickness)
		{
			self.drawShapes(thickness, color, &color);
		}
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::drawWireframe(this Self&& self, const double thickness, const ColorF& color)
	{
		self.drawWireframe(thickness, color);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline const Self& P2BodyRef::drawWireframe(this const Self& self, const double thickness, const ColorF& color, const ColorF& radiusColor)
	{
		if (0 < thickness)
		{
			self.drawShapes(thickness, color, &radiusColor);
		}
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::drawWireframe(this Self&& self, const double thickness, const ColorF& color, const ColorF& radiusColor)
	{
		self.drawWireframe(thickness, color, radiusColor);
		return std::move(self);
	}
}
