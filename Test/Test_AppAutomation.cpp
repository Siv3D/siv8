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
# include <Siv3D/AppAutomation/CAppAutomation.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Scene/IScene.hpp>
# include <Siv3D/Scene/SceneTime.hpp>
# include <Siv3D/ScreenCapture/IScreenCapture.hpp>
# include <Siv3D/UserAction/IUserAction.hpp>

namespace
{
	constexpr auto NoCapture = ScreenCaptureResult::NotRequested;

	FilePath WritePlan(const FilePathView name, const std::string_view json)
	{
		const FilePath directory = Test::OutputPath(U"automation/" + name + U"/");
		REQUIRE(FileSystem::CreateDirectories(directory));
		REQUIRE(JSON::Parse(json).save(directory + U"plan.json"));
		return directory;
	}
}

TEST_CASE("AppAutomation.invalid_plan_stops_before_the_first_frame")
{
	const FilePath directory = Test::OutputPath(U"automation/invalid/");
	REQUIRE(FileSystem::CreateDirectories(directory));
	const FilePath path = directory + U"plan.json";

	for (const std::string_view text : {
		"invalid", "{}", R"({"version":2,"frames":1,"capture":[]})",
		R"({"version":1,"frames":0,"capture":[]})",
		R"({"version":1,"frames":1.5,"capture":[]})",
		R"({"version":1,"frames":2147483648,"capture":[]})",
		R"({"version":1,"frames":1,"fixedFPS":0,"capture":[]})",
		R"({"version":1,"frames":1,"fixedFPS":true,"capture":[]})",
		R"({"version":1,"frames":1,"fixedFPS":2147483648,"capture":[]})",
		R"({"version":1,"frames":1,"capture":{}})",
		R"({"version":1,"frames":1,"capture":[-1]})",
		R"({"version":1,"frames":1,"capture":[1]})",
		R"({"version":1,"frames":2,"capture":[1,0]})",
		R"({"version":1,"frames":2,"fixedFPS":30,"capture":[0,0]})",
		R"({"version":1,"frames":1,"fixedFPS":60,"capture":[],"record":{"start":0,"count":1,"format":"png"}})",
		R"({"version":2,"frames":1,"capture":[],"record":{"start":0,"count":1,"format":"png"}})",
		R"({"version":2,"frames":1,"fixedFPS":60,"capture":[],"record":{"start":0,"count":0,"format":"png"}})",
		R"({"version":2,"frames":2,"fixedFPS":60,"capture":[],"record":{"start":1,"count":2,"format":"png"}})",
		R"({"version":2,"frames":2,"fixedFPS":60,"capture":[],"record":{"start":0,"count":1,"format":"gif"}})",
		R"({"version":2,"frames":2147483647,"fixedFPS":60,"capture":[],"record":{"start":2147483646,"count":2,"format":"png"}})",
		// The engine test binary has no video backend linked.
		R"({"version":2,"frames":1,"fixedFPS":60,"capture":[],"record":{"start":0,"count":1,"format":"mp4"}})" })
	{
		CAPTURE(text);
		REQUIRE((Blob{ text.data(), text.size() }.save(path)));
		SceneTime scene;
		CAppAutomation automation;
		automation.init(directory, scene, *SIV3D_ENGINE(Renderer));
		CHECK_FALSE(FileSystem::Exists(path));
		CHECK_FALSE(scene.getFixedDeltaTime());
		CHECK(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Stop);
		CHECK_FALSE(FileSystem::Exists(directory + U"result.json"));
	}
}

TEST_CASE("AppAutomation.one_shot_plan_and_exact_frame_times")
{
	const FilePath directory = WritePlan(U"fixed", R"({"version":1,"frames":900,"fixedFPS":60,"capture":[]})");
	SceneTime scene;
	CAppAutomation automation;
	automation.init(directory, scene, *SIV3D_ENGINE(Renderer));
	REQUIRE(scene.getFixedDeltaTime() == Duration{ 1.0 / 60 });
	scene.setFixedDeltaTime(Duration{ 1.0 / 60 });
	for (int32 i = 0; i < 900; ++i)
	{
		REQUIRE(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Continue);
		scene.update(i * 100);
		REQUIRE(scene.getAppTimeSec() == (i / 60.0));
	}
	CHECK_FALSE(FileSystem::Exists(directory + U"result.json"));
	scene.setFixedDeltaTime(none); // No more updates. A final settings change does not conflict.
	CHECK(automation.onFrameBoundary(NoCapture, true) == AutomationAction::Stop);
	CHECK(scene.getFrameCount() == 900);
	CHECK(JSON::Load(directory + U"result.json") == JSON::Parse(R"({"version":1,"completedFrames":900,"captures":[]})"));

	SceneTime next;
	CAppAutomation relaunch;
	relaunch.init(directory, next, *SIV3D_ENGINE(Renderer));
	CHECK_FALSE(next.getFixedDeltaTime());
	CHECK(relaunch.onFrameBoundary(NoCapture, false) == AutomationAction::Continue);
}

