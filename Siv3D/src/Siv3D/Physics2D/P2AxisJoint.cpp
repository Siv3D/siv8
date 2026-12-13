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
# include <Siv3D/MathConstants.hpp>
# include <algorithm>
# include <cmath>

namespace s3d
{
	namespace
	{
		// Use the native settings as the only state. Avoid waking a sleeping
		// assembly when the caller keeps supplying the same target each frame.
		template <class Type>
		struct Setting
		{
			Type (*get)(b2JointId);
			void (*set)(b2JointId, Type);

			bool change(const b2JointId id, const Type value) const
			{
				if (get(id) == value)
				{
					return false;
				}
				set(id, value);
				return true;
			}

			void changeAndWake(const b2JointId id, const Type value) const
			{
				if (change(id, value))
				{
					b2Joint_WakeBodies(id);
				}
			}
		};

		using Switch = Setting<bool>;
		using Scalar = Setting<float>;

		struct Motor
		{
			Switch enabled;
			Scalar speed;
			Scalar maximum;
		};

		template <const Motor& control>
		void SetMotor(const b2JointId id, const double target, const double limit)
		{
			if (limit < 0)
			{
				throw Error{ "Physics2D: a motor limit cannot be negative." };
			}

			const float cap = static_cast<float>(limit);
			const bool speedChanged = control.speed.change(id, static_cast<float>(target));
			const bool limitChanged = control.maximum.change(id, cap);
			if (control.enabled.change(id, (0 < cap)) || speedChanged || limitChanged)
			{
				b2Joint_WakeBodies(id);
			}
		}

		template <const Motor& control>
		void SetMotorEnabled(const b2JointId id, const bool enabled)
		{
			if (control.enabled.get(id) == enabled)
			{
				return;
			}
			if (enabled && (control.maximum.get(id) == 0))
			{
				throw Error{ "Physics2D: use setMotor() to specify a positive motor limit before enabling the motor." };
			}
			control.enabled.set(id, enabled);
			b2Joint_WakeBodies(id);
		}

		struct Spring
		{
			Switch enabled;
			Scalar frequency;
			Scalar dampingRatio;
		};

		template <const Spring& control>
		void SetSpring(const b2JointId id, const double hertz, const double ratio)
		{
			if ((hertz < 0) || (ratio < 0))
			{
				throw Error{ "Physics2D: spring frequency and damping ratio cannot be negative." };
			}

			const float hz = static_cast<float>(hertz);
			const bool frequencyChanged = control.frequency.change(id, hz);
			const bool ratioChanged = control.dampingRatio.change(id, static_cast<float>(ratio));
			// Setting hertz alone leaves the previous impulse in the warm start.
			if (control.enabled.change(id, (0 < hz)) || frequencyChanged || ratioChanged)
			{
				b2Joint_WakeBodies(id);
			}
		}

		struct Limits
		{
			Switch enabled;
			float (*lower)(b2JointId);
			float (*upper)(b2JointId);
			void (*setRange)(b2JointId, float, float);
		};

		template <const Limits& control>
		void SetLimits(const b2JointId id, const double min, const double max)
		{
			if (max < min)
			{
				throw Error{ "Physics2D: the lower joint limit cannot exceed the upper limit." };
			}

			const float lo = static_cast<float>(min);
			const float hi = static_cast<float>(max);
			if (control.enabled.get(id))
			{
				if ((control.lower(id) == lo) && (control.upper(id) == hi))
				{
					return;
				}
				// Changing the range alone does not clear the old stop impulses.
				control.enabled.set(id, false);
			}
			control.setRange(id, lo, hi);
			control.enabled.set(id, true);
			b2Joint_WakeBodies(id);
		}

		constexpr Motor PivotMotor{
			{ b2RevoluteJoint_IsMotorEnabled, b2RevoluteJoint_EnableMotor },
			{ b2RevoluteJoint_GetTargetMotorSpeed, b2RevoluteJoint_SetTargetMotorSpeed },
			{ b2RevoluteJoint_GetMaxMotorTorque, b2RevoluteJoint_SetMaxMotorTorque }
		};

		constexpr Spring PivotSpring{
			{ b2RevoluteJoint_IsSpringEnabled, b2RevoluteJoint_EnableSpring },
			{ b2RevoluteJoint_GetSpringHertz, b2RevoluteJoint_SetSpringHertz },
			{ b2RevoluteJoint_GetSpringDampingRatio, b2RevoluteJoint_SetSpringDampingRatio }
		};

