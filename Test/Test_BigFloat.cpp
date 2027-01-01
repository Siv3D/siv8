//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include <Siv3D/BigFloat.hpp>
# include <Siv3D/BigInt.hpp>
# include "Siv3DTestFramework.hpp"
# include <bit>
# include <cmath>
# include <limits>
# include <random>
# include <stdexcept>
# include <type_traits>
# include <utility>

using namespace s3d;

static_assert(std::is_nothrow_move_constructible_v<BigFloat>);
static_assert(not noexcept(static_cast<float>(std::declval<BigFloat>())));
static_assert(not noexcept(static_cast<double>(std::declval<BigFloat>())));
static_assert(std::is_same_v<decltype(std::declval<BigFloat>() <=> 1), std::partial_ordering>);
static_assert(std::is_same_v<decltype(std::declval<BigFloat>() <=> std::declval<BigFloat>()), std::partial_ordering>);
static_assert(not noexcept(std::declval<BigFloat>() == std::declval<BigInt>()));
static_assert(not noexcept(std::declval<BigFloat>() <=> std::declval<BigInt>()));

TEST_CASE("BigFloat.left subtraction")
{
	CHECK((10 - BigFloat{ 3 }) == 7);
	CHECK((0u - BigFloat{ 3 }) == -3);
	CHECK((-10 - BigFloat{ -3 }) == -7);
	CHECK((10.5 - BigFloat{ 3 }) == 7.5);
	CHECK((10.5L - BigFloat{ 3 }) == 7.5);
	CHECK((BigInt{ 10 } - BigFloat{ 3 }) == 7);
}

TEST_CASE("BigFloat.move and swap")
{
	const BigFloat original{ "12345678901234567890.123456789" };
	auto check = [&](auto assign, const BigFloat& expected)
	{
		BigFloat source = original;
		BigFloat destination{ std::move(source) };
		CHECK(destination == original);
		assign(source);
		CHECK(source == expected);
		destination = std::move(source);
		CHECK(destination == expected);
		assign(source);
		CHECK(source == expected);
	};
	check([](BigFloat& x) { x = -2; }, BigFloat{ -2 });
	check([](BigFloat& x) { x = 2u; }, BigFloat{ 2 });
	check([](BigFloat& x) { x = 2.5; }, BigFloat{ 2.5 });
	check([](BigFloat& x) { x = BigInt{ 3 }; }, BigFloat{ 3 });
	check([&](BigFloat& x) { x = original; }, original);
	check([](BigFloat& x) { x = "4.25"; }, BigFloat{ 4.25 });
	check([](BigFloat& x) { x = U"4.5"; }, BigFloat{ 4.5 });
	check([](BigFloat& x) { x = BigFloat{ 5 }; }, BigFloat{ 5 });
	BigFloat a{ 1.25 }, b{ 2.5 };
	a.swap(b);
	CHECK(a == 2.5);
	CHECK(b == 1.25);
	a.swap(a);
	CHECK(a == 2.5);
	BigFloat c{ std::move(a) };
	swap(a, b);
	CHECK(a == 1.25);
	b = 3;
	CHECK(b == 3);
	CHECK(c == 2.5);
	const BigFloat& self = a;
	a = self;
	CHECK(a == 1.25);
}

TEST_CASE("BigFloat.string assignment")
{
	for (const std::string_view initial : { "0", "-7.5", "nan", "inf", "-inf" })
	{
		for (const auto& [number, wideNumber] : {
			std::pair<std::string_view, StringView>{ "0", U"0" },
			{ "-0", U"-0" },
			{ "1.25", U"1.25" },
			{ "-2.5", U"-2.5" },
			{ "1e-1000", U"1e-1000" },
			{ "-1e1000", U"-1e1000" },
			{ "12345678901234567890.123456789", U"12345678901234567890.123456789" },
			{ "nan", U"nan" },
			{ "inf", U"inf" },
			{ "-inf", U"-inf" } })
		{
			CAPTURE(initial, number);
			const BigFloat expected{ number };
			BigFloat narrow{ initial }, wide{ initial };
			CHECK(&(narrow = number) == &narrow);
			CHECK(&(wide = wideNumber) == &wide);
			if (expected.isNaN())
			{
				CHECK(narrow.isNaN());
				CHECK(wide.isNaN());
			}
			else
			{
				CHECK(narrow == expected);
				CHECK(wide == expected);
			}
		}

		BigFloat narrow{ initial }, wide{ initial };
		CHECK_THROWS(narrow = "invalid");
		CHECK_THROWS(wide = U"invalid");
		narrow = "1.25";
		wide = U"-2.5";
		CHECK(narrow == 1.25);
		CHECK(wide == -2.5);
	}
}

