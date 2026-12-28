//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "WindowSceneTestHelper.hpp"
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/Window/WindowUtility.hpp>
# if SIV3D_PLATFORM(WINDOWS)
# include "D3D11TestHelper.hpp"
# elif SIV3D_PLATFORM(MACOS)
# include <Siv3D/Renderer/Metal/CRenderer_Metal.hpp>
# include "MetalTextureAllocationFailure.hpp"
# endif

namespace s3d
{
	namespace
	{
		struct RestoreWindowAndScene : Test::WindowSceneSnapshot
		{
			const ColorF background = Scene::GetBackground();

			~RestoreWindowAndScene()
			{
				if (Window::GetState().fullscreen)
				{
					Test::SetFullscreenWithPause(false);
				}
				Window::Restore();
				Window::SetMinimumFrameBufferSize(window.minFrameBufferSize);
				Window::SetStyle(window.style);
				Test::RestorePlacement(window, Test::WindowSizeUnit::Virtual, Test::PlacementOrder::PositionThenSize);
				Scene::Configure(config);
				Scene::SetBackground(background);
				if (window.maximized) { Window::Maximize(); }
				if (window.minimized) { Window::Minimize(); }
			}
		};

		void WaitForMinimized(const bool minimized)
		{
			for (int32 attempt = 0; attempt < 6; ++attempt)
			{
				Test::PauseForWindowTransition();
				REQUIRE(System::Update());
				if (Window::GetState().minimized == minimized) { return; }
			}
			FAIL("The window did not complete the minimize/restore transition");
		}

		void CheckPresentation(const SceneConfig& config)
		{
			const auto& window = Window::GetState();
			REQUIRE_FALSE(window.minimized);
			REQUIRE_FALSE(window.fullscreen);
			const Size scene = (config.sizeMode == SceneSizeMode::Fixed) ? config.fixedSceneSize
				: ((config.sizeMode == SceneSizeMode::Window) ? window.virtualSize : window.frameBufferSize);
			const double scale = Min(double(window.frameBufferSize.x) / scene.x, double(window.frameBufferSize.y) / scene.y);
			const Size resolution = (config.resolutionMode == SceneResolutionMode::SceneSize) ? scene
				: Math::Round(scene * Max(1.0, scale)).asPoint();
			const Vec2 offset = (window.frameBufferSize - scene * scale) * 0.5;
			CHECK(Scene::GetConfig() == config);
			CHECK(Scene::Size() == scene);
			CHECK(Scene::RenderResolution() == resolution);
			CHECK(Scene::ClientToScene(window.frameBufferSize * 0.5).epsilonEquals(scene * 0.5, 1e-5));
			const auto transform = Cursor::GetBaseWindowTransform();
			const auto expected = Mat3x2::Scale(scale).translated(offset);
			CHECK(transform._11 == expected._11);
			CHECK(transform._12 == expected._12);
			CHECK(transform._21 == expected._21);
			CHECK(transform._22 == expected._22);
			// Independent centering arithmetic can leave cancellation residue on the
			// fitted axis. Allow less than one millionth of a pixel in translation.
			CHECK(Vec2{ transform._31, transform._32 }.epsilonEquals(Vec2{ expected._31, expected._32 }, 1e-6));
			const auto all = Cursor::GetLocalTransform() * Cursor::GetCameraTransform() * Cursor::GetBaseWindowTransform();
			CHECK(Cursor::PosF().epsilonEquals(all.inverse().transformPoint(Cursor::PosRaw()), 1e-3));
		}
	}

