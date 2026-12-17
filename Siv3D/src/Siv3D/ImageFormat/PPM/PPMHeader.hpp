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
# include <Siv3D/Types.hpp>
# include <span>

namespace s3d::detail
{
	[[nodiscard]]
	constexpr bool IsPPMWhitespace(const uint8 ch) noexcept
	{
		return ((ch == ' ') || (('\t' <= ch) && (ch <= '\r')));
	}

	[[nodiscard]]
	constexpr bool IsPPMHeader(const std::span<const uint8> bytes) noexcept
	{
		return ((3 <= bytes.size()) && (bytes[0] == 'P')
			&& ('1' <= bytes[1]) && (bytes[1] <= '6')
			&& (IsPPMWhitespace(bytes[2]) || (bytes[2] == '#')));
	}
}
