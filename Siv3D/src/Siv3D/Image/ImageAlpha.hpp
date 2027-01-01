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
# include <Siv3D/Color.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d::detail::ImageAlpha
{
	// Round up to preserve exact half-integers. Alpha zero maps to black.
	[[nodiscard]]
	constexpr std::array<uint32, 256> MakeReciprocalTable(const uint32 numerator) noexcept
	{
		std::array<uint32, 256> table{};
		for (uint32 a = 1; a < table.size(); ++a)
		{
			table[a] = ((numerator + (a - 1)) / a);
		}
		return table;
	}

	inline constexpr auto UnpremultiplyTable = MakeReciprocalTable(255u << 16);

	[[nodiscard]]
	inline Color Unpremultiply(const Color c) noexcept
	{
		const uint32 invQ16 = UnpremultiplyTable[c.a];
		const auto convert = [invQ16](const uint8 v)
		{
			return Min(((v * invQ16 + 0x8000u) >> 16), 255u);
		};
		return Color{ convert(c.r), convert(c.g), convert(c.b), c.a };
	}
}