		constexpr Limits PivotLimits{
			{ b2RevoluteJoint_IsLimitEnabled, b2RevoluteJoint_EnableLimit },
			b2RevoluteJoint_GetLowerLimit, b2RevoluteJoint_GetUpperLimit, b2RevoluteJoint_SetLimits
		};

		constexpr Motor SliderMotor{
			{ b2PrismaticJoint_IsMotorEnabled, b2PrismaticJoint_EnableMotor },
			{ b2PrismaticJoint_GetTargetMotorSpeed, b2PrismaticJoint_SetTargetMotorSpeed },
			{ b2PrismaticJoint_GetMaxMotorForce, b2PrismaticJoint_SetMaxMotorForce }
		};

		constexpr Spring SliderSpring{
			{ b2PrismaticJoint_IsSpringEnabled, b2PrismaticJoint_EnableSpring },
			{ b2PrismaticJoint_GetSpringHertz, b2PrismaticJoint_SetSpringHertz },
			{ b2PrismaticJoint_GetSpringDampingRatio, b2PrismaticJoint_SetSpringDampingRatio }
		};

		constexpr Limits SliderLimits{
			{ b2PrismaticJoint_IsLimitEnabled, b2PrismaticJoint_EnableLimit },
			b2PrismaticJoint_GetLowerLimit, b2PrismaticJoint_GetUpperLimit, b2PrismaticJoint_SetLimits
		};

		constexpr Motor WheelMotor{
			{ b2WheelJoint_IsMotorEnabled, b2WheelJoint_EnableMotor },
			{ b2WheelJoint_GetTargetMotorSpeed, b2WheelJoint_SetTargetMotorSpeed },
			{ b2WheelJoint_GetMaxMotorTorque, b2WheelJoint_SetMaxMotorTorque }
		};

		constexpr Spring WheelSpring{
			{ b2WheelJoint_IsSpringEnabled, b2WheelJoint_EnableSpring },
			{ b2WheelJoint_GetSpringHertz, b2WheelJoint_SetSpringHertz },
			{ b2WheelJoint_GetSpringDampingRatio, b2WheelJoint_SetSpringDampingRatio }
		};

		constexpr Limits WheelLimits{
			{ b2WheelJoint_IsLimitEnabled, b2WheelJoint_EnableLimit },
			b2WheelJoint_GetLowerLimit, b2WheelJoint_GetUpperLimit, b2WheelJoint_SetLimits
		};

		[[nodiscard]]
		Vec2 Axis(const b2JointId id)
		{
			const auto axis = b2Body_GetWorldVector(b2Joint_GetBodyA(id), b2Rot_GetXAxis(b2Joint_GetLocalFrameA(id).q));
			return{ axis.x, axis.y };
		}

		// Box2D has no wheel translation/speed getters. Express the two joint
		// frames relative to A's origin, exactly as for a prismatic joint.
		struct Suspension
		{
			b2BodyId a, b;
			b2Transform frameA, frameB;
			b2Vec2 axis, displacement;

			explicit Suspension(const b2JointId id)
				: a{ b2Joint_GetBodyA(id) }
				, b{ b2Joint_GetBodyB(id) }
				, frameA{ b2Joint_GetLocalFrameA(id) }
				, frameB{ b2Joint_GetLocalFrameB(id) }
			{
				const auto transformA = b2Body_GetTransform(a);
				const auto transformB = b2ToRelativeTransform(b2Body_GetTransform(b), transformA.p);
				axis = b2RotateVector(transformA.q, b2Rot_GetXAxis(frameA.q));
				displacement = b2Sub(b2TransformPoint(transformB, frameB.p), b2RotateVector(transformA.q, frameA.p));
			}

			[[nodiscard]]
			double speed() const
			{
				const auto velocityA = b2Body_GetLocalPointVelocity(a, frameA.p);
				const auto velocityB = b2Body_GetLocalPointVelocity(b, frameB.p);
				const auto axisVelocity = b2CrossSV(b2Body_GetAngularVelocity(a), axis);
				return (b2Dot(displacement, axisVelocity) + b2Dot(axis, b2Sub(velocityB, velocityA)));
			}
		};
	}

