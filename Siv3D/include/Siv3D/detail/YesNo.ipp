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
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <class Tag>
	constexpr YesNo<Tag>::YesNo(const Concept::ExactlyBool auto yesNo) noexcept
		: m_yesNo{ yesNo } {}

	template <class Tag>
	constexpr YesNo<Tag>::YesNo(const Helper helper) noexcept
		: m_yesNo{ helper.getBool() } {}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	template <class Tag>
	constexpr YesNo<Tag>::operator bool() const noexcept
	{
		return m_yesNo;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBool
	//
	////////////////////////////////////////////////////////////////

	template <class Tag>
	constexpr bool YesNo<Tag>::getBool() const noexcept
	{
		return m_yesNo;
	}
}
