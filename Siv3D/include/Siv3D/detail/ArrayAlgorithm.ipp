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
	//	stable_unique, stable_uniqued
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::stable_unique() &
		requires detail::ArrayStableUniqueElement<value_type>
	{
		HashSet<value_type> seen;
		seen.reserve(m_container.size());

		auto write = m_container.begin();

		for (auto read = m_container.begin(); read != m_container.end(); ++read)
		{
			if (seen.insert(*read).second)
			{
				if (write != read)
				{
					*write = std::move(*read);
				}

				++write;
			}
		}

		m_container.erase(write, m_container.end());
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

		HashSet<value_type> seen;
		seen.reserve(m_container.size());

		for (const auto& value : m_container)
		{
			if (seen.insert(value).second)
			{
				result.push_back(value);
			}
		}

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
