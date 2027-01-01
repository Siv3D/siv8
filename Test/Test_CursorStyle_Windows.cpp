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

# include <Siv3D/CursorStyle/CCursorStyle.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Window/CWindow.hpp>

TEST_CASE("CursorStyle.Windows.custom_cursor_lifetime")
{
	auto& window = *static_cast<CWindow*>(SIV3D_ENGINE(Window));
	CCursorStyle style;
	style.init();

	HCURSOR previous = nullptr;
	window.invokeOnWindowThread([&] { previous = ::GetCursor(); });
	const ScopeExit restore{ [&]
	{
		window.invokeOnWindowThread([&] { ::SetCursor(previous); });
	} };

	// Exercise the WM_SETCURSOR callback between frames without moving the mouse.
	const auto selected = [&]
	{
		HCURSOR cursor = nullptr;
		window.invokeOnWindowThread([&]
		{
			style.onSetCursor();
			cursor = ::GetCursor();
		});
		return cursor;
	};

	const HCURSOR arrow = selected();
	REQUIRE(arrow == ::LoadCursorW(nullptr, IDC_ARROW));
	const Image image{ 16, 16, Palette::White };
	REQUIRE(style.registerCustomStyle(U"first", image, Point{ 0, 0 }, IsAlphaPremultiplied::Yes));
	REQUIRE(style.registerCustomStyle(U"second", image, Point{ 1, 1 }, IsAlphaPremultiplied::Yes));
	style.requestStyle(U"first");
	style.update();
	const HCURSOR first = selected();
	REQUIRE(first != nullptr);
	REQUIRE(first != arrow);

	SECTION("Removing a pending request leaves the active style unchanged")
	{
		style.requestStyle(U"second");
		style.unregisterCustomStyle(U"second");
		CHECK(selected() == first);
		style.update();
		CHECK(selected() == arrow);
	}

	SECTION("Removing the active style immediately restores the default and preserves another request")
	{
		style.setDefaultStyle(CursorStyle::Hand);
		style.requestStyle(U"second");
		style.unregisterCustomStyle(U"first");
		const HCURSOR hand = ::LoadCursorW(nullptr, IDC_HAND);
		CHECK(selected() == hand);
		style.update();
		const HCURSOR second = selected();
		CHECK(second != nullptr);
		CHECK(second != hand);
		CHECK(second != first);
	}

	SECTION("Clearing active and pending custom styles respects a hidden default")
	{
		style.setDefaultStyle(CursorStyle::Hidden);
		style.requestStyle(U"second");
		style.clearCustomStyles();
		CHECK(selected() == nullptr);
		style.requestStyle(CursorStyle::Arrow);
		style.update();
		CHECK(selected() == arrow);
	}

	SECTION("Shutdown deselects the active custom handle")
	{
		HCURSOR cursor = nullptr;
		window.invokeOnWindowThread([&]
		{
			style.onSetCursor();
			style.shutdownOnWindowThread();
			cursor = ::GetCursor();
		});
		CHECK(cursor == arrow);
	}
}

# endif
