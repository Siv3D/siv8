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
	constexpr Transition::Transition(const Duration& inDuration, const Duration& outDuration, const double initialValue) noexcept
		: m_inDuration{ inDuration.count() }
		, m_outDuration{ outDuration.count() }
		, m_value{ Clamp(initialValue, 0.0, 1.0) } {}

	constexpr void Transition::update(const bool in, const double deltaSec)
	{
		const double duration = (in ? m_inDuration : m_outDuration);
		if (duration <= 0.0)
		{
			m_value = (in ? 1.0 : 0.0);
			return;
		}

		if (deltaSec <= 0.0)
		{
			return;
		}

		// 固定刻みの累積誤差を吸収する。微小な刻みでも 1 回分を飛ばさないようにする。
		const double step = (deltaSec / duration);
		const double tolerance = Min(1e-11, (step * 1e-6));
		if (in)
		{
			const double next = (m_value + step);
			m_value = (((1.0 - tolerance) <= next) ? 1.0 : next);
		}
		else
		{
			const double next = (m_value - step);
			m_value = ((next <= tolerance) ? 0.0 : next);
		}
	}

	constexpr void Transition::update(const bool in, const Duration deltaTime)
	{
		update(in, deltaTime.count());
	}

	constexpr double Transition::value() const noexcept
	{
		return m_value;
	}

	constexpr bool Transition::isZero() const noexcept
	{
		return (m_value == 0.0);
	}

	constexpr bool Transition::isOne() const noexcept
	{
		return (m_value == 1.0);
	}

	constexpr double Transition::easeIn(double easingFunction(double)) const
	{
		return EaseIn(easingFunction, m_value);
	}

	constexpr double Transition::easeOut(double easingFunction(double)) const
	{
		return EaseOut(easingFunction, m_value);
	}

	constexpr double Transition::easeInOut(double easingFunction(double)) const
	{
		return EaseInOut(easingFunction, m_value);
	}

	constexpr void Transition::reset(const double initialValue) noexcept
	{
		m_value = Clamp(initialValue, 0.0, 1.0);
	}
}
