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
# include <concepts>
# include <type_traits>

namespace s3d
{
	namespace Concept
	{
		////////////////////////////////////////////////////////////////
		//
		//	ExactlyBool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 参照と cv 修飾を取り除いた型が `bool` であることを表すコンセプト
		/// @tparam Type 判定する型
		template <class Type>
		concept ExactlyBool = std::same_as<std::remove_cvref_t<Type>, bool>;

		////////////////////////////////////////////////////////////////
		//
		//	Integral
		//
		////////////////////////////////////////////////////////////////

		/// @brief 整数型のコンセプト | Integer type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept Integral = std::integral<Type>;

		////////////////////////////////////////////////////////////////
		//
		//	SignedIntegral
		//
		////////////////////////////////////////////////////////////////

		/// @brief 符号付整数型のコンセプト | Signed integer type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept SignedIntegral = std::signed_integral<Type>;

		////////////////////////////////////////////////////////////////
		//
		//	UnsignedIntegral
		//
		////////////////////////////////////////////////////////////////

		/// @brief 符号なし整数型のコンセプト | Unsigned integer type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept UnsignedIntegral = std::unsigned_integral<Type>;

		////////////////////////////////////////////////////////////////
		//
		//	FloatingPoint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 浮動小数点数型のコンセプト | Floating point type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept FloatingPoint = std::floating_point<Type>;

		////////////////////////////////////////////////////////////////
		//
		//	Signed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 符号付数値型のコンセプト | Signed numeric type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept Signed = (SignedIntegral<Type> || FloatingPoint<Type>);

		////////////////////////////////////////////////////////////////
		//
		//	Arithmetic
		//
		////////////////////////////////////////////////////////////////

		/// @brief 整数型（`bool` を含む）または浮動小数点数型を表すコンセプト
		/// @tparam Type 判定する型
		template <class Type>
		concept Arithmetic = (Integral<Type> || FloatingPoint<Type>);

		////////////////////////////////////////////////////////////////
		//
		//	Number
		//
		////////////////////////////////////////////////////////////////

		/// @brief `bool` を除く整数型または浮動小数点数型を表すコンセプト
		/// @tparam Type 判定する型
		/// @remark Arithmetic と同様に、文字型や cv 修飾された数値型を含み、参照型は含みません。
		template <class Type>
		concept Number = (Arithmetic<Type> && (not ExactlyBool<Type>));

		////////////////////////////////////////////////////////////////
		//
		//	Enum
		//
		////////////////////////////////////////////////////////////////

		/// @brief 列挙型のコンセプト | Enum type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept Enum = std::is_enum_v<Type>;

		////////////////////////////////////////////////////////////////
		//
		//	ScopedEnum
		//
		////////////////////////////////////////////////////////////////

		/// @brief スコープ付き列挙型のコンセプト | Scoped enum type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept ScopedEnum = (Enum<Type> && (not std::is_convertible_v<Type, int>));

		////////////////////////////////////////////////////////////////
		//
		//	Pointer
		//
		////////////////////////////////////////////////////////////////

		/// @brief ポインタ型のコンセプト | Pointer type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept Pointer = std::is_pointer_v<Type>;

		////////////////////////////////////////////////////////////////
		//
		//	Scalar
		//
		////////////////////////////////////////////////////////////////

		/// @brief スカラー型のコンセプト | Scalar type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept Scalar = (Arithmetic<Type> || Enum<Type> || Pointer<Type> || std::is_member_pointer_v<Type> || std::is_null_pointer_v<Type>);

		////////////////////////////////////////////////////////////////
		//
		//	TriviallyCopyable
		//
		////////////////////////////////////////////////////////////////

		/// @brief トリビアルコピー可能型のコンセプト | Trivially copyable type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept TriviallyCopyable = std::is_trivially_copyable_v<Type>;

		////////////////////////////////////////////////////////////////
		//
		//	TriviallyHashable
		//
		////////////////////////////////////////////////////////////////

