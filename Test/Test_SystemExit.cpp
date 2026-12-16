//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/System/ExitCode.hpp"
# include "../Siv3D/src/Siv3D/UserAction/CUserAction.hpp"

TEST_CASE("SystemExit.poll_termination")
{
	CUserAction actions;
	actions.reportUserActions(UserAction::AnyKeyDown);
	CHECK(actions.pollTermination() == TerminationAction::None);
	CHECK(actions.getPreviousUserActions() == UserAction::AnyKeyDown);

	actions.reportUserActions(UserAction::SystemExitCalled);
	CHECK(actions.pollTermination() == TerminationAction::AfterFrame);
	CHECK(actions.getPreviousUserActions() == UserAction::SystemExitCalled);
	CHECK(actions.pollTermination() == TerminationAction::None);
	CHECK(actions.getPreviousUserActions() == UserAction::NoAction);

	actions.reportUserActions(UserAction::CloseButtonClicked);
	CHECK(actions.pollTermination() == TerminationAction::Immediate);
	actions.reportUserActions(UserAction::EscapeKeyDown);
	actions.reportUserActions(UserAction::SystemExitCalled);
	CHECK(actions.pollTermination() == TerminationAction::Immediate);
	CHECK(actions.getPreviousUserActions() == (UserAction::EscapeKeyDown | UserAction::SystemExitCalled));

	actions.setTerminationTriggers(UserAction::NoAction);
	actions.reportUserActions(UserAction::EscapeKeyDown | UserAction::SystemExitCalled);
	CHECK(actions.pollTermination() == TerminationAction::AfterFrame);
}

// Run each shutdown case alone in a fresh process. A stopped system cannot be restarted.
TEST_CASE("Shutdown.explicit_exit_captures_final_frame", "[.shutdown]")
{
	REQUIRE(Scene::FrameCount() == 0);
	Scene::Configure(SceneConfig::Fixed({ 80, 60 }));
	REQUIRE(System::Update());
	Scene::Rect().draw(Palette::Magenta);
	const FilePath path = Test::OutputPath(U"system-exit/final.png");
	ScreenCapture::SaveCurrentFrameTo(path);
	System::Exit(23);
	CHECK(GetExitCode() == 23);
	REQUIRE_FALSE(System::Update());
	CHECK(Scene::FrameCount() == 1);
	REQUIRE(ScreenCapture::HasNewFrame());
	CHECK((ScreenCapture::GetFrame() == Image{ Size{ 80, 60 }, Palette::Magenta }));
	CHECK(Image{ path } == ScreenCapture::GetFrame());
	CHECK_FALSE(System::Update());
	CHECK(Scene::FrameCount() == 1);
	CHECK(GetExitCode() == 23);
}

TEST_CASE("Shutdown.exit_before_first_update", "[.shutdown]")
{
	REQUIRE(Scene::FrameCount() == 0);
	ScreenCapture::RequestCurrentFrame();
	System::Exit();
	REQUIRE_FALSE(System::Update());
	CHECK(Scene::FrameCount() == 0);
	CHECK_FALSE(ScreenCapture::HasNewFrame());
}

TEST_CASE("Shutdown.trigger_preempts_exit", "[.shutdown]")
{
	REQUIRE(Scene::FrameCount() == 0);
	REQUIRE(System::Update());
	ScreenCapture::RequestCurrentFrame();
	System::Exit();
	SIV3D_ENGINE(UserAction)->reportUserActions(UserAction::EscapeKeyDown);
	REQUIRE_FALSE(System::Update());
	CHECK(Scene::FrameCount() == 1);
	CHECK_FALSE(ScreenCapture::HasNewFrame());
}