TEST_CASE("BigFloat.partial comparison")
{
	const BigFloat nan{ "nan" };
	auto checkUnordered = [&](const auto& rhs)
	{
		CHECK(nan.compare(rhs) == std::partial_ordering::unordered);
		CHECK((nan <=> rhs) == std::partial_ordering::unordered);
		CHECK((rhs <=> nan) == std::partial_ordering::unordered);
		CHECK_FALSE(nan == rhs);
		CHECK_FALSE(rhs == nan);
		CHECK_FALSE(nan < rhs);
		CHECK_FALSE(nan <= rhs);
		CHECK_FALSE(nan > rhs);
		CHECK_FALSE(nan >= rhs);
		CHECK_FALSE(rhs < nan);
		CHECK_FALSE(rhs <= nan);
		CHECK_FALSE(rhs > nan);
		CHECK_FALSE(rhs >= nan);
		CHECK(nan != rhs);
	};
	checkUnordered(nan);
	checkUnordered(BigFloat{ 0 });
	checkUnordered(BigFloat{ "inf" });
	checkUnordered(BigInt{ 0 });
	checkUnordered(0);
	checkUnordered(0u);
	checkUnordered(0.0);
	checkUnordered(std::numeric_limits<long double>::quiet_NaN());
	const double nativeNaN = std::numeric_limits<double>::quiet_NaN();
	CHECK(BigFloat{ 1 }.compare(nativeNaN) == std::partial_ordering::unordered);
	CHECK_FALSE(BigFloat{ 1 } == nativeNaN);
	CHECK_FALSE(BigFloat{ 1 } > nativeNaN);
	const BigFloat inf{ "inf" }, negativeInf{ "-inf" };
	CHECK(inf == std::numeric_limits<double>::infinity());
	CHECK(negativeInf == -std::numeric_limits<double>::infinity());
	CHECK(inf == inf);
	CHECK(negativeInf < inf);
	CHECK(inf > BigInt{ 1 });
	CHECK(negativeInf < BigInt{ -1 });
	CHECK(BigFloat{ 0 } == -0.0);
	CHECK(BigFloat{ "2.5" } > 2);
	CHECK(BigFloat{ "-2.5" } < -2);
	CHECK(BigFloat{ 3 } > BigFloat{ 2 });
}

TEST_CASE("BigFloat.rounded BigInt comparison")
{
	const BigInt n = BigInt{ 10 }.pow(200);
	const BigFloat f{ n };
	CHECK(f == n);
	CHECK(f == n + 1);
	CHECK(n + 1 == f);
	CHECK(f > -n);
	CHECK(-f < n);
	CHECK(BigFloat{ 0 } < n);
	CHECK(BigFloat{ 0 } > -n);
	CHECK(BigFloat{ 0 } == BigInt{ 0 });
}

