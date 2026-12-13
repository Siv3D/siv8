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
# include "../Formatter.hpp"

namespace s3d
{
	constexpr Hertz::Hertz(const Concept::Number auto frequency) noexcept
		: m_count{ static_cast<double>(frequency) } {}

	constexpr double Hertz::count() const noexcept
	{
		return m_count;
	}

	constexpr Duration Hertz::period() const
	{
		if (m_count <= 0.0)
		{
			throw Error{ "Hertz::period() requires a positive frequency." };
		}

		return Duration{ 1.0 / m_count };
	}

	constexpr Hertz Hertz::FromPeriod(const Duration period)
	{
		if (period.count() <= 0.0)
		{
			throw Error{ "Hertz::FromPeriod() requires a positive period." };
		}

		return Hertz{ 1.0 / period.count() };
	}

	inline void Formatter(FormatData& formatData, const Hertz frequency)
	{
		Formatter(formatData, frequency.count());
		formatData.string.append(U" Hz");
	}

	inline namespace Literals
	{
		inline namespace HertzLiterals
		{
			constexpr Hertz operator ""_Hz(const unsigned long long frequency) noexcept
			{
				return Hertz{ frequency };
			}

			constexpr Hertz operator ""_Hz(const long double frequency) noexcept
			{
				return Hertz{ frequency };
			}
		}
	}
}
