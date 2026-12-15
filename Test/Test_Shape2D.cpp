//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------
# include "Siv3DTest.hpp"

TEST_CASE("Shape2D.Squircle.quality")
{
	const auto check = [](const uint32 quality, const size_t count)
	{
		CAPTURE(quality);
		const Shape2D shape = Shape2D::Squircle(10, { 3, 5 }, quality);
		REQUIRE(shape.vertices().size() == count);
		REQUIRE(shape.indices().size() == (count - 2));
		CHECK(shape.boundingRect() == RectF{ -7, -5, 20, 20 });
		CHECK(shape.vertices().front() == Float2{ 3, -5 });
		CHECK(shape.vertices()[count / 4] == Float2{ 13, 5 });
		CHECK(shape.vertices()[count / 2] == Float2{ 3, 15 });
		CHECK(shape.vertices()[count * 3 / 4] == Float2{ -7, 5 });

		for (size_t i = 0; i < shape.indices().size(); ++i)
		{
			const auto& t = shape.indices()[i];
			if ((t.i0 != 0) || (t.i1 != (i + 1)) || (t.i2 != (i + 2)))
			{
				CAPTURE(i, t.i0, t.i1, t.i2);
				FAIL("Unexpected triangle fan index");
			}
		}
	};

	check(1, 8);
	check(8, 8);
	check(9, 16);
	check(24, 24);
	check(65528, 65528);
}

TEST_CASE("Shape2D.Squircle.empty")
{
	for (const uint32 quality : { 0u, 65529u, 65535u, 65536u, 0xFFFFFFFFu })
	{
		CAPTURE(quality);
		const Shape2D shape = Shape2D::Squircle(10, { 3, 5 }, quality);
		CHECK(shape.vertices().isEmpty());
		CHECK(shape.indices().isEmpty());
	}

	CHECK(Shape2D::Squircle(0, {}, 8).vertices().isEmpty());
	CHECK(Shape2D::Squircle(-1, {}, 8).vertices().isEmpty());
}
