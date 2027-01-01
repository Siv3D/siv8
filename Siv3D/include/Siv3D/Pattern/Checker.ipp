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
	inline Checker::operator PatternParameters() const noexcept
	{
		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(origin, angle, (1.0 / scale), offset),
			.param0 = static_cast<float>(verticalIntensity),
			.param1 = static_cast<float>(horizontalIntensity),
			.type = PatternType::Checker
		};
	}
}