	TEST_CASE("WindowSceneSync.explicit_geometry_immediate_and_next_frame")
	{
		REQUIRE(System::Update());
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		Window::Restore();
		const Transformer2D local{ Mat3x2::Translate(20, 10), TransformCursor::Yes, Transformer2D::Target::SetLocal };
		const Transformer2D camera{ Mat3x2::Scale(1.5), TransformCursor::Yes, Transformer2D::Target::SetCamera };
		int32 step = 0;
		for (const auto& config : { SceneConfig::Fixed({ 320, 240 }), SceneConfig::Fixed({ 320, 240 }, SceneResolutionMode::Display),
			SceneConfig::PixelArt({ 200, 150 }), SceneConfig::Window(), SceneConfig::Window(SceneResolutionMode::Display), SceneConfig::WindowPixels() })
		{
			CAPTURE(config.sizeMode, config.resolutionMode, config.scalingFilter);
			Scene::Configure(config);
			const Size requested{ 640 + step * 2, 480 + step * 2 };
			if ((step % 3) == 0) { REQUIRE(Window::Resize(requested)); }
			else if ((step % 3) == 1) { REQUIRE(Window::Resize(requested.x, requested.y, CenterWindow::No)); }
			else { REQUIRE(Window::ResizePixels(requested, CenterWindow::No)); }
			CheckPresentation(config);
			Window::SetPos(Window::GetPos() + Point{ 13, 7 });
			CheckPresentation(config);
			REQUIRE(((step % 2) ? Window::CenterToScreen() : Window::CenterToScreen(System::GetCurrentMonitorIndex())));
			CheckPresentation(config);
			const WindowStyle style = (step % 3 == 0) ? WindowStyle::Fixed : ((step % 3 == 1) ? WindowStyle::Sizable : WindowStyle::Frameless);
			Window::SetStyle(style);
			CheckPresentation(config);
			REQUIRE(System::Update());
			CheckPresentation(config);
			++step;
		}
	}

	TEST_CASE("WindowSceneSync.fit_virtual_size")
	{
		using WindowMisc::FitVirtualSize;
		CHECK(FitVirtualSize({ 1280, 800 }, { 1920, 1080 }, 1.0) == Size{ 1280, 800 });
		CHECK(FitVirtualSize({ 1440, 900 }, { 1600, 1150 }, 1.25) == Size{ 1280, 800 });
		CHECK(FitVirtualSize({ 1001, 600 }, { 1000, 460 }, 1.0) == Size{ 767, 460 });

		// A fractional pixel may round down and fit, or round up beyond the work area.
		CHECK(FitVirtualSize({ 1280, 800 }, { 1001, 1000 }, 1.25) == Size{ 801, 501 });
		CHECK(FitVirtualSize({ 1344, 896 }, { 1920, 1000 }, 1.5) == Size{ 999, 666 });
		CHECK(FitVirtualSize({ 1280, 800 }, { 1, 800 }, 1.5) == Size{ 0, 0 });
		CHECK(FitVirtualSize({ 1280, 800 }, { 800, 0 }, 1.0) == Size{ 0, 0 });
	}

	TEST_CASE("WindowSceneSync.resize_to_fit")
	{
		// Run alone to fit the initially hidden HWND before the first frame.
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		const auto config = SceneConfig::Fixed({ 400, 800 });
		Scene::Configure(config);
		const Rect area = System::GetCurrentMonitor().workArea;
		const bool success = Window::ResizeToFit({ 4096, 8192 });
		const auto fitted = Window::GetState();
		CAPTURE(area, restore.window.bounds, restore.window.frameBufferSize, fitted.bounds, fitted.virtualSize, fitted.scaling);
		REQUIRE(success);
		CHECK(area.contains(fitted.bounds));
		CHECK(fitted.bounds.pos == (area.pos + (area.size - fitted.bounds.size) / 2));
		CHECK(Abs(2 * fitted.virtualSize.x - fitted.virtualSize.y) <= 1);
		const Size spare = (area.size - fitted.bounds.size);
		CHECK(((fitted.virtualSize == Size{ 4096, 8192 }) || (Min(spare.x, spare.y) <= 2 * fitted.scaling)));
		CheckPresentation(config);
		REQUIRE(System::Update());
		CHECK(Window::GetState().bounds == fitted.bounds);
		CheckPresentation(config);

		Window::SetStyle(WindowStyle::Sizable);
		const auto follow = SceneConfig::Window();
		Scene::Configure(follow);
		REQUIRE(Window::ResizeToFit(320, 200));
		const auto centered = Window::GetState();
		CHECK(centered.virtualSize == Size{ 320, 200 });
		CheckPresentation(follow);
		Window::SetPos(centered.bounds.pos + Point{ 11, 7 });
		REQUIRE(Window::ResizeToFit(centered.virtualSize));
		CHECK(Window::GetState().bounds == centered.bounds);

		Window::SetMinimumFrameBufferSize(centered.frameBufferSize);
		CHECK_FALSE(Window::ResizeToFit(160, 100));
		CHECK_THROWS_AS(Window::ResizeToFit({ 0, 200 }), Error);
		CHECK_THROWS_AS(Window::ResizeToFit(320, 8193), Error);
		CHECK(Window::GetState().bounds == centered.bounds);
		CheckPresentation(follow);
	}

