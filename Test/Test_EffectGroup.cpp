//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("EffectGroup.scene_delta_is_applied_per_call")
{
	EffectGroup effects;
	Array<double> ages;
	effects.add([&](double t) { ages << t; return true; });
	REQUIRE(System::Update());
	REQUIRE(System::Update());
	const double dt = Scene::DeltaTime();
	effects.update(0s);
	effects.update();
	effects.update();
	CHECK(ages == Array<double>{ 0.0, dt, (dt * 2) });
}

TEST_CASE("EffectGroup.fixed_steps_count_only_time_since_addition")
{
	EffectGroup effects{ SortingEnabled::No };
	const EffectGroup shared = effects;
	Array<double> ages;
	const auto first = [&](double t) { ages << t; return true; };
	effects.advance(10ms).add(first);
	shared.advance(0.01).add([&, count = std::make_unique<int32>(0)](double t)
	{
		ages << t;
		return (++*count < 2);
	});
	CHECK(ages.isEmpty());
	shared.update(0s);
	CHECK(ages == Array<double>{ 0.01, 0.0 });
	effects.update(0.0);
	CHECK(ages == Array<double>{ 0.01, 0.0, 0.01, 0.0 });
	CHECK(shared.size() == 1);
	effects.advance(2s);
	shared.clear();
	effects.add(first).update(125ms);
	CHECK(ages.back() == 0.125);
}

TEST_CASE("EffectGroup.pause_and_speed_apply_when_time_is_supplied")
{
	EffectGroup effects;
	Array<double> ages;
	effects.add([&](double t) { ages << t; return true; });
	effects.advance(0.125).setSpeed(2).advance(125ms);
	effects.pause();
	effects.advance(1s).update(1.0);
	effects.resume();
	effects.setSpeed(0.5);
	CHECK_THROWS_AS(effects.advance(-1ms), Error);
	CHECK_THROWS_AS(effects.update(-0.25), Error);
	effects.update(250ms);
	CHECK(ages == Array<double>{ 0.375, 0.5 });
}

TEST_CASE("EffectGroup.initial_age_sort_order_and_lifetime")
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
	EffectGroup effects{ 1s };
	effects.add<Probe>(ages, 2.0).advance(250ms);
	effects.add(std::make_unique<Probe>(ages, 1.0), 0.5);
	effects.add(std::make_unique<Probe>(ages, 3.0), 1.0);
	CHECK(effects.size() == 2);
	effects.update(0s);
	CHECK(ages == Array<double>{ 0.5, 0.25 });
	effects.advance(0.5);
	CHECK(effects.size() == 2);
	effects.update(0s);
	CHECK(ages == Array<double>{ 0.5, 0.25, 0.75 });
	CHECK(effects.size() == 1);
}

TEST_CASE("EffectGroup.deferred_add_and_clear")
{
	EffectGroup effects{ SortingEnabled::No };
	Array<double> ages;
	effects.add([&](double)
	{
		effects.add([&](double t)
		{
			ages << t;
			effects.add([](double) { return true; });
			effects.clear();
			return true;
		});
		return false;
	});
	effects.update(1s);
	CHECK(ages.isEmpty());
	CHECK(effects.size() == 1);
	effects.advance(125ms).update(125ms);
	CHECK(ages == Array<double>{ 0.25 });
	CHECK(effects.isEmpty());
}

TEST_CASE("EffectGroup.rejects_reentrancy_and_recovers_after_callback_exception")
{
	EffectGroup effects{ SortingEnabled::No };
	const EffectGroup shared = effects;
	Array<double> ages;
	effects.add([](double) { return false; });
	effects.add([&](double t) { ages << t; return true; });
	effects.add([&, first = true](double) mutable
	{
		if (std::exchange(first, false))
		{
			CHECK_THROWS_AS(shared.advance(1s), Error);
			CHECK_THROWS_AS(shared.update(1s), Error);
			throw std::runtime_error{ "callback" };
		}
		return false;
	});
	CHECK_THROWS_AS(effects.update(250ms), std::runtime_error);
	effects.advance(250ms).update(0s);
	CHECK(ages == Array<double>{ 0.25, 0.5 });
	CHECK(effects.size() == 1);
}

TEST_CASE("EffectGroup.copy_move_and_swap_preserve_group_identity")
{
	EffectGroup effects;
	const EffectGroup original = effects;
	CHECK(effects == original);
	effects.add([](double) { return true; });

	effects = EffectGroup{};
	CHECK(effects != original);
	CHECK(effects.isEmpty());
	CHECK(original.size() == 1);

	EffectGroup other{ std::move(effects) };
	REQUIRE(effects == other);
	effects.pause();
	CHECK(other.isPaused());

	effects = original;
	const EffectGroup paused = other;
	swap(effects, other);
	CHECK(effects == paused);
	CHECK(other == original);

	effects = std::move(other);
	REQUIRE(other == original);
	other.clear();
	CHECK(effects == original);
	CHECK(effects.isEmpty());
}

TEST_CASE("EffectGroup.update_keeps_the_original_group_alive_after_reassignment")
{
	EffectGroup effects{ SortingEnabled::No };
	bool finished = false;
	Array<double> newAges;
	effects.add([&](double)
	{
		effects = EffectGroup{};
		effects.add([&](double t) { newAges << t; return false; });
		return false;
	});
	effects.add([&](double) { finished = true; return false; });
	effects.update(250ms);
	CHECK(finished);
	CHECK(newAges.isEmpty());
	CHECK(effects.size() == 1);
	effects.update(125ms);
	CHECK(newAges == Array<double>{ 0.125 });
	CHECK(effects.isEmpty());
}

TEST_CASE("EffectGroup.callback_can_own_another_group")
{
	const auto calls = std::make_shared<int32>(0);
	EffectGroup outer;
	{
		EffectGroup inner;
		inner.add([calls](double) { ++*calls; return true; });
		outer.add([inner](double) { inner.update(0s); return true; });
	}
	outer.update(0s);
	CHECK(*calls == 1);
	outer = EffectGroup{};
	CHECK(calls.use_count() == 1);
}
