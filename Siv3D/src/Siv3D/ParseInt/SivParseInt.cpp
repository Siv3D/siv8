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

# include <Siv3D/ParseInt.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/FormatLiteral.hpp>
# include <Siv3D/Error/ParseError.hpp>
# include <Siv3D/Char.hpp>
# include <array>
# include <limits>
# include <type_traits>

namespace s3d
{
	namespace detail
	{
	# if SIV3D_BUILD(DEBUG)

		[[noreturn]]
		void ThrowParseIntError(const std::string_view s, const ParseErrorReason reason, const std::source_location& location)
		{
			if (reason == ParseErrorReason::EmptyInput)
			{
				throw ParseError{ "ParseInt(): Empty input", location };
			}
			else
			{
				throw ParseError{ fmt::format("ParseInt(): Failed to parse `{}`", s), location };
			}
		}

		[[noreturn]]
		void ThrowParseIntError(const StringView s, const ParseErrorReason reason, const std::source_location& location)
		{
			ThrowParseIntError(Unicode::ToUTF8(s), reason, location);
		}

	# else

		[[noreturn]]
		void ThrowParseIntError(const std::string_view s, const ParseErrorReason reason)
		{
			if (reason == ParseErrorReason::EmptyInput)
			{
				throw ParseError{ "ParseInt(): Empty input" };
			}
			else
			{
				throw ParseError{ fmt::format("ParseInt(): Failed to parse `{}`", s) };
			}
		}

		[[noreturn]]
		void ThrowParseIntError(const StringView s, const ParseErrorReason reason)
		{
			ThrowParseIntError(Unicode::ToUTF8(s), reason);
		}

	# endif
	}

	namespace
	{
		// Adapted from Abseil's integer parser for Siv3D's input types and error reporting.
		// Copyright 2017 The Abseil Authors.
		//
		// Licensed under the Apache License, Version 2.0 (the "License");
		// you may not use this file except in compliance with the License.
		// You may obtain a copy of the License at
		//
		//      http://www.apache.org/licenses/LICENSE-2.0
		//
		// Unless required by applicable law or agreed to in writing, software
		// distributed under the License is distributed on an "AS IS" BASIS,
		// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
		// See the License for the specific language governing permissions and
		// limitations under the License.

		// どの基数でも無効な桁には 36 を割り当てる。
		constexpr auto DigitValues = []()
		{
			std::array<uint8, 256> values;
			values.fill(36);

			for (uint8 i = 0; i < 10; ++i)
			{
				values['0' + i] = i;
			}

			for (uint8 i = 0; i < 26; ++i)
			{
				values['A' + i] = values['a' + i] = static_cast<uint8>(10 + i);
			}

			return values;
		}();

		// 絶対値の上限を基数で割った商と余り。最後の桁を加える前に判定する。
		template <class UInt>
		struct DigitLimit
		{
			UInt prefix;
			uint32 last;
		};

		template <auto Limit>
		constexpr auto DigitLimits = []()
		{
			std::array<DigitLimit<decltype(Limit)>, 37> table{};

			for (uint32 base = 2; base <= 36; ++base)
			{
				table[base] = { (Limit / base), static_cast<uint32>(Limit % base) };
			}

			return table;
		}();

