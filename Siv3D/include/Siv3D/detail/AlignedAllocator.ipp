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

	template <class Type, size_t Alignment>
	template <class U, size_t A>
	constexpr AlignedAllocator<Type, Alignment>::AlignedAllocator(const AlignedAllocator<U, A>&) noexcept {}

	////////////////////////////////////////////////////////////////
	//
	//	allocate
	//
	////////////////////////////////////////////////////////////////

	template <class Type, size_t Alignment>
	Type* AlignedAllocator<Type, Alignment>::allocate(const size_type n)
	{
		if (n > (std::numeric_limits<size_type>::max() / sizeof(Type))) [[unlikely]]
		{
			throw std::bad_array_new_length{};
		}

		const auto p = AlignedMalloc((n * sizeof(Type)), alignment);

		if (p == nullptr)
		{
			throw std::bad_alloc{};
		}

		return static_cast<Type*>(p);
	}

	////////////////////////////////////////////////////////////////
	//
	//	deallocate
	//
	////////////////////////////////////////////////////////////////

	template <class Type, size_t Alignment>
	void AlignedAllocator<Type, Alignment>::deallocate(Type* const p, const size_type) noexcept
	{
		AlignedFree(p, alignment);
	}
}
