//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("Effect.scene_delta_is_applied_per_call")
{
	Effect effect;
	Array<double> ages;
	effect.add([&](double t) { ages << t; return true; });
	REQUIRE(System::Update());
	REQUIRE(System::Update());
	const double dt = Scene::DeltaTime();
	effect.update(0s);
	effect.update();
	effect.update();
	CHECK(ages == Array<double>{ 0.0, dt, (dt * 2) });
}

TEST_CASE("Effect.fixed_steps_count_only_time_since_addition")
{
	Effect effect{ SortingEnabled::No };
	const Effect shared = effect;
	Array<double> ages;
	const auto first = [&](double t) { ages << t; return true; };
	effect.advance(10ms).add(first);
	shared.advance(0.01).add([&, count = std::make_unique<int>(0)](double t)
	{
		ages << t;
		return (++*count < 2);
	});
	CHECK(ages.isEmpty());
	shared.update(0s);
	CHECK(ages == Array<double>{ 0.01, 0.0 });
	effect.update(0.0);
	CHECK(ages == Array<double>{ 0.01, 0.0, 0.01, 0.0 });
	CHECK(shared.size() == 1);
	effect.advance(2s);
	shared.clear();
	effect.add(first).update(125ms);
	CHECK(ages.back() == 0.125);
}

TEST_CASE("Effect.pause_and_speed_apply_when_time_is_supplied")
{
	Effect effect;
	Array<double> ages;
	effect.add([&](double t) { ages << t; return true; });
	effect.advance(0.125).setSpeed(2).advance(125ms);
	effect.pause();
	effect.advance(1s).update(1.0);
	effect.resume();
	effect.setSpeed(0.5);
	CHECK_THROWS_AS(effect.advance(-1ms), Error);
	CHECK_THROWS_AS(effect.update(-0.25), Error);
	effect.update(250ms);
	CHECK(ages == Array<double>{ 0.375, 0.5 });
}

TEST_CASE("Effect.initial_age_sort_order_and_lifetime")
{
	struct Probe : IEffect
	{
		Array<double>& ages;
		double order;

		Probe(Array<double>& out, double priority) : ages{ out }, order{ priority } {}
		bool update(double t) override { ages << t; return true; }
		double getOrder() const noexcept override { return order; }
	};

	Array<double> ages;
	Effect effect{ 1s };
	effect.add<Probe>(ages, 2.0).advance(250ms);
	effect.add(std::make_unique<Probe>(ages, 1.0), 0.5);
	effect.add(std::make_unique<Probe>(ages, 3.0), 1.0);
	CHECK(effect.size() == 2);
	effect.update(0s);
	CHECK(ages == Array<double>{ 0.5, 0.25 });
	effect.advance(0.5);
	CHECK(effect.size() == 2);
	effect.update(0s);
	CHECK(ages == Array<double>{ 0.5, 0.25, 0.75 });
	CHECK(effect.size() == 1);
}

TEST_CASE("Effect.deferred_add_and_clear")
{
	Effect effect{ SortingEnabled::No };
	Array<double> ages;
	effect.add([&](double)
	{
		effect.add([&](double t)
		{
			ages << t;
			effect.add([](double) { return true; });
			effect.clear();
			return true;
		});
		return false;
	});
	effect.update(1s);
	CHECK(ages.isEmpty());
	CHECK(effect.size() == 1);
	effect.advance(125ms).update(125ms);
	CHECK(ages == Array<double>{ 0.25 });
	CHECK(effect.isEmpty());
}

TEST_CASE("Effect.rejects_reentrancy_and_recovers_after_callback_exception")
{
	Effect effect{ SortingEnabled::No };
	const Effect shared = effect;
	Array<double> ages;
	effect.add([](double) { return false; });
	effect.add([&](double t) { ages << t; return true; });
	effect.add([&, first = true](double) mutable
	{
		if (std::exchange(first, false))
		{
			CHECK_THROWS_AS(shared.advance(1s), Error);
			CHECK_THROWS_AS(shared.update(1s), Error);
			throw std::runtime_error{ "callback" };
		}
		return false;
	});
	CHECK_THROWS_AS(effect.update(250ms), std::runtime_error);
	effect.advance(250ms).update(0s);
	CHECK(ages == Array<double>{ 0.25, 0.5 });
	CHECK(effect.size() == 1);
}

TEST_CASE("Effect.update_keeps_group_alive_after_release")
{
	Effect effect{ SortingEnabled::No };
	bool finished = false;
	effect.add([&](double) { effect.release(); return false; });
	effect.add([&](double) { finished = true; return false; });
	effect.update(0s);
	CHECK(finished);
	CHECK(effect.id().isNull());
}

TEST_CASE("Effect.callback_can_own_another_group")
{
	const auto calls = std::make_shared<int>(0);
	Effect outer;
	{
		Effect inner;
		inner.add([calls](double) { ++*calls; return true; });
		outer.add([inner](double) { inner.update(0s); return true; });
	}
	outer.update(0s);
	CHECK(*calls == 1);
	outer.release();
	CHECK(calls.use_count() == 1);
}
