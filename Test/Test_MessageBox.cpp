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
# include "WindowSceneTestHelper.hpp"
# include "../Siv3D/src/Siv3D/MessageBox/MessageBoxDetail.hpp"

namespace
{
	using Buttons = s3d::detail::MessageBoxButtons;
	using s3d::detail::DefaultMessageBoxTitle;
	using s3d::detail::ValidateMessageBoxResult;

	static_assert(MessageBoxResult{} == MessageBoxResult::Failed);

	static_assert(std::same_as<decltype(Dialog::ShowMessage(U"本文")), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::ShowMessage(U"本文", MessageBoxStyle::Info)), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::ShowMessage(U"タイトル", U"本文")), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::ShowMessage(U"タイトル", U"本文", MessageBoxStyle::Warning)), MessageBoxResult>);

	static_assert(std::same_as<decltype(Dialog::AskOkCancel(U"本文")), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::AskOkCancel(U"本文", MessageBoxStyle::Info)), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::AskOkCancel(U"タイトル", U"本文")), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::AskOkCancel(U"タイトル", U"本文", MessageBoxStyle::Warning)), MessageBoxResult>);

	static_assert(std::same_as<decltype(Dialog::AskYesNo(U"本文")), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::AskYesNo(U"本文", MessageBoxStyle::Info)), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::AskYesNo(U"タイトル", U"本文")), MessageBoxResult>);
	static_assert(std::same_as<decltype(Dialog::AskYesNo(U"タイトル", U"本文", MessageBoxStyle::Warning)), MessageBoxResult>);
}

TEST_CASE("MessageBox.default_title")
{
	CHECK(DefaultMessageBoxTitle(Buttons::Ok, MessageBoxStyle::Default) == U"Message");
	CHECK(DefaultMessageBoxTitle(Buttons::OkCancel, MessageBoxStyle::Default) == U"Confirmation");
	CHECK(DefaultMessageBoxTitle(Buttons::YesNo, MessageBoxStyle::Default) == U"Confirmation");

	for (const auto buttons : { Buttons::Ok, Buttons::OkCancel, Buttons::YesNo })
	{
		CHECK(DefaultMessageBoxTitle(buttons, MessageBoxStyle::Info) == U"Information");
		CHECK(DefaultMessageBoxTitle(buttons, MessageBoxStyle::Warning) == U"Warning");
		CHECK(DefaultMessageBoxTitle(buttons, MessageBoxStyle::Error) == U"Error");
	}
}

TEST_CASE("MessageBox.result")
{
	using enum MessageBoxResult;

	CHECK(ValidateMessageBoxResult(Buttons::Ok, Ok) == Ok);
	CHECK(ValidateMessageBoxResult(Buttons::OkCancel, Ok) == Ok);
	CHECK(ValidateMessageBoxResult(Buttons::OkCancel, Cancel) == Cancel);
	CHECK(ValidateMessageBoxResult(Buttons::YesNo, Yes) == Yes);
	CHECK(ValidateMessageBoxResult(Buttons::YesNo, No) == No);

	for (const auto buttons : { Buttons::Ok, Buttons::OkCancel, Buttons::YesNo })
	{
		CHECK(ValidateMessageBoxResult(buttons, Failed) == Failed);
		CHECK(ValidateMessageBoxResult(buttons, static_cast<MessageBoxResult>(255)) == Failed);
	}

	CHECK(ValidateMessageBoxResult(Buttons::Ok, Cancel) == Failed);
	CHECK(ValidateMessageBoxResult(Buttons::Ok, Yes) == Failed);
	CHECK(ValidateMessageBoxResult(Buttons::Ok, No) == Failed);
	CHECK(ValidateMessageBoxResult(Buttons::OkCancel, Yes) == Failed);
	CHECK(ValidateMessageBoxResult(Buttons::OkCancel, No) == Failed);
	CHECK(ValidateMessageBoxResult(Buttons::YesNo, Ok) == Failed);
	CHECK(ValidateMessageBoxResult(Buttons::YesNo, Cancel) == Failed);
}

TEST_CASE("MessageBox.invalid_style")
{
	// Reject an unknown style before entering a native modal loop.
	constexpr auto invalid = static_cast<MessageBoxStyle>(255);
	CHECK(Dialog::ShowMessage(U"本文", invalid) == MessageBoxResult::Failed);
	CHECK(Dialog::AskOkCancel(U"本文", invalid) == MessageBoxResult::Failed);
	CHECK(Dialog::AskYesNo(U"タイトル", U"本文", invalid) == MessageBoxResult::Failed);
}

# if SIV3D_PLATFORM(WINDOWS) || SIV3D_PLATFORM(MACOS)

# if SIV3D_PLATFORM(WINDOWS)
TEST_CASE("MessageBox.Windows.minimized", "[.window-ui]")
# else
TEST_CASE("MessageBox.macOS.minimized", "[.window-ui]")
# endif
{
	REQUIRE(System::Update());
	REQUIRE_FALSE(Window::GetState().fullscreen);
	REQUIRE_FALSE(Window::GetState().minimized);

	const auto waitForMinimize = []([[maybe_unused]] const bool minimized)
	{
		Test::PauseForWindowTransition();
	# if SIV3D_PLATFORM(MACOS)
		// AppKit finishes the animation asynchronously while processing events.
		const RealtimeStopwatch wait{ StartImmediately::Yes };
		do
		{
			REQUIRE(System::Update());
		} while ((Window::GetState().minimized != minimized) && (wait < SecondsF{ 2 }));
	# endif
	};

	ScopeExit restore{ [] { Window::Restore(); } };
	Window::Minimize();
	waitForMinimize(true);
	REQUIRE(Window::GetState().minimized);

	const auto frame = Scene::FrameCount();
	CHECK(Dialog::AskYesNo(U"Should not be displayed") == MessageBoxResult::Failed);
	CHECK(Window::GetState().minimized);
	CHECK(Scene::FrameCount() == frame);

	Window::Restore();
	restore.release();
	waitForMinimize(false);
	CHECK_FALSE(Window::GetState().minimized);
}

# endif
