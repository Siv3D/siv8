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

	constexpr OKLab::OKLab(const double _l, const double _a, const double _b, const double _alpha) noexcept
		: l{ _l }
		, a{ _a }
		, b{ _b }
		, alpha{ _alpha } {}

	////////////////////////////////////////////////////////////////
	//
	//	withAlpha
	//
	////////////////////////////////////////////////////////////////

	constexpr OKLab OKLab::withAlpha(const double _alpha) const noexcept
	{
		return{ l, a, b, _alpha };
	}

	////////////////////////////////////////////////////////////////
	//
	//	lerp
	//
	////////////////////////////////////////////////////////////////

	constexpr OKLab OKLab::lerp(const OKLab& other, const double f) const noexcept
	{
		const double t = (1.0 - f);
		return{ (l * t + other.l * f),
				(a * t + other.a * f),
				(b * t + other.b * f),
				(alpha * t + other.alpha * f) };
	}
}
