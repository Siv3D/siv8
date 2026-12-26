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
# include <cmath>
# include <limits>

TEST_CASE("FloatFormatter.rounding")
{
	CHECK(ToFixed(2.5, 0) == U"3");
	CHECK(ToString(-1.25, 1) == U"-1.3");
	CHECK(ToFixed(std::nextafter(0.125, 0.0), 2) == U"0.12");
	CHECK(ToFixed(0.125, 2) == U"0.13");
	CHECK(ToFixed(std::nextafter(0.125, 1.0), 2) == U"0.13");
	CHECK(ToFixed(0.15, 1) == U"0.1");
	CHECK(ToFixed(0.15f, 1) == U"0.2");
	CHECK(ToFixed(2.675, 2) == U"2.67");
	CHECK(ToString(9.999, 2) == U"10");
	CHECK(ThousandSeparate(999.999, 2, FixDecimalPlaces::Yes) == U"1,000.00");
}

TEST_CASE("FloatFormatter.precision")
{
	CHECK(ToString(123.5, 4) == U"123.5");
	CHECK(ToFixed(123.5, 4) == U"123.5000");

	// 2^-(p+1) lies exactly halfway between two decimals at precision p.
	CHECK(ToFixed(0x1p-5, 4) == U"0.0313");
	CHECK(ToFixed(0x1p-6, 5) == U"0.01563");
	CHECK(ToFixed(0x1p-19, 18) == U"0.000001907348632813");
	CHECK(ToFixed(0x1p-20, 19) == U"0.0000009536743164063");
	CHECK(ToFixed(0x1p-21, 20) == U"0.00000047683715820313");
	CHECK(ToFixed(-0x1p-22, 21) == U"-0.000000238418579101563");
	CHECK(ToFixed(3 * 0x1p-22, 21) == U"0.000000715255737304688");

	CHECK(ToFixed(0.9375, 19) == U"0.9375000000000000000");
	CHECK(ToFixed(std::nextafter(1.0, 0.0), 20) == U"0.99999999999999988898");
	CHECK(ToFixed(0.5, 100) == (U"0.5" + String(99, U'0')));
	CHECK(ToString(0.5, 100) == U"0.5");
	CHECK(ToFixed(std::nextafter(0x1p64, 0.0), 2) == U"18446744073709549568.00");
	CHECK(ToFixed(0x1p64, 2) == U"18446744073709551616.00");
}

TEST_CASE("FloatFormatter.zero")
{
	CHECK(ToFixed(0.0, 0) == U"0");
	CHECK(ToFixed(-0.0, 2) == U"0.00");
	CHECK(ToString(-0.0, 2) == U"0");
	CHECK(ToFixed(0.0, 100) == (U"0." + String(100, U'0')));
	CHECK(ToFixed(-0.0, 101) == U"0");
	CHECK(ToFixed(-0.001, 2) == U"-0.00");
	CHECK(ToString(-0.001, 2) == U"0");
	CHECK(ToFixed(-0.1, 0) == U"0");
	CHECK(ToFixed(std::numeric_limits<double>::denorm_min(), 4) == U"0.0000");
}

TEST_CASE("FloatFormatter.limits_and_special_values")
{
	using Limits = std::numeric_limits<double>;

	CHECK(ToFixed(1.25, -1) == U"1.25");
	CHECK(ToString(1.25, std::numeric_limits<int32>::min()) == U"1.25");
	CHECK(ToFixed(1.25, 101) == U"1.25");
	CHECK(ToFixed(1e60, 2) == (U"1" + String(60, U'0')));
	CHECK(ToFixed(-Limits::max(), 0) == (U"-17976931348623157" + String(292, U'0')));
	CHECK(ToString(-Limits::denorm_min(), 101) == (U"-0." + String(323, U'0') + U'5'));
	CHECK(ToFixed(Limits::infinity(), 2) == U"inf");
	CHECK(ToString(-Limits::infinity(), 2) == U"-inf");
	CHECK(ToFixed(-Limits::quiet_NaN(), 2) == U"nan");
}
