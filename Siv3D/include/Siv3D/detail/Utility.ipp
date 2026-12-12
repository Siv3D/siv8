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
		requires Concept::LessThanTestable<Scalar>
	constexpr auto Min(const Scalar a, const Scalar b)
		noexcept(Concept::NothrowLessThanTestable<Scalar>)
	{
		return (detail::LessThan(b, a) ? b : a);
	}

	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	constexpr const Type& Min(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>)
	{
		return (detail::LessThan(b, a) ? b : a);
	}

	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	constexpr auto Min(const Scalar a, const Scalar b, const Scalar c)
		noexcept(Concept::NothrowLessThanTestable<Scalar>)
	{
		return s3d::Min(s3d::Min(a, b), c);
	}

	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	constexpr const Type& Min(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND, const Type& c SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>)
	{
		return s3d::Min(s3d::Min(a, b), c);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Max
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	constexpr auto Max(const Scalar a, const Scalar b)
		noexcept(Concept::NothrowLessThanTestable<Scalar>)
	{
		return (detail::LessThan(a, b) ? b : a);
	}

	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	constexpr const Type& Max(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>)
	{
		return (detail::LessThan(a, b) ? b : a);
	}

	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	constexpr auto Max(const Scalar a, const Scalar b, const Scalar c)
		noexcept(Concept::NothrowLessThanTestable<Scalar>)
	{
		return s3d::Max(s3d::Max(a, b), c);
	}

	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	constexpr const Type& Max(const Type& a SIV3D_LIFETIMEBOUND, const Type& b SIV3D_LIFETIMEBOUND, const Type& c SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>)
	{
		return s3d::Max(s3d::Max(a, b), c);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Clamp
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	constexpr auto Clamp(const Scalar v, const Scalar min, const Scalar max)
		noexcept(Concept::NothrowLessThanTestable<Scalar>)
	{
		if (detail::LessThan(max, v))
		{
			return max;
		}

		if (detail::LessThan(v, min))
		{
			return min;
		}

		return v;
	}

	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	constexpr const Type& Clamp(const Type& v SIV3D_LIFETIMEBOUND, const Type& min SIV3D_LIFETIMEBOUND, const Type& max SIV3D_LIFETIMEBOUND)
		noexcept(Concept::NothrowLessThanTestable<Type>)
	{
		if (detail::LessThan(max, v))
		{
			return max;
		}

		if (detail::LessThan(v, min))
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
		requires Concept::LessEqualTestable<Scalar>
	constexpr bool InRange(const Scalar v, const Scalar min, const Scalar max)
		noexcept(Concept::NothrowLessEqualTestable<Scalar>)
	{
		return (detail::LessEqual(min, v) && detail::LessEqual(v, max));
	}

	template <Concept::LessEqualTestable Type>
		requires (not Concept::Scalar<Type>)
	constexpr bool InRange(const Type& v, const Type& min, const Type& max)
		noexcept(Concept::NothrowLessEqualTestable<Type>)
	{
		return (detail::LessEqual(min, v) && detail::LessEqual(v, max));
	}

	////////////////////////////////////////////////////////////////
	//
	//	InOpenRange
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Scalar Scalar>
		requires Concept::LessThanTestable<Scalar>
	constexpr bool InOpenRange(const Scalar v, const Scalar min, const Scalar max)
		noexcept(Concept::NothrowLessThanTestable<Scalar>)
	{
		return (detail::LessThan(min, v) && detail::LessThan(v, max));
	}

	template <Concept::LessThanTestable Type>
		requires (not Concept::Scalar<Type>)
	constexpr bool InOpenRange(const Type& v, const Type& min, const Type& max)
		noexcept(Concept::NothrowLessThanTestable<Type>)
	{
		return (detail::LessThan(min, v) && detail::LessThan(v, max));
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
