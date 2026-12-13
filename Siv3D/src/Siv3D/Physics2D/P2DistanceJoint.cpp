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
		float CheckedLength(const double length)
		{
			const float value = static_cast<float>(length);
			if (value < B2_LINEAR_SLOP)
			{
				throw Error{ "P2DistanceJoint: the length must be at least 0.5 cm." };
			}
			return value;
		}

		// Changing the active bounds or switching from rigid to spring changes the
		// meaning of the stored impulse. Keep the motor's independent impulse.
		void ClearLengthImpulses(const b2JointId id)
		{
			b2DistanceJoint_SetRestLength(id, b2DistanceJoint_GetRestLength(id));
		}

		// Box2D requires this flag for limits and motors as well as for springs.
		// A flexible joint at 0 Hz has no spring force.
		void ReleaseFixedLength(const b2JointId id)
		{
			if (not b2DistanceJoint_IsSpringEnabled(id))
			{
				b2DistanceJoint_EnableSpring(id, true);
				ClearLengthImpulses(id);
			}
		}
	}

	P2DistanceJoint P2World::createDistanceJoint(const P2BodyRef& a, const P2BodyRef& b, const Vec2 anchorA,
		const Vec2 anchorB, const P2JointSettings& settings)
	{
		auto& w = world();
		auto def = b2DefaultDistanceJointDef();
		def.length = CheckedLength(anchorA.distanceFrom(anchorB));
		w.initJoint(def.base, a.id(), b.id(), anchorA, anchorB, settings.collideConnected);
		return P2DistanceJoint{ w.state, w.addJoint(a.id(), b.id(), b2CreateDistanceJoint(w.handle, &def)) };
	}

	P2DistanceJoint P2World::createRopeJoint(const P2BodyRef& a, const P2BodyRef& b, const Vec2 anchorA,
		const Vec2 anchorB, const double maxLength, const P2JointSettings& settings)
	{
		const float length = static_cast<float>(maxLength);
		if (length <= B2_LINEAR_SLOP)
		{
			throw Error{ "P2World::createRopeJoint(): the maximum length must exceed 0.5 cm." };
		}

		auto& w = world();
		auto def = b2DefaultDistanceJointDef();
		def.length = length;
		def.enableSpring = true;
		def.enableLimit = true;
		def.maxLength = length;
		w.initJoint(def.base, a.id(), b.id(), anchorA, anchorB, settings.collideConnected);
		return P2DistanceJoint{ w.state, w.addJoint(a.id(), b.id(), b2CreateDistanceJoint(w.handle, &def)) };
	}

	double P2DistanceJoint::getLength() const
	{
		return b2DistanceJoint_GetCurrentLength(world().native(m_id));
	}

	bool P2DistanceJoint::isFixedLength() const
	{
		return (not b2DistanceJoint_IsSpringEnabled(world().native(m_id)));
	}

	P2DistanceJoint& P2DistanceJoint::setFixedLength(const double length) &
	{
		const auto id = world().editable(m_id);
		const float value = CheckedLength(length);
		if (b2DistanceJoint_IsSpringEnabled(id))
		{
			b2DistanceJoint_EnableMotor(id, false);
			b2DistanceJoint_EnableLimit(id, false);
			b2DistanceJoint_SetSpringHertz(id, 0);
			b2DistanceJoint_EnableSpring(id, false);
		}
		else if (value == b2DistanceJoint_GetRestLength(id))
		{
			return *this;
		}
		b2DistanceJoint_SetRestLength(id, value);
		b2Joint_WakeBodies(id);
		return *this;
	}

	double P2DistanceJoint::getRestLength() const
	{
		return b2DistanceJoint_GetRestLength(world().native(m_id));
	}

	P2DistanceJoint& P2DistanceJoint::setRestLength(const double length) &
	{
		const auto id = world().editable(m_id);
		const float value = CheckedLength(length);
		if (value != b2DistanceJoint_GetRestLength(id))
		{
			b2DistanceJoint_SetRestLength(id, value);
			b2Joint_WakeBodies(id);
		}
		return *this;
	}

	bool P2DistanceJoint::hasLimits() const
	{
		return b2DistanceJoint_IsLimitEnabled(world().native(m_id));
	}

	double P2DistanceJoint::getLowerLimit() const
	{
		return b2DistanceJoint_GetLowerLimit(world().native(m_id));
	}

	double P2DistanceJoint::getUpperLimit() const
	{
		return b2DistanceJoint_GetUpperLimit(world().native(m_id));
	}

	P2DistanceJoint& P2DistanceJoint::setLimits(const double lower, const double upper) &
	{
		if (lower == upper)
		{
			return setFixedLength(lower);
		}

		const float minLength = b2MaxFloat(static_cast<float>(lower), B2_LINEAR_SLOP);
		const float maxLength = static_cast<float>(upper);
		if ((lower < 0) || (maxLength <= minLength))
		{
			throw Error{ "P2DistanceJoint::setLimits(): invalid length range." };
		}

		const auto id = world().editable(m_id);
		if (b2DistanceJoint_IsLimitEnabled(id)
			&& (minLength == b2DistanceJoint_GetLowerLimit(id))
			&& (maxLength == b2DistanceJoint_GetUpperLimit(id)))
		{
			return *this;
		}
		b2DistanceJoint_SetLimits(id, minLength, maxLength);
		b2DistanceJoint_EnableLimit(id, true);
		b2DistanceJoint_EnableSpring(id, true);
		ClearLengthImpulses(id);
		b2Joint_WakeBodies(id);
		return *this;
	}

	P2DistanceJoint& P2DistanceJoint::disableLimits() &
	{
		const auto id = world().editable(m_id);
		if (b2DistanceJoint_IsLimitEnabled(id))
		{
			b2DistanceJoint_EnableLimit(id, false);
			b2Joint_WakeBodies(id);
		}
		return *this;
	}

	bool P2DistanceJoint::isSpringEnabled() const
	{
		return (0 < getSpringFrequency());
	}

	double P2DistanceJoint::getSpringFrequency() const
	{
		return b2DistanceJoint_GetSpringHertz(world().native(m_id));
	}

	double P2DistanceJoint::getSpringDampingRatio() const
	{
		return b2DistanceJoint_GetSpringDampingRatio(world().native(m_id));
	}

	double P2DistanceJoint::getSpringForce() const
	{
		const auto id = world().native(m_id);
		return (0 < b2DistanceJoint_GetSpringHertz(id)) ? b2DistanceJoint_GetSpringForce(id) : 0.0;
	}

	P2DistanceJoint& P2DistanceJoint::setSpring(const double hertz, const double dampingRatio) &
	{
		if ((hertz < 0) || (dampingRatio < 0))
		{
			throw Error{ "P2DistanceJoint::setSpring(): frequency and damping ratio must be non-negative." };
		}
		const auto id = world().editable(m_id);
		const float frequency = static_cast<float>(hertz);
		const float ratio = static_cast<float>(dampingRatio);
		const float previous = b2DistanceJoint_GetSpringHertz(id);
		if ((frequency == previous) && (ratio == b2DistanceJoint_GetSpringDampingRatio(id)))
		{
			return *this;
		}
		if (frequency != previous)
		{
			if (previous == 0)
			{
				ReleaseFixedLength(id);
			}
			b2DistanceJoint_SetSpringHertz(id, frequency);
		}
		b2DistanceJoint_SetSpringDampingRatio(id, ratio);
		b2Joint_WakeBodies(id);
		return *this;
	}

	P2DistanceJoint& P2DistanceJoint::setSpringForceRange(const double lower, const double upper) &
	{
		if (upper < lower)
		{
			throw Error{ "P2DistanceJoint: the lower spring force cannot exceed the upper force." };
		}
		const auto id = world().editable(m_id);
		const float lo = static_cast<float>(lower);
		const float hi = static_cast<float>(upper);
		float oldLo, oldHi;
		b2DistanceJoint_GetSpringForceRange(id, &oldLo, &oldHi);
		if ((lo != oldLo) || (hi != oldHi))
		{
			b2DistanceJoint_SetSpringForceRange(id, lo, hi);
			b2Joint_WakeBodies(id);
		}
		return *this;
	}

	std::pair<double, double> P2DistanceJoint::getSpringForceRange() const
	{
		float lower, upper;
		b2DistanceJoint_GetSpringForceRange(world().native(m_id), &lower, &upper);
		return{ lower, upper };
	}

	P2DistanceJoint& P2DistanceJoint::resetSpringForceRange() &
	{
		const auto def = b2DefaultDistanceJointDef();
		return setSpringForceRange(def.lowerSpringForce, def.upperSpringForce);
	}

	P2DistanceJoint& P2DistanceJoint::disableSpring() &
	{
		const auto id = world().editable(m_id);
		if (0 < b2DistanceJoint_GetSpringHertz(id))
		{
			b2DistanceJoint_SetSpringHertz(id, 0);
			b2Joint_WakeBodies(id);
		}
		return *this;
	}

	bool P2DistanceJoint::isMotorEnabled() const
	{
		return b2DistanceJoint_IsMotorEnabled(world().native(m_id));
	}

	double P2DistanceJoint::getMotorSpeed() const
	{
		return b2DistanceJoint_GetTargetMotorSpeed(world().native(m_id));
	}

	double P2DistanceJoint::getMaxMotorForce() const
	{
		return b2DistanceJoint_GetMaxMotorForce(world().native(m_id));
	}

	double P2DistanceJoint::getMotorForce() const
	{
		return b2DistanceJoint_GetCurrentMotorForce(world().native(m_id));
	}

	P2DistanceJoint& P2DistanceJoint::setMotor(const double speed, const double maxForce) &
	{
		if (maxForce < 0)
		{
			throw Error{ "P2DistanceJoint::setMotor(): maximum force must be non-negative." };
		}
		const auto id = world().editable(m_id);
		const float target = static_cast<float>(speed);
		const float force = static_cast<float>(maxForce);
		const bool enabled = (0 < force);
		const bool wasEnabled = b2DistanceJoint_IsMotorEnabled(id);
		if ((enabled == wasEnabled) && (target == b2DistanceJoint_GetTargetMotorSpeed(id))
			&& (force == b2DistanceJoint_GetMaxMotorForce(id)))
		{
			return *this;
		}
		if (enabled && not wasEnabled)
		{
			ReleaseFixedLength(id);
		}
		b2DistanceJoint_SetTargetMotorSpeed(id, target);
		b2DistanceJoint_SetMaxMotorForce(id, force);
		b2DistanceJoint_EnableMotor(id, enabled);
		b2Joint_WakeBodies(id);
		return *this;
	}

	P2DistanceJoint& P2DistanceJoint::setMotorSpeed(const double speed) &
	{
		const auto id = world().editable(m_id);
		const float target = static_cast<float>(speed);
		if (target != b2DistanceJoint_GetTargetMotorSpeed(id))
		{
			b2DistanceJoint_SetTargetMotorSpeed(id, target);
			b2Joint_WakeBodies(id);
		}
		return *this;
	}

	P2DistanceJoint& P2DistanceJoint::setMotorEnabled(const bool enabled) &
	{
		const auto id = world().editable(m_id);
		if (b2DistanceJoint_IsMotorEnabled(id) == enabled)
		{
			return *this;
		}
		if (enabled)
		{
			if (b2DistanceJoint_GetMaxMotorForce(id) == 0)
			{
				throw Error{ "P2DistanceJoint: use setMotor() to specify a positive maximum force before enabling the motor." };
			}
			ReleaseFixedLength(id);
		}
		b2DistanceJoint_EnableMotor(id, enabled);
		b2Joint_WakeBodies(id);
		return *this;
	}

	P2DistanceJoint& P2DistanceJoint::disableMotor() &
	{
		return setMotorEnabled(false);
	}
}
