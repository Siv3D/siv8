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
	namespace detail
	{
		template <class ValueType, class Arg>
		[[nodiscard]]
		constexpr decltype(auto) ForwardMinMaxElement(Arg&& arg) noexcept
		{
			if constexpr (std::is_constructible_v<ValueType, Arg>)
			{
				return std::forward<Arg>(arg);
			}
			else
			{
				return std::as_const(arg);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	MinMax
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires Concept::LessThanComparable<Scalar>
	constexpr std::pair<Scalar, Scalar> MinMax(const Scalar a, const Scalar b) noexcept
	{
		return ((b < a) ? std::pair<Scalar, Scalar>{ b, a } : std::pair<Scalar, Scalar>{ a, b });
	}

	template <class Type>
		requires ((not Concept::Scalar<Type>) && Concept::LessThanComparable<Type>)
	constexpr std::pair<const Type&, const Type&> MinMax(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND)
		noexcept(noexcept(b < a))
	{
		return ((b < a) ? std::pair<const Type&, const Type&>{ b, a } : std::pair<const Type&, const Type&>{ a, b });
	}

	template <class Type, class TypeA, class TypeB>
		requires (detail::MinMaxRvalueCandidate<Type, TypeA, TypeB>
			&& detail::MinMaxCanBuildValuePair<detail::MinMaxTargetType<Type, TypeA>, TypeA, TypeB>)
	constexpr std::pair<detail::MinMaxTargetType<Type, TypeA>, detail::MinMaxTargetType<Type, TypeA>> MinMax(TypeA&& a, TypeB&& b)
		noexcept(noexcept(std::declval<const detail::MinMaxTargetType<Type, TypeA>&>() < std::declval<const detail::MinMaxTargetType<Type, TypeA>&>())
			&& detail::IsNothrowMinMaxValuePair_v<detail::MinMaxTargetType<Type, TypeA>, TypeA, TypeB>)
	{
		using ValueType = detail::MinMaxTargetType<Type, TypeA>;

		if constexpr (not std::same_as<std::remove_cvref_t<TypeA>, ValueType>)
		{
			ValueType va(detail::ForwardMinMaxElement<ValueType>(std::forward<TypeA>(a)));
			return MinMax<Type>(std::move(va), std::forward<TypeB>(b));
		}
		else if constexpr (not std::same_as<std::remove_cvref_t<TypeB>, ValueType>)
		{
			ValueType vb(detail::ForwardMinMaxElement<ValueType>(std::forward<TypeB>(b)));
			return MinMax<Type>(std::forward<TypeA>(a), std::move(vb));
		}
		else if constexpr (std::is_lvalue_reference_v<TypeA> && (not std::is_lvalue_reference_v<TypeB>))
		{
			ValueType aCopy(a);

			if (std::as_const(b) < std::as_const(aCopy))
			{
				return std::pair<ValueType, ValueType>{ detail::ForwardMinMaxElement<ValueType>(std::forward<TypeB>(b)), detail::ForwardMinMaxElement<ValueType>(std::move(aCopy)) };
			}
			else
			{
				return std::pair<ValueType, ValueType>{ detail::ForwardMinMaxElement<ValueType>(std::move(aCopy)), detail::ForwardMinMaxElement<ValueType>(std::forward<TypeB>(b)) };
			}
		}
		else if constexpr ((not std::is_lvalue_reference_v<TypeA>) && std::is_lvalue_reference_v<TypeB>)
		{
			ValueType bCopy(b);

			if (std::as_const(bCopy) < std::as_const(a))
			{
				return std::pair<ValueType, ValueType>{ detail::ForwardMinMaxElement<ValueType>(std::move(bCopy)), detail::ForwardMinMaxElement<ValueType>(std::forward<TypeA>(a)) };
			}
			else
			{
				return std::pair<ValueType, ValueType>{ detail::ForwardMinMaxElement<ValueType>(std::forward<TypeA>(a)), detail::ForwardMinMaxElement<ValueType>(std::move(bCopy)) };
			}
		}
		else
		{
			if (std::as_const(b) < std::as_const(a))
			{
				return std::pair<ValueType, ValueType>{ detail::ForwardMinMaxElement<ValueType>(std::forward<TypeB>(b)), detail::ForwardMinMaxElement<ValueType>(std::forward<TypeA>(a)) };
			}
			else
			{
				return std::pair<ValueType, ValueType>{ detail::ForwardMinMaxElement<ValueType>(std::forward<TypeA>(a)), detail::ForwardMinMaxElement<ValueType>(std::forward<TypeB>(b)) };
			}
		}
	}
}