	P2PivotJoint P2World::createPivotJoint(const P2BodyRef& a, const P2BodyRef& b, const Vec2 anchor,
		const P2JointSettings& settings)
	{
		auto& w = world();
		auto def = b2DefaultRevoluteJointDef();
		w.initJoint(def.base, a.id(), b.id(), anchor, anchor, settings.collideConnected);
		return P2PivotJoint{ w.state, w.addJoint(a.id(), b.id(), b2CreateRevoluteJoint(w.handle, &def)) };
	}

	double P2PivotJoint::getAngle() const
	{
		return b2RevoluteJoint_GetCurrentAngle(world().native(m_id));
	}

	double P2PivotJoint::getAngularVelocity() const
	{
		return b2RevoluteJoint_GetCurrentSpeed(world().native(m_id));
	}

	P2PivotJoint& P2PivotJoint::setMotor(const double speed, const double maxTorque) &
	{
		SetMotor<PivotMotor>(world().editable(m_id), speed, maxTorque);
		return *this;
	}

	P2PivotJoint& P2PivotJoint::setMotorSpeed(const double speed) &
	{
		PivotMotor.speed.changeAndWake(world().editable(m_id), static_cast<float>(speed));
		return *this;
	}

	P2PivotJoint& P2PivotJoint::setMotorEnabled(const bool enabled) &
	{
		SetMotorEnabled<PivotMotor>(world().editable(m_id), enabled);
		return *this;
	}

	P2PivotJoint& P2PivotJoint::disableMotor() &
	{
		return setMotorEnabled(false);
	}

	bool P2PivotJoint::isMotorEnabled() const
	{
		return PivotMotor.enabled.get(world().native(m_id));
	}

	double P2PivotJoint::getMotorSpeed() const
	{
		return PivotMotor.speed.get(world().native(m_id));
	}

	double P2PivotJoint::getMaxMotorTorque() const
	{
		return PivotMotor.maximum.get(world().native(m_id));
	}

	double P2PivotJoint::getMotorTorque() const
	{
		return b2RevoluteJoint_GetCurrentMotorTorque(world().native(m_id));
	}

	P2PivotJoint& P2PivotJoint::setLimits(const double lower, const double upper) &
	{
		if ((lower < -Math::Pi) || (Math::Pi < upper) || (upper < lower))
		{
			throw Error{ "Physics2D: pivot limits must satisfy -pi <= lower <= upper <= pi." };
		}
		constexpr double Limit = (0.99f * B2_PI);
		SetLimits<PivotLimits>(world().editable(m_id), std::clamp(lower, -Limit, Limit), std::clamp(upper, -Limit, Limit));
		return *this;
	}

	P2PivotJoint& P2PivotJoint::disableLimits() &
	{
		PivotLimits.enabled.changeAndWake(world().editable(m_id), false);
		return *this;
	}

	bool P2PivotJoint::hasLimits() const
	{
		return PivotLimits.enabled.get(world().native(m_id));
	}

	double P2PivotJoint::getLowerLimit() const
	{
		return PivotLimits.lower(world().native(m_id));
	}

	double P2PivotJoint::getUpperLimit() const
	{
		return PivotLimits.upper(world().native(m_id));
	}

	P2PivotJoint& P2PivotJoint::setSpring(const double hertz, const double dampingRatio) &
	{
		SetSpring<PivotSpring>(world().editable(m_id), hertz, dampingRatio);
		return *this;
	}

	P2PivotJoint& P2PivotJoint::disableSpring() &
	{
		PivotSpring.enabled.changeAndWake(world().editable(m_id), false);
		return *this;
	}

	bool P2PivotJoint::isSpringEnabled() const
	{
		return PivotSpring.enabled.get(world().native(m_id));
	}

	double P2PivotJoint::getSpringFrequency() const
	{
		return PivotSpring.frequency.get(world().native(m_id));
	}

	double P2PivotJoint::getSpringDampingRatio() const
	{
		return PivotSpring.dampingRatio.get(world().native(m_id));
	}

	P2PivotJoint& P2PivotJoint::setTargetAngle(const double angle) &
	{
		constexpr Scalar Target{ b2RevoluteJoint_GetTargetAngle, b2RevoluteJoint_SetTargetAngle };
		const auto id = world().editable(m_id);
		const double wrapped = ((Math::Pi < std::abs(angle)) ? std::remainder(angle, Math::TwoPi) : angle);
		Target.changeAndWake(id, static_cast<float>(wrapped));
		return *this;
	}

	double P2PivotJoint::getTargetAngle() const
	{
		return b2RevoluteJoint_GetTargetAngle(world().native(m_id));
	}

