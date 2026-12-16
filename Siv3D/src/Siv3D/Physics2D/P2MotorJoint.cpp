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
# include <Siv3D/Physics2D/P2MotorJoint.hpp>

namespace s3d
{
	namespace
	{
		void CheckSpring(const Hertz frequency, const double dampingRatio)
		{
			if ((frequency < 0_Hz) || (dampingRatio < 0))
			{
				throw Error{ "Physics2D: spring frequency and damping ratio must be non-negative." };
			}
		}

		[[nodiscard]]
		float MotorLimit(const double limit)
		{
			if (limit < 0)
			{
				throw Error{ "P2MotorJoint: force and torque limits must be non-negative." };
			}
			return static_cast<float>(limit);
		}

		[[nodiscard]]
		b2MotorJointDef MakeMotorDef(const P2MotorJointSettings& settings)
		{
			CheckSpring(settings.linearSpringFrequency, settings.linearSpringDampingRatio);
			CheckSpring(settings.angularSpringFrequency, settings.angularSpringDampingRatio);

			auto def = b2DefaultMotorJointDef();
			def.base.collideConnected = settings.collideConnected;
			def.linearVelocity = detail::P2Vector(settings.linearVelocity);
			def.maxVelocityForce = MotorLimit(settings.maxVelocityForce);
			def.angularVelocity = static_cast<float>(settings.angularVelocity);
			def.maxVelocityTorque = MotorLimit(settings.maxVelocityTorque);
			def.linearHertz = static_cast<float>(settings.linearSpringFrequency.count());
			def.linearDampingRatio = static_cast<float>(settings.linearSpringDampingRatio);
			def.maxSpringForce = MotorLimit(settings.maxSpringForce);
			def.angularHertz = static_cast<float>(settings.angularSpringFrequency.count());
			def.angularDampingRatio = static_cast<float>(settings.angularSpringDampingRatio);
			def.maxSpringTorque = MotorLimit(settings.maxSpringTorque);
			return def;
		}

		[[nodiscard]]
		P2MotorJointSettings ReadMotor(const b2JointId joint)
		{
			const auto velocity = b2MotorJoint_GetLinearVelocity(joint);
			return{
				.linearVelocity = { velocity.x, velocity.y },
				.maxVelocityForce = b2MotorJoint_GetMaxVelocityForce(joint),
				.angularVelocity = b2MotorJoint_GetAngularVelocity(joint),
				.maxVelocityTorque = b2MotorJoint_GetMaxVelocityTorque(joint),
				.linearSpringFrequency = b2MotorJoint_GetLinearHertz(joint),
				.linearSpringDampingRatio = b2MotorJoint_GetLinearDampingRatio(joint),
				.maxSpringForce = b2MotorJoint_GetMaxSpringForce(joint),
				.angularSpringFrequency = b2MotorJoint_GetAngularHertz(joint),
				.angularSpringDampingRatio = b2MotorJoint_GetAngularDampingRatio(joint),
				.maxSpringTorque = b2MotorJoint_GetMaxSpringTorque(joint),
				.collideConnected = b2Joint_GetCollideConnected(joint),
			};
		}
	}

	P2MotorJoint P2World::createMotorJoint(const P2BodyRef& a, const P2BodyRef& b, const Vec2 anchor, const P2MotorJointSettings& settings)
	{
		auto& w = world();
		auto def = MakeMotorDef(settings);
		if ((def.maxVelocityForce == 0) && (def.maxVelocityTorque == 0)
			&& ((def.linearHertz == 0) || (def.maxSpringForce == 0))
			&& ((def.angularHertz == 0) || (def.maxSpringTorque == 0)))
		{
			throw Error{ "P2MotorJoint: enable at least one velocity or spring drive." };
		}

		w.initJoint(def.base, a.id(), b.id(), anchor, anchor, settings.collideConnected);
		return P2MotorJoint{ w.state, w.addJoint(a.id(), b.id(), b2CreateMotorJoint(w.handle, &def)) };
	}

	P2WeldJoint P2World::createWeldJoint(const P2BodyRef& a, const P2BodyRef& b, const Vec2 anchor, const P2JointSettings& settings)
	{
		auto& w = world();
		auto def = b2DefaultWeldJointDef();
		w.initJoint(def.base, a.id(), b.id(), anchor, anchor, settings.collideConnected);
		return P2WeldJoint{ w.state, w.addJoint(a.id(), b.id(), b2CreateWeldJoint(w.handle, &def)) };
	}

	P2MotorJointSettings P2MotorJoint::getSettings() const
	{
		return ReadMotor(world().native(m_id));
	}

	P2MotorJoint& P2MotorJoint::setLinearVelocity(const Vec2 velocity, const double maxForce) &
	{
		const auto joint = world().editable(m_id);
		const auto target = detail::P2Vector(velocity);
		const float limit = MotorLimit(maxForce);
		if ((target == b2MotorJoint_GetLinearVelocity(joint)) && (limit == b2MotorJoint_GetMaxVelocityForce(joint)))
		{
			return *this;
		}

		b2MotorJoint_SetLinearVelocity(joint, target);
		b2MotorJoint_SetMaxVelocityForce(joint, limit);
		b2Joint_WakeBodies(joint);
		return *this;
	}

