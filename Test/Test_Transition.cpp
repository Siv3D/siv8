//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include <Siv3D/Transition.hpp>
# include "Siv3DTest.hpp"

TEST_CASE("Transition.reverse_midway")
{
	constexpr auto halfway = []
	{
		Transition door{ 400ms, 200ms };
		door.update(true, 200ms);
		return door;
	}();
	static_assert(halfway.value() == 0.5);
	static_assert(halfway.easeOut(Easing::Quad) == 0.75);

	auto door = halfway;
	door.update(false, 0.05);
	CHECK(door.value() == 0.25);
	CHECK(door.easeOut(Easing::Quad) == 0.4375);
	door.update(true, 100ms);
	CHECK(door.easeOut(Easing::Quad) == halfway.easeOut(Easing::Quad));
	door.update(false, 100ms);
	CHECK(door.isZero());
}

TEST_CASE("Transition.fixed_step_endpoints")
{
	for (const int32 hz : { 30, 60, 120 })
	{
		CAPTURE(hz);
		const Duration dt{ 1.0 / hz };
		Transition hover;
		for (int32 i = 1; i < (hz / 5); ++i)
		{
			hover.update(true, dt);
		}
		CHECK_FALSE(hover.isOne());
		hover.update(true, dt);
		CHECK(hover.isOne());
		CHECK(hover.value() == 1.0);

		for (int32 i = 1; i < (hz / 10); ++i)
		{
			hover.update(false, dt);
		}
		CHECK_FALSE(hover.isZero());
		hover.update(false, dt);
		CHECK(hover.isZero());
		CHECK(hover.value() == 0.0);
	}

	Transition slow{ 600s, 600s };
	for (int32 i = 0; i < (600 * 120); ++i)
	{
		slow.update(true, (120_Hz).period());
	}
	CHECK(slow.isOne());
}

TEST_CASE("Transition.pause_near_endpoints")
{
	Transition t{ 1s, 1s };
	constexpr double step = 1e-13;
	t.update(true, step);
	t.update(false, 0s);
	CHECK(t.value() == step);
	t.update(false, -10ms);
	CHECK(t.value() == step);
	t.update(false, (step * 0.5));
	CHECK(t.value() == (step * 0.5));
	t.reset(1.0);
	t.update(false, step);
	t.update(true, 0.0);
	CHECK(t.value() == (1.0 - step));
	t.update(true, (step * 0.5));
	CHECK_FALSE(t.isOne());
}

TEST_CASE("Transition.instant_and_reset")
{
	Transition t{ 0s, 0s, -1.0 };
	CHECK(t.isZero());
	t.update(true, 0s);
	CHECK(t.isOne());
	t.update(false, 0.0);
	CHECK(t.isZero());
	t.reset(2.0);
	CHECK(t.isOne());
	t.reset();
	CHECK(t.isZero());
}
