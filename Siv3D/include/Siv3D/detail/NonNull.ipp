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

	template <Concept::Pointer Pointer>
	constexpr NonNull<Pointer>::NonNull(const Pointer pointer) noexcept
		: m_pointer{ pointer }
	{
		SIV3D_ASSERT(m_pointer != nullptr);
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	operator Pointer
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Pointer Pointer>
	constexpr NonNull<Pointer>::operator Pointer() const noexcept
	{
		return m_pointer;
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	get
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Pointer Pointer>
	constexpr std::conditional_t<std::is_copy_constructible_v<Pointer>, Pointer, const Pointer&> NonNull<Pointer>::get() const noexcept
	{
		return m_pointer;
	}
}
