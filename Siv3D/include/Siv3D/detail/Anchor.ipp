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

# pragma once

namespace s3d
{
	constexpr Anchor::Name::Name(const uint8 value) noexcept
		: m_value{ value } {}

	inline constexpr Anchor::Name Anchor::TopLeft{ VTop | HLeft };
	inline constexpr Anchor::Name Anchor::TopCenter{ VTop | HCenter };
	inline constexpr Anchor::Name Anchor::TopRight{ VTop | HRight };
	inline constexpr Anchor::Name Anchor::MiddleLeft{ VMiddle | HLeft };
	inline constexpr Anchor::Name Anchor::Center{ VMiddle | HCenter };
	inline constexpr Anchor::Name Anchor::MiddleRight{ VMiddle | HRight };
	inline constexpr Anchor::Name Anchor::BottomLeft{ VBottom | HLeft };
	inline constexpr Anchor::Name Anchor::BottomCenter{ VBottom | HCenter };
	inline constexpr Anchor::Name Anchor::BottomRight{ VBottom | HRight };

	constexpr Anchor::Anchor(const Name name) noexcept
		: m_value{ name.m_value } {}

	constexpr Anchor::Anchor(const StringView name) noexcept
	{
		if (name == U"TopLeft")
		{
			m_value = TopLeft.m_value;
		}
		else if (name == U"TopCenter")
		{
			m_value = TopCenter.m_value;
		}
		else if (name == U"TopRight")
		{
			m_value = TopRight.m_value;
		}
		else if (name == U"MiddleLeft")
		{
			m_value = MiddleLeft.m_value;
		}
		else if (name == U"Center")
		{
			m_value = Center.m_value;
		}
		else if (name == U"MiddleRight")
		{
			m_value = MiddleRight.m_value;
		}
		else if (name == U"BottomLeft")
		{
			m_value = BottomLeft.m_value;
		}
		else if (name == U"BottomCenter")
		{
			m_value = BottomCenter.m_value;
		}
		else if (name == U"BottomRight")
		{
			m_value = BottomRight.m_value;
		}
		else
		{
			m_value = Center.m_value;
		}
	}

	constexpr bool Anchor::isTop() const noexcept
	{
		return ((m_value & VTop) != 0);
	}

	constexpr bool Anchor::isVMiddle() const noexcept
	{
		return ((m_value & VMiddle) != 0);
	}

	constexpr bool Anchor::isBottom() const noexcept
	{
		return ((m_value & VBottom) != 0);
	}

	constexpr bool Anchor::isLeft() const noexcept
	{
		return ((m_value & HLeft) != 0);
	}

	constexpr bool Anchor::isHCenter() const noexcept
	{
		return ((m_value & HCenter) != 0);
	}

	constexpr bool Anchor::isRight() const noexcept
	{
		return ((m_value & HRight) != 0);
	}
}
