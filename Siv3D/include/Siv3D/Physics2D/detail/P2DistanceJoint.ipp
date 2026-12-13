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
	inline P2DistanceJoint P2DistanceJoint::setFixedLength(const double length) &&
	{
		setFixedLength(length);
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::setRestLength(const double length) &&
	{
		setRestLength(length);
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::setLimits(const double lower, const double upper) &&
	{
		setLimits(lower, upper);
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::disableLimits() &&
	{
		disableLimits();
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::setSpring(const double hertz, const double dampingRatio) &&
	{
		setSpring(hertz, dampingRatio);
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::setSpringForceRange(const double lower, const double upper) &&
	{
		setSpringForceRange(lower, upper);
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::resetSpringForceRange() &&
	{
		resetSpringForceRange();
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::disableSpring() &&
	{
		disableSpring();
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::setMotor(const double speed, const double maxForce) &&
	{
		setMotor(speed, maxForce);
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::setMotorSpeed(const double speed) &&
	{
		setMotorSpeed(speed);
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::setMotorEnabled(const bool enabled) &&
	{
		setMotorEnabled(enabled);
		return std::move(*this);
	}

	inline P2DistanceJoint P2DistanceJoint::disableMotor() &&
	{
		disableMotor();
		return std::move(*this);
	}

	inline const P2DistanceJoint& P2DistanceJoint::drawSpring(const double thickness, const ColorF& color, const JoinStyle joinStyle) const&
	{
		return drawSpring(SpringStyle{}, thickness, color, joinStyle);
	}

	inline void P2DistanceJoint::drawSpring(const double thickness, const ColorF& color, const JoinStyle joinStyle) const&&
	{
		drawSpring(thickness, color, joinStyle);
	}

	inline void P2DistanceJoint::drawSpring(const SpringStyle& style, const double thickness, const ColorF& color, const JoinStyle joinStyle) const&&
	{
		drawSpring(style, thickness, color, joinStyle);
	}
}
