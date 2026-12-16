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
	//	MinMax
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	constexpr std::pair<Scalar, Scalar> MinMax(const Scalar a, const Scalar b) noexcept(Concept::NothrowLessThanTestable<Scalar>)
	{
		return (detail::LessThan(b, a) ? std::pair{ b, a } : std::pair{ a, b });
	}

	template <class Type, class... ExplicitArgs, class TypeA, class TypeB>
		requires ((sizeof...(ExplicitArgs) == 0) && detail::MinMaxReferenceArguments<Type, TypeA, TypeB>)
	constexpr auto MinMax(TypeA&& a SIV3D_LIFETIMEBOUND, TypeB&& b SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<detail::MinMaxTargetType<Type, TypeA>>)
	{
		using Value = detail::MinMaxTargetType<Type, TypeA>;
		using Pair = std::pair<const Value&, const Value&>;
		return (detail::LessThan<Value>(b, a) ? Pair{ b, a } : Pair{ a, b });
	}

	template <class Type, class TypeA, class TypeB>
		requires detail::MinMaxValueArguments<Type, TypeA, TypeB>
	constexpr auto MinMax(TypeA&& a, TypeB&& b)
		noexcept(detail::IsNothrowMinMaxValue_v<Type, TypeA, TypeB>)
	{
		using Value = detail::MinMaxTargetType<Type, TypeA>;
		using Pair = std::pair<Value, Value>;
		using ElementA = detail::MinMaxElementArg<Value, TypeA>;
		using ElementB = detail::MinMaxElementArg<Value, TypeB>;

		detail::MinMaxInput<Value, TypeA> va(std::forward<TypeA>(a));
		detail::MinMaxInput<Value, TypeB> vb(std::forward<TypeB>(b));

		if (detail::LessThan<Value>(vb, va))
		{
			return Pair{ static_cast<ElementB>(vb), static_cast<ElementA>(va) };
		}

		if constexpr ((not std::is_lvalue_reference_v<ElementA>) && std::is_lvalue_reference_v<ElementB>)
		{
			// If both inputs denote the same value, copy it before moving it into the other element.
			if (std::addressof(va) == std::addressof(vb))
			{
				return Pair{ static_cast<ElementB>(vb), static_cast<ElementA>(va) };
			}
		}

		return Pair{ static_cast<ElementA>(va), static_cast<ElementB>(vb) };
	}
}
