//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

# if SIV3D_PLATFORM(WINDOWS)
# include <Siv3D/Mouse/CMouse.hpp>

namespace s3d
{
	namespace
	{
		TOUCHINPUT Contact(const DWORD id, const DWORD flags, const LONG x = 0, const LONG y = 0)
		{
			return TOUCHINPUT{ .x = x, .y = y, .dwID = id, .dwFlags = flags };
		}
	}

	TEST_CASE("MouseTouch.Windows.partial_batches_preserve_the_primary_contact")
	{
		CMouse mouse;
		mouse.onTouchInput({ Contact(2, TOUCHEVENTF_DOWN), Contact(1, TOUCHEVENTF_DOWN | TOUCHEVENTF_PRIMARY, -1250, 3456) });
		CHECK(mouse.getPrimaryTouchPos() == Point{ -12, 34 });

		mouse.onTouchInput({ Contact(2, TOUCHEVENTF_MOVE) });
		CHECK(mouse.getPrimaryTouchPos() == Point{ -12, 34 });
		mouse.onTouchInput({ Contact(2, TOUCHEVENTF_UP) });
		CHECK(mouse.getPrimaryTouchPos() == Point{ -12, 34 });

		mouse.onTouchInput({ Contact(1, TOUCHEVENTF_MOVE | TOUCHEVENTF_PRIMARY, 7800, -2000) });
		CHECK(mouse.getPrimaryTouchPos() == Point{ 78, -20 });
		mouse.onTouchInput({ Contact(1, TOUCHEVENTF_UP | TOUCHEVENTF_PRIMARY) });
		CHECK_FALSE(mouse.getPrimaryTouchPos());
	}

	TEST_CASE("MouseTouch.Windows.dialog_discards_stale_contact_and_button")
	{
		CMouse mouse;
		auto& left = mouse.getInputState(0);
		left.update(true);
		mouse.onTouchInput({ Contact(1, TOUCHEVENTF_DOWN | TOUCHEVENTF_PRIMARY) });
		mouse.onDialogClosed();
		CHECK_FALSE(left.pressed());
		CHECK_FALSE(left.down());
		left.update(false);
		CHECK_FALSE(left.up());

		mouse.onTouchInput({ Contact(1, TOUCHEVENTF_MOVE | TOUCHEVENTF_PRIMARY) });
		CHECK_FALSE(mouse.getPrimaryTouchPos());
		mouse.onTouchInput({ Contact(1, TOUCHEVENTF_DOWN | TOUCHEVENTF_PRIMARY, 500, 600) });
		CHECK(mouse.getPrimaryTouchPos() == Point{ 5, 6 });
	}

	TEST_CASE("MouseTouch.Windows.primary_release_is_independent_of_contact_order")
	{
		for (const bool primaryFirst : { false, true })
		{
			INFO(primaryFirst);
			CMouse mouse;
			mouse.onTouchInput({ Contact(1, TOUCHEVENTF_DOWN | TOUCHEVENTF_PRIMARY), Contact(2, TOUCHEVENTF_DOWN) });
			REQUIRE(mouse.getPrimaryTouchPos());

			const auto release = Contact(1, TOUCHEVENTF_UP | TOUCHEVENTF_PRIMARY);
			const auto move = Contact(2, TOUCHEVENTF_MOVE);
			mouse.onTouchInput({ (primaryFirst ? release : move), (primaryFirst ? move : release) });
			CHECK_FALSE(mouse.getPrimaryTouchPos());

			mouse.onTouchInput({ move, Contact(3, TOUCHEVENTF_DOWN) });
			CHECK_FALSE(mouse.getPrimaryTouchPos());
			mouse.onTouchInput({ Contact(2, TOUCHEVENTF_UP), Contact(3, TOUCHEVENTF_UP) });
			mouse.onTouchInput({ Contact(2, TOUCHEVENTF_DOWN | TOUCHEVENTF_PRIMARY, 300, 400) });
			CHECK(mouse.getPrimaryTouchPos() == Point{ 3, 4 });
		}
	}
}
# endif
