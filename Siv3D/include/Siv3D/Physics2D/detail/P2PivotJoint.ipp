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
	inline P2PivotJoint P2PivotJoint::setMotor(const double speed, const double maxTorque) &&
	{
		setMotor(speed, maxTorque);
		return std::move(*this);
	}

	inline P2PivotJoint P2PivotJoint::setMotorSpeed(const double speed) &&
	{
		setMotorSpeed(speed);
		return std::move(*this);
	}

	inline P2PivotJoint P2PivotJoint::setMotorEnabled(const bool enabled) &&
	{
		setMotorEnabled(enabled);
		return std::move(*this);
	}

	inline P2PivotJoint P2PivotJoint::disableMotor() &&
	{
		disableMotor();
		return std::move(*this);
	}

	inline P2PivotJoint P2PivotJoint::setLimits(const double lower, const double upper) &&
	{
		setLimits(lower, upper);
		return std::move(*this);
	}

	inline P2PivotJoint P2PivotJoint::disableLimits() &&
	{
		disableLimits();
		return std::move(*this);
	}

	inline P2PivotJoint P2PivotJoint::setSpring(const double hertz, const double dampingRatio) &&
	{
		setSpring(hertz, dampingRatio);
		return std::move(*this);
	}

	inline P2PivotJoint P2PivotJoint::disableSpring() &&
	{
		disableSpring();
		return std::move(*this);
	}

	inline P2PivotJoint P2PivotJoint::setTargetAngle(const double angle) &&
	{
		setTargetAngle(angle);
		return std::move(*this);
	}
}
