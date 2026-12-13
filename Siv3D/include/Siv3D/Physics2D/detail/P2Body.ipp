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
	inline P2Body::P2Body(P2Body&& other) noexcept
	{
		m_state = std::move(other.m_state);
		m_id = std::exchange(other.m_id, {});
	}

	inline P2Body::~P2Body()
	{
		if (m_state)
		{
			reset();
		}
	}
}
