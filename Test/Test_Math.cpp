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
# include <limits>

TEST_CASE("Math::AbsDiff")
{
	static_assert(Math::AbsDiff('a', 'b') == 1);
	static_assert(Math::AbsDiff(U'z', u'a') == 25);
	static_assert(Math::AbsDiff(-1, U'A') == 66);
	static_assert(Math::AbsDiff(L'A', -1) == 66);
	static_assert(Math::AbsDiff(u8'0', u8'9') == 9);
	static_assert(not std::is_invocable_v<decltype(Math::AbsDiff), int, bool>);
	static_assert(not std::is_invocable_v<decltype(Math::AbsDiff), bool, bool>);

	static_assert(std::same_as<decltype(Math::AbsDiff(int8{}, int8{})), int>);
	static_assert(std::same_as<decltype(Math::AbsDiff(int32{}, int32{})), uint32>);
	static_assert(Math::AbsDiff(int8{ -1 }, int8{ 2 }) == 3);
	static_assert(Math::AbsDiff(int16{ 32767 }, int16{ -32768 }) == 65535);
	static_assert(Math::AbsDiff(std::numeric_limits<int64>::min(), std::numeric_limits<int64>::max()) == std::numeric_limits<uint64>::max());
	static_assert(Math::AbsDiff(3u, -4) == 7u);
	static_assert(Math::AbsDiff(1.5, -2) == 3.5);
	static_assert(Math::AbsDiff(1.5L, true) == 0.5L);
	static_assert(noexcept(Math::AbsDiff('a', 'b')));

	for (const int8 x : { int8{ -128 }, int8{ -1 }, int8{ 0 }, int8{ 127 } })
	{
		CHECK(Math::AbsDiff(x, int8{ 1 }) == s3d::AbsDiff(x, int8{ 1 }));
		CHECK(Math::AbsDiff(int8{ 1 }, x) == s3d::AbsDiff(x, int8{ 1 }));
	}
}

TEST_CASE("Math::ClampAngle")
{
	static_assert(std::same_as<decltype(Math::ClampAngle(1, 0, 2)), double>);
	static_assert(std::same_as<decltype(Math::ClampAngle(1.0f, 0, 2)), double>);
	static_assert(std::same_as<decltype(Math::ClampAngle(1.0f, 0.0f, 2.0f)), float>);
	static_assert(not std::is_invocable_v<decltype(Math::ClampAngle), bool, int, int>);
	static_assert(noexcept(Math::ClampAngle(1, 0, 2)));

	CHECK(Math::ClampAngle(1, 0, 2) == 1.0);
	CHECK(Math::ClampAngle(-2, -1, 1u) == -1.0);
	CHECK(Math::ClampAngle(3.0f, 0, 2.0) == 2.0);
	CHECK(Math::ClampAngle(0.5, false, 1.0f) == 0.5);
	CHECK(Math::ClampAngle(Math::TwoPi + 1.5, 0, 1) == Test::Approx(Math::TwoPi + 1));
	CHECK(Math::ClampAngle(-Math::TwoPi - 1.5, -1, 0) == Test::Approx(-Math::TwoPi - 1));
}
