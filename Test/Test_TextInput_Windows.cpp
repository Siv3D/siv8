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

# if SIV3D_PLATFORM(WINDOWS)

# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/TextInput/CTextInput.hpp>
# include <Siv3D/Window/CWindow.hpp>

namespace s3d
{
	namespace
	{
		HIMC CurrentWindowContext(CWindow& window)
		{
			HIMC context = nullptr;
			window.invokeOnWindowThread([&]
			{
				const HWND hWnd = static_cast<HWND>(window.getHandle());
				context = ::ImmGetContext(hWnd);
				if (context) { ::ImmReleaseContext(hWnd, context); }
			});
			return context;
		}
	}

	TEST_CASE("TextInput.Windows.native_context_round_trip")
	{
		auto& window = *static_cast<CWindow*>(SIV3D_ENGINE(Window));
		REQUIRE_FALSE(TextInput::IsActive());
		const ScopeExit cleanup{ [] { TextInput::Stop(); } };

		REQUIRE(CurrentWindowContext(window) == nullptr);
		REQUIRE(TextInput::Start());
		const HIMC first = CurrentWindowContext(window);
		if (not first)
		{
			SKIP("No default IMM context on this desktop");
		}

		for (int32 i = 0; i < 3; ++i)
		{
			REQUIRE(TextInput::Stop());
			CHECK(CurrentWindowContext(window) == nullptr);
			REQUIRE(TextInput::Start());
			CHECK(CurrentWindowContext(window) == first);
		}
	}

	TEST_CASE("TextInput.Windows.window_messages_and_focus")
	{
		auto& window = *static_cast<CWindow*>(SIV3D_ENGINE(Window));
		auto& input = *static_cast<CTextInput*>(SIV3D_ENGINE(TextInput));
		const HWND hWnd = static_cast<HWND>(window.getHandle());

		REQUIRE_FALSE(TextInput::IsActive());
		const ScopeExit cleanup{ [&]
		{
			TextInput::Stop();
			window.invokeOnWindowThread([&] { input.onFocus(::GetFocus() == hWnd); });
		} };

		// Exercise the actual window procedure without taking foreground focus
		// or sending key strokes to an installed input method.
		::SendMessageW(hWnd, WM_CHAR, 'X', 1);
		::SendMessageW(hWnd, WM_KEYDOWN, VK_RETURN, 1);
		REQUIRE(TextInput::Start());
		window.invokeOnWindowThread([&] { input.onFocus(true); });

		CHECK(::SendMessageW(hWnd, WM_UNICHAR, UNICODE_NOCHAR, 0) == TRUE);
		::SendMessageW(hWnd, WM_CHAR, VK_RETURN, 1);
		::SendMessageW(hWnd, WM_CHAR, 'a', 1);
		::SendMessageW(hWnd, WM_CHAR, 0xD83D, 1);
		input.update();
		CHECK(TextInput::GetRawInput() == U"a");

		::SendMessageW(hWnd, WM_CHAR, 0xDE00, 1);
		::SendMessageW(hWnd, WM_UNICHAR, U'猫', 1);
		::SendMessageW(hWnd, WM_UNICHAR, 0x110000, 1);
		::SendMessageW(hWnd, WM_CHAR, 0x16, 1);
		::SendMessageW(hWnd, WM_CHAR, 0x7F, 1);
		::SendMessageW(hWnd, WM_CHAR, VK_TAB, 1);
		::SendMessageW(hWnd, WM_CHAR, VK_BACK, 1);
		::SendMessageW(hWnd, WM_KEYDOWN, VK_DELETE, 1);
		::SendMessageW(hWnd, WM_CHAR, VK_RETURN, 1);
		::SendMessageW(hWnd, WM_CHAR, VK_RETURN, 0x40000001);
		::SendMessageW(hWnd, WM_CHAR, VK_ESCAPE, 1);
		::SendMessageW(hWnd, WM_CHAR, VK_ESCAPE, 0x40000001);
		input.update();
		CHECK(TextInput::GetRawInput() == U"😀猫\t\b\x7F\r\x1B");

		::SendMessageW(hWnd, WM_CHAR, 0xD83D, 1);
		window.invokeOnWindowThread([&] { input.onFocus(false); });
		::SendMessageW(hWnd, WM_CHAR, 'x', 1);
		window.invokeOnWindowThread([&] { input.onFocus(true); });
		::SendMessageW(hWnd, WM_CHAR, 'y', 1);
		input.update();
		CHECK(TextInput::GetRawInput() == U"y");

		::SendMessageW(hWnd, WM_CHAR, 0xD83D, 1);
		REQUIRE(TextInput::Stop());
		REQUIRE(TextInput::Start());
		::SendMessageW(hWnd, WM_CHAR, 'z', 1);
		input.update();
		CHECK(TextInput::GetRawInput() == U"z");
	}

