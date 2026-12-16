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
	namespace detail
	{
		template <class Type>
		class ArrayStableUniqueHelper
		{
		public:

			[[nodiscard]]
			bool operator()(const Type& value)
			{
				return m_set.insert(value).second;
			}

			void reserve(size_t n)
			{
				m_set.reserve(n);
			}

		private:

			HashSet<Type> m_set;
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	stable_unique, stable_uniqued
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::stable_unique() &
		requires detail::ArrayStableUniqueElement<value_type>
	{
		detail::ArrayStableUniqueHelper<value_type> pred;
		pred.reserve(m_container.size());

		const auto removed = std::ranges::remove_if(m_container, [&pred](const value_type& v) { return (not pred(v)); });
		m_container.erase(removed.begin(), removed.end());
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_unique() &&
		requires detail::ArrayStableUniqueElement<value_type>
	{
		return std::move(stable_unique());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_uniqued() const&
		requires detail::ArrayStableUniqueElement<value_type>
	{
		Array result(m_container.get_allocator());
		result.reserve(m_container.size());

		detail::ArrayStableUniqueHelper<value_type> pred;
		pred.reserve(m_container.size());

		std::ranges::copy_if(m_container, std::back_inserter(result), std::ref(pred));
		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_uniqued() &&
		requires detail::ArrayStableUniqueElement<value_type>
	{
		if constexpr (detail::ArrayCanShiftInPlace<value_type, Allocator>
			&& std::is_trivially_copy_constructible_v<value_type> && std::permutable<iterator>)
		{
			return std::move(stable_unique());
		}
		else
		{
			return std::as_const(*this).stable_uniqued();
		}
	}
}
