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
	inline std::span<const P2BodyID> P2SensorTracker::current() const& noexcept
	{
		return m_current;
	}

	inline std::span<const P2BodyID> P2SensorTracker::entered() const& noexcept
	{
		return m_entered;
	}

	inline std::span<const P2BodyID> P2SensorTracker::exited() const& noexcept
	{
		return m_exited;
	}
}
