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

# include "Siv3DTest.hpp"
# include <charconv>
# include <limits>

namespace
{
	template <class Int>
	void CheckValue(const std::string_view text, const Int expected, const int32 radix = 10)
	{
		CAPTURE(text, radix, sizeof(Int), std::is_signed_v<Int>);
		const auto check = [=](const auto input)
		{
			const auto result = ParseIntResult<Int>(input, radix);
			const auto optional = ParseIntOpt<Int>(input, radix);
			REQUIRE(result);
			REQUIRE(optional);
			CHECK(*result == expected);
			CHECK(*optional == expected);
			CHECK(ParseInt<Int>(input, radix) == expected);
		};

		check(text);
		const String wide = Unicode::FromUTF8(text);
		check(StringView{ wide });
	}

	template <class Int>
	void CheckFailure(const std::string_view text, const ParseErrorReason reason, const int32 radix = 10)
	{
		CAPTURE(text, radix, sizeof(Int), std::is_signed_v<Int>);
		const auto check = [=](const auto input)
		{
			const auto result = ParseIntResult<Int>(input, radix);
			REQUIRE_FALSE(result);
			CHECK(result.error() == reason);
			CHECK_FALSE(ParseIntOpt<Int>(input, radix));
			CHECK_THROWS_AS(ParseInt<Int>(input, radix), ParseError);
		};

		check(text);
		const String wide = Unicode::FromUTF8(text);
		check(StringView{ wide });
	}

	template <class Int>
	void CheckLimits(const std::string_view aboveMax, const std::string_view belowMin)
	{
		using Limits = std::numeric_limits<Int>;

		for (int32 radix = 2; radix <= 36; ++radix)
		{
			for (const Int value : { Limits::min(), Limits::max() })
			{
				char buffer[66];
				const auto [end, ec] = std::to_chars(std::begin(buffer), std::end(buffer), value, radix);
				REQUIRE(ec == std::errc{});
				const std::string_view text{ buffer, static_cast<size_t>(end - buffer) };
				CheckValue(text, value, radix);

				if (radix == 10)
				{
					CheckFailure<Int>(std::string{ text } + 'x', ParseErrorReason::InvalidFormat);
				}
			}
		}

		CheckFailure<Int>(aboveMax, ParseErrorReason::NumericOverflow);
		CheckFailure<Int>(belowMin, (std::is_signed_v<Int> ? ParseErrorReason::NumericOverflow : ParseErrorReason::InvalidValueForType));
	}
}

TEST_CASE("ParseInt.all_widths_and_radices")
{
	CheckLimits<int8>("128", "-129");
	CheckLimits<uint8>("256", "-1");
	CheckLimits<int16>("32768", "-32769");
	CheckLimits<uint16>("65536", "-1");
	CheckLimits<int32>("2147483648", "-2147483649");
	CheckLimits<uint32>("4294967296", "-1");
	CheckLimits<int64>("9223372036854775808", "-9223372036854775809");
	CheckLimits<uint64>("18446744073709551616", "-1");

	CheckFailure<int32>("80000000", ParseErrorReason::NumericOverflow, 16);
	CheckFailure<int32>("-0x80000001", ParseErrorReason::NumericOverflow, 0);
	CheckFailure<uint64>("10000000000000000", ParseErrorReason::NumericOverflow, 16);
	CheckFailure<int64>(std::string(100, '9'), ParseErrorReason::NumericOverflow);
}

TEST_CASE("ParseInt.signs_whitespace_and_prefixes")
{
	CheckValue<int32>("\t\n\v\f\r +00042 \t", 42);
	CheckValue<uint64>(" +001 ", 1);
	CheckValue<int8>("-0", 0);
	CheckValue<int32>("010", 10);
	CheckValue<int32>("010", 8, 0);
	CheckValue<int32>("0", 0, 0);
	CheckValue<int32>("+10", 10, 0);
	CheckValue<int32>("-0XfF", -255, 0);
	CheckValue<uint32>("+0x42", 66, 16);
	CheckValue<uint32>("aBcD", 0xABCD, 16);
	CheckValue<uint8>("Z", 35, 36);
	CheckValue<uint32>(std::string(100, '0') + '1', 1);
	CHECK(ParseInt<int32>(U"　-42　") == -42);
}