namespace
{
	void CheckBigIntConversion(const BigInt& integer, const BigFloat& expected)
	{
		const BigFloat converted{ integer };
		CHECK(converted == expected);
		CHECK(static_cast<BigFloat>(integer) == expected);
		CHECK(integer.operator BigFloat() == expected);
		BigFloat assigned{ "nan" };
		CHECK(&(assigned = integer) == &assigned);
		CHECK(assigned == expected);
		assigned = std::numeric_limits<double>::infinity();
		assigned = integer;
		CHECK(assigned == expected);
		assigned = -std::numeric_limits<double>::infinity();
		assigned = integer;
		CHECK(assigned == expected);
		CHECK(expected == integer);
		CHECK(integer == expected);
		CHECK(expected.compare(integer) == std::partial_ordering::equivalent);
		CHECK((expected <=> integer) == std::partial_ordering::equivalent);
		CHECK((BigFloat{ 0 } + integer) == expected);
		CHECK((BigFloat{ 0 } - integer) == -expected);
		CHECK((BigFloat{ 1 } * integer) == expected);
		CHECK((integer + BigFloat{ 0 }) == expected);
		CHECK((integer - BigFloat{ 0 }) == expected);
		CHECK((integer * BigFloat{ 1 }) == expected);
		CHECK((integer / BigFloat{ 1 }) == expected);
		assigned = 0;
		CHECK((assigned += integer) == expected);
		assigned = 0;
		CHECK((assigned -= integer) == -expected);
		assigned = 1;
		CHECK((assigned *= integer) == expected);
		if (integer != 0)
		{
			CHECK((BigFloat{ 1 } / integer) == (BigFloat{ 1 } / expected));
			assigned = 1;
			CHECK((assigned /= integer) == (BigFloat{ 1 } / expected));
		}
		CHECK(BigFloat{ converted.to_string(0, std::ios_base::fmtflags{}) } == converted);
	}
}

TEST_CASE("BigFloat.BigInt exact conversion")
{
	for (const auto text : { "0", "1", "-1", "9223372036854775807", "9223372036854775808",
		"-9223372036854775808", "-9223372036854775809", "18446744073709551615",
		"-18446744073709551615", "18446744073709551616", "-18446744073709551616" })
	{
		CheckBigIntConversion(BigInt{ text }, BigFloat{ text });
	}
	for (const uint32 exponent : { 38u, 100u, 120u, 128u, 200u, 201u, 207u, 208u, 1000u })
	{
		const BigInt integer = BigInt{ 10 }.pow(exponent);
		const BigFloat expected{ "1e" + std::to_string(exponent) };
		CheckBigIntConversion(integer, expected);
		CheckBigIntConversion(-integer, -expected);
	}
	const std::string significant = ("1234567890" + std::string(89, '9') + "1");
	const BigInt exact{ significant + std::string(200, '0') };
	const BigFloat expected{ significant + "e200" };
	CheckBigIntConversion(exact, expected);
	CheckBigIntConversion(-exact, -expected);

	BigFloat source{ 1 };
	const BigFloat destination{ std::move(source) };
	source = BigInt{ 10 }.pow(200);
	CHECK(source == BigFloat{ "1e200" });
	CHECK(destination == 1);
}

TEST_CASE("BigFloat.BigInt decimal input agreement")
{
	std::mt19937_64 random{ 0xB16F10A7 };
	for (const size_t digits : { 19u, 20u, 21u, 38u, 39u, 100u, 120u, 121u, 127u, 128u, 129u,
		150u, 151u, 152u, 153u, 159u, 160u, 161u, 199u, 200u, 201u, 999u, 1000u, 10000u })
	{
		std::string text(digits, '0');
		text[0] = static_cast<char>('1' + (random() % 9));
		for (size_t index = 1; index < digits; ++index)
		{
			text[index] = static_cast<char>('0' + (random() % 10));
		}
		const BigInt integer{ text };
		const BigFloat expected{ text };
		CheckBigIntConversion(integer, expected);
		CheckBigIntConversion(-integer, -expected);
	}
}

TEST_CASE("BigFloat.BigInt truncation toward zero")
{
	// At this decimal alignment the backend retains 128 digits, including its guard digits.
	const std::string prefix(128, '9');
	const BigFloat expected{ prefix + "e32" };
	for (const char discardedDigit : { '0', '4', '5', '9' })
	{
		const BigInt integer{ prefix + std::string(32, discardedDigit) };
		CheckBigIntConversion(integer, expected);
		CheckBigIntConversion(-integer, -expected);
	}
	const BigInt power = BigInt{ 10 }.pow(200);
	CHECK(BigFloat{ power + 1 } == BigFloat{ "1e200" });
	CHECK(BigFloat{ power - 1 } < BigFloat{ "1e200" });
	CHECK(BigFloat{ -power - 1 } == BigFloat{ "-1e200" });
	CHECK(BigFloat{ -power + 1 } > BigFloat{ "-1e200" });
}

