//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <array>
# include <cmath>

TEST_CASE("Periodic.frequency_and_period")
{
	using namespace Periodic;

	const auto sample = [](const auto rate, const double t)
	{
		return std::array{
			Sine0_1(rate, t), Sine1_1(rate, t),
			Square0_1(rate, t), Square1_1(rate, t),
			Pulse0_1(rate, 0.25, t), Pulse1_1(rate, 0.25, t),
			Triangle0_1(rate, t), Triangle1_1(rate, t),
			Sawtooth0_1(rate, t), Sawtooth1_1(rate, t),
			Jump0_1(rate, t), Jump1_1(rate, t)
		};
	};

	CHECK(sample(2_Hz, 0.125) == sample(500ms, 0.125));
	CHECK(sample(0.5_Hz, 1.25) == sample(2, 1.25));
	CHECK(sample(0_Hz, 17.0) == sample(1.0, 0.0));
	CHECK(Sawtooth0_1(2, 0.125) == 0.0625);
	CHECK(Sawtooth0_1(2_Hz, 0.125) == 0.25);
	CHECK(Sine0_1(0_Hz) == 0.5);
	CHECK(Pulse1_1(0_Hz, 0.25) == 1.0);
}

TEST_CASE("Periodic.frequency_cycle_boundaries")
{
	using namespace Periodic;

	// 1 / 5 is not exactly representable. After one second five cycles are complete.
	const double before = std::nextafter(1.0, 0.0);
	const double after = std::nextafter(1.0, 2.0);
	CHECK(Sawtooth0_1(5_Hz, before) > 0.99);
	CHECK(Sawtooth0_1(5_Hz, 1.0) == 0.0);
	CHECK(Sawtooth0_1(5_Hz, after) < 0.01);
	CHECK(Square1_1(5_Hz, before) == -1.0);
	CHECK(Square1_1(5_Hz, 1.0) == 1.0);
	CHECK(Pulse0_1(2_Hz, 0.25, std::nextafter(0.125, 0.0)) == 1.0);
	CHECK(Pulse0_1(2_Hz, 0.25, 0.125) == 0.0);
}