	P2MotorJoint& P2MotorJoint::setAngularVelocity(const double velocity, const double maxTorque) &
	{
		const auto joint = world().editable(m_id);
		const float target = static_cast<float>(velocity);
		const float limit = MotorLimit(maxTorque);
		if ((target == b2MotorJoint_GetAngularVelocity(joint)) && (limit == b2MotorJoint_GetMaxVelocityTorque(joint)))
		{
			return *this;
		}

		b2MotorJoint_SetAngularVelocity(joint, target);
		b2MotorJoint_SetMaxVelocityTorque(joint, limit);
		b2Joint_WakeBodies(joint);
		return *this;
	}

	P2MotorJoint& P2MotorJoint::setLinearSpring(const Hertz frequency, const double dampingRatio, const double maxForce) &
	{
		const auto joint = world().editable(m_id);
		CheckSpring(frequency, dampingRatio);
		const float hertz = static_cast<float>(frequency.count());
		const float ratio = static_cast<float>(dampingRatio);
		const float limit = MotorLimit(maxForce);
		const float oldHertz = b2MotorJoint_GetLinearHertz(joint);
		const float oldLimit = b2MotorJoint_GetMaxSpringForce(joint);
		if ((hertz == oldHertz) && (limit == oldLimit) && (ratio == b2MotorJoint_GetLinearDampingRatio(joint)))
		{
			return *this;
		}

		b2MotorJoint_SetLinearHertz(joint, hertz);
		b2MotorJoint_SetLinearDampingRatio(joint, ratio);
		b2MotorJoint_SetMaxSpringForce(joint, limit);
		b2Joint_WakeBodies(joint);
		return *this;
	}

	P2MotorJoint& P2MotorJoint::setAngularSpring(const Hertz frequency, const double dampingRatio, const double maxTorque) &
	{
		const auto joint = world().editable(m_id);
		CheckSpring(frequency, dampingRatio);
		const float hertz = static_cast<float>(frequency.count());
		const float ratio = static_cast<float>(dampingRatio);
		const float limit = MotorLimit(maxTorque);
		const float oldHertz = b2MotorJoint_GetAngularHertz(joint);
		const float oldLimit = b2MotorJoint_GetMaxSpringTorque(joint);
		if ((hertz == oldHertz) && (limit == oldLimit) && (ratio == b2MotorJoint_GetAngularDampingRatio(joint)))
		{
			return *this;
		}

		b2MotorJoint_SetAngularHertz(joint, hertz);
		b2MotorJoint_SetAngularDampingRatio(joint, ratio);
		b2MotorJoint_SetMaxSpringTorque(joint, limit);
		b2Joint_WakeBodies(joint);
		return *this;
	}

	P2WeldJoint& P2WeldJoint::setLinearSpring(const Hertz frequency, const double dampingRatio) &
	{
		const auto joint = world().editable(m_id);
		CheckSpring(frequency, dampingRatio);
		const float hertz = static_cast<float>(frequency.count());
		const float ratio = static_cast<float>(dampingRatio);
		if ((hertz == b2WeldJoint_GetLinearHertz(joint)) && (ratio == b2WeldJoint_GetLinearDampingRatio(joint)))
		{
			return *this;
		}

		b2WeldJoint_SetLinearHertz(joint, hertz);
		b2WeldJoint_SetLinearDampingRatio(joint, ratio);
		b2Joint_WakeBodies(joint);
		return *this;
	}

	P2WeldJoint& P2WeldJoint::setAngularSpring(const Hertz frequency, const double dampingRatio) &
	{
		const auto joint = world().editable(m_id);
		CheckSpring(frequency, dampingRatio);
		const float hertz = static_cast<float>(frequency.count());
		const float ratio = static_cast<float>(dampingRatio);
		if ((hertz == b2WeldJoint_GetAngularHertz(joint)) && (ratio == b2WeldJoint_GetAngularDampingRatio(joint)))
		{
			return *this;
		}

		b2WeldJoint_SetAngularHertz(joint, hertz);
		b2WeldJoint_SetAngularDampingRatio(joint, ratio);
		b2Joint_WakeBodies(joint);
		return *this;
	}

	Hertz P2WeldJoint::getLinearSpringFrequency() const
	{
		return b2WeldJoint_GetLinearHertz(world().native(m_id));
	}

	double P2WeldJoint::getLinearSpringDampingRatio() const
	{
		return b2WeldJoint_GetLinearDampingRatio(world().native(m_id));
	}

	Hertz P2WeldJoint::getAngularSpringFrequency() const
	{
		return b2WeldJoint_GetAngularHertz(world().native(m_id));
	}

	double P2WeldJoint::getAngularSpringDampingRatio() const
	{
		return b2WeldJoint_GetAngularDampingRatio(world().native(m_id));
	}
}
