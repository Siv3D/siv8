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
	inline Motif::operator PatternParameters() const noexcept
	{
		// Approximate areas of the unit-radius motifs, used for the mean under minification.
		const auto area = [](const Shape motif)
		{
			switch (motif)
			{
			case Shape::Plus:    return 1.872;
			case Shape::Diamond: return 2.0;
			case Shape::Star:    return 1.323;
			case Shape::Sparkle: return 0.849;
			case Shape::Heart:   return 2.244;
			default:             return 2.555; // Flower
			}
		};
		const double invPitch = (1.0 / pitch);
		const double radius = (0.5 * size * invPitch);
		const double mean = (area(shape) * radius * radius);

		return{
			.primaryColor = primary.toFloat4(),
			.backgroundColor = background.toFloat4(),
			.uvTransform = detail::MakePatternUVTransform(origin, angle, invPitch).translated(0.5f, 0.5f),
			.param0 = static_cast<float>(radius),
			.param1 = static_cast<float>(shape),
			.type = PatternType::Motif,
			.extraParams = { static_cast<float>(std::cos(motifAngle)), static_cast<float>(std::sin(motifAngle)),
				static_cast<float>(rowOffset), static_cast<float>(mean) },
		};
	}
}
