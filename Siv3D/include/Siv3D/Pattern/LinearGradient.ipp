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
	constexpr LinearGradient::operator PatternParameters() const noexcept
	{
		const Vec2 axis = (end - start);
		const double lengthSq = axis.lengthSq();
		Mat3x2 uv{ 0, 0, 0, 0, 1, 0 };

		if (lengthSq != 0)
		{
			const Vec2 k = (axis / lengthSq);
			uv = { static_cast<float>(k.x), 0.0f, static_cast<float>(k.y), 0.0f,
				static_cast<float>(-start.dot(k)), 0.0f };
		}

		return{
			.primaryColor = startColor.toFloat4(),
			.backgroundColor = endColor.toFloat4(),
			.uvTransform = uv,
			.type = PatternType::LinearGradient,
		};
	}
}
