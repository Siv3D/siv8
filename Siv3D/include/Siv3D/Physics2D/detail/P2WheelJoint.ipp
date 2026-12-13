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
	inline P2WheelJoint P2WheelJoint::setMotor(const double speed, const double maxTorque) &&
	{
		setMotor(speed, maxTorque);
		return std::move(*this);
	}

	inline P2WheelJoint P2WheelJoint::setMotorSpeed(const double speed) &&
	{
		setMotorSpeed(speed);
		return std::move(*this);
	}

	inline P2WheelJoint P2WheelJoint::setMotorEnabled(const bool enabled) &&
	{
		setMotorEnabled(enabled);
		return std::move(*this);
	}

	inline P2WheelJoint P2WheelJoint::disableMotor() &&
	{
		disableMotor();
		return std::move(*this);
	}

	inline P2WheelJoint P2WheelJoint::setLimits(const double lower, const double upper) &&
	{
		setLimits(lower, upper);
		return std::move(*this);
	}

	inline P2WheelJoint P2WheelJoint::disableLimits() &&
	{
		disableLimits();
		return std::move(*this);
	}

	inline P2WheelJoint P2WheelJoint::setSpring(const double hertz, const double dampingRatio) &&
	{
		setSpring(hertz, dampingRatio);
		return std::move(*this);
	}

	inline P2WheelJoint P2WheelJoint::disableSpring() &&
	{
		disableSpring();
		return std::move(*this);
	}
}
