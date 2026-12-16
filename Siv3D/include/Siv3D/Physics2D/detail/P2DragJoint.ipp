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
	inline P2DragJoint P2DragJoint::setTarget(const Vec2 target) &&
	{
		setTarget(target);
		return std::move(*this);
	}
}
