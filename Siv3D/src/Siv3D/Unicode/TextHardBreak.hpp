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

namespace s3d::Unicode
{
	[[nodiscard]]
	constexpr bool IsHardBreak(const char32 ch) noexcept
	{
		return (((U'\n' <= ch) && (ch <= U'\r')) || (ch == U'\x85') || (ch == U'\u2028') || (ch == U'\u2029'));
	}
}