	TEST_CASE("WindowSceneSync.resize_to_fit_from_screen_edge", "[.screen-coordinates][.window-ui]")
	{
		REQUIRE(System::Update());
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		const auto config = SceneConfig::Fixed({ 1280, 800 });
		Scene::Configure(config);
		const auto monitors = System::EnumerateMonitors();
		REQUIRE_FALSE(monitors.isEmpty());
		for (size_t i = 0; i < monitors.size(); ++i)
		{
			for (const auto style : { WindowStyle::Sizable, WindowStyle::Frameless })
			{
				Window::SetStyle(style);
				REQUIRE(Window::Resize(320, 200));
				REQUIRE(Window::CenterToScreen(i));
				const Rect area = System::GetCurrentMonitor().workArea;
				const auto& window = Window::GetState();
				// Growing at this origin first could move the window to another display.
				Window::SetPos(area.pos + (area.size - window.bounds.size));
				CAPTURE(i, style, area, window.scaling);
				REQUIRE(Window::ResizeToFit(8192, 5120));
				CHECK(System::GetCurrentMonitorIndex() == i);
				CHECK(area.contains(window.bounds));
				CHECK(window.bounds.pos == (area.pos + (area.size - window.bounds.size) / 2));
				CHECK(Abs(5 * window.virtualSize.x - 8 * window.virtualSize.y) <= 4);
				CheckPresentation(config);
				Test::UpdateWithPause();
				CHECK(area.contains(window.bounds));
			}
		}
	}

	TEST_CASE("WindowSceneSync.maximize_restore_and_minimize", "[.window-ui]")
	{
		REQUIRE(System::Update());
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		Window::Restore();
		Window::SetStyle(WindowStyle::Sizable);
		REQUIRE(Window::Resize(600, 400, CenterWindow::No));
		for (const auto& config : { SceneConfig::Window(SceneResolutionMode::Display), SceneConfig::Fixed({ 320, 240 }, SceneResolutionMode::Display) })
		{
			Scene::Configure(config);
			Window::Maximize();
			CheckPresentation(config);
			Test::PauseForWindowTransition();
			REQUIRE(System::Update());
			REQUIRE(Window::GetState().maximized);
			CHECK_FALSE(Window::ResizeToFit(320, 240));
			CHECK(Window::GetState().maximized);
			CheckPresentation(config);
			Window::Restore();
			CheckPresentation(config);
			Test::PauseForWindowTransition();
			REQUIRE(System::Update());
			CheckPresentation(config);
		}
		const Size scene = Scene::Size(), resolution = Scene::RenderResolution();
		const auto config = Scene::GetConfig();
		Window::Minimize();
		CHECK(Scene::Size() == scene);
		CHECK(Scene::RenderResolution() == resolution);
		WaitForMinimized(true);
		CHECK_FALSE(Window::ResizeToFit(320, 240));
		CHECK(Window::GetState().minimized);
		CHECK(Scene::GetConfig() == config);
		CHECK(Scene::Size() == scene);
		CHECK(Scene::RenderResolution() == resolution);
		Window::Restore();
		if (Window::GetState().minimized)
		{
			CHECK(Scene::Size() == scene);
			CHECK(Scene::RenderResolution() == resolution);
		}
		else { CheckPresentation(config); }
		WaitForMinimized(false);
		CheckPresentation(config);
	}

	TEST_CASE("WindowSceneSync.rejected_center_applies_observed_geometry")
	{
		REQUIRE(System::Update());
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		Window::Restore();
		REQUIRE(Window::Resize(600, 400, CenterWindow::No));
		const auto config = SceneConfig::Window(SceneResolutionMode::Display);
		Scene::Configure(config);
		// Native work publishes geometry without applying Scene. A rejected public
		// operation must still synchronize that observed state before returning.
		REQUIRE(SIV3D_ENGINE(Window)->resizeByVirtualSize({ 620, 420 }));
		REQUIRE(Scene::Size() == Size{ 600, 400 });
		const Rect bounds = Window::GetState().bounds;
		CHECK_FALSE(Window::CenterToScreen(std::numeric_limits<size_t>::max()));
		CHECK(Window::GetState().bounds == bounds);
		CheckPresentation(config);
		REQUIRE(System::Update());
		CheckPresentation(config);
	}

