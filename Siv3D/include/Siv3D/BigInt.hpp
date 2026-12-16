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
# include <compare>
# include <limits>
# include "Common.hpp"
# include "Concepts.hpp"
# include "String.hpp"
# include "Optional.hpp"

namespace s3d
{
	class BigFloat;
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	BigInt
	//
	////////////////////////////////////////////////////////////////

	/// @brief 多倍長整数
	/// @remark 組み込み浮動小数点数との比較は小数部分まで厳密に行い、NaN を比較不能として扱います。
	/// @remark ムーブ元は、破棄、代入先としての使用、swap() が可能です。値を読む操作の前に再代入してください。
	class BigInt
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt();

		[[nodiscard]]
		BigInt(const BigInt& other);

		[[nodiscard]]
		BigInt(BigInt&& other) noexcept;

		[[nodiscard]]
		BigInt(Concept::SignedIntegral auto i);

		[[nodiscard]]
		BigInt(Concept::UnsignedIntegral auto i);

		[[nodiscard]]
		BigInt(int64 i);

		[[nodiscard]]
		BigInt(uint64 i);

		/// @brief 文字列から多倍長整数を作成します。
		/// @param number 整数を表す文字列
		/// @throw std::runtime_error 文字列を整数に変換できない場合
		/// @anchor bigint_string_syntax
		/// @par 整数の書式
		/// ASCII の整数表記を受け付けます。先頭に `-` を付けられます。`+` や前後の空白は使えません。
		/// `0x` または `0X` で始まる数は 16 進数、それ以外で先頭が `0` なら 8 進数、ほかは 10 進数として読み取ります。
		/// 空文字列、符号だけ、または基数接頭辞の後に数字がない文字列は変換できません。
		/// ASCII 文字列に埋め込み NUL がある場合は、その手前までを読み取ります。
		[[nodiscard]]
		explicit BigInt(std::string_view number);

		/// @brief 文字列から多倍長整数を作成します。
		/// @param number 整数を表す文字列
		/// @throw std::runtime_error 非 ASCII 文字を含む場合、または文字列を整数に変換できない場合
		/// @see @ref bigint_string_syntax "整数の書式"
		[[nodiscard]]
		explicit BigInt(StringView number);

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		~BigInt();

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator =(int64 i);

		BigInt& operator =(uint64 i);

		BigInt& operator =(Concept::SignedIntegral auto i);

		BigInt& operator =(Concept::UnsignedIntegral auto i);

		BigInt& operator =(const BigInt& other);

		BigInt& operator =(BigInt&& other) noexcept;

		/// @brief 文字列を多倍長整数に変換して代入します。
		/// @param number 整数を表す文字列
		/// @return *this
		/// @throw std::runtime_error 文字列を整数に変換できない場合
		/// @remark 変換中に例外が発生した場合、代入先は変更されません。
		/// @see @ref bigint_string_syntax "整数の書式"
		BigInt& operator =(std::string_view number);

		/// @brief 文字列を多倍長整数に変換して代入します。
		/// @param number 整数を表す文字列
		/// @return *this
		/// @throw std::runtime_error 非 ASCII 文字を含む場合、または文字列を整数に変換できない場合
		/// @remark 変換中に例外が発生した場合、代入先は変更されません。
		/// @see @ref bigint_string_syntax "整数の書式"
		BigInt& operator =(StringView number);

		////////////////////////////////////////////////////////////////
		//
		//	operator +
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const BigInt& operator +() const& noexcept;

		[[nodiscard]]
		BigInt operator +() && noexcept;

		[[nodiscard]]
		BigInt operator +(int64 i) const;

		[[nodiscard]]
		BigInt operator +(uint64 i) const;

