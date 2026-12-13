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
	inline P2WeldJoint P2WeldJoint::setLinearSpring(const double frequency, const double dampingRatio) &&
	{
		setLinearSpring(frequency, dampingRatio);
		return std::move(*this);
	}

	inline P2WeldJoint P2WeldJoint::setAngularSpring(const double frequency, const double dampingRatio) &&
	{
		setAngularSpring(frequency, dampingRatio);
		return std::move(*this);
	}
}
