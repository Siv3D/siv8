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
	inline PixelTile::operator PatternParameters() const noexcept
	{
		// Store each pair of rows as an exactly representable 16-bit number.
		const auto pack = [this](const size_t i)
		{
			return static_cast<float>(rows[i] | (rows[i + 1] << 8));
		};

		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(origin, angle, (1.0 / pixelSize)),
			.param0 = (static_cast<float>(std::popcount(std::bit_cast<uint64>(rows))) / 64.0f),
			.type = PatternType::PixelTile,
			.extraParams = { pack(0), pack(2), pack(4), pack(6) },
		};
	}
}