namespace
{
	template <class Float>
	void CheckNativeFloatConversion()
	{
		auto convert = [](const BigFloat& value)
		{
			const Float result = static_cast<Float>(value);
			if constexpr (std::is_same_v<Float, float>)
			{
				CHECK(value.asFloat() == result);
			}
			else
			{
				CHECK(value.asDouble() == result);
			}
			return result;
		};
		const Float infinity = std::numeric_limits<Float>::infinity();
		for (const Float value : { Float{ 0 }, Float{ 1.25 }, Float{ -2.5 },
			std::numeric_limits<Float>::denorm_min(), std::numeric_limits<Float>::min(),
			std::nextafter(std::numeric_limits<Float>::min(), Float{ 0 }),
			std::numeric_limits<Float>::max() })
		{
			CAPTURE(value);
			CHECK(convert(BigFloat{ value }) == value);
			CHECK(convert(BigFloat{ -value }) == -value);
		}
		CHECK(convert(BigFloat{ "inf" }) == infinity);
		CHECK(convert(BigFloat{ "-inf" }) == -infinity);
		CHECK(convert(BigFloat{ "1e10000" }) == infinity);
		CHECK(convert(BigFloat{ "-1e10000" }) == -infinity);
		CHECK(convert(BigFloat{ "1e-10000" }) == 0);
		const Float negativeUnderflow = convert(BigFloat{ "-1e-10000" });
		CHECK(negativeUnderflow == 0);
		CHECK(std::signbit(negativeUnderflow));
		CHECK(std::isnan(static_cast<Float>(BigFloat{ "nan" })));

		const BigFloat halfway{ std::is_same_v<Float, float>
			? "1.000000059604644775390625"
			: "1.00000000000000011102230246251565404236316680908203125" };
		const BigFloat epsilon{ "1e-100" };
		CHECK(convert(halfway) == Float{ 1 });
		CHECK(convert(halfway - epsilon) == Float{ 1 });
		CHECK(convert(halfway + epsilon) == std::nextafter(Float{ 1 }, infinity));
		CHECK(convert(-halfway - epsilon) == std::nextafter(Float{ -1 }, -infinity));

		using Bits = std::conditional_t<std::is_same_v<Float, float>, uint32, uint64>;
		std::mt19937_64 random{ 0xB16F10A7 };
		for (size_t index = 0; index < 512; ++index)
		{
			const Float value = std::bit_cast<Float>(static_cast<Bits>(random()));
			if (std::isfinite(value))
			{
				CAPTURE(value);
				CHECK(convert(BigFloat{ value }) == value);
			}
		}
	}
}

TEST_CASE("BigFloat.native floating conversion")
{
	CheckNativeFloatConversion<float>();
	CheckNativeFloatConversion<double>();
	CHECK(BigFloat{ "1e-308" }.asDouble() == 1e-308);
	CHECK(BigFloat{ "-1e-308" }.asDouble() == -1e-308);
	CHECK(std::isnan(BigFloat{ "nan" }.asFloat()));
	CHECK(std::isnan(BigFloat{ "nan" }.asDouble()));
}

