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
	inline Wave::operator PatternParameters() const noexcept
	{
		const double invPitch = (1.0 / pitch);
		const double invWavelength = (1.0 / wavelength);

		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(origin, angle, invWavelength, invPitch),
			.param0 = static_cast<float>(thickness * invPitch),
			.param1 = static_cast<float>(amplitude * invPitch),
			.type = PatternType::Wave,
			.extraParams = { static_cast<float>(Math::TwoPi * amplitude * invWavelength), 0.0f, 0.0f, 0.0f },
		};
	}
}
