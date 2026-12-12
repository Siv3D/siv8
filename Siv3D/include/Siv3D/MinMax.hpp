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
# include <memory>
# include <type_traits>
# include <utility>
# include "Common.hpp"
# include "Concepts.hpp"

namespace s3d
{
	namespace detail
	{
		template <class Type, class Arg>
		using MinMaxTargetType = std::conditional_t<std::is_void_v<Type>, std::remove_cvref_t<Arg>, std::remove_cv_t<Type>>;

		template <class Type, class TypeA, class TypeB>
		concept MinMaxObjectArguments = (not Concept::Scalar<MinMaxTargetType<Type, TypeA>>)
			&& Concept::LessThanTestable<MinMaxTargetType<Type, TypeA>>
			&& (not std::is_reference_v<Type>)
			&& ((std::is_void_v<Type> && std::same_as<std::remove_cvref_t<TypeA>, std::remove_cvref_t<TypeB>>)
				|| ((not std::is_void_v<Type>) && std::convertible_to<TypeA, const Type&> && std::convertible_to<TypeB, const Type&>));

		template <class Value, class Arg>
		concept MinMaxBindsDirectly = std::convertible_to<std::add_pointer_t<std::remove_reference_t<Arg>>, const Value*>;

		template <class Type, class TypeA, class TypeB>
		concept MinMaxReferenceArguments = MinMaxObjectArguments<Type, TypeA, TypeB>
			&& std::is_lvalue_reference_v<TypeA> && std::is_lvalue_reference_v<TypeB>
			&& MinMaxBindsDirectly<MinMaxTargetType<Type, TypeA>, TypeA>
			&& MinMaxBindsDirectly<MinMaxTargetType<Type, TypeA>, TypeB>;

		// Keep direct arguments in place and materialize each conversion once before comparing.
		template <class Value, class Arg>
		using MinMaxInput = std::conditional_t<MinMaxBindsDirectly<Value, Arg>,
			decltype(std::forward_like<Arg>(std::declval<Value&>())), Value>;

		// A type with a deleted move constructor can still be copied from its const lvalue.
		template <class Value, class Arg>
		using MinMaxElementArg = std::conditional_t<std::is_constructible_v<Value, MinMaxInput<Value, Arg>&&>,
			MinMaxInput<Value, Arg>&&, const Value&>;

		template <class Value, class Arg>
		concept MinMaxCanOwn = (std::is_constructible_v<MinMaxInput<Value, Arg>, Arg&&>
			&& std::is_constructible_v<Value, MinMaxElementArg<Value, Arg>>);

		template <class Type, class TypeA, class TypeB>
		concept MinMaxValueArguments = MinMaxObjectArguments<Type, TypeA, TypeB>
			&& (not MinMaxReferenceArguments<Type, TypeA, TypeB>)
			&& MinMaxCanOwn<MinMaxTargetType<Type, TypeA>, TypeA>
			&& MinMaxCanOwn<MinMaxTargetType<Type, TypeA>, TypeB>;

		template <class Value, class Arg>
		inline constexpr bool IsNothrowMinMaxElement_v = (std::is_nothrow_constructible_v<MinMaxInput<Value, Arg>, Arg&&>
			&& std::is_nothrow_constructible_v<Value, MinMaxElementArg<Value, Arg>>);

		template <class Type, class TypeA, class TypeB>
		inline constexpr bool IsNothrowMinMaxValue_v =
			Concept::NothrowLessThanTestable<MinMaxTargetType<Type, TypeA>>
			&& IsNothrowMinMaxElement_v<MinMaxTargetType<Type, TypeA>, TypeA>
			&& IsNothrowMinMaxElement_v<MinMaxTargetType<Type, TypeA>, TypeB>;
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
		requires Concept::LessThanTestable<Scalar>
	[[nodiscard]]
	constexpr std::pair<Scalar, Scalar> MinMax(Scalar a, Scalar b) noexcept(Concept::NothrowLessThanTestable<Scalar>);

	// The empty pack keeps TypeA and TypeB deduced, so explicitly supplied const references cannot bind temporaries.
	/// @brief 両方の左辺値を要素型への参照として直接受け取れる場合、最小値と最大値への参照ペアを返します。
	/// @tparam Type 明示的に指定する場合の要素型（省略時は引数から推論）
	/// @param a 比較する値
	/// @param b 比較する値
	/// @return `{ 最小値への参照, 最大値への参照 }` のペア。等しい場合は `{ a, b }`
	template <class Type = void, class... ExplicitArgs, class TypeA, class TypeB>
		requires ((sizeof...(ExplicitArgs) == 0) && detail::MinMaxReferenceArguments<Type, TypeA, TypeB>)
	[[nodiscard]]
	constexpr auto MinMax(TypeA&& a SIV3D_LIFETIMEBOUND, TypeB&& b SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<detail::MinMaxTargetType<Type, TypeA>>);

	/// @brief 右辺値や型変換を含む 2 つの引数から、最小値と最大値を所有するペアを返します。
	/// @tparam Type 明示的に指定する場合の要素型（省略時は引数から推論）
	/// @param a 比較する値
	/// @param b 比較する値
	/// @pre 両方の引数が右辺値の場合、それぞれ異なるオブジェクトを渡してください。
	/// @return `{ 最小値, 最大値 }` のペア。等しい場合は `{ a, b }` の順で構築されます
	/// @remark 空の文字列と比較する例は `MinMax(s, String{})` または `MinMax<String>(s, {})` です。
	template <class Type = void, class TypeA = Type, class TypeB = Type>
		requires detail::MinMaxValueArguments<Type, TypeA, TypeB>
	[[nodiscard]]
	constexpr auto MinMax(TypeA&& a, TypeB&& b)
		noexcept(detail::IsNothrowMinMaxValue_v<Type, TypeA, TypeB>);
}

# include "detail/MinMax.ipp"