TEST_CASE("BigFloat.long double conversion")
{
	using Limits = std::numeric_limits<long double>;
	for (const long double value : { 0.0L, 1.25L, -2.5L, Limits::denorm_min(), Limits::min(),
		std::nextafter(Limits::min(), 0.0L), Limits::max(), std::nextafter(1.0L, 2.0L) })
	{
		CAPTURE(value);
		CHECK(BigFloat{ value }.asLongDouble() == value);
		CHECK(BigFloat{ -value }.asLongDouble() == -value);
	}
	CHECK(BigFloat{ "1e-308" }.asLongDouble() == 1e-308L);
	CHECK(BigFloat{ "-1e-308" }.asLongDouble() == -1e-308L);
	CHECK(BigFloat{ "inf" }.asLongDouble() == Limits::infinity());
	CHECK(BigFloat{ "-inf" }.asLongDouble() == -Limits::infinity());
	CHECK(std::isnan(BigFloat{ "nan" }.asLongDouble()));
	CHECK(BigFloat{ "1e10000" }.asLongDouble() == Limits::infinity());
	CHECK(BigFloat{ "-1e10000" }.asLongDouble() == -Limits::infinity());
	CHECK(BigFloat{ "1e-10000" }.asLongDouble() == 0);
	const long double negativeUnderflow = BigFloat{ "-1e-10000" }.asLongDouble();
	CHECK(negativeUnderflow == 0);
	CHECK(std::signbit(negativeUnderflow));

	const BigFloat halfway = BigFloat{ 1 } + BigFloat{ std::ldexp(1.0L, -Limits::digits) };
	const BigFloat epsilon{ "1e-100" };
	CHECK(halfway.asLongDouble() == 1.0L);
	CHECK((halfway - epsilon).asLongDouble() == 1.0L);
	CHECK((halfway + epsilon).asLongDouble() == std::nextafter(1.0L, 2.0L));
	CHECK((-halfway - epsilon).asLongDouble() == std::nextafter(-1.0L, -2.0L));

	if constexpr (Limits::max_exponent > std::numeric_limits<double>::max_exponent)
	{
		for (const int32 exponent : { -12000, 12000 })
		{
			const long double value = std::ldexp(1.0L, exponent);
			CHECK(BigFloat{ value }.asLongDouble() == value);
			CHECK(BigFloat{ -value }.asLongDouble() == -value);
		}
	}
}

TEST_CASE("BigFloat.format precision and round trip")
{
	CHECK(BigFloat{ "1e-101" }.to_string() == "0");
	CHECK(BigFloat{ "1.2300" }.to_string() == "1.23");
	CHECK(BigFloat{ "1.23456" }.to_string(3) == "1.235");
	CHECK(BigFloat{ "1.23456" }.to_string(3, std::ios_base::scientific) == "1.235e+00");
	CHECK(BigFloat{ "1.23456" }.to_string(3, std::ios_base::fmtflags{}) == "1.23");
	for (const auto text : { "0", "-0", "1e-101", "-1e-1000", "1e10000", "inf", "-inf",
		"1.2345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789" })
	{
		const BigFloat value{ text };
		const std::string encoded = value.to_string(0, std::ios_base::fmtflags{});
		CHECK(encoded.size() < 160);
		CHECK(BigFloat{ encoded } == value);
		CHECK(BigFloat{ value.str(0, std::ios_base::fmtflags{}) } == value);
	}
	const BigFloat fraction = BigFloat{ 1 } / 7;
	CHECK(BigFloat{ fraction.to_string(0, std::ios_base::fmtflags{}) } == fraction);
	CHECK(BigFloat{ BigFloat{ "nan" }.to_string(0, std::ios_base::fmtflags{}) }.isNaN());
	CHECK_THROWS(BigFloat{ "invalid" });
}

TEST_CASE("BigFloat.zero division and recovery")
{
	for (const int32 number : { -7, 0, 7 })
	{
		auto check = [&](const auto& zero)
		{
			BigFloat value{ number };
			const BigFloat result = value / zero;
			value /= zero;
			if (number == 0)
			{
				CHECK(result.isNaN());
				CHECK(value.isNaN());
			}
			else
			{
				CHECK(result.isInf());
				CHECK(value == result);
				CHECK(result.sign() == ((number < 0) ? -1 : 1));
			}
			value = "1.25";
			CHECK(value == 1.25);
		};
		check(0);
		check(0u);
		check(0.0);
		check(BigInt{ 0 });
		check(BigFloat{ 0 });
	}
	for (const std::string_view text : { "nan", "inf", "-inf" })
	{
		auto check = [&](const auto zero)
		{
			BigFloat value{ text };
			value /= zero;
			if (text == "nan")
			{
				CHECK(value.isNaN());
			}
			else
			{
				CHECK(value == BigFloat{ text });
			}
		};
		check(0);
		check(0u);
	}
	for (const int64 divisor : { int64{ -7 }, int64{ -1 }, int64{ 1 }, int64{ 7 }, std::numeric_limits<int64>::min() })
	{
		BigFloat value{ -42 };
		value /= divisor;
		CHECK(value.asDouble() == (-42.0 / static_cast<double>(divisor)));
	}
	for (const uint64 divisor : { uint64{ 1 }, uint64{ 7 }, std::numeric_limits<uint64>::max() })
	{
		BigFloat value{ -42 };
		value /= divisor;
		CHECK(value.asDouble() == (-42.0 / static_cast<double>(divisor)));
	}
	BigFloat value{ 7 };
	CHECK((7 / BigFloat{ 0 }).isInf());
	CHECK((BigInt{ 0 } / BigFloat{ 0 }).isNaN());
	value /= value;
	CHECK(value == 1);
}