	TEST_CASE("WindowSceneSync.invalid_and_same_size_requests")
	{
		REQUIRE(System::Update());
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		Window::Restore();
		REQUIRE(Window::Resize(600, 400, CenterWindow::No));
		Scene::Configure(SceneConfig::Window(SceneResolutionMode::Display));
		const auto window = Window::GetState();
		const auto config = Scene::GetConfig();
		const Size scene = Scene::Size(), resolution = Scene::RenderResolution();
		const auto cursor = Cursor::GetBaseWindowTransform();
		CHECK_THROWS_WITH(Window::Resize(0, 400), Catch::Matchers::StartsWith("Window::Resize()"));
		CHECK_THROWS_WITH(Window::ResizePixels(600, 8193), Catch::Matchers::StartsWith("Window::ResizePixels()"));
		for (const auto unit : { Test::WindowSizeUnit::Virtual, Test::WindowSizeUnit::FrameBuffer })
		{
			CAPTURE(unit);
			for (const Size invalid : { Size{ 0, 400 }, Size{ 600, -1 }, Size{ 8193, 400 }, Size{ 600, 8193 } })
			{
				CAPTURE(invalid);
				CHECK_THROWS_AS(Test::ResizeWindow(invalid, unit, CenterWindow::Yes), Error);
				CHECK(Window::GetState().bounds == window.bounds);
				CHECK(Window::GetState().frameBufferSize == window.frameBufferSize);
				CHECK(Window::GetState().fullscreen == window.fullscreen);
				CHECK(Scene::GetConfig() == config);
				CHECK(Scene::Size() == scene);
				CHECK(Scene::RenderResolution() == resolution);
				CHECK(Cursor::GetBaseWindowTransform() == cursor);
			}
			const Size current = (unit == Test::WindowSizeUnit::Virtual) ? window.virtualSize : window.frameBufferSize;
			REQUIRE(Test::ResizeWindow(current, unit));
			CHECK(Window::GetState().bounds == window.bounds);
		}
		Window::SetPos(window.bounds.pos + Point{ 17, 11 });
		REQUIRE(Window::Resize(window.virtualSize));
		const Rect centered = Window::GetState().bounds;
		REQUIRE(Window::CenterToScreen());
		CHECK(Window::GetState().bounds == centered);
		CHECK_FALSE(Window::CenterToScreen(std::numeric_limits<size_t>::max()));
		CHECK(Window::GetState().bounds == centered);
		CheckPresentation(config);
	}

# if SIV3D_PLATFORM(WINDOWS)

	TEST_CASE("WindowSceneSync.below_minimum_resize_keeps_restoration", "[.window-ui]")
	{
		REQUIRE(System::Update());
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		Window::Restore();
		Window::SetStyle(WindowStyle::Sizable);
		Window::SetMinimumFrameBufferSize({ 200, 200 });
		REQUIRE(Window::Resize(600, 400, CenterWindow::No));
		const auto config = SceneConfig::Window(SceneResolutionMode::Display);
		Scene::Configure(config);
		const auto windowed = Window::GetState();
		Window::Maximize();
		Test::PauseForWindowTransition();
		REQUIRE(Window::GetState().maximized);
		CHECK_FALSE(Window::Resize(1, 1));
		CHECK_FALSE(Window::GetState().maximized);
		CHECK(Window::GetState().bounds == windowed.bounds);
		CHECK(Window::GetState().frameBufferSize == windowed.frameBufferSize);
		CheckPresentation(config);
		REQUIRE(System::Update());
		CheckPresentation(config);
	}

# elif SIV3D_PLATFORM(MACOS)


