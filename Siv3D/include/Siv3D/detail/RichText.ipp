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

namespace s3d
{
	constexpr TextSpanSize::TextSpanSize(const Concept::Number auto pixels) noexcept
		: value{ static_cast<double>(pixels) } {}

	constexpr TextSpanSize TextSpanSize::Em(const double scale) noexcept
	{
		TextSpanSize result{ scale };
		result.relative = true;
		return result;
	}

	constexpr double TextSpanSize::resolve(const double bodySize) const noexcept
	{
		return (relative ? (value * bodySize) : value);
	}

	inline namespace Literals
	{
		inline namespace TextSpanSizeLiterals
		{
			constexpr TextSpanSize operator ""_em(const unsigned long long scale) noexcept
			{
				return TextSpanSize::Em(static_cast<double>(scale));
			}

			constexpr TextSpanSize operator ""_em(const long double scale) noexcept
			{
				return TextSpanSize::Em(static_cast<double>(scale));
			}
		}
	}
}
