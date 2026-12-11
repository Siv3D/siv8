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
# include <type_traits>
# include <utility>
# include "Common.hpp"
# include "Concepts.hpp"

namespace s3d
{
	namespace detail
	{
		template <class ExplicitType, class TypeA>
		using MinMaxTargetType = std::conditional_t<std::is_void_v<ExplicitType>, std::remove_cvref_t<TypeA>, std::remove_cv_t<ExplicitType>>;

		template <class Target, class Arg>
		concept MinMaxBindsLvalueDirectly = (std::is_lvalue_reference_v<Arg>
			&& std::convertible_to<std::add_pointer_t<std::remove_reference_t<Arg>>, const Target*>);

		template <class ExplicitType, class TypeA, class TypeB>
		concept MinMaxTypesMatch =
			(std::is_void_v<ExplicitType> && std::same_as<std::remove_cvref_t<TypeA>, std::remove_cvref_t<TypeB>>)
			|| ((not std::is_void_v<ExplicitType>) && (not std::is_reference_v<ExplicitType>)
				&& std::convertible_to<TypeA, const MinMaxTargetType<ExplicitType, TypeA>&>
				&& std::convertible_to<TypeB, const MinMaxTargetType<ExplicitType, TypeA>&>);

		template <class ExplicitType, class TypeA, class TypeB>
		concept MinMaxRvalueCandidate =
			MinMaxTypesMatch<ExplicitType, TypeA, TypeB>
			&& (not (MinMaxBindsLvalueDirectly<MinMaxTargetType<ExplicitType, TypeA>, TypeA>
				&& MinMaxBindsLvalueDirectly<MinMaxTargetType<ExplicitType, TypeA>, TypeB>))
			&& (not Concept::Scalar<MinMaxTargetType<ExplicitType, TypeA>>)
			&& Concept::LessThanComparable<MinMaxTargetType<ExplicitType, TypeA>>;

		template <class ValueType, class Arg>
		concept MinMaxElementConstructible = (std::is_constructible_v<ValueType, Arg>
			|| (std::same_as<std::remove_cvref_t<Arg>, ValueType> && std::is_copy_constructible_v<ValueType>));

		template <class ValueType, class TypeA, class TypeB>
		concept MinMaxCanBuildValuePair =
			MinMaxElementConstructible<ValueType, TypeA>
			&& MinMaxElementConstructible<ValueType, TypeB>
			&& (std::same_as<std::remove_cvref_t<TypeA>, ValueType> || MinMaxElementConstructible<ValueType, ValueType>)
			&& (std::same_as<std::remove_cvref_t<TypeB>, ValueType> || MinMaxElementConstructible<ValueType, ValueType>);

		template <class ValueType, class Arg>
		inline constexpr bool IsNothrowMinMaxElementConstructible_v = std::conditional_t<
			std::is_constructible_v<ValueType, Arg>,
			std::is_nothrow_constructible<ValueType, Arg>,
			std::is_nothrow_copy_constructible<ValueType>>::value;

		template <class ValueType, class TypeA, class TypeB>
		inline constexpr bool IsNothrowMinMaxValuePair_v =
			IsNothrowMinMaxElementConstructible_v<ValueType, TypeA>
			&& IsNothrowMinMaxElementConstructible_v<ValueType, TypeB>
			&& (std::same_as<std::remove_cvref_t<TypeA>, ValueType> || IsNothrowMinMaxElementConstructible_v<ValueType, ValueType>)
			&& (std::same_as<std::remove_cvref_t<TypeB>, ValueType> || IsNothrowMinMaxElementConstructible_v<ValueType, ValueType>);
	}

	////////////////////////////////////////////////////////////////
	//
	//	MinMax
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2 つの値のうち最小の値と最大の値のペアを返します。
	/// @tparam Scalar 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @return `{ 最小値, 最大値 }` のペア。等しい場合は `{ a, b }`
	template <Concept::Scalar Scalar>
		requires Concept::LessThanComparable<Scalar>
	[[nodiscard]]
	constexpr std::pair<Scalar, Scalar> MinMax(Scalar a, Scalar b) noexcept;

	/// @brief 2 つの左辺値のうち最小の値と最大の値への参照ペアを返します。
	/// @tparam Type 比較する値の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @return `{ 最小値への参照, 最大値への参照 }` のペア。等しい場合は `{ a, b }`
	template <class Type>
		requires ((not Concept::Scalar<Type>) && Concept::LessThanComparable<Type>)
	[[nodiscard]]
	constexpr std::pair<const Type&, const Type&> MinMax(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND)
		noexcept(noexcept(b < a));

	/// @brief 右辺値または一時オブジェクトを含む 2 つの値のうち最小の値と最大の値のペアを値で返します。
	/// @tparam Type 明示的に指定する場合の要素型（省略時は引数から推論）
	/// @tparam TypeA 1 つ目の引数の型
	/// @tparam TypeB 2 つ目の引数の型
	/// @param a 比較する値
	/// @param b 比較する値
	/// @return `{ 最小値, 最大値 }` の値ペア。等しい場合は `{ a, b }` の順で構築されます
	template <class Type = void, class TypeA, class TypeB>
		requires (detail::MinMaxRvalueCandidate<Type, TypeA, TypeB>
			&& detail::MinMaxCanBuildValuePair<detail::MinMaxTargetType<Type, TypeA>, TypeA, TypeB>)
	[[nodiscard]]
	constexpr std::pair<detail::MinMaxTargetType<Type, TypeA>, detail::MinMaxTargetType<Type, TypeA>> MinMax(TypeA&& a, TypeB&& b)
		noexcept(noexcept(std::declval<const detail::MinMaxTargetType<Type, TypeA>&>() < std::declval<const detail::MinMaxTargetType<Type, TypeA>&>())
			&& detail::IsNothrowMinMaxValuePair_v<detail::MinMaxTargetType<Type, TypeA>, TypeA, TypeB>);

	/// @brief 値ペアを構築できない型における右辺値混在呼び出しからのダングリング参照を防止します。
	template <class Type = void, class TypeA, class TypeB>
		requires (detail::MinMaxRvalueCandidate<Type, TypeA, TypeB>
			&& (not detail::MinMaxCanBuildValuePair<detail::MinMaxTargetType<Type, TypeA>, TypeA, TypeB>))
	constexpr void MinMax(TypeA&& a, TypeB&& b) = delete;
}

# include "detail/MinMax.ipp"