	TEST_CASE("TextInput.Windows.inline_composition_and_native_candidates")
	{
		auto& window = *static_cast<CWindow*>(SIV3D_ENGINE(Window));
		auto& input = *static_cast<CTextInput*>(SIV3D_ENGINE(TextInput));
		const HWND hWnd = static_cast<HWND>(window.getHandle());

		REQUIRE_FALSE(TextInput::IsActive());
		const ScopeExit cleanup{ [&]
		{
			TextInput::Stop();
			window.invokeOnWindowThread([&] { input.onFocus(::GetFocus() == hWnd); });
		} };
		REQUIRE(TextInput::Start());

		LPARAM mask = ISC_SHOWUIALL;
		window.invokeOnWindowThread([&]
		{
			input.onFocus(true);
			(void)input.handleMessage(WM_IME_SETCONTEXT, TRUE, mask);
		});
		CHECK((mask & ISC_SHOWUICOMPOSITIONWINDOW) == 0);
		CHECK((mask & ISC_SHOWUIALLCANDIDATEWINDOW) == ISC_SHOWUIALLCANDIDATEWINDOW);

		input.setCaretRect(Rect{ 21, 37, 2, 18 });
		IMECHARPOSITION pos{};
		pos.dwSize = sizeof(pos);
		REQUIRE(::SendMessageW(hWnd, WM_IME_REQUEST, IMR_QUERYCHARPOSITION, reinterpret_cast<LPARAM>(&pos)) == TRUE);
		CHECK((pos.pt.x - pos.rcDocument.left) == 21);
		CHECK((pos.pt.y - pos.rcDocument.top) == 37);
		CHECK(pos.cLineHeight == 18);

		::SendMessageW(hWnd, WM_IME_STARTCOMPOSITION, 0, 0);
		input.setEditingText(U"へんかん", { 0, 4 });
		::SendMessageW(hWnd, WM_CHAR, VK_RETURN, 1);
		::SendMessageW(hWnd, WM_CHAR, VK_ESCAPE, 1);
		::SendMessageW(hWnd, WM_KEYDOWN, VK_DELETE, 1);
		window.invokeOnWindowThread([&]
		{
			LPARAM flags = 1;
			(void)input.handleMessage(WM_IME_NOTIFY, IMN_CLOSECANDIDATE, flags);
		});
		input.update();
		CHECK(TextInput::GetRawInput().isEmpty());
		CHECK(TextInput::GetEditingText() == U"へんかん");

		::SendMessageW(hWnd, WM_IME_ENDCOMPOSITION, 0, 0);
		input.update();
		CHECK(TextInput::GetEditingText().isEmpty());
	}

	TEST_CASE("TextInput.Windows.preedit_target_and_cursor_are_utf32_offsets")
	{
		constexpr std::u16string_view text = u"😀東京へ";
		constexpr BYTE attributes[] = { ATTR_CONVERTED, ATTR_CONVERTED,
			ATTR_TARGET_CONVERTED, ATTR_TARGET_CONVERTED, ATTR_INPUT };
		CHECK(detail::WindowsTextInputSelection(text, attributes, 0) == TextRange{ 1, 3 });
		CHECK(detail::WindowsTextInputSelection(text, {}, 3) == TextRange{ 2, 2 });
		CHECK(detail::WindowsTextInputSelection(text, {}, -1) == TextRange{ 0, 0 });
	}
}

# endif
