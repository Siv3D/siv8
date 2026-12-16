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
# include "../P2ContactContext.hpp"
# include <iterator>
# include <ranges>
# include <span>

namespace s3d
{
	struct P2SensorEvent;
}

namespace s3d::detail
{
	template <class ID>
	struct P2SingleMatch
	{
		ID target{};

		template <class Event>
		[[nodiscard]]
		bool operator ()(const Event& event) const noexcept
		{
			if constexpr (std::same_as<Event, P2SensorEvent>)
			{
				return P2Matches(event.sensor, target);
			}
			else
			{
				return (P2Matches(event.a, target) || P2Matches(event.b, target));
			}
		}
	};

	template <class FirstID, class SecondID>
	struct P2PairMatch
	{
		FirstID first{};
		SecondID second{};

		template <class Event>
		[[nodiscard]]
		bool operator ()(const Event& event) const noexcept
		{
			if constexpr (std::same_as<Event, P2SensorEvent>)
			{
				return (P2Matches(event.sensor, first) && P2Matches(event.visitor, second));
			}
			else
			{
				return event.isPair(first, second);
			}
		}
	};

	// Keep the IDs in the iterator. A saved iterator must not refer to a temporary
	// view or to a body handle that can be reset during iteration.
	template <class Event, class Match>
	class P2EventIterator
	{
	public:

		using iterator_concept = std::forward_iterator_tag;
		using iterator_category = std::forward_iterator_tag;
		using value_type = Event;
		using difference_type = std::ptrdiff_t;
		using pointer = const Event*;
		using reference = const Event&;

		P2EventIterator() noexcept = default;

		P2EventIterator(std::span<const Event> events, Match match) noexcept
			: m_remaining{ events }
			, m_match{ match }
		{
			skipUnmatched();
		}

		[[nodiscard]]
		reference operator *() const noexcept
		{
			return m_remaining.front();
		}

		[[nodiscard]]
		pointer operator ->() const noexcept
		{
			return m_remaining.data();
		}

		P2EventIterator& operator ++() noexcept
		{
			m_remaining = m_remaining.subspan(1);
			skipUnmatched();
			return *this;
		}

		P2EventIterator operator ++(int) noexcept
		{
			const auto previous = *this;
			++(*this);
			return previous;
		}

		friend bool operator ==(const P2EventIterator& a, const P2EventIterator& b) noexcept
		{
			return (a.m_remaining.data() == b.m_remaining.data());
		}

		friend bool operator ==(const P2EventIterator& it, std::default_sentinel_t) noexcept
		{
			return it.m_remaining.empty();
		}

	private:

		std::span<const Event> m_remaining;
		Match m_match;

		void skipUnmatched() noexcept
		{
			while ((not m_remaining.empty()) && (not m_match(m_remaining.front())))
			{
				m_remaining = m_remaining.subspan(1);
			}
		}
	};

	template <class Event, P2EventTarget Target>
	[[nodiscard]]
	auto P2FilterEvents(const std::span<const Event> events, const Target& target) noexcept
	{
		const auto match = P2SingleMatch{ P2TargetID(target) };
		return std::ranges::subrange{ P2EventIterator{ events, match }, std::default_sentinel };
	}

	template <class Event, P2EventTarget First, P2EventTarget Second>
	[[nodiscard]]
	auto P2FilterEvents(const std::span<const Event> events, const First& first, const Second& second) noexcept
	{
		const auto match = P2PairMatch{ P2TargetID(first), P2TargetID(second) };
		return std::ranges::subrange{ P2EventIterator{ events, match }, std::default_sentinel };
	}
}
