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

namespace
{
	using Coordinates = std::array<int32, 3>;

	Array<Coordinates> Collect3D(const auto& range)
	{
		Array<Coordinates> result;
		for (const Point3D p : range)
		{
			REQUIRE(result.size() < 32);
			result.push_back({ p.x, p.y, p.z });
		}
		return result;
	}
}

TEST_CASE("Step3D.order_and_reverse")
{
	constexpr Size3D n{ 2, 2, 2 };
	const Array<Coordinates> expected{
		{ 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 },
		{ 0, 0, 1 }, { 1, 0, 1 }, { 0, 1, 1 }, { 1, 1, 1 },
	};
	const auto range = step(n);
	static_assert(std::ranges::forward_range<decltype(range)>);
	CHECK(Collect3D(range) == expected);
	CHECK(Collect3D(range) == expected);
	CHECK(Collect3D(step_backward(n)) == expected.reversed());

	auto it = range.begin();
	const auto old = it++;
	CHECK((*old).x == 0);
	CHECK((*it).x == 1);
	CHECK((*++it).y == 1);
}

TEST_CASE("Step3D.start_and_stride")
{
	constexpr Point3D start{ 1, 5, 9 };
	constexpr Size3D n{ 2, 1, 2 };
	CHECK(Collect3D(step(start, n)) == Array<Coordinates>{
		{ 1, 5, 9 }, { 2, 5, 9 }, { 1, 5, 10 }, { 2, 5, 10 } });

	const auto range = step(start, Size3D{ 2, 2, 2 }, Size3D{ -2, 3, -5 });
	CHECK(Collect3D(range) == Array<Coordinates>{
		{ 1, 5, 9 }, { -1, 5, 9 }, { 1, 8, 9 }, { -1, 8, 9 },
		{ 1, 5, 4 }, { -1, 5, 4 }, { 1, 8, 4 }, { -1, 8, 4 } });
	CHECK(Collect3D(step(start, Size3D{ 1, 2, 1 }, Size3D{})) == Array<Coordinates>{ { 1, 5, 9 }, { 1, 5, 9 } });
}

TEST_CASE("Step3D.empty_axes")
{
	constexpr Point3D start{ 4, 5, 6 };
	for (const int32 bad : { 0, -1, std::numeric_limits<int32>::min() })
	{
		for (const Size3D n : { Size3D{ bad, 2, 2 }, Size3D{ 2, bad, 2 }, Size3D{ 2, 2, bad } })
		{
			CAPTURE(n);
			CHECK(std::ranges::empty(step(n)));
			CHECK(std::ranges::empty(step(start, n)));
			CHECK(std::ranges::empty(step(start, n, Size3D{ 1, -1, 2 })));
			CHECK(std::ranges::empty(step_backward(n)));
		}
	}
}

TEST_CASE("Step3D.representable_endpoints")
{
	constexpr int32 hi = std::numeric_limits<int32>::max();
	constexpr int32 lo = std::numeric_limits<int32>::min();
	CHECK(Collect3D(step(Point3D{ hi, hi, hi }, Size3D{ 1, 1, 1 })) == Array<Coordinates>{ { hi, hi, hi } });
	CHECK(Collect3D(step(Point3D{ lo, 0, 0 }, Size3D{ 3, 1, 1 }, Size3D{ hi, 1, 1 }))
		== Array<Coordinates>{ { lo, 0, 0 }, { -1, 0, 0 }, { hi - 1, 0, 0 } });
}
