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
# include <utility>
# include "Common.hpp"
# include "Concepts.hpp"
# include "detail/UtilityClass.ipp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Min
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2 つの値のうち小さい方の値を返します。
	/// @tparam Scalar 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @return 2 つの値のうち小さい方の値。等しい場合は a
	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	[[nodiscard]]
	constexpr auto Min(Scalar a, Scalar b)
		noexcept(Concept::NothrowLessThanTestable<Scalar>);

	/// @brief 2 つの値のうち小さい方の値を返します。
	/// @tparam Type 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @return 2 つの値のうち小さい方の値。等しい場合は a
	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	[[nodiscard]]
	constexpr const Type& Min(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>);

	/// @brief 3 つの値のうち最小の値を返します。
	/// @tparam Scalar 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @param c 比較する値
	/// @return 3 つの値のうち最小の値。複数が等しい場合はその中で最も左の値
	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	[[nodiscard]]
	constexpr auto Min(Scalar a, Scalar b, Scalar c)
		noexcept(Concept::NothrowLessThanTestable<Scalar>);

	/// @brief 3 つの値のうち最小の値を返します。
	/// @tparam Type 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @param c 比較する値
	/// @return 3 つの値のうち最小の値。複数が等しい場合はその中で最も左の値
	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	[[nodiscard]]
	constexpr const Type& Min(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND, const Type& c SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>);

	////////////////////////////////////////////////////////////////
	//
	//	Max
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2 つの値のうち大きい方の値を返します。
	/// @tparam Scalar 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @return 2 つの値のうち大きい方の値。等しい場合は a
	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	[[nodiscard]]
	constexpr auto Max(Scalar a, Scalar b)
		noexcept(Concept::NothrowLessThanTestable<Scalar>);

	/// @brief 2 つの値のうち大きい方の値を返します。
	/// @tparam Type 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @return 2 つの値のうち大きい方の値。等しい場合は a
	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	[[nodiscard]]
	constexpr const Type& Max(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>);

	/// @brief 3 つの値のうち最大の値を返します。
	/// @tparam Scalar 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @param c 比較する値
	/// @return 3 つの値のうち最大の値。複数が等しい場合はその中で最も左の値
	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	[[nodiscard]]
	constexpr auto Max(Scalar a, Scalar b, Scalar c)
		noexcept(Concept::NothrowLessThanTestable<Scalar>);

	/// @brief 3 つの値のうち最大の値を返します。
	/// @tparam Type 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @param c 比較する値
	/// @return 3 つの値のうち最大の値。複数が等しい場合はその中で最も左の値
	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	[[nodiscard]]
	constexpr const Type& Max(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND, const Type& c SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>);

	////////////////////////////////////////////////////////////////
	//
	//	Clamp
	//
	////////////////////////////////////////////////////////////////

	/// @brief 最小値と最大値の範囲にクランプした値を返します。
	/// @tparam Scalar クランプする値の型
	/// @param v クランプする値
	/// @param min 範囲の最小値
	/// @param max 範囲の最大値
	/// @pre `min <= max` でなければなりません。
	/// @return v をクランプした値
	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	[[nodiscard]]
	constexpr auto Clamp(Scalar v, Scalar min, Scalar max)
		noexcept(Concept::NothrowLessThanTestable<Scalar>);

	/// @brief 最小値と最大値の範囲にクランプした値を返します。
	/// @tparam Type クランプする値の型
	/// @param v クランプする値
	/// @param min 範囲の最小値
	/// @param max 範囲の最大値
	/// @pre `min <= max` でなければなりません。
	/// @return v をクランプした値
	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	[[nodiscard]]
	constexpr const Type& Clamp(const Type& v SIV3D_LIFETIMEBOUND, const Type& min SIV3D_LIFETIMEBOUND, const Type& max SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>);

	////////////////////////////////////////////////////////////////
	//
	//	InRange
	//
	////////////////////////////////////////////////////////////////

	/// @brief 値が閉区間 [min, max] にあるかを返します。
	/// @tparam Scalar 比較する値の型
	/// @param v 比較する値
	/// @param min 範囲の最小値
	/// @param max 範囲の最大値
	/// @pre `min <= max` でなければなりません。
	/// @return 閉区間 [min, max] にある場合 true, それ以外の場合は false
	template <Concept::Scalar Scalar>
		requires Concept::LessEqualTestable<Scalar>
	[[nodiscard]]
	constexpr bool InRange(Scalar v, Scalar min, Scalar max)
		noexcept(Concept::NothrowLessEqualTestable<Scalar>);

	/// @brief 値が閉区間 [min, max] にあるかを返します。
	/// @tparam Type 比較する値の型
	/// @param v 比較する値
	/// @param min 範囲の最小値
	/// @param max 範囲の最大値
	/// @pre `min <= max` でなければなりません。
	/// @return 閉区間 [min, max] にある場合 true, それ以外の場合は false
	template <Concept::LessEqualTestable Type>
		requires (not Concept::Scalar<Type>)
	[[nodiscard]]
	constexpr bool InRange(const Type& v, const Type& min, const Type& max)
		noexcept(Concept::NothrowLessEqualTestable<Type>);

	////////////////////////////////////////////////////////////////
	//
	//	InOpenRange
	//
	////////////////////////////////////////////////////////////////

	/// @brief 値が開区間 (min, max) にあるかを返します。
	/// @tparam Scalar 比較する値の型
	/// @param v 比較する値
	/// @param min 範囲の最小値
	/// @param max 範囲の最大値
	/// @pre `min <= max` でなければなりません。
	/// @return 開区間 (min, max) にある場合 true, それ以外の場合は false
	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	[[nodiscard]]
	constexpr bool InOpenRange(Scalar v, Scalar min, Scalar max)
		noexcept(Concept::NothrowLessThanTestable<Scalar>);

	/// @brief 値が開区間 (min, max) にあるかを返します。
	/// @tparam Type 比較する値の型
	/// @param v 比較する値
	/// @param min 範囲の最小値
	/// @param max 範囲の最大値
	/// @pre `min <= max` でなければなりません。
	/// @return 開区間 (min, max) にある場合 true, それ以外の場合は false
	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	[[nodiscard]]
	constexpr bool InOpenRange(const Type& v, const Type& min, const Type& max)
		noexcept(Concept::NothrowLessThanTestable<Type>);

	////////////////////////////////////////////////////////////////
	//
	//	Abs
	//
	////////////////////////////////////////////////////////////////

	/// @brief 絶対値を計算する関数オブジェクトです。
	/// @remark `int` 以上の幅を持つ符号付き整数型では型の最小値を渡してはいけません。`int8`, `int16` は整数昇格により `int` 型で返ります。
	inline constexpr auto Abs = detail::Abs_impl{};

	////////////////////////////////////////////////////////////////
	//
	//	AbsDiff
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2 つの数値の差の絶対値を返します。
	/// @tparam Arithmetic 数値の型（`bool` を除く）
	/// @param a 1 つ目の値
	/// @param b 2 つ目の値
	/// @return 2 つの値の差の絶対値。整数型の場合は対応する符号なし整数型で返ります。
	template <Concept::Arithmetic Arithmetic>
		requires (not Concept::ExactlyBool<Arithmetic>)
	[[nodiscard]]
	inline constexpr auto AbsDiff(Arithmetic a, Arithmetic b) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	FromEnum
	//
	////////////////////////////////////////////////////////////////

	/// @brief 列挙型を整数型に変換する関数オブジェクトです。
	inline constexpr auto FromEnum = detail::FromEnum_impl{};

	////////////////////////////////////////////////////////////////
	//
	//	ToEnum
	//
	////////////////////////////////////////////////////////////////

	/// @brief 整数を列挙型の値に変換する関数オブジェクトです。
	/// @tparam Enum 変換先の列挙型
	/// @pre 基底型が固定されていない列挙型では、入力がその列挙型の表現可能な値の範囲内でなければなりません。
	template <Concept::Enum Enum>
	inline constexpr auto ToEnum = detail::ToEnum_impl<Enum>{};

	////////////////////////////////////////////////////////////////
	//
	//	IsOdd
	//
	////////////////////////////////////////////////////////////////

	/// @brief 数が奇数かを判定する関数オブジェクトです。
	inline constexpr auto IsOdd = detail::IsOdd_impl{};

	////////////////////////////////////////////////////////////////
	//
	//	IsEven
	//
	////////////////////////////////////////////////////////////////

	/// @brief 数が偶数かを判定する関数オブジェクトです。
	inline constexpr auto IsEven = detail::IsEven_impl{};

	////////////////////////////////////////////////////////////////
	//
	//	Identity
	//
	////////////////////////////////////////////////////////////////

	/// @brief 渡された値をそのまま返す関数オブジェクトです。
	inline constexpr auto Identity = detail::Identity_impl{};
}

# include "detail/Utility.ipp"
