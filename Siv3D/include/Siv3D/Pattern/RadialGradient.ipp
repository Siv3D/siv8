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
	constexpr RadialGradient::operator PatternParameters() const noexcept
	{
		Mat3x2 uv{ 0, 0, 0, 0, 1, 0 };

		if (radius != 0)
		{
			const double invRadius = (1.0 / radius);
			uv = { static_cast<float>(invRadius), 0.0f, 0.0f, static_cast<float>(invRadius),
				static_cast<float>(-center.x * invRadius), static_cast<float>(-center.y * invRadius) };
		}

		return{
			.primaryColor = innerColor.toFloat4(),
			.backgroundColor = outerColor.toFloat4(),
			.uvTransform = uv,
			.type = PatternType::RadialGradient,
		};
	}
}