TEST_CASE("BigFloat.special value strings")
{
	BigFloat value;
	for (const std::string_view text : { "nan", "+NaN", "-NAN" })
	{
		CAPTURE(text);
		CHECK(BigFloat{ text }.isNaN());
		value = String{ text.begin(), text.end() };
		CHECK(value.isNaN());
	}

	for (const std::string_view text : { "inf", "-INF", "+infinity", "-INFINITY" })
	{
		CAPTURE(text);
		const BigFloat expected{ text };
		CHECK(expected.isInf());
		CHECK(expected.sign() == (text.starts_with('-') ? -1 : 1));
		value = String{ text.begin(), text.end() };
		CHECK(value == expected);
	}

	CHECK(BigFloat{ std::string_view{ "nanX", 3 } }.isNaN());
	CHECK(BigFloat{ std::string_view{ "nan\0x", 5 } }.isNaN());
	value = StringView{ U"-inf\0e2", 7 };
	CHECK(value.isInf());
	CHECK(value.sign() == -1);
}

TEST_CASE("BigFloat.string parsing and recovery")
{
	CHECK(BigFloat{ std::string_view{ "1.25x", 4 } } == 1.25);
	CHECK(BigFloat{ StringView{ U"1.25x", 4 } } == 1.25);
	CHECK(BigFloat{ std::string_view{ "12\0x", 4 } } == 12);
	CHECK(BigFloat{ "+12" } == 12);
	CHECK(BigFloat{ "012" } == 12);
	CHECK(BigFloat{ ".5" } == 0.5);
	CHECK(BigFloat{ "1." } == 1);
	CHECK(BigFloat{ "0e1" } == 0);
	CHECK(BigFloat{ "1e1" } == 10);
	CHECK(BigFloat{ "-.5E+2" } == -50);
	BigFloat number{ 5 };
	number = U"+012";
	CHECK(number == 12);
	number = U"+1.25e-1";
	CHECK(number == 0.125);
	number = StringView{ U"12\0x", 4 };
	CHECK(number == 12);
	const BigFloat large{ "-1.25e1000" };
	const auto checkFailure = [&]<class Exception>(const std::string_view text)
	{
		CAPTURE(text);
		const String wide{ text.begin(), text.end() };
		CHECK_THROWS_AS(BigFloat{ text }, Exception);
		CHECK_THROWS_AS(BigFloat{ StringView{ wide } }, Exception);
		BigFloat a{ 123 }, b{ large };
		CHECK_THROWS_AS(a = text, Exception);
		CHECK_THROWS_AS(b = StringView{ wide }, Exception);
		CHECK(a == 123);
		CHECK(b == large);
		a = 5;
		b = 6;
		CHECK(a == 5);
		CHECK(b == 6);
		const BigFloat moved{ std::move(a) };
		CHECK_THROWS_AS(a = text, Exception);
		a = U"7";
		CHECK(a == 7);
		CHECK(moved == 5);
	};

	for (const std::string_view text : { "", "+", "-", ".", "+.", "-.", "e1", "E+2", "-e1", ".e2" })
	{
		checkFailure.operator()<std::invalid_argument>(text);
	}
	checkFailure.operator()<std::invalid_argument>(std::string_view{ ".\0" "5", 3 });
	for (const std::string_view text : { " 12", "12 ", "xyz", "123x", "0xGG", "1e", "e+", "error", ".e-", "1.2.3", "123456789012345678901234567890x",
		"nanX", "NaN(1)", "-NAN ", "+nane1", "infe2", "-INFE+3", "infinitye0", "+INFINITYx", "nAn", "Infinity" })
	{
		checkFailure.operator()<std::runtime_error>(text);
	}
}