		[[nodiscard]]
		BigInt operator +(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator +(Concept::UnsignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator +(const BigInt& i) const;

		[[nodiscard]]
		friend BigInt operator +(const Concept::Integral auto a, const BigInt& b)
		{
			return (b + a);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator -
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator -() const&;

		[[nodiscard]]
		BigInt operator -()&&;

		[[nodiscard]]
		BigInt operator -(int64 i) const;

		[[nodiscard]]
		BigInt operator -(uint64 i) const;

		[[nodiscard]]
		BigInt operator -(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator -(Concept::UnsignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator -(const BigInt& i) const;

		/// @brief 整数から多倍長整数を引いた値を返します。
		/// @param a 引かれる整数
		/// @param b 引く多倍長整数
		/// @return a - b
		[[nodiscard]]
		friend BigInt operator -(const Concept::Integral auto a, const BigInt& b)
		{
			return -(b - a);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator *
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator *(int64 i) const;

		[[nodiscard]]
		BigInt operator *(uint64 i) const;

		[[nodiscard]]
		BigInt operator *(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator *(Concept::UnsignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator *(const BigInt& i) const;

		[[nodiscard]]
		friend BigInt operator *(Concept::Integral auto a, const BigInt& b)
		{
			return (b * a);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator /
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator /(int64 i) const;

		[[nodiscard]]
		BigInt operator /(uint64 i) const;

		[[nodiscard]]
		BigInt operator /(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator /(Concept::UnsignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator /(const BigInt& i) const;

		[[nodiscard]]
		friend BigInt operator /(Concept::SignedIntegral auto a, const BigInt& b)
		{
			return (static_cast<int64>(a) / b);
		}

		[[nodiscard]]
		friend BigInt operator /(const Concept::UnsignedIntegral auto a, const BigInt& b)
		{
			return (static_cast<uint64>(a) / b);
		}

		[[nodiscard]]
		friend BigInt operator /(const int64 a, const BigInt& b)
		{
			return b._divI(a);
		}

		[[nodiscard]]
		friend BigInt operator /(const uint64 a, const BigInt& b)
		{
			return b._divI(a);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator %
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator %(int64 i) const;

		[[nodiscard]]
		BigInt operator %(uint64 i) const;

		[[nodiscard]]
		BigInt operator %(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator %(Concept::UnsignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator %(const BigInt& i) const;

		[[nodiscard]]
		friend BigInt operator %(Concept::SignedIntegral auto a, const BigInt& b)
		{
			return (static_cast<int64>(a) % b);
		}

		[[nodiscard]]
		friend BigInt operator %(const Concept::UnsignedIntegral auto a, const BigInt& b)
		{
			return (static_cast<uint64>(a) % b);
		}

		[[nodiscard]]
		friend BigInt operator %(const int64 a, const BigInt& b)
		{
			return b._modI(a);
		}

		[[nodiscard]]
		friend BigInt operator %(const uint64 a, const BigInt& b)
		{
			return b._modI(a);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator +=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator +=(int64 i);

		BigInt& operator +=(uint64 i);

		BigInt& operator +=(Concept::SignedIntegral auto i);

		BigInt& operator +=(Concept::UnsignedIntegral auto i);

		BigInt& operator +=(const BigInt& i);

		////////////////////////////////////////////////////////////////
		//
		//	operator -=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator -=(int64 i);

		BigInt& operator -=(uint64 i);

		BigInt& operator -=(Concept::SignedIntegral auto i);

		BigInt& operator -=(Concept::UnsignedIntegral auto i);

		BigInt& operator -=(const BigInt& i);

		////////////////////////////////////////////////////////////////
		//
		//	operator *=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator *=(int64 i);

		BigInt& operator *=(uint64 i);

		BigInt& operator *=(Concept::SignedIntegral auto i);

		BigInt& operator *=(Concept::UnsignedIntegral auto i);

		BigInt& operator *=(const BigInt& i);

		////////////////////////////////////////////////////////////////
		//
		//	operator /=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator /=(int64 i);

		BigInt& operator /=(uint64 i);

		BigInt& operator /=(Concept::SignedIntegral auto i);

		BigInt& operator /=(Concept::UnsignedIntegral auto i);

		BigInt& operator /=(const BigInt& i);

		////////////////////////////////////////////////////////////////
		//
		//	operator %=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator %=(int64 i);

		BigInt& operator %=(uint64 i);

		BigInt& operator %=(Concept::SignedIntegral auto i);

		BigInt& operator %=(Concept::UnsignedIntegral auto i);

		BigInt& operator %=(const BigInt& i);

		////////////////////////////////////////////////////////////////
		//
		//	operator ++
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator ++()&;

		BigInt operator ++()&&;

		BigInt operator ++(int);

		////////////////////////////////////////////////////////////////
		//
		//	operator --
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator --()&;

		BigInt operator --()&&;

		BigInt operator --(int);

		////////////////////////////////////////////////////////////////
		//
		//	operator &
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator &(int64 i) const;

		[[nodiscard]]
		BigInt operator &(uint64 i) const;

		[[nodiscard]]
		BigInt operator &(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator &(Concept::UnsignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator &(const BigInt& i) const;

		[[nodiscard]]
		friend BigInt operator &(Concept::Integral auto a, const BigInt& b)
		{
			return (b & a);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator |
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator |(int64 i) const;

		[[nodiscard]]
		BigInt operator |(uint64 i) const;

		[[nodiscard]]
		BigInt operator |(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator |(Concept::UnsignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator |(const BigInt& i) const;

		[[nodiscard]]
		friend BigInt operator |(Concept::Integral auto a, const BigInt& b)
		{
			return (b | a);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator ^
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator ^(int64 i) const;

		[[nodiscard]]
		BigInt operator ^(uint64 i) const;

		[[nodiscard]]
		BigInt operator ^(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator ^(Concept::UnsignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator ^(const BigInt& i) const;

		[[nodiscard]]
		friend BigInt operator ^(Concept::Integral auto a, const BigInt& b)
		{
			return (b ^ a);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator &=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator &=(int64 i);

		BigInt& operator &=(uint64 i);

		BigInt& operator &=(Concept::SignedIntegral auto i);

		BigInt& operator &=(Concept::UnsignedIntegral auto i);

		BigInt& operator &=(const BigInt& i);

		////////////////////////////////////////////////////////////////
		//
		//	operator |=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator |=(int64 i);

		BigInt& operator |=(uint64 i);

		BigInt& operator |=(Concept::SignedIntegral auto i);

		BigInt& operator |=(Concept::UnsignedIntegral auto i);

		BigInt& operator |=(const BigInt& i);

		////////////////////////////////////////////////////////////////
		//
		//	operator ^=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator ^=(int64 i);

		BigInt& operator ^=(uint64 i);

		BigInt& operator ^=(Concept::SignedIntegral auto i);

		BigInt& operator ^=(Concept::UnsignedIntegral auto i);

		BigInt& operator ^=(const BigInt& i);

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator <<(int64 i) const;

		[[nodiscard]]
		BigInt operator <<(uint64 i) const;

		[[nodiscard]]
		BigInt operator <<(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator <<(Concept::UnsignedIntegral auto i) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt operator >>(int64 i) const;

		[[nodiscard]]
		BigInt operator >>(uint64 i) const;

		[[nodiscard]]
		BigInt operator >>(Concept::SignedIntegral auto i) const;

		[[nodiscard]]
		BigInt operator >>(Concept::UnsignedIntegral auto i) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator <<=(int64 i);

		BigInt& operator <<=(uint64 i);

		BigInt& operator <<=(Concept::SignedIntegral auto i);

		BigInt& operator <<=(Concept::UnsignedIntegral auto i);

		////////////////////////////////////////////////////////////////
		//
		//	operator >>=
		//
		////////////////////////////////////////////////////////////////

		BigInt& operator >>=(int64 i);

		BigInt& operator >>=(uint64 i);

		BigInt& operator >>=(Concept::SignedIntegral auto i);

		BigInt& operator >>=(Concept::UnsignedIntegral auto i);

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		friend bool operator ==(const BigInt& a, const BigInt& b) noexcept
		{
			return (a.compare(b) == 0);
		}

		[[nodiscard]]
		friend bool operator ==(const BigInt& a, const Concept::Arithmetic auto b) noexcept(noexcept(a.compare(b)))
		{
			return (a.compare(b) == 0);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <=>
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		friend auto operator <=>(const BigInt& a, const BigInt& b) noexcept
		{
			return (a.compare(b) <=> 0);
		}

		[[nodiscard]]
		friend auto operator <=>(const BigInt& a, const Concept::Arithmetic auto b) noexcept(noexcept(a.compare(b)))
		{
			if constexpr (Concept::FloatingPoint<decltype(b)>)
			{
				return a.compare(b);
			}
			else
			{
				return (a.compare(b) <=> 0);
			}
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 0 でない場合 true, それ以外の場合は false
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isZero
		//
		////////////////////////////////////////////////////////////////

		/// @brief 0 であるかを返します。
		/// @return 0 である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isZero() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	sign
		//
		////////////////////////////////////////////////////////////////

		/// @brief 符号を返します。
		/// @return 符号が正の場合 +1, 負の場合 -1, 0 の場合 0
		[[nodiscard]]
		int32 sign() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	abs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 絶対値を返します。
		/// @return 絶対値
		[[nodiscard]]
		BigInt abs() const;

		////////////////////////////////////////////////////////////////
		//
		//	pow
		//
		////////////////////////////////////////////////////////////////

		/// @brief べき乗を計算します。
		/// @param x 指数
		/// @return べき乗した結果
		[[nodiscard]]
		BigInt pow(uint32 x) const;

		////////////////////////////////////////////////////////////////
		//
		//	divmod
		//
		////////////////////////////////////////////////////////////////

		/// @brief 除算と剰余を計算します。
		/// @param x 割る数
		/// @param q 0 方向に切り捨てた商
		/// @param r 剰余。0 または被除数と同じ符号
		/// @pre q と r は異なるオブジェクトであること。
		/// @remark 入力と出力は同じオブジェクトを共有できます。
		/// @throws std::overflow_error x が 0 の場合
		void divmod(const BigInt& x, BigInt& q, BigInt& r) const;

		////////////////////////////////////////////////////////////////
		//
		//	lsb
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 のビットが立っている最下位ビットの位置を返します。
		/// @return 1 のビットが立っている最下位ビットの位置。値が 0 以下の場合は none
		[[nodiscard]]
		Optional<uint64> lsb() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	msb
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 のビットが立っている最上位ビットの位置を返します。
		/// @return 1 のビットが立っている最上位ビットの位置。値が 0 以下の場合は none
		[[nodiscard]]
		Optional<uint64> msb() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	bitTest
		//
		////////////////////////////////////////////////////////////////

		/// @brief 絶対値の指定したビットを調べます。
		/// @param index ビット位置
		/// @return 指定したビットが 1 の場合 true、それ以外の場合 false
		[[nodiscard]]
		bool bitTest(uint32 index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	bitSet
		//
		////////////////////////////////////////////////////////////////

		/// @brief 絶対値の指定したビットを設定します。
		/// @param index ビット位置
		/// @param value 設定する値
		/// @return *this
		/// @remark 例えば -3 のビット 0 を false にすると -2 になります。
		/// @throws std::bad_alloc 領域の確保に失敗した場合
		BigInt& bitSet(uint32 index, bool value);

		////////////////////////////////////////////////////////////////
		//
		//	bitFlip
		//
		////////////////////////////////////////////////////////////////

		/// @brief 絶対値の指定したビットを反転します。
		/// @param index ビット位置
		/// @return *this
		/// @remark 例えば -3 のビット 2 を反転すると -7 になります。
		/// @throws std::bad_alloc 領域の確保に失敗した場合
		BigInt& bitFlip(uint32 index);

		////////////////////////////////////////////////////////////////
		//
		//	gcd
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt gcd(const BigInt& x) const;

		////////////////////////////////////////////////////////////////
		//
		//	lcm
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigInt lcm(const BigInt& x) const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		void swap(BigInt& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hash
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		uint64 hash() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	convertTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値を正確に表現できる場合に整数型へ変換します。
		/// @tparam Int bool を除く 64 ビット以下の組み込み整数型
		/// @return 変換した値。Int の表現範囲外の場合は none
		/// @code
		/// BigInt{ 255 }.convertTo<uint8>(); // Optional<uint8>{ 255 }
		/// BigInt{ 256 }.convertTo<uint8>(); // none
		/// BigInt{ -1 }.convertTo<uint32>(); // none
		/// @endcode
		template <Concept::Integral Int>
		[[nodiscard]]
		Optional<Int> convertTo() const noexcept
			requires ((not std::same_as<std::remove_cv_t<Int>, bool>) && (sizeof(Int) <= sizeof(uint64)));

		////////////////////////////////////////////////////////////////
		//
		//	operator size_t
		//
		////////////////////////////////////////////////////////////////

		/// @brief size_t に変換します。
		/// @return 2^(sizeof(size_t) * CHAR_BIT) を法とする非負の剰余（例: -1 は最大値）
		[[nodiscard]]
		explicit operator size_t() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator float, operator double
		//
		////////////////////////////////////////////////////////////////

		/// @brief float に変換します。
		/// @return float の精度に応じて丸めた値
		[[nodiscard]]
		explicit operator float() const noexcept;

		/// @brief double に変換します。
		/// @return double の精度に応じて丸めた値
		[[nodiscard]]
		explicit operator double() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator BigFloat
		//
		////////////////////////////////////////////////////////////////

		/// @brief BigFloat に変換します。
		/// @return BigFloat に変換した値。精度を超える下位桁は 0 方向へ切り捨て
		[[nodiscard]]
		explicit operator BigFloat() const;

		////////////////////////////////////////////////////////////////
		//
		//	to_string
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		std::string to_string() const;

		////////////////////////////////////////////////////////////////
		//
		//	str
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		String str() const;

		////////////////////////////////////////////////////////////////
		//
		//	compare
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		int32 compare(int64 i) const noexcept;

		[[nodiscard]]
		int32 compare(uint64 i) const noexcept;

		/// @brief 浮動小数点数と小数部分も含めて厳密に比較します。
		/// @param f 比較する値
		/// @return 大小関係。f が NaN の場合は unordered
		[[nodiscard]]
		std::partial_ordering compare(float f) const;

		/// @brief 浮動小数点数と小数部分も含めて厳密に比較します。
		/// @param f 比較する値
		/// @return 大小関係。f が NaN の場合は unordered
		[[nodiscard]]
		std::partial_ordering compare(double f) const;

		/// @brief 浮動小数点数と小数部分も含めて厳密に比較します。
		/// @param f 比較する値
		/// @return 大小関係。f が NaN の場合は unordered
		[[nodiscard]]
		std::partial_ordering compare(long double f) const;

		[[nodiscard]]
		int32 compare(Concept::SignedIntegral auto i) const noexcept;

		[[nodiscard]]
		int32 compare(Concept::UnsignedIntegral auto i) const noexcept;

		[[nodiscard]]
		int32 compare(const BigInt& i) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		friend void swap(BigInt& lhs, BigInt& rhs) noexcept
		{
			lhs.swap(rhs);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const BigInt& value)
		{
			return (output << value.str());
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, BigInt& value)
		{
			if (String s; input >> s)
			{
				value = s;
			}

			return input;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////
		
		/// @brief 多倍長整数を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value 多倍長整数
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const BigInt& value);

	private:

		struct BigIntDetail;

		std::unique_ptr<BigIntDetail> pImpl;

		BigInt _divI(int64 a) const;
		BigInt _divI(uint64 a) const;
		BigInt _modI(int64 a) const;
		BigInt _modI(uint64 a) const;

		Optional<int64> _convertToInt64(int64 min, int64 max) const noexcept;
		Optional<uint64> _convertToUint64(uint64 max) const noexcept;

	public:

		////////////////////////////////////////////////////////////////
		//
		//	_detail (internal)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BigIntDetail& _detail() noexcept;

		[[nodiscard]]
		const BigIntDetail& _detail() const noexcept;
	};

	inline namespace Literals
	{
		inline namespace BigNumLiterals
		{
			////////////////////////////////////////////////////////////////
			//
			//	_big
			//
			////////////////////////////////////////////////////////////////

			[[nodiscard]]
			BigInt operator ""_big(const char* s);

			/// @remark BigFloat 用のサフィックスは _bigF です。
			[[nodiscard]]
			BigInt operator ""_big(long double) = delete;
		}
	}
}

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::BigInt>
{
	[[nodiscard]]
	size_t operator ()(const s3d::BigInt& value) const noexcept
	{
		return value.hash();
	}
};

# include "detail/BigInt.ipp"
