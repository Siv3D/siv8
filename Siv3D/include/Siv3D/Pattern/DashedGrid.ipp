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
	inline DashedGrid::operator PatternParameters() const noexcept
	{
		const double invPitch = (1.0 / pitch);
		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(origin, angle, invPitch),
			.param0 = static_cast<float>(thickness * invPitch),
			.param1 = static_cast<float>(dashRatio),
			.type = PatternType::DashedGrid,
			.extraParams = { static_cast<float>(dashesPerCell), 0.0f, 0.0f, 0.0f },
		};
	}
}