TEST_CASE("ParseInt.failure_reasons")
{
	for (const int32 radix : { -1, 1, 37, std::numeric_limits<int32>::max() })
	{
		CheckFailure<int32>("42", ParseErrorReason::InvalidRadix, radix);
		CheckFailure<uint64>("", ParseErrorReason::InvalidRadix, radix);
	}

	CheckFailure<int32>("", ParseErrorReason::EmptyInput);
	CheckFailure<uint64>(" \n\t ", ParseErrorReason::EmptyInput);
	CHECK(ParseIntResult<int32>(StringView{}) == Unexpected<ParseErrorReason>{ ParseErrorReason::EmptyInput });
	CHECK(ParseIntResult<int32>(std::string_view{}) == Unexpected<ParseErrorReason>{ ParseErrorReason::EmptyInput });
	CHECK(ParseIntResult<int32>(U"　") == Unexpected<ParseErrorReason>{ ParseErrorReason::EmptyInput });

	for (const std::string_view text : { "+", "-", "+ 1", "1 2", "1.0", "0x10", "_1", "+-1", "1x" })
	{
		CheckFailure<int32>(text, ParseErrorReason::InvalidFormat);
	}

	CheckFailure<uint32>(" -0 ", ParseErrorReason::InvalidValueForType);
	CheckFailure<int32>("0x", ParseErrorReason::InvalidFormat, 0);
	CheckFailure<int32>("-0X", ParseErrorReason::InvalidFormat, 16);
	CheckFailure<int32>("08", ParseErrorReason::InvalidFormat, 0);
	CheckFailure<int32>("12", ParseErrorReason::InvalidFormat, 2);
	CheckFailure<int32>("G", ParseErrorReason::InvalidFormat, 16);
}

TEST_CASE("ParseInt.error_diagnostics")
{
	const auto check = [](const auto input, const std::string_view expected)
	{
		const auto location = std::source_location::current();
		try
		{
			(void)ParseInt<int32>(input, 10, location);
			FAIL("Expected ParseError");
		}
		catch (const ParseError& error)
		{
			CHECK(error.messageUTF8() == expected);
		# if SIV3D_LIBRARY_BUILD_DEBUG
			CHECK(std::string_view{ error.location().file_name() } == location.file_name());
			CHECK(error.location().line() == location.line());
		# endif
		}
	};

	check("", "ParseInt(): Empty input");
	check(U"", "ParseInt(): Empty input");
	check("bad", "ParseInt(): Failed to parse `bad`");
	check(U"あ", "ParseInt(): Failed to parse `あ`");
}

TEST_CASE("ParseInt.character_width_and_view_boundaries")
{
	CheckFailure<int32>("就", ParseErrorReason::InvalidFormat);
	CheckFailure<int32>("-1就", ParseErrorReason::InvalidFormat);
	CheckFailure<uint32>("あ", ParseErrorReason::InvalidFormat, 16);
	CheckFailure<int32>("１２", ParseErrorReason::InvalidFormat);
	CheckFailure<int32>(std::string_view{ "12\0" "3", 4 }, ParseErrorReason::InvalidFormat);
	CHECK(ParseInt<int32>(std::string_view{ "1234", 2 }) == 12);
	CHECK(ParseInt<int32>(StringView{ U"1234", 2 }) == 12);
}

TEST_CASE("ParseInt.decimal_entry_points")
{
	static_assert(noexcept(ParseIntResult<int32>(StringView{})));
	static_assert(noexcept(ParseIntOpt<uint64>(std::string_view{})));

	CHECK(ParseInt<int32>("010") == 10);
	CHECK(ParseIntOpt<int32>(U"010") == 10);
	CHECK(ParseIntResult<int32>("010") == 10);
	CHECK(Parse<int32>(U"-17") == -17);
	CHECK(ParseOpt<uint32>("+17") == 17u);
	CHECK(ParseOr<int32>(U"就", -1) == -1);
	CHECK(ParseResult<int32>("2147483647x") == Unexpected<ParseErrorReason>{ ParseErrorReason::InvalidFormat });
	CHECK_FALSE(ParseOpt<int32>(U"就"));
	CHECK_THROWS_AS(Parse<int32>(U"就"), ParseError);
}