	P2SliderJoint P2World::createSliderJoint(const P2BodyRef& a, const P2BodyRef& b, const Vec2 anchor, const Vec2 axis,
		const P2JointSettings& settings)
	{
		auto& w = world();
		auto def = b2DefaultPrismaticJointDef();
		w.initJoint(def.base, a.id(), b.id(), anchor, anchor, settings.collideConnected, axis);
		return P2SliderJoint{ w.state, w.addJoint(a.id(), b.id(), b2CreatePrismaticJoint(w.handle, &def)) };
	}

	Vec2 P2SliderJoint::getAxis() const
	{
		return Axis(world().native(m_id));
	}

	double P2SliderJoint::getTranslation() const
	{
		return b2PrismaticJoint_GetCurrentTranslation(world().native(m_id));
	}

	double P2SliderJoint::getSpeed() const
	{
		return b2PrismaticJoint_GetCurrentSpeed(world().native(m_id));
	}

	P2SliderJoint& P2SliderJoint::setMotor(const double speed, const double maxForce) &
	{
		SetMotor<SliderMotor>(world().editable(m_id), speed, maxForce);
		return *this;
	}

	P2SliderJoint& P2SliderJoint::setMotorSpeed(const double speed) &
	{
		SliderMotor.speed.changeAndWake(world().editable(m_id), static_cast<float>(speed));
		return *this;
	}

	P2SliderJoint& P2SliderJoint::setMotorEnabled(const bool enabled) &
	{
		SetMotorEnabled<SliderMotor>(world().editable(m_id), enabled);
		return *this;
	}

	P2SliderJoint& P2SliderJoint::disableMotor() &
	{
		return setMotorEnabled(false);
	}

	bool P2SliderJoint::isMotorEnabled() const
	{
		return SliderMotor.enabled.get(world().native(m_id));
	}

	double P2SliderJoint::getMotorSpeed() const
	{
		return SliderMotor.speed.get(world().native(m_id));
	}

	double P2SliderJoint::getMaxMotorForce() const
	{
		return SliderMotor.maximum.get(world().native(m_id));
	}

	double P2SliderJoint::getMotorForce() const
	{
		return b2PrismaticJoint_GetCurrentMotorForce(world().native(m_id));
	}

	P2SliderJoint& P2SliderJoint::setLimits(const double lower, const double upper) &
	{
		SetLimits<SliderLimits>(world().editable(m_id), lower, upper);
		return *this;
	}

	P2SliderJoint& P2SliderJoint::disableLimits() &
	{
		SliderLimits.enabled.changeAndWake(world().editable(m_id), false);
		return *this;
	}

	bool P2SliderJoint::hasLimits() const
	{
		return SliderLimits.enabled.get(world().native(m_id));
	}

	double P2SliderJoint::getLowerLimit() const
	{
		return SliderLimits.lower(world().native(m_id));
	}

	double P2SliderJoint::getUpperLimit() const
	{
		return SliderLimits.upper(world().native(m_id));
	}

	P2SliderJoint& P2SliderJoint::setSpring(const double hertz, const double dampingRatio) &
	{
		SetSpring<SliderSpring>(world().editable(m_id), hertz, dampingRatio);
		return *this;
	}

	P2SliderJoint& P2SliderJoint::disableSpring() &
	{
		SliderSpring.enabled.changeAndWake(world().editable(m_id), false);
		return *this;
	}

	bool P2SliderJoint::isSpringEnabled() const
	{
		return SliderSpring.enabled.get(world().native(m_id));
	}

	double P2SliderJoint::getSpringFrequency() const
	{
		return SliderSpring.frequency.get(world().native(m_id));
	}

	double P2SliderJoint::getSpringDampingRatio() const
	{
		return SliderSpring.dampingRatio.get(world().native(m_id));
	}

	P2SliderJoint& P2SliderJoint::setTargetTranslation(const double translation) &
	{
		constexpr Scalar Target{ b2PrismaticJoint_GetTargetTranslation, b2PrismaticJoint_SetTargetTranslation };
		const auto id = world().editable(m_id);
		Target.changeAndWake(id, static_cast<float>(translation));
		return *this;
	}

	double P2SliderJoint::getTargetTranslation() const
	{
		return b2PrismaticJoint_GetTargetTranslation(world().native(m_id));
	}

