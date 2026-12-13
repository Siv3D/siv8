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
	inline uint64 P2JointRef::localID() const noexcept
	{
		return m_id.localID();
	}

	inline P2JointRef::operator bool() const noexcept
	{
		return isValid();
	}

	template <detail::P2MutableJoint Self>
	inline Self& P2JointRef::setCollideConnected(this Self& self, const bool enabled)
	{
		self.setCollideConnectedImpl(enabled);
		return self;
	}

	template <detail::P2MutableJoint Self> requires std::move_constructible<Self>
	inline Self P2JointRef::setCollideConnected(this Self&& self, const bool enabled)
	{
		self.setCollideConnected(enabled);
		return std::move(self);
	}

	inline P2Joint::P2Joint(P2Joint&& other) noexcept
	{
		m_state = std::move(other.m_state);
		m_id = std::exchange(other.m_id, {});
	}

	inline P2Joint::~P2Joint()
	{
		if (m_state)
		{
			reset();
		}
	}
}
