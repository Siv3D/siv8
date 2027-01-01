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
	inline Spiral::operator PatternParameters() const noexcept
	{
		const double turns = (armCount / Math::TwoPi);
		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(center, angle, (1.0 / pitch)),
			.param0 = static_cast<float>(bandRatio),
			.param1 = static_cast<float>(clockwise ? turns : -turns),
			.type = PatternType::Spiral,
		};
	}
}
