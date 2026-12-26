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

namespace
{
	template <class... Args>
	concept CanProgress = requires (Args... args) { Timing::Progress(args...); };

	template <class... Args>
	concept CanFade = requires (Args... args) { Timing::FadeInOut(args...); };

	static_assert(not CanProgress<int32, Duration> && not CanProgress<Duration, double>);
	static_assert(not CanFade<int32, Duration, Duration, Duration>);
	static_assert(not CanFade<double, Duration, double, Duration>);
	static_assert(not CanFade<Duration, double, double, double>);
}

TEST_CASE("Timing.progress_units_and_delay")
{
	using Timing::Progress;
	static_assert(std::same_as<decltype(Progress(1, 2)), double>);
	static_assert(noexcept(Progress(0.0, Duration{})));
	static_assert(Progress(22, 44) == 0.5);
	static_assert(Progress(250ms, 500ms) == 0.5);
	static_assert(Progress(0.25f, 500ms) == 0.5);

	const auto sample = [](Duration t) { return Progress(t - 250ms, 500ms); };
	CHECK(sample(0ms) == 0.0);
	CHECK(sample(250ms) == 0.0);
	CHECK(sample(375ms) == 0.25);
	CHECK(sample(750ms) == 1.0);
	CHECK(sample(1s) == 1.0);
	CHECK(Progress(-1, 0) == 0.0);
	CHECK(Progress(0, 0) == 1.0);
	CHECK(Progress(1, 0) == 1.0);
}

TEST_CASE("Timing.fade_sampling")
{
	using Timing::FadeInOut;
	static_assert(std::same_as<decltype(FadeInOut(0, 1, 0, 0)), double>);
	static_assert(noexcept(FadeInOut(0.0, Duration{}, Duration{}, Duration{})));
	static_assert(FadeInOut(125ms, 2s, 500ms, 250ms) == 0.25);

	// Seek in both directions through an asymmetric fade.
	const auto sample = [](double t) { return FadeInOut(t, 2s, 500ms, 250ms); };
	CHECK(sample(1.875) == 0.5);
	CHECK(sample(0.0) == 0.0);
	CHECK(sample(0.5) == 1.0);
	CHECK(sample(1.75) == 1.0);
	CHECK(sample(2.0) == 0.0);
	CHECK(sample(0.125) == 0.25);
	CHECK(sample(1.875) == 0.5);
}

TEST_CASE("Timing.fade_instant_edges_and_overlap")
{
	using Timing::FadeInOut;
	CHECK(FadeInOut(0, 0, 0, 0) == 0.0);
	CHECK(FadeInOut(-1, 8, 0, 0) == 0.0);
	CHECK(FadeInOut(300ms, 300ms, 100ms, 0ms) == 0.0);
	CHECK(FadeInOut(9, 8, 0, 0) == 0.0);

	struct Sample { double elapsed, fadeIn, fadeOut; };
	for (const auto [elapsed, fadeIn, fadeOut] : {
		Sample{ 0, 0, 2 }, Sample{ std::nextafter(8.0, 0.0), 0, 0 }, Sample{ 3, 3, 5 } })
	{
		CAPTURE(elapsed, fadeIn, fadeOut);
		CHECK(FadeInOut(elapsed, 8, fadeIn, fadeOut) == 1.0);
	}

	CHECK(FadeInOut(4, 8, 6, 6) == Test::Approx(2.0 / 3));
}
