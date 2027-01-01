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

# include <algorithm>
# include <array>
# include <bit>
# include <charconv>
# include <cmath>
# include <cstring>
# include <limits>
# include <Siv3D/FloatFormatter.hpp>
# include <Siv3D/Int128.hpp>
# include <Siv3D/String.hpp>

namespace s3d
{
	namespace
	{
		constexpr int32 MaxDecimalPlaces = 100;

		constexpr auto PowersOfFive = []
		{
			std::array<uint64, 21> powers{ 1 };
			for (size_t i = 1; i < powers.size(); ++i)
			{
				powers[i] = (powers[i - 1] * 5);
			}
			return powers;
		}();

		// 正規化数の絶対値を m * 2^(e - 1075) とすると、2 * |x| * 10^p = m * 5^p / 2^shift。
		// 0 と非正規化数は p <= 100 では必ず 0 に丸まり、仮数の値は結果に影響しない。
		int32 RoundingShift(const uint64 bits, const int32 places) noexcept
		{
			const int32 e = static_cast<int32>((bits >> 52) & 0x7FF);
			return (1074 - e - places);
		}

		uint64 Significand(const uint64 bits) noexcept
		{
			constexpr uint64 ImplicitBit = (1ULL << 52);
			return ((bits & (ImplicitBit - 1)) | ImplicitBit);
		}

		// 19～20 桁の小数部は先頭の 1 を含めても 2^68 未満。
		// 10000 = 16 * 625 なので、下 4 桁の切り出しに 128 ビット除算は不要。
		char* WriteLongFraction(char* const first, char* const last, const uint128 digits)
		{
			const uint64 head = (static_cast<uint64>(digits >> 4) / 625);
			uint32 tail = static_cast<uint32>(digits - (uint128{ head } * 10000));
			char* const end = std::to_chars(first, last, head).ptr;
			for (int32 i = 3; i >= 0; --i)
			{
				end[i] = static_cast<char>('0' + (tail % 10));
				tail /= 10;
			}
			return (end + 4);
		}

		// 小数部だけを整数演算で丸める。53 ビットの仮数と 5^p の積は
		// p <= 4 なら 63 ビット、p <= 20 なら 100 ビットに収まる。
		template <class UInt>
		char* FormatFixed(char* first, char* const last, const double value, const int32 places)
		{
			const double magnitude = std::abs(value);
			uint64 whole = static_cast<uint64>(magnitude);
			const uint64 bits = std::bit_cast<uint64>(magnitude - static_cast<double>(whole));
			const int32 shift = RoundingShift(bits, places);
			const UInt power5 = PowersOfFive[places];
			const UInt scale = (power5 << places);
			UInt fraction = 0;
			if (shift < std::numeric_limits<UInt>::digits)
			{
				// 最下位に丸め用の 1 ビットを残し、ちょうど中間なら絶対値を切り上げる。
				const UInt twiceFraction = ((Significand(bits) * power5) >> shift);
				fraction = ((twiceFraction + 1) >> 1);
				if (fraction == scale)
				{
					++whole;
					fraction = 0;
				}
			}

			if (value < 0)
			{
				*first++ = '-';
			}
			char* const point = std::to_chars(first, last, whole).ptr;
			if (places == 0)
			{
				return point;
			}

			// 先頭に 1 を付けて小数部の 0 を保ち、最後に小数点で置き換える。
			const UInt digits = (scale + fraction);
			char* const end = ((places <= 18)
				? std::to_chars(point, last, static_cast<uint64>(digits)).ptr
				: WriteLongFraction(point, last, digits));
			*point = '.';
			return end;
		}

		// 指定精度の範囲外では、元の値に戻せる最短の有効桁を指数なしで表示する。
		char* FormatShortest(char* const first, char* const last, const double value)
		{
			if (std::isnan(value))
			{
				std::memcpy(first, "nan", 3);
				return (first + 3);
			}

			if ((std::abs(value) < 0x1p53) || std::isinf(value))
			{
				return std::to_chars(first, last, value, std::chars_format::fixed).ptr;
			}

			// 大きな整数は fixed だと下位桁まで正確に出力されるため、scientific の最短の仮数に 0 を補う。
			char* const end = std::to_chars(first, last, value, std::chars_format::scientific).ptr;
			char* const digits = (first + (value < 0));
			char* exponent = std::find(digits, end, 'e');
			SIV3D_ASSERT(exponent != end);
			int32 power = 0;
			const auto result = std::from_chars((exponent + 2), end, power);
			SIV3D_ASSERT(result.ec == std::errc{});
			(void)result;
			if (digits[1] == '.')
			{
				std::memmove((digits + 1), (digits + 2), (exponent - digits - 2));
				--exponent;
			}
			char* const integerEnd = (digits + power + 1);
			SIV3D_ASSERT((exponent <= integerEnd) && (integerEnd <= last));
			std::fill(exponent, integerEnd, '0');
			return integerEnd;
		}

