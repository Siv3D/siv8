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
	inline Brick::operator PatternParameters() const noexcept
	{
		const double invWidth = (1.0 / size.x);
		const double invHeight = (1.0 / size.y);
		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(origin, angle, invWidth, invHeight),
			.param0 = static_cast<float>(thickness * invWidth),
			.param1 = static_cast<float>(thickness * invHeight),
			.type = PatternType::Brick,
			.extraParams = { detail::PackPatternSeed(seed), static_cast<float>(rowOffset), static_cast<float>(variation) },
		};
	}
}
