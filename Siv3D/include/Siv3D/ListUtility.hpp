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
# include <cassert>
# include <initializer_list>
# include <memory>
# include <type_traits>
# include <utility>
# include "Common.hpp"
# include "Concepts.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Min
	//
	////////////////////////////////////////////////////////////////

	/// @brief 渡された初期化リストの中で最小の値を返します。
	/// @tparam Type 比較する値の型
	/// @param values 比較する値の初期化リスト
	/// @pre `values` は空であってはなりません。
	/// @return 初期化リストの中で最小の値。複数が等しい場合はその中で最も左の値
	template <class Type>
		requires (Concept::LessThanComparable<Type> && std::is_copy_constructible_v<Type>)
	[[nodiscard]]
	constexpr Type Min(std::initializer_list<Type> values)
		noexcept(noexcept(*values.begin() < *values.begin()) && std::is_nothrow_copy_constructible_v<Type>);

	////////////////////////////////////////////////////////////////
	//
	//	Max
	//
	////////////////////////////////////////////////////////////////

	/// @brief 渡された初期化リストの中で最大の値を返します。
	/// @tparam Type 比較する値の型
	/// @param values 比較する値の初期化リスト
	/// @pre `values` は空であってはなりません。
	/// @return 初期化リストの中で最大の値。複数が等しい場合はその中で最も左の値
	template <class Type>
		requires (Concept::LessThanComparable<Type> && std::is_copy_constructible_v<Type>)
	[[nodiscard]]
	constexpr Type Max(std::initializer_list<Type> values)
		noexcept(noexcept(*values.begin() < *values.begin()) && std::is_nothrow_copy_constructible_v<Type>);

	////////////////////////////////////////////////////////////////
	//
	//	MinMax
	//
	////////////////////////////////////////////////////////////////

	/// @brief 渡された初期化リストの中で最小の値と最大の値のペアを返します。
	/// @tparam Type 比較する値の型
	/// @param values 比較する値の初期化リスト
	/// @pre `values` は空であってはなりません。
	/// @return `{ 最小値, 最大値 }` のペア。最小値が複数ある場合は最も左の値、最大値が複数ある場合は最も右の値
	template <class Type>
		requires (Concept::LessThanComparable<Type> && std::is_copy_constructible_v<Type>)
	[[nodiscard]]
	constexpr std::pair<Type, Type> MinMax(std::initializer_list<Type> values)
		noexcept(noexcept(*values.begin() < *values.begin()) && std::is_nothrow_copy_constructible_v<Type>);
}

# include "detail/ListUtility.ipp"
