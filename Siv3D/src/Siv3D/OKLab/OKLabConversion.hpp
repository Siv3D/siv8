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
# include <cmath>
# include <Siv3D/Colors.hpp>

namespace s3d::detail
{
	// D65, without transfer functions or gamut mapping. https://bottosson.github.io/posts/oklab/
	[[nodiscard]]
	inline Vec3 LinearSRGBToOKLab(const ColorF& rgb) noexcept
	{
		const double l = std::cbrt(0.4122214708 * rgb.r + 0.5363325363 * rgb.g + 0.0514459929 * rgb.b);
		const double m = std::cbrt(0.2119034982 * rgb.r + 0.6806995451 * rgb.g + 0.1073969566 * rgb.b);
		const double s = std::cbrt(0.0883024619 * rgb.r + 0.2817188376 * rgb.g + 0.6299787005 * rgb.b);
		return {
			0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s,
			1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
			0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s
		};
	}

	[[nodiscard]]
	inline Vec3 OKLabToLinearSRGB(const double light, const double a, const double b) noexcept
	{
		const auto cube = [](double x) { return (x * x * x); };
		const double l = cube(light + 0.3963377774 * a + 0.2158037573 * b);
		const double m = cube(light - 0.1055613458 * a - 0.0638541728 * b);
		const double s = cube(light - 0.0894841775 * a - 1.2914855480 * b);
		return {
			4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s,
			-1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
			-0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s
		};
	}
}
