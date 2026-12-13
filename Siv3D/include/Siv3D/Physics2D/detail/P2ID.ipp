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

namespace s3d::detail
{
	inline constexpr uint32 P2LocalIDBits = 40;
	inline constexpr uint64 P2LocalIDMask = ((uint64{ 1 } << P2LocalIDBits) - 1);

	[[nodiscard]]
	constexpr uint64 P2IDKey(const uint32 low, const uint32 high) noexcept
	{
		return ((static_cast<uint64>(high) << 32) | low);
	}
}

namespace s3d
{
	constexpr uint32 P2BodyID::worldID() const noexcept
	{
		return m_world;
	}

	constexpr uint64 P2BodyID::localID() const noexcept
	{
		return (detail::P2IDKey(m_low, m_high) & detail::P2LocalIDMask);
	}

	constexpr uint32 P2ShapeID::worldID() const noexcept
	{
		return m_world;
	}

	constexpr uint64 P2ShapeID::localID() const noexcept
	{
		return (detail::P2IDKey(m_low, m_high) & detail::P2LocalIDMask);
	}

	constexpr uint32 P2JointID::worldID() const noexcept
	{
		return m_world;
	}

	constexpr uint64 P2JointID::localID() const noexcept
	{
		return (detail::P2IDKey(m_low, m_high) & detail::P2LocalIDMask);
	}
}
