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
# include "../Error.hpp"
# include "../Utility.hpp"

namespace s3d
{
	template <class T>
	constexpr ParticleCurve<T>::ParticleCurve(const T value) noexcept
		: m_keys{ Key{ 0.0, value } }
		, m_count{ 1 } {}

	template <class T>
	constexpr ParticleCurve<T>::ParticleCurve(const Color value) noexcept requires std::same_as<T, ColorF>
		: ParticleCurve{ ColorF{ value } } {}

	template <class T>
	constexpr ParticleCurve<T>::ParticleCurve(const T from, const T to, const EasingFunction easing)
		: m_keys{ Key{ 0.0, from }, Key{ 1.0, to } }
		, m_count{ 2 }
		, m_easing{ easing }
	{
		if (not easing)
		{
			throw Error{ "ParticleCurve requires a non-null easing function." };
		}
	}

	template <class T>
	constexpr ParticleCurve<T>::ParticleCurve(const std::initializer_list<Key> keys)
		: m_count{ keys.size() }
	{
		if ((m_count == 0) || (m_keys.size() < m_count))
		{
			throw Error{ "ParticleCurve requires 1 to 4 keys." };
		}

		for (size_t i = 0; i < m_count; ++i)
		{
			const Key& key = keys.begin()[i];

			if (not ((0.0 <= key.time) && (key.time <= 1.0)
				&& ((i == 0) || (m_keys[i - 1].time < key.time))))
			{
				throw Error{ "ParticleCurve key times must be strictly increasing in [0, 1]." };
			}

			m_keys[i] = key;
		}
	}

	template <class T>
	constexpr T ParticleCurve<T>::operator ()(const double progress) const
	{
		if (m_count == 1)
		{
			return m_keys[0].value;
		}

		if (m_easing)
		{
			const double t = Clamp(progress, 0.0, 1.0);
			return Math::Lerp(m_keys[0].value, m_keys[1].value, ((m_easing == EaseInLinear) ? t : m_easing(t)));
		}

		if (progress <= m_keys[0].time)
		{
			return m_keys[0].value;
		}

		for (size_t i = 1; i < m_count; ++i)
		{
			const Key& right = m_keys[i];

			if (progress < right.time)
			{
				const Key& left = m_keys[i - 1];
				const double t = ((progress - left.time) / (right.time - left.time));
				return Math::Lerp(left.value, right.value, t);
			}
		}

		return m_keys[m_count - 1].value;
	}
}
