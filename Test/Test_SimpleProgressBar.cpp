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
	template <class... Args>
	concept CanDrawProgressBar = requires (Args... args) { SimpleGUI::ProgressBar(args...); };

	template <class Current, class Total>
	concept CanSetProgress = requires (SimpleProgressBar& bar, Current current, Total total)
	{
		bar.setProgress(current, total);
	};
}

TEST_CASE("SimpleProgressBar.numeric_progress_and_enabled")
{
	static_assert(CanDrawProgressBar<double, Vec2, bool>);
	static_assert(CanDrawProgressBar<int32, uint32, Vec2, bool>);
	static_assert(not CanDrawProgressBar<double, bool, Vec2>);
	static_assert(not CanDrawProgressBar<bool, int32, Vec2>);
	static_assert(not std::is_constructible_v<SimpleProgressBar, double, bool, Vec2>);
	static_assert(not std::is_constructible_v<SimpleProgressBar, bool, int32, Vec2>);
	static_assert(not CanSetProgress<int32, bool>);
	static_assert(not CanSetProgress<bool, int32>);

	SimpleProgressBar bar{ 1, 4u, Vec2{ 10, 20 }, false };
	CHECK(bar.getProgress() == 0.25);
	CHECK_FALSE(bar.isEnabled());
	CHECK(bar.setProgress(1.5, 2).getProgress() == 0.75);
	CHECK(bar.setProgress(3, 2).getProgress() == 1.0);
}