	P2WheelJoint P2World::createWheelJoint(const P2BodyRef& a, const P2BodyRef& b, const Vec2 anchor, const Vec2 axis,
		const P2JointSettings& settings)
	{
		auto& w = world();
		auto def = b2DefaultWheelJointDef();
		w.initJoint(def.base, a.id(), b.id(), anchor, anchor, settings.collideConnected, axis);
		return P2WheelJoint{ w.state, w.addJoint(a.id(), b.id(), b2CreateWheelJoint(w.handle, &def)) };
	}

	Vec2 P2WheelJoint::getAxis() const
	{
		return Axis(world().native(m_id));
	}

	double P2WheelJoint::getTranslation() const
	{
		const Suspension suspension{ world().native(m_id) };
		return b2Dot(suspension.axis, suspension.displacement);
	}

	double P2WheelJoint::getSpeed() const
	{
		return Suspension{ world().native(m_id) }.speed();
	}

	double P2WheelJoint::getAngle() const
	{
		const auto id = world().native(m_id);
		const auto a = b2MulRot(b2Body_GetRotation(b2Joint_GetBodyA(id)), b2Joint_GetLocalFrameA(id).q);
		const auto b = b2MulRot(b2Body_GetRotation(b2Joint_GetBodyB(id)), b2Joint_GetLocalFrameB(id).q);
		return b2RelativeAngle(a, b);
	}

	double P2WheelJoint::getAngularVelocity() const
	{
		const auto id = world().native(m_id);
		return (b2Body_GetAngularVelocity(b2Joint_GetBodyB(id)) - b2Body_GetAngularVelocity(b2Joint_GetBodyA(id)));
	}

	P2WheelJoint& P2WheelJoint::setMotor(const double speed, const double maxTorque) &
	{
		SetMotor<WheelMotor>(world().editable(m_id), speed, maxTorque);
		return *this;
	}

	P2WheelJoint& P2WheelJoint::setMotorSpeed(const double speed) &
	{
		WheelMotor.speed.changeAndWake(world().editable(m_id), static_cast<float>(speed));
		return *this;
	}

	P2WheelJoint& P2WheelJoint::setMotorEnabled(const bool enabled) &
	{
		SetMotorEnabled<WheelMotor>(world().editable(m_id), enabled);
		return *this;
	}

	P2WheelJoint& P2WheelJoint::disableMotor() &
	{
		return setMotorEnabled(false);
	}

	bool P2WheelJoint::isMotorEnabled() const
	{
		return WheelMotor.enabled.get(world().native(m_id));
	}

	double P2WheelJoint::getMotorSpeed() const
	{
		return WheelMotor.speed.get(world().native(m_id));
	}

	double P2WheelJoint::getMaxMotorTorque() const
	{
		return WheelMotor.maximum.get(world().native(m_id));
	}

	double P2WheelJoint::getMotorTorque() const
	{
		return b2WheelJoint_GetCurrentMotorTorque(world().native(m_id));
	}

	P2WheelJoint& P2WheelJoint::setLimits(const double lower, const double upper) &
	{
		SetLimits<WheelLimits>(world().editable(m_id), lower, upper);
		return *this;
	}

	P2WheelJoint& P2WheelJoint::disableLimits() &
	{
		WheelLimits.enabled.changeAndWake(world().editable(m_id), false);
		return *this;
	}

	bool P2WheelJoint::hasLimits() const
	{
		return WheelLimits.enabled.get(world().native(m_id));
	}

	double P2WheelJoint::getLowerLimit() const
	{
		return WheelLimits.lower(world().native(m_id));
	}

	double P2WheelJoint::getUpperLimit() const
	{
		return WheelLimits.upper(world().native(m_id));
	}

	P2WheelJoint& P2WheelJoint::setSpring(const double hertz, const double dampingRatio) &
	{
		SetSpring<WheelSpring>(world().editable(m_id), hertz, dampingRatio);
		return *this;
	}

	P2WheelJoint& P2WheelJoint::disableSpring() &
	{
		WheelSpring.enabled.changeAndWake(world().editable(m_id), false);
		return *this;
	}

	bool P2WheelJoint::isSpringEnabled() const
	{
		return WheelSpring.enabled.get(world().native(m_id));
	}

	double P2WheelJoint::getSpringFrequency() const
	{
		return WheelSpring.frequency.get(world().native(m_id));
	}

	double P2WheelJoint::getSpringDampingRatio() const
	{
		return WheelSpring.dampingRatio.get(world().native(m_id));
	}
}
