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

TEST_CASE("HardwareTickClock.ticks")
{
	const uint64 before = GetHardwareTickCount();
	const HardwareTickClock clock;
	System::Sleep(1ms);
	const uint64 elapsed = clock.ticks();
	const uint64 after = GetHardwareTickCount();

	CHECK(0 < elapsed);
	CHECK(elapsed <= (after - before));

# if SIV3D_CPU(ARM64)
	CHECK(0 < GetHardwareTickFrequency());
# else
	CHECK(GetHardwareTickFrequency() == 0);
# endif
}