		template <class Int, class SV>
		[[nodiscard]]
		Result<Int, ParseErrorReason> ParseIntResult_impl(const SV s, int32 radix) noexcept
		{
			if ((radix != 0) && ((radix < 2) || (36 < radix)))
			{
				return Err{ ParseErrorReason::InvalidRadix };
			}

			const auto* first = s.data();
			const auto* last = (first + s.size());

			while ((first != last) && IsSpace(*first))
			{
				++first;
			}

			while ((first != last) && IsSpace(last[-1]))
			{
				--last;
			}

			if (first == last)
			{
				return Err{ ParseErrorReason::EmptyInput };
			}

			const bool negative = (*first == '-');

			if constexpr (std::is_unsigned_v<Int>)
			{
				if (negative)
				{
					return Err{ ParseErrorReason::InvalidValueForType };
				}
			}

			if (negative || (*first == '+'))
			{
				if (++first == last)
				{
					return Err{ ParseErrorReason::InvalidFormat };
				}
			}

			if ((radix == 0) || (radix == 16))
			{
				if (((last - first) >= 2) && (first[0] == '0') && ((first[1] == 'x') || (first[1] == 'X')))
				{
					first += 2;

					if (first == last)
					{
						return Err{ ParseErrorReason::InvalidFormat };
					}

					radix = 16;
				}
				else if (radix == 0)
				{
					radix = ((*first == '0') ? 8 : 10);
				}
			}

			// 符号付き最小値の絶対値も表せるよう、符号なしで蓄積する。
			using UInt = std::conditional_t<(sizeof(Int) <= 4), uint32, uint64>;
			constexpr UInt MaxValue = std::numeric_limits<Int>::max();
			const uint32 base = static_cast<uint32>(radix);
			auto limit = DigitLimits<MaxValue>[base];

			if constexpr (std::is_signed_v<Int>)
			{
				if (negative)
				{
					limit = DigitLimits<(MaxValue + 1)>[base];
				}
			}

			UInt value = 0;

			for (; first != last; ++first)
			{
				if constexpr (std::is_same_v<SV, StringView>)
				{
					if (U'\x7F' < *first)
					{
						return Err{ ParseErrorReason::InvalidFormat };
					}
				}

				const uint32 digit = DigitValues[static_cast<uint8>(*first)];

				if (base <= digit)
				{
					return Err{ ParseErrorReason::InvalidFormat };
				}

				if ((limit.prefix <= value) && ((limit.prefix < value) || (limit.last < digit)))
				{
					return Err{ ParseErrorReason::NumericOverflow };
				}

				value = (value * base + digit);
			}

			return static_cast<Int>(negative ? (UInt{ 0 } - value) : value);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	ParseIntResult
	//
	////////////////////////////////////////////////////////////////

	template <>
	Result<int8, ParseErrorReason> ParseIntResult<int8>(const std::string_view s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<int8>(s, radix);
	}

	template <>
	Result<int8, ParseErrorReason> ParseIntResult<int8>(const StringView s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<int8>(s, radix);
	}

	template <>
	Result<uint8, ParseErrorReason> ParseIntResult<uint8>(const std::string_view s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<uint8>(s, radix);
	}

	template <>
	Result<uint8, ParseErrorReason> ParseIntResult<uint8>(const StringView s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<uint8>(s, radix);
	}

	template <>
	Result<int16, ParseErrorReason> ParseIntResult<int16>(const std::string_view s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<int16>(s, radix);
	}

	template <>
	Result<int16, ParseErrorReason> ParseIntResult<int16>(const StringView s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<int16>(s, radix);
	}

	template <>
	Result<uint16, ParseErrorReason> ParseIntResult<uint16>(const std::string_view s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<uint16>(s, radix);
	}

	template <>
	Result<uint16, ParseErrorReason> ParseIntResult<uint16>(const StringView s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<uint16>(s, radix);
	}

	template <>
	Result<int32, ParseErrorReason> ParseIntResult<int32>(const std::string_view s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<int32>(s, radix);
	}

	template <>
	Result<int32, ParseErrorReason> ParseIntResult<int32>(const StringView s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<int32>(s, radix);
	}

	template <>
	Result<uint32, ParseErrorReason> ParseIntResult<uint32>(const std::string_view s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<uint32>(s, radix);
	}

	template <>
	Result<uint32, ParseErrorReason> ParseIntResult<uint32>(const StringView s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<uint32>(s, radix);
	}

	template <>
	Result<int64, ParseErrorReason> ParseIntResult<int64>(const std::string_view s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<int64>(s, radix);
	}

	template <>
	Result<int64, ParseErrorReason> ParseIntResult<int64>(const StringView s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<int64>(s, radix);
	}

	template <>
	Result<uint64, ParseErrorReason> ParseIntResult<uint64>(const std::string_view s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<uint64>(s, radix);
	}

	template <>
	Result<uint64, ParseErrorReason> ParseIntResult<uint64>(const StringView s, const int32 radix) noexcept
	{
		return ParseIntResult_impl<uint64>(s, radix);
	}
}
