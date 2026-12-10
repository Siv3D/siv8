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
	//	all
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr bool StringView::all(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::all_of(m_view, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	any
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr bool StringView::any(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::any_of(m_view, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	contains_if
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr bool StringView::contains_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return any(std::forward<Fty>(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	count
	//
	////////////////////////////////////////////////////////////////

	constexpr int64 StringView::count(const value_type ch) const noexcept
	{
		return std::ranges::count(m_view, ch);
	}

	////////////////////////////////////////////////////////////////
	//
	//	count_if
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr int64 StringView::count_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::count_if(m_view, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	drop
	//
	////////////////////////////////////////////////////////////////

	constexpr String StringView::drop(const size_type n) const
	{
		const size_type k = Min(n, m_view.size());
		return String((m_view.begin() + k), m_view.end());
	}

	////////////////////////////////////////////////////////////////
	//
	//	drop_while
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr String StringView::drop_while(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		const auto it = std::find_if_not(m_view.begin(), m_view.end(), detail::PassFunction(std::forward<Fty>(f)));
		return String(it, m_view.end());
	}

	////////////////////////////////////////////////////////////////
	//
	//	each
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr void StringView::each(Fty f) const
		requires std::invocable<Fty&, const value_type&>
	{
		std::ranges::for_each(m_view, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	each_index
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr void StringView::each_index(Fty f) const
		requires std::invocable<Fty&, size_t, const value_type&>
	{
		for (size_t i = 0; auto ch : m_view)
		{
			std::invoke(f, i++, ch);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	each_sindex
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr void StringView::each_sindex(Fty f) const
		requires std::invocable<Fty&, isize, const value_type&>
	{
		for (isize i = 0; auto ch : m_view)
		{
			std::invoke(f, i++, ch);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	filter
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr String StringView::filter(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		String result;
		result.reserve(m_view.size());

		for (const auto ch : m_view)
		{
			if (std::invoke(f, ch))
			{
				result.push_back(ch);
			}
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	find_if
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr const StringView::value_type* StringView::find_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		const auto it = std::find_if(m_view.begin(), m_view.end(), detail::PassFunction(std::forward<Fty>(f)));
		return (it == m_view.end()) ? nullptr : std::addressof(*it);
	}

	////////////////////////////////////////////////////////////////
	//
	//	indexOf_if
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr std::optional<StringView::size_type> StringView::indexOf_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		const auto it = std::find_if(m_view.begin(), m_view.end(), detail::PassFunction(std::forward<Fty>(f)));
		return (it == m_view.end()) ? std::nullopt : std::optional<size_type>{ static_cast<size_type>(it - m_view.begin()) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	isSorted
	//
	////////////////////////////////////////////////////////////////

	constexpr bool StringView::isSorted() const noexcept
	{
		return std::ranges::is_sorted(m_view);
	}

	////////////////////////////////////////////////////////////////
	//
	//	map
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr auto StringView::map(Fty f) const
		requires std::invocable<Fty&, const value_type&>
			&& std::is_object_v<std::decay_t<std::invoke_result_t<Fty&, const value_type&>>>
			&& std::constructible_from<std::decay_t<std::invoke_result_t<Fty&, const value_type&>>, std::invoke_result_t<Fty&, const value_type&>>
			&& std::move_constructible<std::decay_t<std::invoke_result_t<Fty&, const value_type&>>>
	{
		using result_value_type = std::decay_t<std::invoke_result_t<Fty&, const value_type&>>;

		Array<result_value_type, std::allocator<result_value_type>> result;

		result.reserve(m_view.size());

		for (const auto ch : m_view)
		{
			result.push_back(std::invoke(f, ch));
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	none
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr bool StringView::none(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::none_of(m_view, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	replaced_if
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr String StringView::replaced_if(Fty f, const value_type newChar) const
		requires std::predicate<Fty&, const value_type&>
	{
		String result{ m_view };

		for (auto& c : result)
		{
			if (std::invoke(f, c))
			{
				c = newChar;
			}
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	reverse_each
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr void StringView::reverse_each(Fty f) const
		requires std::invocable<Fty&, const value_type&>
	{
		auto it = m_view.rbegin();
		const auto itEnd = m_view.rend();

		while (it != itEnd)
		{
			std::invoke(f, *it++);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	sort_by, sorted_by
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	String StringView::sorted_by(Fty f) const
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		String result{ m_view };
		std::ranges::sort(result, detail::PassFunction(std::forward<Fty>(f)));
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	tail
	//
	////////////////////////////////////////////////////////////////

	constexpr String StringView::tail(const size_type n) const
	{
		const size_type k = Min(n, m_view.size());
		return String((m_view.end() - k), m_view.end());
	}

	////////////////////////////////////////////////////////////////
	//
	//	take
	//
	////////////////////////////////////////////////////////////////

	constexpr String StringView::take(const size_type n) const
	{
		const size_type k = Min(n, m_view.size());
		return String(m_view.begin(), (m_view.begin() + k));
	}

	////////////////////////////////////////////////////////////////
	//
	//	take_while
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr String StringView::take_while(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		const auto it = std::find_if_not(m_view.begin(), m_view.end(), detail::PassFunction(std::forward<Fty>(f)));
		return String(m_view.begin(), it);
	}

	////////////////////////////////////////////////////////////////
	//
	//	without_if
	//
	////////////////////////////////////////////////////////////////

	template <class Fty>
	constexpr String StringView::without_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		String result;
		result.reserve(m_view.size());

		for (const auto ch : m_view)
		{
			if (not std::invoke(f, ch))
			{
				result.push_back(ch);
			}
		}

		return result;
	}
}
