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

	constexpr CurveQuality::CurveQuality(const double value) noexcept
		: m_value{ Max(value, 0.0) } {}

	////////////////////////////////////////////////////////////////
	//
	//	operator *
	//
	////////////////////////////////////////////////////////////////

	constexpr CurveQuality CurveQuality::operator *(const double s) const noexcept
	{
		return CurveQuality{ m_value * s };
	}

	////////////////////////////////////////////////////////////////
	//
	//	value
	//
	////////////////////////////////////////////////////////////////

	constexpr double CurveQuality::value() const noexcept
	{
		return m_value;
	}

	////////////////////////////////////////////////////////////////
	//
	//	toPointsPerCircle
	//
	////////////////////////////////////////////////////////////////

	constexpr PointsPerCircle CurveQuality::toPointsPerCircle(const double r) const noexcept
	{
		const double t = (m_value * Abs(r));

		if (t <= 2.0)
		{
			return PointsPerCircle{ 8u };
		}
		else if (t <= 4.0)
		{
			return PointsPerCircle{ 12u };
		}
		else if (t < 8.0)
		{
			return PointsPerCircle{ 16u };
		}
		else
		{
			const uint32 n = Min((5 + static_cast<uint32>((t - 8.0) / 8.0)), 63u);
			return PointsPerCircle{ n * 4 };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Default
	//
	////////////////////////////////////////////////////////////////

	constexpr CurveQuality CurveQuality::Default() noexcept
	{
		return CurveQuality{ DefaultQuality };
	}
}
