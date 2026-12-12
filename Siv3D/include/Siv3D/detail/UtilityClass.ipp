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

namespace s3d::detail
{
	template <Concept::LessEqualTestable Type>
	[[nodiscard]]
	constexpr bool LessEqual(const Type& a, const Type& b) noexcept(Concept::NothrowLessEqualTestable<Type>)
	{
		return static_cast<bool>(a <= b);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Abs
	//
	////////////////////////////////////////////////////////////////

	struct Abs_impl
	{
		/// @brief 絶対値を返します。
		/// @param x 数値
		/// @return x の絶対値
		/// @pre `int` 以上の幅を持つ符号付き整数型では、型の最小値（`std::numeric_limits<T>::min()`）を渡してはいけません。
		/// @remark `int8` および `int16` は整数昇格により `int` 型で返ります。
		[[nodiscard]]
		static constexpr auto operator ()(const Concept::Signed auto x) noexcept
		{
			return ((x < 0) ? -x : x);
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	FromEnum
	//
	////////////////////////////////////////////////////////////////

	struct FromEnum_impl
	{
		[[nodiscard]]
		static constexpr auto operator ()(const Concept::Enum auto x) noexcept
		{
			return static_cast<std::underlying_type_t<decltype(x)>>(x);
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	ToEnum
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Enum Enum>
	struct ToEnum_impl
	{
		[[nodiscard]]
		SIV3D_MSVC_INTRINSIC
		static constexpr auto operator ()(const std::underlying_type_t<Enum> x) noexcept
		{
			return static_cast<Enum>(x);
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	IsOdd
	//
	////////////////////////////////////////////////////////////////

	struct IsOdd_impl
	{
		/// @brief 数が奇数であるかを返します。
		/// @param x 数
		/// @return 数が奇数の場合 true, それ以外の場合は false
		[[nodiscard]]
		static constexpr bool operator()(const Concept::Integral auto x) noexcept
		{
			return ((x % 2) != 0);
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	IsEven
	//
	////////////////////////////////////////////////////////////////

	struct IsEven_impl
	{
		/// @brief 数が偶数であるかを返します。
		/// @param x 数
		/// @return 数が偶数の場合 true, それ以外の場合は false
		[[nodiscard]]
		static constexpr bool operator()(const Concept::Integral auto x) noexcept
		{
			return ((x % 2) == 0);
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	Identity
	//
	////////////////////////////////////////////////////////////////

	struct Identity_impl
	{
		using is_transparent = void;

		template <class Type>
		[[nodiscard]]
		SIV3D_MSVC_INTRINSIC
		static constexpr Type&& operator()(Type&& x) noexcept
		{
			return std::forward<Type>(x);
		}
	};
}