	TEST_CASE("WindowSceneSync.macOS.center_propagates_scene_allocation_error")
	{
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		const auto originalSamples = Scene::GetMSAASampleCount();
		const ScopeExit restoreSamples{ [=] { Scene::SetMSAASampleCount(originalSamples); } };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		const ScopedViewport2D viewport{ none };
		const ScopedScissorRect2D scissor{ none };
		Window::Restore();
		auto* renderer = static_cast<CRenderer_Metal*>(SIV3D_ENGINE(Renderer));
		const auto config = SceneConfig::Window();
		Scene::SetBackground(Palette::Black);
		REQUIRE(System::Update());
		for (const auto samples : { MSAASampleCount::NoMSAA, Scene::DefaultMSAASampleCount })
		{
			Scene::SetMSAASampleCount(samples);
			const int32 allocationCount = ((samples == MSAASampleCount::NoMSAA) ? 1 : 2);
			for (int32 failOnAttempt = 1; failOnAttempt <= allocationCount; ++failOnAttempt)
			{
				for (const bool indexed : { false, true })
				{
					CAPTURE(samples, failOnAttempt, indexed);
					REQUIRE(Window::Resize(600, 400, CenterWindow::No));
					Scene::Configure(config);
					const auto scene = renderer->getSceneTextureMSAA();
					const auto resolved = renderer->getSceneTextureNonMSAA();
					const auto cursor = Cursor::GetBaseWindowTransform();
					Scene::Rect().draw(Palette::Red);
					Graphics2D::Flush();
					Rect{ 0, 0, 32, 32 }.draw(Palette::Blue);
					REQUIRE(SIV3D_ENGINE(Window)->resizeByVirtualSize({ 620, 420 }));
					const auto nativeSize = Window::GetState().virtualSize;
					{
						Test::TextureAllocationFailure failure{ renderer->getDevice(), failOnAttempt };
						if (indexed) { CHECK_THROWS_AS(Window::CenterToScreen(System::GetCurrentMonitorIndex()), Error); }
						else { CHECK_THROWS_AS(Window::CenterToScreen(), Error); }
						CHECK(failure.attempts.load() == failOnAttempt);
						CHECK(failure.successes.load() == (failOnAttempt - 1));
					}
					CHECK(Window::GetState().virtualSize == nativeSize);
					CHECK(Scene::GetConfig() == config);
					CHECK(Scene::GetMSAASampleCount() == samples);
					CHECK(Scene::Size() == Size{ 600, 400 });
					CHECK(Scene::RenderResolution() == Size{ 600, 400 });
					CHECK(Cursor::GetBaseWindowTransform() == cursor);
					CHECK(renderer->getSceneTextureMSAA().getTexture() == scene.getTexture());
					CHECK(renderer->getSceneTextureNonMSAA().getTexture() == resolved.getTexture());
					if (not indexed)
					{
						// Explicit retry applies the new geometry and clears the executed red draw.
						REQUIRE(Window::CenterToScreen());
						CheckPresentation(config);
					}
					// Without an explicit retry, the retained frame is captured before
					// beginFrame applies the new window geometry. Pending blue survives both paths.
					ScreenCapture::RequestCurrentFrame();
					REQUIRE(System::Update());
					REQUIRE(ScreenCapture::HasNewFrame());
					const auto& image = ScreenCapture::GetFrame();
					REQUIRE(image.size() == (indexed ? Size{ 600, 400 } : Size{ 620, 420 }));
					CHECK(image[240][320] == (indexed ? Palette::Red : Palette::Black));
					CHECK(image[16][16] == Palette::Blue);
					CheckPresentation(config);
					CHECK(Scene::GetMSAASampleCount() == samples);
				}
			}
		}
	}

# endif

	TEST_CASE("WindowSceneSync.placement_across_monitors", "[.screen-coordinates][.window-ui]")
	{
		REQUIRE(System::Update());
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		Window::Restore();
		REQUIRE(Window::Resize(600, 400, CenterWindow::No));
		const auto monitors = System::EnumerateMonitors();
		REQUIRE_FALSE(monitors.isEmpty());
		for (const auto& config : { SceneConfig::Fixed({ 320, 240 }, SceneResolutionMode::Display),
			SceneConfig::Window(SceneResolutionMode::Display), SceneConfig::WindowPixels() })
		{
			Scene::Configure(config);
			for (const bool center : { false, true })
			{
				// Close each route so both APIs cross DPI boundaries in both directions,
				// including when only two monitors are attached.
				const size_t moves = (monitors.size() + (monitors.size() > 1));
				for (size_t step = 0; step < moves; ++step)
				{
					const size_t i = (step % monitors.size());
					const double sourceScaling = Window::GetState().scaling;
					CAPTURE(center, i, monitors[i].name, monitors[i].displayRect, config.sizeMode);
					if (center) { REQUIRE(Window::CenterToScreen(i)); }
					else { Window::SetPos(monitors[i].workArea.pos + Point{ 40, 40 }); }
					CHECK(System::GetCurrentMonitorIndex() == i);
					Catch::cout() << (center ? "CenterToScreen" : "SetPos") << " monitor[" << i
						<< "] scaling " << sourceScaling << " -> " << Window::GetState().scaling
						<< " mode=" << static_cast<int32>(config.sizeMode) << '\n';
					CheckPresentation(config);
					Test::PauseForWindowTransition();
					REQUIRE(System::Update());
					CheckPresentation(config);
				}
			}
		}
	}

