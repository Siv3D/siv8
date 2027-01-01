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
# include <array>

namespace
{
	static_assert(Morton::Encode2D32(1, 2) == 9);
	static_assert(Morton::Decode2D32(Morton::Encode2D32(Point{ -1, -2 })) == Point{ 65535, 65534 });
	static_assert(Morton::Encode2D64(0, 0x80000000u) == (uint64{ 1 } << 63));
	static_assert(Morton::Decode2D64(Morton::Encode2D64(Point{ -1, -2 })) == Point{ -1, -2 });
	static_assert(Morton::Encode3D32(1024, 1024, 1024) == 0xC0000000u);
	static_assert(Morton::Decode3D32(Morton::Encode3D32(Point3D{ -1, -1, -1 })).z == 1023);
	static_assert(Morton::Encode3D64(1u << 21, 0, 0) == (uint64{ 1 } << 63));
	static_assert(Morton::Decode3D64(Morton::Encode3D64(Point3D{ -1, -1, -1 })).x == 0x3FFFFF);

	// Pick one source bit per output bit. The 32-bit code is the low half.
	template <size_t N>
	uint64 Interleave(const std::array<uint32, N>& coordinates)
	{
		uint64 code = 0;
		for (size_t i = 0; i < 64; ++i)
		{
			const uint64 bit = ((coordinates[i % N] >> (i / N)) & 1u);
			code |= (bit << i);
		}
		return code;
	}
}

TEST_CASE("Morton.2D")
{
	const auto check = [](const uint32 x, const uint32 y)
	{
		CAPTURE(x, y);
		const uint64 code64 = Interleave(std::array{ x, y });
		const uint32 code32 = static_cast<uint32>(code64);
		const Point p{ x, y };
		CHECK(Morton::Encode2D32(static_cast<uint16>(x), static_cast<uint16>(y)) == code32);
		CHECK(Morton::Encode2D32(p) == code32);
		CHECK(Morton::Decode2D32(code32) == Point{ x & 0xFFFFu, y & 0xFFFFu });
		CHECK(Morton::Encode2D64(x, y) == code64);
		CHECK(Morton::Encode2D64(p) == code64);
		CHECK(Morton::Decode2D64(code64) == p);
	};

	check(0, 0);
	check(0xFFFFFFFFu, 0xFFFFFFFFu);
	check(0x89ABCDEFu, 0x12345678u);
	for (uint32 bit = 1; bit; bit <<= 1)
	{
		check(bit, 0);
		check(0, bit);
	}
}

TEST_CASE("Morton.3D")
{
	const auto check = [](const uint32 x, const uint32 y, const uint32 z)
	{
		CAPTURE(x, y, z);
		const uint64 code64 = Interleave(std::array{ x, y, z });
		const uint32 code32 = static_cast<uint32>(code64);
		const Point3D p{ x, y, z };
		CHECK(Morton::Encode3D32(static_cast<uint16>(x), static_cast<uint16>(y), static_cast<uint16>(z)) == code32);
		CHECK(Morton::Encode3D32(p) == code32);
		CHECK(Morton::Encode3D64(x, y, z) == code64);
		CHECK(Morton::Encode3D64(p) == code64);

		const Point3D a = Morton::Decode3D32(code32);
		CHECK(a.x == static_cast<int32>(x & 0x7FFu));
		CHECK(a.y == static_cast<int32>(y & 0x7FFu));
		CHECK(a.z == static_cast<int32>(z & 0x3FFu));
		const Point3D b = Morton::Decode3D64(code64);
		CHECK(b.x == static_cast<int32>(x & 0x3FFFFFu));
		CHECK(b.y == static_cast<int32>(y & 0x1FFFFFu));
		CHECK(b.z == static_cast<int32>(z & 0x1FFFFFu));
	};

	check(0, 0, 0);
	check(0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu);
	check(0x89ABCDEFu, 0x12345678u, 0xFEDCBA98u);
	for (uint32 bit = 1; bit; bit <<= 1)
	{
		check(bit, 0, 0);
		check(0, bit, 0);
		check(0, 0, bit);
	}
}