		// |x| * 10^p = m * 5^p * 2^(e - 1075 + p) が偶数 + 0.5 のときだけ
		// to_chars の偶数丸めを補正する。5^p ≡ 1 (mod 4) なので m の奇数部で判定できる。
		bool RoundedHalfDown(const double value, const int32 places) noexcept
		{
			const uint64 bits = std::bit_cast<uint64>(value);
			const uint64 m = Significand(bits);
			const int32 t = std::countr_zero(m);
			return ((RoundingShift(bits, places) == t) && (((m >> t) & 2) == 0));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	FloatFormatter::FloatFormatter(const double value, const int32 decimalPlace, const bool fixed)
		: m_view{ formatFloat(value, decimalPlace, fixed) } {}

	////////////////////////////////////////////////////////////////
	//
	//	formatFloat
	//
	////////////////////////////////////////////////////////////////

	std::string_view FloatFormatter::formatFloat(const double value, const int32 decimalPlace, const bool fixed)
	{
		if (value == 0)
		{
			m_buffer[0] = '0';
			size_t length = 1;
			if (fixed && (0 < decimalPlace) && (decimalPlace <= MaxDecimalPlaces))
			{
				m_buffer[1] = '.';
				std::memset((m_buffer + 2), '0', decimalPlace);
				length = (2 + decimalPlace);
			}
			m_buffer[length] = '\0';
			return{ m_buffer, length };
		}

		// 最大長は -denorm_min() を指数なしで表す 327 文字と終端の NUL。
		static_assert(328 <= FormatFloatBufferSize);
		char* const last = (m_buffer + FormatFloatBufferSize - 1);
		if ((decimalPlace < 0) || (MaxDecimalPlaces < decimalPlace) || (not (std::abs(value) < 1e60)))
		{
			char* const end = FormatShortest(m_buffer, last, value);
			*end = '\0';
			return{ m_buffer, static_cast<size_t>(end - m_buffer) };
		}

		char* end;
		if ((decimalPlace < static_cast<int32>(PowersOfFive.size())) && (std::abs(value) < 0x1p64))
		{
			end = ((decimalPlace <= 4)
				? FormatFixed<uint64>(m_buffer, last, value, decimalPlace)
				: FormatFixed<uint128>(m_buffer, last, value, decimalPlace));
		}
		else
		{
			end = std::to_chars(m_buffer, last, value, std::chars_format::fixed, decimalPlace).ptr;
			if (RoundedHalfDown(value, decimalPlace))
			{
				// 偶数に丸められた末尾の数字なので、繰り上がりはない。
				++end[-1];
			}
		}

		if ((not fixed) && (decimalPlace != 0))
		{
			while (end[-1] == '0')
			{
				--end;
			}
			if (end[-1] == '.')
			{
				--end;
			}
		}

		*end = '\0';
		const char* p = m_buffer;
		if (((end - p) == 2) && (p[0] == '-') && (p[1] == '0'))
		{
			++p;
		}
		return{ p, static_cast<size_t>(end - p) };
	}

	namespace detail
	{
		void AppendFloat(String& dst, const float value)
		{
			char buffer[50];

			if (const auto result = std::to_chars(buffer, (buffer + std::size(buffer)), value, std::chars_format::fixed);
				result.ec == std::errc{})
			{
				dst.append(buffer, result.ptr);
			}
		}

		void AppendFloat(String& dst, const double value)
		{
			char buffer[328];

			if (const auto result = std::to_chars(buffer, (buffer + std::size(buffer)), value, std::chars_format::fixed);
				result.ec == std::errc{})
			{
				dst.append(buffer, result.ptr);
			}
		}
	}
}
