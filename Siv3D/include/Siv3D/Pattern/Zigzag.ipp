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

namespace s3d::Pattern
{
	inline Zigzag::operator PatternParameters() const noexcept
	{
		const double invPitch = (1.0 / pitch);
		const double invWavelength = (1.0 / wavelength);
		const double slope = (4.0 * amplitude * invWavelength);
		const double width = Min((thickness * std::sqrt(1.0 + slope * slope) * invPitch), 1.0);

		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(origin, angle, invWavelength, invPitch),
			.param0 = static_cast<float>(width),
			.param1 = static_cast<float>(amplitude * invPitch),
			.type = PatternType::Zigzag,
		};
	}
}
