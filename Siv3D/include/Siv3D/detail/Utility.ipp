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

	template <Concept::Scalar Scalar>
		requires Concept::LessThanComparable<Scalar>
	constexpr auto Min(const Scalar a, const Scalar b) noexcept
	{
		return ((b < a) ? b : a);
	}

	template <class Type>
		requires ((not Concept::Scalar<Type>) && Concept::LessThanComparable<Type>)
	constexpr const Type& Min(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND)
		noexcept(noexcept(b < a))
	{
		return ((b < a) ? b : a);
	}

	template <Concept::Scalar Scalar>
		requires Concept::LessThanComparable<Scalar>
	constexpr auto Min(const Scalar a, const Scalar b, const Scalar c) noexcept
	{
		return Min(Min(a, b), c);
	}

	template <class Type>
		requires ((not Concept::Scalar<Type>) && Concept::LessThanComparable<Type>)
	constexpr const Type& Min(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND, const Type& c SIV3D_LIFETIMEBOUND)
		noexcept(noexcept(b < a))
	{
		return Min(Min(a, b), c);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Max
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires Concept::LessThanComparable<Scalar>
	constexpr auto Max(const Scalar a, const Scalar b) noexcept
	{
		return ((a < b) ? b : a);
	}

	template <class Type>
		requires ((not Concept::Scalar<Type>) && Concept::LessThanComparable<Type>)
	constexpr const Type& Max(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND)
		noexcept(noexcept(a < b))
	{
		return ((a < b) ? b : a);
	}

	template <Concept::Scalar Scalar>
		requires Concept::LessThanComparable<Scalar>
	constexpr auto Max(const Scalar a, const Scalar b, const Scalar c) noexcept
	{
		return Max(Max(a, b), c);
	}

	template <class Type>
		requires ((not Concept::Scalar<Type>) && Concept::LessThanComparable<Type>)
	constexpr const Type& Max(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND, const Type& c SIV3D_LIFETIMEBOUND)
		noexcept(noexcept(a < b))
	{
		return Max(Max(a, b), c);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Clamp
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires Concept::LessThanComparable<Scalar>
	constexpr auto Clamp(const Scalar v, const Scalar min, const Scalar max) noexcept
	{
		if (max < v)
		{
			return max;
		}

		if (v < min)
		{
			return min;
		}

		return v;
	}

	template <class Type>
		requires ((not Concept::Scalar<Type>) && Concept::LessThanComparable<Type>)
	constexpr const Type& Clamp(const Type& v SIV3D_LIFETIMEBOUND, const Type& min SIV3D_LIFETIMEBOUND, const Type& max SIV3D_LIFETIMEBOUND)
		noexcept(noexcept(max < v) && noexcept(v < min))
	{
		if (max < v)
		{
			return max;
		}

		if (v < min)
		{
			return min;
		}

		return v;
	}

	////////////////////////////////////////////////////////////////
	//
	//	InRange
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires detail::LessEqualComparable<Scalar>
	constexpr bool InRange(const Scalar v, const Scalar min, const Scalar max) noexcept
	{
		return ((min <= v) && (v <= max));
	}

	template <class Type>
		requires ((not Concept::Scalar<Type>) && detail::LessEqualComparable<Type>)
	constexpr bool InRange(const Type& v, const Type& min, const Type& max)
		noexcept(noexcept(min <= v) && noexcept(v <= max))
	{
		return ((min <= v) && (v <= max));
	}

	////////////////////////////////////////////////////////////////
	//
	//	InOpenRange
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires Concept::LessThanComparable<Scalar>
	constexpr bool InOpenRange(const Scalar v, const Scalar min, const Scalar max) noexcept
	{
		return ((min < v) && (v < max));
	}

	template <class Type>
		requires ((not Concept::Scalar<Type>) && Concept::LessThanComparable<Type>)
	constexpr bool InOpenRange(const Type& v, const Type& min, const Type& max)
		noexcept(noexcept(min < v) && noexcept(v < max))
	{
		return ((min < v) && (v < max));
	}

	////////////////////////////////////////////////////////////////
	//
	//	AbsDiff
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Arithmetic Arithmetic>
		requires (not Concept::ExactlyBool<Arithmetic>)
	constexpr auto AbsDiff(const Arithmetic a, const Arithmetic b) noexcept
	{
		if constexpr (std::is_integral_v<Arithmetic>)
		{
			using U = std::make_unsigned_t<std::remove_cv_t<Arithmetic>>;
			return static_cast<U>((a > b) ? (static_cast<U>(a) - static_cast<U>(b))
				: (static_cast<U>(b) - static_cast<U>(a)));
		}
		else
		{
			return Abs(a - b);
		}
	}
}
