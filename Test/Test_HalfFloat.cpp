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
# include <sstream>

namespace
{
	constexpr HalfFloat FromHalfBits(const uint16 bits)
	{
		HalfFloat h;
		h.setBits(bits);
		return h;
	}

	static_assert(sizeof(HalfFloat) == sizeof(uint16));
	static_assert(HalfFloat{}.isZero());
	static_assert((-HalfFloat{}).signBit());
	static_assert(FromHalfBits(0xFC00).isInfinity());
	static_assert(FromHalfBits(0x7E01).isNaN());
	static_assert(FromHalfBits(0xBC00).abs().getBits() == 0x3C00);
}

TEST_CASE("HalfFloat.construction_and_conversion")
{
	HalfFloat h{ 1 };
	CHECK(h.getBits() == 0x3C00);
	CHECK(&(h = -1.5f) == &h);
	CHECK(h.asFloat() == -1.5f);
	CHECK(h.signBit());
	CHECK((+h).getBits() == 0xBE00);
	CHECK((-h).getBits() == 0x3E00);
	CHECK(h.abs() == -h);
	CHECK(&(h = 0.25) == &h);
	CHECK(static_cast<float>(h) == 0.25f);
	CHECK(HalfFloat{ 65504 }.getBits() == 0x7BFF);
	CHECK(HalfFloat{ 0x1p-14f }.getBits() == 0x0400);
	CHECK(HalfFloat{ 0x1p-24f }.getBits() == 1);
	CHECK(HalfFloat{ 0x1p-26f }.isZero());
	CHECK(HalfFloat{ 65536 }.isInfinity());
	CHECK(HalfFloat{ std::numeric_limits<float>::quiet_NaN() }.isNaN());
}

TEST_CASE("HalfFloat.all_bit_patterns")
{
	for (uint32 bits = 0; bits < 65536; ++bits)
	{
		const auto h = FromHalfBits(static_cast<uint16>(bits));
		const auto magnitude = (bits & 0x7FFFu);
		const bool nan = (magnitude > 0x7C00);
		if ((h.getBits() != bits) || (h.signBit() != (bits >= 0x8000))
			|| (h.isZero() != (magnitude == 0)) || (h.isInfinity() != (magnitude == 0x7C00))
			|| (h.isNaN() != nan) || (h.abs().getBits() != magnitude)
			|| ((-h).getBits() != (bits ^ 0x8000))
			|| (nan ? (not std::isnan(h.asFloat())) : (HalfFloat{ h.asFloat() }.getBits() != bits)))
		{
			CAPTURE(bits);
			FAIL("Unexpected binary16 classification, sign or round trip");
		}
	}
	SUCCEED();
}

TEST_CASE("HalfFloat.comparison_and_hash")
{
	constexpr uint16 patterns[]{ 0xFC00, 0xC000, 0xBC00, 0x8000, 0, 1, 0x3C00, 0x4000, 0x7C00, 0x7E01 };
	for (const uint16 a : patterns)
	{
		for (const uint16 b : patterns)
		{
			CAPTURE(a, b);
			const HalfFloat x = FromHalfBits(a), y = FromHalfBits(b);
			const float fx = x, fy = y;
			CHECK((x == y) == (fx == fy));
			CHECK((x != y) == (fx != fy));
			CHECK((x < y) == (fx < fy));
			CHECK((x <= y) == (fx <= fy));
			CHECK((x > y) == (fx > fy));
			CHECK((x >= y) == (fx >= fy));
		}
	}

	const HalfFloat zero{ 0.0f }, negative{ -0.0f };
	CHECK(negative.getBits() == 0x8000);
	CHECK(zero.hash() == negative.hash());
	CHECK(std::hash<HalfFloat>{}(zero) == std::hash<HalfFloat>{}(negative));
	const HashSet<HalfFloat> keys{ zero };
	CHECK(keys.contains(negative));
}

TEST_CASE("HalfFloat.format_and_streams")
{
	const HalfFloat value{ -1.25f };
	CHECK(Format(value) == U"-1.25");
	std::stringstream stream;
	stream << value;
	CHECK(stream.str() == "-1.25");
	HalfFloat read{};
	REQUIRE(static_cast<bool>(stream >> read));
	CHECK(read == value);
	std::istringstream invalid{ "invalid" };
	CHECK_FALSE(static_cast<bool>(invalid >> read));
	CHECK(read == value);
}
