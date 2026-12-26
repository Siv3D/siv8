//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

namespace
{
	template <class T>
	concept CanScaleHertz = requires (Hertz frequency, T factor)
	{
		frequency * factor;
		factor * frequency;
		frequency / factor;
	};
}

TEST_CASE("Hertz.values_and_units")
{
	static_assert(std::is_trivially_copyable_v<Hertz> && (sizeof(Hertz) == sizeof(double)));
	static_assert(std::same_as<decltype(120_Hz), Hertz>);
	static_assert(std::same_as<decltype(0.5_Hz), Hertz>);
	static_assert(std::is_convertible_v<int32, Hertz> && std::is_convertible_v<double, Hertz>);
	static_assert(not std::is_constructible_v<Hertz, bool>);
	static_assert(not std::is_convertible_v<Hertz, double>);
	static_assert(not std::is_convertible_v<Hertz, int32>);
	static_assert(not std::is_convertible_v<Duration, Hertz>);
	static_assert(not std::is_convertible_v<Hertz, Duration>);
	static_assert(not std::is_constructible_v<Timer, Hertz>);
	static_assert(CanScaleHertz<int32> && CanScaleHertz<double>);
	static_assert(not CanScaleHertz<bool> && not CanScaleHertz<Hertz>);

	static_assert(Hertz{} == 0_Hz);
	static_assert(0.5_Hz < 1_Hz);
	static_assert((2 * 3.5_Hz) == 7_Hz);
	static_assert((7_Hz * 0.5) == 3.5_Hz);
	static_assert((3_Hz / 2).count() == 1.5);

	CHECK(Format(120_Hz) == U"120 Hz");
	CHECK(Format(U"Spring ", 3.5_Hz) == U"Spring 3.5 Hz");
}

TEST_CASE("Hertz.period_conversions")
{
	static_assert((2_Hz).period() == 500ms);
	static_assert((0.5_Hz).period() == 2s);
	static_assert(Hertz::FromPeriod(250ms) == 4_Hz);
	static_assert(Hertz::FromPeriod(2s) == 0.5_Hz);
	static_assert(Hertz::FromPeriod((120_Hz).period()) == 120_Hz);

	CHECK_THROWS_AS((void)(0_Hz).period(), Error);
	CHECK_THROWS_AS((void)Hertz{ -1 }.period(), Error);
	CHECK_THROWS_AS((void)Hertz::FromPeriod(0s), Error);
	CHECK_THROWS_AS((void)Hertz::FromPeriod(-1ms), Error);
}
