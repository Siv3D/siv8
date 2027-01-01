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
# include "Siv3DTest.hpp"

namespace s3d::ArrayTest
{
	struct ArrayTestRecord
	{
		int32 value;
		bool selected;

		constexpr int32 doubled() const noexcept
		{
			return (value * 2);
		}

		constexpr void bump() noexcept
		{
			value += 10;
		}

		friend constexpr bool operator ==(const ArrayTestRecord&, const ArrayTestRecord&) = default;
	};

	struct ArrayLessOnly
	{
		int32 value;

		friend constexpr bool operator <(const ArrayLessOnly& a, const ArrayLessOnly& b) noexcept
		{
			return (a.value < b.value);
		}
	};

	struct ArrayConstructOnly
	{
		int32 value;

		ArrayConstructOnly() = delete;
		explicit ArrayConstructOnly(int32 v) noexcept : value(v) {}
		ArrayConstructOnly(ArrayConstructOnly&&) = default;
		ArrayConstructOnly(const ArrayConstructOnly&) = delete;
		ArrayConstructOnly& operator =(ArrayConstructOnly&&) = delete;
	};

	struct ArrayThrowingEquality
	{
		int32 value;

		friend bool operator ==(const ArrayThrowingEquality&, const ArrayThrowingEquality&)
		{
			throw std::runtime_error("comparison");
		}
	};

	struct ArrayAllocationState
	{
		size_t allocations = 0;
		size_t deallocations = 0;
		size_t intConstructions = 0;
	};

	template <class T, bool Propagate = false, bool AlwaysEqual = false>
	struct ArrayTestAllocator
	{
		using value_type = T;
		using propagate_on_container_move_assignment = std::bool_constant<Propagate>;
		using propagate_on_container_swap = std::bool_constant<Propagate>;
		using is_always_equal = std::bool_constant<AlwaysEqual>;
		template <class U>
		struct rebind { using other = ArrayTestAllocator<U, Propagate, AlwaysEqual>; };

		ArrayAllocationState* state = nullptr;

		ArrayTestAllocator() = default;
		explicit ArrayTestAllocator(ArrayAllocationState* s) noexcept : state(s) {}

		template <class U>
		ArrayTestAllocator(const ArrayTestAllocator<U, Propagate, AlwaysEqual>& a) noexcept : state(a.state) {}

		T* allocate(const size_t n)
		{
			if (state)
			{
				++state->allocations;
			}
			return std::allocator<T>{}.allocate(n);
		}

		void deallocate(T* const ptr, const size_t n) noexcept
		{
			if (state)
			{
				++state->deallocations;
			}
			std::allocator<T>{}.deallocate(ptr, n);
		}

		template <class... Args>
		void construct(int32* ptr, Args&&... args)
		{
			std::construct_at(ptr, std::forward<Args>(args)...);
			if (state)
			{
				++state->intConstructions;
			}
		}

		// Ordinary copy construction intentionally resets state to verify select_on_container_copy_construction.
		ArrayTestAllocator select_on_container_copy_construction() const noexcept
		{
			return {};
		}

		template <class U>
		bool operator ==(const ArrayTestAllocator<U, Propagate, AlwaysEqual>& a) const noexcept
		{
			return (AlwaysEqual || (state == a.state));
		}
	};
}
