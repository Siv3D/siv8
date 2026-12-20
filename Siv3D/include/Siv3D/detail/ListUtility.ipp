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
	////////////////////////////////////////////////////////////////
	//
	//	Min
	//
	////////////////////////////////////////////////////////////////

	template <Concept::LessThanTestable Type>
		requires std::is_copy_constructible_v<Type>
	constexpr Type Min(std::initializer_list<Type> values)
		noexcept(Concept::NothrowLessThanTestable<Type> && std::is_nothrow_copy_constructible_v<Type>)
	{
		SIV3D_ASSERT(values.size() != 0);

		return Type(*std::min_element(values.begin(), values.end(), detail::LessThan<Type>));
	}

	////////////////////////////////////////////////////////////////
	//
	//	Max
	//
	////////////////////////////////////////////////////////////////

	template <Concept::LessThanTestable Type>
		requires std::is_copy_constructible_v<Type>
	constexpr Type Max(std::initializer_list<Type> values)
		noexcept(Concept::NothrowLessThanTestable<Type> && std::is_nothrow_copy_constructible_v<Type>)
	{
		SIV3D_ASSERT(values.size() != 0);

		return Type(*std::max_element(values.begin(), values.end(), detail::LessThan<Type>));
	}

	////////////////////////////////////////////////////////////////
	//
	//	MinMax
	//
	////////////////////////////////////////////////////////////////

	template <Concept::LessThanTestable Type>
		requires std::is_copy_constructible_v<Type>
	constexpr std::ranges::minmax_result<Type> MinMax(std::initializer_list<Type> values)
		noexcept(Concept::NothrowLessThanTestable<Type> && std::is_nothrow_copy_constructible_v<Type>)
	{
		SIV3D_ASSERT(values.size() != 0);

		const auto [min, max] = std::minmax_element(values.begin(), values.end(), detail::LessThan<Type>);
		return{ Type(*min), Type(*max) };
	}
}
