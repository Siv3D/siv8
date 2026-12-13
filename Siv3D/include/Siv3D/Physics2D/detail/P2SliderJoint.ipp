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
	inline P2SliderJoint P2SliderJoint::setMotor(const double speed, const double maxForce) &&
	{
		setMotor(speed, maxForce);
		return std::move(*this);
	}

	inline P2SliderJoint P2SliderJoint::setMotorSpeed(const double speed) &&
	{
		setMotorSpeed(speed);
		return std::move(*this);
	}

	inline P2SliderJoint P2SliderJoint::setMotorEnabled(const bool enabled) &&
	{
		setMotorEnabled(enabled);
		return std::move(*this);
	}

	inline P2SliderJoint P2SliderJoint::disableMotor() &&
	{
		disableMotor();
		return std::move(*this);
	}

	inline P2SliderJoint P2SliderJoint::setLimits(const double lower, const double upper) &&
	{
		setLimits(lower, upper);
		return std::move(*this);
	}

	inline P2SliderJoint P2SliderJoint::disableLimits() &&
	{
		disableLimits();
		return std::move(*this);
	}

	inline P2SliderJoint P2SliderJoint::setSpring(const double hertz, const double dampingRatio) &&
	{
		setSpring(hertz, dampingRatio);
		return std::move(*this);
	}

	inline P2SliderJoint P2SliderJoint::disableSpring() &&
	{
		disableSpring();
		return std::move(*this);
	}

	inline P2SliderJoint P2SliderJoint::setTargetTranslation(const double translation) &&
	{
		setTargetTranslation(translation);
		return std::move(*this);
	}
}
