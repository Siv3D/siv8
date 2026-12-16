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
# include <algorithm>
# include <cmath>
# include "../Error.hpp"

namespace s3d
{
	template <detail::KeyframeValue T>
	KeyframeTrack<T>::KeyframeTrack(const std::initializer_list<Key> keys)
		: KeyframeTrack(Array<Key>(keys)) {}

	template <detail::KeyframeValue T>
	KeyframeTrack<T>::KeyframeTrack(Array<Key> keys)
		: m_keys{ std::move(keys) }
	{
		if (m_keys.empty())
		{
			throw Error{ "KeyframeTrack requires at least one key." };
		}

		for (size_t i = 0; i < m_keys.size(); ++i)
		{
			const Key& key = m_keys[i];

			if ((not std::isfinite(key.time.count())) || (i && (key.time <= m_keys[i - 1].time)))
			{
				throw Error{ "KeyframeTrack key times must be finite and strictly increasing." };
			}

			if (not key.easeFromPrevious)
			{
				throw Error{ "KeyframeTrack requires a non-null easing function." };
			}
		}
	}

	template <detail::KeyframeValue T>
	T KeyframeTrack<T>::operator ()(const Duration time) const
	{
		if (time <= startTime())
		{
			return m_keys.front().value;
		}

		if (endTime() <= time)
		{
			return m_keys.back().value;
		}

		// 内側のキーがすべて時刻より前なら、末尾のキーが到着点になる
		const auto right = std::ranges::lower_bound((m_keys.begin() + 1), (m_keys.end() - 1), time, {}, &Key::time);
		if (right->time == time)
		{
			return right->value;
		}

		const Key& left = *(right - 1);
		const double t = ((time - left.time) / (right->time - left.time));
		const auto easing = right->easeFromPrevious;
		return static_cast<T>(Math::Lerp(left.value, right->value, ((easing == EaseInLinear) ? t : easing(t))));
	}

	template <detail::KeyframeValue T>
	T KeyframeTrack<T>::operator ()(const Concept::FloatingPoint auto timeSec) const
	{
		return operator ()(Duration{ timeSec });
	}

	template <detail::KeyframeValue T>
	Duration KeyframeTrack<T>::startTime() const noexcept
	{
		return m_keys.front().time;
	}

	template <detail::KeyframeValue T>
	Duration KeyframeTrack<T>::endTime() const noexcept
	{
		return m_keys.back().time;
	}

	template <detail::KeyframeValue T>
	std::span<const typename KeyframeTrack<T>::Key> KeyframeTrack<T>::keys() const& noexcept
	{
		return m_keys;
	}
}