TEST_CASE("AppAutomation.raising_the_limit_after_frame_zero_preserves_hertz")
{
	const FilePath directory = WritePlan(U"slow", R"({"version":1,"frames":4,"fixedFPS":5,"capture":[]})");
	SceneTime scene;
	CAppAutomation automation;
	automation.init(directory, scene, *SIV3D_ENGINE(Renderer));
	REQUIRE(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Continue);
	scene.update(0);
	scene.setMaxDeltaTimeSec(0.2);
	scene.setFixedDeltaTime(Duration{ 0.2 });
	for (int32 i = 1; i <= 3; ++i)
	{
		REQUIRE(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Continue);
		scene.update(i);
		CHECK(scene.getAppTimeSec() == (i / 5.0));
	}
	CHECK(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Stop);
}

TEST_CASE("AppAutomation.detect_changes_before_advancing")
{
	const FilePath directory = WritePlan(U"conflict", R"({"version":1,"frames":2,"fixedFPS":60,"capture":[]})");
	SceneTime scene;
	CAppAutomation automation;
	automation.init(directory, scene, *SIV3D_ENGINE(Renderer));
	SECTION("changed before the first frame")
	{
		scene.setFixedDeltaTime(30_Hz);
	}
	SECTION("cleared after the first frame")
	{
		REQUIRE(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Continue);
		scene.update(0);
		scene.setFixedDeltaTime(none);
	}
	SECTION("zero delta on the first frame only")
	{
		scene.setMaxDeltaTimeSec(0.0);
		REQUIRE(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Continue);
		scene.update(0);
	}
	CHECK(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Stop);
	CHECK_FALSE(FileSystem::Exists(directory + U"result.json"));
}

TEST_CASE("AppAutomation.early_exit_does_not_publish_a_result")
{
	const FilePath directory = WritePlan(U"early", R"({"version":1,"frames":2,"capture":[]})");
	SceneTime scene;
	scene.setFixedDeltaTime(30_Hz);
	CAppAutomation automation;
	automation.init(directory, scene, *SIV3D_ENGINE(Renderer));
	REQUIRE(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Continue);
	CHECK(scene.getFixedDeltaTime() == (30_Hz).period());
	scene.update(0);
	CHECK(automation.onFrameBoundary(NoCapture, true) == AutomationAction::Stop);
	CHECK_FALSE(FileSystem::Exists(directory + U"result.json"));
}

TEST_CASE("AppAutomation.cannot_publish_result")
{
	const FilePath directory = WritePlan(U"blocked", R"({"version":1,"frames":1,"fixedFPS":5,"capture":[]})");
	REQUIRE(FileSystem::CreateDirectories(directory + U"result.json.tmp/"));
	SceneTime scene;
	CAppAutomation automation;
	automation.init(directory, scene, *SIV3D_ENGINE(Renderer));
	REQUIRE(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Continue);
	scene.update(0);
	CHECK(automation.onFrameBoundary(NoCapture, false) == AutomationAction::Stop);
	CHECK_FALSE(FileSystem::Exists(directory + U"result.json"));
}

// Run alone in a fresh process on each renderer.
TEST_CASE("Shutdown.automation_captures_final_frame", "[.shutdown]")
{
	REQUIRE(Scene::FrameCount() == 0);
	const FilePath directory = WritePlan(U"capture", R"({"version":1,"frames":3,"fixedFPS":60,"capture":[0,2]})");
	auto& automation = static_cast<CAppAutomation&>(*SIV3D_ENGINE(AppAutomation));
	automation.init(directory, SIV3D_ENGINE(Scene)->getSceneTime(), *SIV3D_ENGINE(Renderer));
	constexpr Size size{ 80, 60 };
	Scene::Configure(SceneConfig::Fixed(size));
	Scene::Rect().draw(Palette::Black);
	REQUIRE(System::Update());
	Scene::Rect().draw(Palette::Red);
	ScreenCapture::RequestCurrentFrame();
	REQUIRE(System::Update());
	REQUIRE(ScreenCapture::HasNewFrame());
	Scene::Rect().draw(Palette::Green);
	Scene::SetPaused(true);
	REQUIRE(System::Update());
	Scene::Rect().draw(Palette::Blue);
	REQUIRE_FALSE(System::Update());
	CHECK_FALSE(System::Update());
	CHECK(Scene::FrameCount() == 3);
	CHECK_FALSE(System::GetUserActions() & UserAction::SystemExitCalled);
	CHECK_FALSE(ScreenCapture::HasNewFrame());
	CHECK((ScreenCapture::GetFrame() == Image{ size, Palette::Red }));
	CHECK(Image{ directory + U"frame-000000.png" } == ScreenCapture::GetFrame());
	CHECK_FALSE(FileSystem::Exists(directory + U"frame-000001.png"));
	CHECK((Image{ directory + U"frame-000002.png" } == Image{ size, Palette::Blue }));
	const JSON result = JSON::Load(directory + U"result.json");
	REQUIRE(result.isObject());
	REQUIRE(result["completedFrames"].get<int32>() == 3);
	REQUIRE(result["captures"].size() == 2);
	CHECK(result["captures"][1]["appTime"].get<double>() == (2.0 / 60));
	CHECK(result["captures"][1]["sceneTime"].get<double>() == (1.0 / 60));
}