	TEST_CASE("WindowSceneSync.fullscreen_resize_uses_final_geometry", "[.fullscreen][.window-ui]")
	{
		REQUIRE(System::Update());
		REQUIRE_FALSE(Window::GetState().fullscreen);
		const RestoreWindowAndScene restore;
		Window::Restore();
		REQUIRE(Window::Resize(600, 400, CenterWindow::No));
		Window::SetFullscreen(true);
		Test::PauseForWindowTransition();
		REQUIRE(System::Update());
		REQUIRE(Window::GetState().fullscreen);
		const auto fullscreen = Window::GetState();
		CHECK_FALSE(Window::ResizeToFit(320, 240));
		CHECK(Window::GetState().fullscreen);
		Window::SetFullscreen(true, System::GetCurrentMonitorIndex());
		CHECK(Window::GetState().bounds == fullscreen.bounds);
		CHECK(Window::GetState().frameBufferSize == fullscreen.frameBufferSize);
		CHECK(Window::GetState().fullscreen);
		Scene::SetBackground(Palette::Black);
		Scene::Configure(SceneConfig::Fixed({ 640, 480 }));
		const auto config = SceneConfig::Window();
		Scene::Configure(config); // KeepSize retains 640 x 480 in fullscreen.
		REQUIRE(Scene::Size() == Size{ 640, 480 });
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		const ScopedViewport2D viewport{ none };
		const ScopedScissorRect2D scissor{ none };
# if SIV3D_PLATFORM(WINDOWS)
		auto* renderer = Test::GetD3D11Renderer();
		const ComPtr<ID3D11Texture2D> texture{ renderer ? renderer->getBackBuffer().getSceneTexture() : nullptr };
# elif SIV3D_PLATFORM(MACOS)
		auto* renderer = static_cast<CRenderer_Metal*>(SIV3D_ENGINE(Renderer));
		const auto texture = renderer->getSceneTextureMSAA();
		const auto resolved = renderer->getSceneTextureNonMSAA();
# endif
		Scene::Rect().draw(Palette::Red);
		Graphics2D::Flush();
		Rect{ 0, 0, 32, 32 }.draw(Palette::Blue);
		const auto monitors = System::EnumerateMonitors();
		if (1 < monitors.size())
		{
			Window::SetFullscreen(true, (System::GetCurrentMonitorIndex() + 1) % monitors.size());
			Test::PauseForWindowTransition();
			REQUIRE(Window::GetState().fullscreen);
			CHECK(Scene::GetConfig() == config);
			CHECK(Scene::Size() == Size{ 640, 480 });
		}
		// Restoring 600 x 400 internally must not replace/clear the 640 x 480 scene.
		REQUIRE(Window::Resize(640, 480));
		Test::PauseForWindowTransition();
		REQUIRE_FALSE(Window::GetState().fullscreen);
		CheckPresentation(config);
# if SIV3D_PLATFORM(WINDOWS)
		if (renderer)
		{
			CHECK(renderer->getBackBuffer().getSceneTexture() == texture.Get());
		}
# elif SIV3D_PLATFORM(MACOS)
		CHECK(renderer->getSceneTextureMSAA().getTexture() == texture.getTexture());
		CHECK(renderer->getSceneTextureNonMSAA().getTexture() == resolved.getTexture());
# endif
		ScreenCapture::RequestCurrentFrame();
		REQUIRE(System::Update());
		REQUIRE(ScreenCapture::HasNewFrame());
		const auto& image = ScreenCapture::GetFrame();
		REQUIRE(image.size() == Size{ 640, 480 });
		CHECK(image[240][320] == Palette::Red);
		CHECK(image[16][16] == Palette::Blue);
		CheckPresentation(config);
	}
}
