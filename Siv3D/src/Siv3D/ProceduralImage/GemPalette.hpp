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
# include <array>
# include <Siv3D/Colors.hpp>
# include <Siv3D/Math.hpp>

namespace s3d::ProceduralImage::inline v1::detail
{
	// Display-space stops from the outline through the body color to the brightest reflection.
	struct GemPalette
	{
		std::array<Vec3, 7> colors;

		explicit GemPalette(const ColorF& color) noexcept;

		[[nodiscard]]
		Vec3 operator ()(const double tone) const noexcept
		{
			const double t = (6 * Math::Saturate(tone));
			const int32 i = Min(5, static_cast<int32>(t));
			return colors[i].lerp(colors[i + 1], (t - i));
		}
	};
}
