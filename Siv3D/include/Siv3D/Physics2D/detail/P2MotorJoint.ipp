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
	inline P2MotorJoint P2MotorJoint::setLinearVelocity(const Vec2 velocity, const double maxForce) &&
	{
		setLinearVelocity(velocity, maxForce);
		return std::move(*this);
	}

	inline P2MotorJoint P2MotorJoint::setAngularVelocity(const double velocity, const double maxTorque) &&
	{
		setAngularVelocity(velocity, maxTorque);
		return std::move(*this);
	}

	inline P2MotorJoint P2MotorJoint::setLinearSpring(const double frequency, const double dampingRatio, const double maxForce) &&
	{
		setLinearSpring(frequency, dampingRatio, maxForce);
		return std::move(*this);
	}

	inline P2MotorJoint P2MotorJoint::setAngularSpring(const double frequency, const double dampingRatio, const double maxTorque) &&
	{
		setAngularSpring(frequency, dampingRatio, maxTorque);
		return std::move(*this);
	}
}
