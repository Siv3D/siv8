//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <cmath>
# include <limits>

namespace
{
	using ScalarTrack = KeyframeTrack<double>;

	template <class T>
	concept CanTrack = requires { typename KeyframeTrack<T>; };

	template <class T>
	concept CanBorrowKeys = requires { std::declval<T>().keys(); };

	static_assert(not CanTrack<int32> && not CanTrack<bool> && not CanTrack<Point>);
	static_assert(not std::invocable<const ScalarTrack&, int32>);
	static_assert(std::same_as<std::invoke_result_t<const KeyframeTrack<float>&, double>, float>);
	static_assert(std::same_as<decltype(std::declval<const ScalarTrack&>().keys()), std::span<const ScalarTrack::Key>>);
	static_assert(not CanBorrowKeys<ScalarTrack&&> && not CanBorrowKeys<const ScalarTrack&&>);
}

TEST_CASE("KeyframeTrack.seek_and_incoming_easing")
{
	const ScalarTrack scale{
		{ -500ms, 0 }, { 0s, 2, EaseOutQuad }, { 1s, 1, EaseInQuad },
		{ 1500ms, 1 }, { 2s, 0 },
	};
	CHECK(scale.startTime() == -500ms);
	CHECK(scale.endTime() == 2s);
	CHECK(scale(1.75) == 0.5);
	CHECK(scale(-250ms) == 1.5);
	CHECK(scale(0.5f) == 1.75);
	CHECK(scale(1250ms) == 1);
	CHECK(scale(-1s) == 0);
	CHECK(scale(3s) == 0);
	CHECK(scale((120_Hz).period() * 60) == 1.75);

	const ParticleStyle2D style{ .scale = scale(0.5), .alpha = { 1, 0, EaseOutQuad } };
	CHECK(style.scale(0.25) == 1.75);
	CHECK(style.alpha(0.25) == 0.5625);
}

TEST_CASE("KeyframeTrack.hold_and_switch")
{
	const ScalarTrack light{ { 0s, 0 }, { 500ms, 1, Easing::Zero }, { 1s, 0, Easing::Zero } };
	CHECK(light(std::nextafter(0.5, 0.0)) == 0);
	CHECK(light(500ms) == 1);
	CHECK(light(std::nextafter(1.0, 0.0)) == 1);
	CHECK(light(1s) == 0);
}

TEST_CASE("KeyframeTrack.easing_only_between_keys")
{
	const auto fail = [](double) -> double { throw Error{ "Unexpected easing call" }; };
	const ScalarTrack track{ { 0s, 1, fail }, { 1s, 2, fail }, { 2s, 3, fail } };
	CHECK(track(-1s) == 1);
	CHECK(track(0s) == 1);
	CHECK(track(1s) == 2);
	CHECK(track(2s) == 3);
	CHECK(track(3s) == 3);
	CHECK_THROWS_AS((void)track(1500ms), Error);
}

TEST_CASE("KeyframeTrack.typed_interpolation")
{
	const KeyframeTrack<Vec2> center{ { 0s, { 400, 300 } }, { 1s, { 600, 200 }, EaseOutQuad } };
	const KeyframeTrack<ColorF> tint{ { 0s, Palette::Red }, { 1s, Palette::Blue, EaseOutBack } };
	CHECK(center(500ms) == Vec2(550, 225));
	CHECK(tint(750ms).b > 1.0);
	CHECK(tint(1s) == ColorF(Palette::Blue));

	const KeyframeTrack<float> single{ { 100ms, 3.0f } };
	CHECK(single.startTime() == single.endTime());
	CHECK(single(-1s) == 3.0f);
	CHECK(single(1s) == 3.0f);
}

TEST_CASE("KeyframeTrack.owned_keys")
{
	Array<ScalarTrack::Key> keys{ { 0s, 1 }, { 2s, 3 } };
	const ScalarTrack copy{ keys };
	keys.back().value = 5;
	const auto* data = keys.data();
	const ScalarTrack moved{ std::move(keys) };
	CHECK(copy(1s) == 2);
	CHECK(moved(1s) == 3);
	CHECK(moved.keys().data() == data);
	REQUIRE(moved.keys().size() == 2);
	CHECK(moved.keys()[1].time == 2s);
}

TEST_CASE("KeyframeTrack.invalid_keys")
{
	CHECK_THROWS_AS((void)ScalarTrack(std::initializer_list<ScalarTrack::Key>{}), Error);
	CHECK_THROWS_AS((void)ScalarTrack(Array<ScalarTrack::Key>{}), Error);
	CHECK_THROWS_AS((void)ScalarTrack({ { 1s, 0 }, { 1000ms, 1 } }), Error);
	CHECK_THROWS_AS((void)ScalarTrack({ { 1s, 0 }, { 0s, 1 } }), Error);
	CHECK_THROWS_AS((void)ScalarTrack({ { 0s, 0, nullptr } }), Error);
	CHECK_THROWS_AS((void)ScalarTrack({ { 0s, 0 }, { 1s, 1, nullptr } }), Error);
	const Duration nan{ std::numeric_limits<double>::quiet_NaN() };
	const Duration inf{ std::numeric_limits<double>::infinity() };
	CHECK_THROWS_AS((void)ScalarTrack({ { nan, 0 } }), Error);
	CHECK_THROWS_AS((void)ScalarTrack({ { 0s, 0 }, { inf, 1 } }), Error);
}
