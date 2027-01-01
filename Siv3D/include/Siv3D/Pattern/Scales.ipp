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
	inline Scales::operator PatternParameters() const noexcept
	{
		// Approximate the mean coverage by the area fraction of all rings in a full disk.
		const double mean = (ringRatio * (1.0 + (1.0 - ringRatio) / ringCount));
		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(origin, angle, (1.0 / radius)),
			.param0 = static_cast<float>(ringCount),
			.param1 = static_cast<float>(ringRatio),
			.type = PatternType::Scales,
			.extraParams = { static_cast<float>(mean), 0.0f, 0.0f, 0.0f },
		};
	}
}