		/// @brief トリビアルハッシュ可能型のコンセプト | Trivially hashable type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept TriviallyHashable = (TriviallyCopyable<Type> && std::has_unique_object_representations_v<Type>);

		////////////////////////////////////////////////////////////////
		//
		//	UniformRandomBitGenerator
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一様ランダムビットジェネレータ型のコンセプト | Uniform random bit generator type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept UniformRandomBitGenerator = (std::invocable<Type&> && std::unsigned_integral<std::invoke_result_t<Type&>>);

		////////////////////////////////////////////////////////////////
		//
		//	LessThanTestable, NothrowLessThanTestable
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの `const Type&` に対して `a < b` を条件式に使える型です。
		/// @remark 比較結果が `explicit operator bool()` を持つ場合も含みます。
		template <class Type>
		concept LessThanTestable = requires(const Type& a, const Type& b)
		{
			(a < b) ? true : false;
		};

		/// @brief `a < b` の比較と結果の `bool` への変換がともに例外を送出しない型です。
		template <class Type>
		concept NothrowLessThanTestable = LessThanTestable<Type> && requires(const Type& a, const Type& b)
		{
			{ static_cast<bool>(a < b) } noexcept;
		};

		////////////////////////////////////////////////////////////////
		//
		//	LessEqualTestable, NothrowLessEqualTestable
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの `const Type&` に対して `a <= b` を条件式に使える型です。
		/// @remark 比較結果が `explicit operator bool()` を持つ場合も含みます。
		template <class Type>
		concept LessEqualTestable = requires(const Type& a, const Type& b)
		{
			(a <= b) ? true : false;
		};

		/// @brief `a <= b` の比較と結果の `bool` への変換がともに例外を送出しない型です。
		template <class Type>
		concept NothrowLessEqualTestable = LessEqualTestable<Type> && requires(const Type& a, const Type& b)
		{
			{ static_cast<bool>(a <= b) } noexcept;
		};

		////////////////////////////////////////////////////////////////
		//
		//	LessThanComparable
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの `const Type&` に対して `a < b` の結果を `bool` に暗黙変換できる型です。
		/// @see LessThanTestable
		template <class Type>
		concept LessThanComparable = LessThanTestable<Type> && requires(const Type& a, const Type& b)
		{
			{ a < b } -> std::convertible_to<bool>;
		};

		////////////////////////////////////////////////////////////////
		//
		//	GreaterThanComparable
		//
		////////////////////////////////////////////////////////////////

		/// @brief `>` 演算子による比較が可能な型のコンセプト | Greater-than comparable type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept GreaterThanComparable = requires(const Type& a, const Type& b)
		{
			{ a > b } -> std::convertible_to<bool>;
		};

		////////////////////////////////////////////////////////////////
		//
		//	EqualityComparable
		//
		////////////////////////////////////////////////////////////////

		/// @brief `==` 演算子による比較が可能な型のコンセプト | Equality comparable type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept EqualityComparable = std::equality_comparable<Type>;

		////////////////////////////////////////////////////////////////
		//
		//	Addable
		//
		////////////////////////////////////////////////////////////////

		/// @brief `+` 演算子による加算が可能な型のコンセプト | Addable type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept Addable = requires(const Type& a, const Type& b)
		{
			{ a + b } -> std::convertible_to<Type>;
		};

		////////////////////////////////////////////////////////////////
		//
		//	AddAssignable
		//
		////////////////////////////////////////////////////////////////

		/// @brief `+=` 演算子による加算が可能な型のコンセプト | Add-assignable type concept
		/// @tparam Type 型 | Type
		template <class Type>
		concept AddAssignable = requires(Type& a, const Type& b)
		{
			{ a += b } -> std::convertible_to<Type>;
		};
	}

	namespace detail
	{
		template <Concept::LessThanTestable Type>
		[[nodiscard]]
		constexpr bool LessThan(const Type& a, const Type& b) noexcept(Concept::NothrowLessThanTestable<Type>)
		{
			return static_cast<bool>(a < b);
		}
	}
}
