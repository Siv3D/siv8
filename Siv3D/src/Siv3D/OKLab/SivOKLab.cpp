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

# include <cmath>
# include <Siv3D/Math.hpp>
# include "OKLabConversion.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	distanceFrom
	//
	////////////////////////////////////////////////////////////////

	double OKLab::distanceFrom(const OKLab& other) const noexcept
	{
		return Vec3{ l, a, b }.distanceFrom({ other.l, other.a, other.b });
	}

	////////////////////////////////////////////////////////////////
	//
	//	toColorF, toColor
	//
	////////////////////////////////////////////////////////////////

	ColorF OKLab::toColorF() const noexcept
	{
		return ColorF{ Math::Saturate(toLinearSRGB().rgba()) }.linearToSRGB();
	}

	Color OKLab::toColor() const noexcept
	{
		return toColorF().toColor();
	}

	////////////////////////////////////////////////////////////////
	//
	//	toLinearSRGB
	//
	////////////////////////////////////////////////////////////////

	ColorF OKLab::toLinearSRGB() const noexcept
	{
		if ((a == 0.0) && (b == 0.0))
		{
			return ColorF{ (l * l * l), alpha };
		}

		return ColorF{ detail::OKLabToLinearSRGB(l, a, b), alpha };
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromLinearSRGB
	//
	////////////////////////////////////////////////////////////////

	OKLab OKLab::FromLinearSRGB(const ColorF& color) noexcept
	{
		// Keep neutral colors on the lightness axis despite rounded matrix coefficients.
		if ((color.r == color.g) && (color.g == color.b))
		{
			return{ std::cbrt(color.r), 0.0, 0.0, color.a };
		}

		const Vec3 lab = detail::LinearSRGBToOKLab(color);
		return{ lab.x, lab.y, lab.z, color.a };
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromLCH
	//
	////////////////////////////////////////////////////////////////

	OKLab OKLab::FromLCH(const double l, const double c, const double h, const double alpha) noexcept
	{
		const double angle = Math::ToRadians(std::remainder(h, 360.0));
		return{ l, (c * std::cos(angle)), (c * std::sin(angle)), alpha };
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const OKLab& value)
	{
		Formatter(formatData, Vec4{ value.l, value.a, value.b, value.alpha });
	}
}
