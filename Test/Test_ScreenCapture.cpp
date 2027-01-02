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
# include <Siv3D/InputState.hpp>
# include <Siv3D/Keyboard/IKeyboard.hpp>
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Scene/SceneStyle.hpp>
# include <Siv3D/Scene/SceneTime.hpp>
# include <Siv3D/Scene/SceneUtility.hpp>
# include <Siv3D/ScreenCapture/CScreenCapture.hpp>

# if SIV3D_PLATFORM(WINDOWS)
# include "D3D11TestHelper.hpp"
# endif

namespace
{
	class CaptureRenderer final : public ISiv3DRenderer
	{
	public:
		Image image{ 3, 2, Palette::Red };
		bool captureResult = true;
		uint32 captureCalls = 0;
		mutable uint32 imageReads = 0;

		bool captureScreenshot() override
		{
			++captureCalls;
			return captureResult;
		}

		bool captureScreenshot(Image&) override
		{
			FAIL("An application request must not trigger a separate readback");
		}

		const Image& getScreenCapture() const override
		{
			++imageReads;
			return image;
		}

		StringView getName() const override { return U"Capture test renderer"; }
		void init() override {}
		void waitForFrame() override {}
		void beginFrame() override {}
		void flush() override {}
		bool present() override { return true; }
		SceneStyle& getSceneStyle() noexcept override { return m_style; }
		void configureScene(const SceneConfig&) override {}
		SceneConfig getSceneConfig() const noexcept override { return SceneConfig{}; }
		void setSceneSampleCount(uint32) override {}
		uint32 getSceneSampleCount() const noexcept override { return 1; }
		const Size& getSceneSize() const noexcept override { return m_size; }
		const Size& getSceneBufferSize() const noexcept override { return m_size; }
		LetterboxComposition getLetterboxComposition() const noexcept override { return { 1.0, RectF{ m_size } }; }
		void updateSceneSize() override {}
		void setVSyncEnabled(bool) override {}
		bool isVSyncEnabled() const override { return false; }

	private:
		SceneStyle m_style;
		Size m_size{ 3, 2 };
	};

	struct ScopedCaptureSettings
	{
		const FilePath directory = ScreenCapture::GetScreenshotDirectory();
		const FilePath currentDirectory = FileSystem::CurrentDirectory();
		const Array<InputGroup> shortcutKeys = ScreenCapture::GetShortcutKeys();

		ScopedCaptureSettings()
		{
			ScreenCapture::SetShortcutKeys({});
		}

		~ScopedCaptureSettings()
		{
			FileSystem::ChangeCurrentDirectory(currentDirectory);
			ScreenCapture::SetScreenshotDirectory(directory);
			ScreenCapture::SetShortcutKeys(shortcutKeys);
		}
	};

	void CheckSavedFrame(const FilePathView path)
	{
		INFO(Unicode::ToUTF8(path));
		REQUIRE(FileSystem::IsFile(path));
		const Image saved{ path };
		REQUIRE(saved);
		CHECK(saved == ScreenCapture::GetFrame());
	}

	void CheckPNGEncoding(const FilePathView path, const Image& image, const bool sequence = false,
		const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes)
	{
		INFO(Unicode::ToUTF8(path));
		const Blob expected = (sequence
			? PNGEncoder{}.encode(image, PNGFilter::None_, 1, premultiplied)
			: PNGEncoder{}.encode(image, PNGFilter::Fast, 2, premultiplied));
		REQUIRE(expected);
		CHECK(Blob{ path } == expected);
	}
}

TEST_CASE("ScreenCapture.default_directory")
{
	CHECK(ScreenCapture::GetScreenshotDirectory()
		== FileSystem::PathAppend(FileSystem::GetFolderPath(SpecialFolder::Pictures), U"Screenshot/"));
}

TEST_CASE("ScreenCapture.capture_failure_does_not_publish_or_save_stale_image")
{
	CaptureRenderer renderer;
	CScreenCapture capture;
	capture.setScreenshotShortcutKeys({});
	const FilePath saved = Test::OutputPath(U"screen-capture/readback/saved.png");
	const FilePath failed = Test::OutputPath(U"screen-capture/readback/failed.png");

	// Multiple requests share one readback, including memory-only requests.
	capture.requestScreenCapture();
	capture.requestScreenCapture(saved);
	CHECK(capture.update(renderer) == ScreenCaptureResult::Captured);
	REQUIRE(capture.hasNewFrame());
	CHECK(renderer.captureCalls == 1);
	CHECK(Image{ saved } == renderer.image);
	const uint32 previousReads = renderer.imageReads;

	// A failed readback may leave a nonempty previous image in the backend.
	renderer.captureResult = false;
	renderer.image.fill(Palette::Blue);
	capture.requestScreenCapture(saved);
	capture.requestScreenCapture(failed);
	capture.requestScreenCapture();
	CHECK(capture.update(renderer) == ScreenCaptureResult::Failed);
	CHECK_FALSE(capture.hasNewFrame());
	CHECK(renderer.captureCalls == 2);
	CHECK(renderer.imageReads == previousReads);
	CHECK((Image{ saved } == Image{ 3, 2, Palette::Red }));
	CHECK_FALSE(FileSystem::Exists(failed));

	// Failed requests are consumed, and a later request can succeed.
	renderer.captureResult = true;
	CHECK(capture.update(renderer) == ScreenCaptureResult::NotRequested);
	CHECK_FALSE(capture.hasNewFrame());
	CHECK(renderer.captureCalls == 2);
	CHECK_FALSE(FileSystem::Exists(failed));
	capture.requestScreenCapture(saved);
	CHECK(capture.update(renderer) == ScreenCaptureResult::Captured);
	CHECK(capture.hasNewFrame());
	CHECK(renderer.captureCalls == 3);
	CHECK(Image{ saved } == renderer.image);
}

TEST_CASE("ScreenCapture.automation_shares_app_readback_without_retry")
{
	for (const bool success : { true, false })
	{
		CAPTURE(success);
		const FilePath directory = Test::OutputPath(success ? U"screen-capture/shared/" : U"screen-capture/failed/");
		REQUIRE(FileSystem::CreateDirectories(directory));
		JSON plan = JSON::Parse(R"({"frames":1,"capture":[0]})");
		plan["version"] = CAppAutomation::Version;
		REQUIRE(plan.saveMinified(directory + U"plan.json"));

		CaptureRenderer renderer;
		CScreenCapture capture;
		capture.setScreenshotShortcutKeys({});
		SceneTime scene;
		CAppAutomation automation;
		automation.init(directory, scene, renderer);
		REQUIRE(automation.onFrameBoundary(ScreenCaptureResult::NotRequested, false) == AutomationAction::Continue);
		scene.update(0);

		// A failed app save must still allow automation to use a successful readback.
		const FilePath appPath = (directory + U"app.unsupported-image-extension");
		renderer.captureResult = success;
		capture.requestScreenCapture(appPath);
		const auto result = capture.update(renderer);
		CHECK(result == (success ? ScreenCaptureResult::Captured : ScreenCaptureResult::Failed));
		CHECK(automation.onFrameBoundary(result, false) == AutomationAction::Stop);
		CHECK(renderer.captureCalls == 1);
		CHECK(capture.hasNewFrame() == success);
		CHECK_FALSE(FileSystem::Exists(appPath));
		CHECK(FileSystem::IsFile(directory + U"result.json") == success);

		const FilePath frame = (directory + U"frame-000000.png");
		if (success)
		{
			CHECK(Image{ frame } == renderer.image);
			CheckPNGEncoding(frame, renderer.image, false, IsAlphaPremultiplied::No);
		}
		else
		{
			// The renderer still holds a previous image. It must never be read.
			CHECK(renderer.imageReads == 0);
			CHECK_FALSE(FileSystem::Exists(frame));
		}
		CHECK(capture.update(renderer) == ScreenCaptureResult::NotRequested);
		CHECK_FALSE(capture.hasNewFrame());
		CHECK(renderer.captureCalls == 1);
	}
}

TEST_CASE("ScreenCapture.recording_and_snapshot_share_one_image")
{
	const FilePath directory = Test::OutputPath(U"screen-capture/sequence/");
	REQUIRE(FileSystem::CreateDirectories(directory));
	JSON plan = JSON::Parse(R"({"frames":5,"fixedFPS":60,"capture":[2,4],
		"record":{"start":1,"count":2,"format":"png"}})");
	plan["version"] = CAppAutomation::Version;
	REQUIRE(plan.save(directory + U"plan.json"));

	CaptureRenderer renderer;
	SceneTime scene;
	CAppAutomation automation;
	automation.init(directory, scene, renderer);
	REQUIRE(automation.onFrameBoundary(ScreenCaptureResult::NotRequested, false) == AutomationAction::Continue);
	for (int32 i = 0; i < 5; ++i)
	{
		scene.update(i);
		renderer.image[0][0] = Color{ 7, 53, 129, (i * 30) };
		const bool sequence = ((i == 1) || (i == 2));
		const bool requested = (sequence || (i == 4));
		const auto status = (requested ? ScreenCaptureResult::Captured : ScreenCaptureResult::NotRequested);
		const auto action = automation.onFrameBoundary(status, false);
		REQUIRE(action == ((i == 4) ? AutomationAction::Stop : AutomationAction::Continue));
		const FilePath path = directory + U"frame-{:06}.png"_fmt(i);
		CHECK(FileSystem::IsFile(path) == requested);
		if (requested)
		{
			CHECK(Image{ path, PremultiplyAlpha::No } == renderer.image);
			CheckPNGEncoding(path, renderer.image, sequence, IsAlphaPremultiplied::No);
		}
	}
	CHECK(renderer.imageReads == 3);
	CHECK(renderer.captureCalls == 0);
	const JSON result = JSON::Load(directory + U"result.json");
	REQUIRE(result.isObject());
	CHECK(result["version"].get<int32>() == CAppAutomation::Version);
	CHECK(result["completedFrames"].get<int32>() == 5);
	CHECK(result["captures"].size() == 2);
	CHECK(result["record"]["start"].get<int32>() == 1);
	CHECK(result["record"]["count"].get<int32>() == 2);
	CHECK(result["record"]["timing"]["sharedFrames"].get<int32>() == 2);
}

TEST_CASE("ScreenCapture.shortcut_only_applies_without_an_app_request")
{
	const ScopedCaptureSettings settings;
	const FilePath directory = Test::OutputPath(U"screen-capture/shortcut/");
	ScreenCapture::SetScreenshotDirectory(directory);
	REQUIRE(System::Update());
	ScreenCapture::SetShortcutKeys({ KeyF12 });
	auto& key = SIV3D_ENGINE(Keyboard)->getInputState(KeyF12.code());
	const ScopeExit restore{ [&, saved = key] { key = saved; } };

	key.reset();
	key.update(true);
	ScreenCapture::RequestCurrentFrame();
	REQUIRE(System::Update());
	REQUIRE(ScreenCapture::HasNewFrame());
	CHECK_FALSE(FileSystem::Exists(directory));

	key.reset();
	key.update(true);
	REQUIRE(System::Update());
	REQUIRE(ScreenCapture::HasNewFrame());
	const auto files = FileSystem::DirectoryContents(directory, Recursive::No);
	REQUIRE(files.size() == 1);
	CheckSavedFrame(files.front());
	CheckPNGEncoding(files.front(), ScreenCapture::GetFrame());
}

TEST_CASE("ScreenCapture.named_and_automatic_save")
{
	const ScopedCaptureSettings settings;
	const FilePath directory = Test::OutputPath(U"screen-capture/named-名前-😀/");
	// A trailing separator is optional, and configuration does not create folders.
	ScreenCapture::SetScreenshotDirectory(directory.substr(0, directory.size() - 1));
	CHECK(ScreenCapture::GetScreenshotDirectory() == directory);
	CHECK_FALSE(FileSystem::Exists(directory));

	REQUIRE(System::Update());
	Rect{ 10, 10, 40, 40 }.draw(Palette::Red);
	ScreenCapture::SaveCurrentFrame(U"boss-clear-勝利-😀.png");
	ScreenCapture::SaveCurrentFrame();
	CHECK_FALSE(FileSystem::Exists(directory));
	REQUIRE(System::Update());
	REQUIRE(ScreenCapture::HasNewFrame());

	const auto files = FileSystem::DirectoryContents(directory, Recursive::No);
	REQUIRE(files.size() == 2);
	CheckPNGEncoding(directory + U"boss-clear-勝利-😀.png", ScreenCapture::GetFrame());
	for (const auto& file : files)
	{
		CheckSavedFrame(file);
		if (FileSystem::FileName(file) != U"boss-clear-勝利-😀.png")
		{
			const String name = FileSystem::FileName(file);
			CHECK(name.size() == 23); // yyyyMMdd-HHmmss-SSS.png
			CHECK(name.ends_with(U".png"));
		}
	}

	// Reusing a name overwrites the file with the newly captured frame.
	Rect{ 10, 10, 40, 40 }.draw(Palette::Blue);
	ScreenCapture::SaveCurrentFrame(U"boss-clear-勝利-😀.png");
	REQUIRE(System::Update());
	CheckSavedFrame(directory + U"boss-clear-勝利-😀.png");
	CHECK(FileSystem::DirectoryContents(directory, Recursive::No).size() == 2);
}

TEST_CASE("ScreenCapture.destinations_are_fixed_when_requested")
{
	const ScopedCaptureSettings settings;
	const FilePath root = Test::OutputPath(U"screen-capture/resolve/");
	const FilePath first = (root + U"first/");
	const FilePath second = (root + U"second/");
	REQUIRE(FileSystem::CreateDirectories(first));
	REQUIRE(FileSystem::CreateDirectories(second));
	REQUIRE(FileSystem::ChangeCurrentDirectory(first));
	ScreenCapture::SetScreenshotDirectory(U"named");
	CHECK(ScreenCapture::GetScreenshotDirectory() == (first + U"named/"));

	REQUIRE(System::Update());
	ScreenCapture::SaveCurrentFrame(U"first.png");
	ScreenCapture::SaveCurrentFrameTo(U"relative/sub/shot.png");
	ScreenCapture::SaveCurrentFrameTo(root + U"absolute/sub/shot.png");
	CHECK(FileSystem::ChangeCurrentDirectory(second));
	// Changing the working directory alone must not move the configured directory.
	ScreenCapture::SaveCurrentFrame(U"still-first.png");
	ScreenCapture::SetScreenshotDirectory(U"named/");
	ScreenCapture::SaveCurrentFrame(U"second.png");
	CHECK_FALSE(FileSystem::Exists(first + U"named/"));
	REQUIRE(System::Update());
	REQUIRE(ScreenCapture::HasNewFrame());

	for (const auto& path : { first + U"named/first.png", first + U"named/still-first.png",
		first + U"relative/sub/shot.png", root + U"absolute/sub/shot.png", second + U"named/second.png" })
	{
		CheckSavedFrame(path);
	}
	CHECK_FALSE(FileSystem::Exists(second + U"relative/"));
	CHECK_FALSE(FileSystem::Exists(second + U"named/first.png"));
	CHECK_FALSE(FileSystem::Exists(first + U"named/relative/"));
}

TEST_CASE("ScreenCapture.rejects_invalid_names_and_empty_paths")
{
	const ScopedCaptureSettings settings;
	const FilePath directory = Test::OutputPath(U"screen-capture/invalid/");
	ScreenCapture::SetScreenshotDirectory(directory);
	const String embeddedNul{ U"shot.png\0other.png", 18 };

	ScreenCapture::SetScreenshotDirectory(U"");
	CHECK(ScreenCapture::GetScreenshotDirectory() == directory);
	ScreenCapture::SetScreenshotDirectory(embeddedNul);
	CHECK(ScreenCapture::GetScreenshotDirectory() == directory);
	ScreenCapture::SetScreenshotDirectory(Resource(U"screen-capture/"));
	CHECK(ScreenCapture::GetScreenshotDirectory() == directory);

	REQUIRE(System::Update());
	for (const FilePathView name : { U"", U".", U"..", U"nested/shot.png", U"../shot.png",
		U"nested\\shot.png", U"C:shot.png", U"C:\\shot.png", U"/shot.png", U"\\\\server\\share\\shot.png" })
	{
		ScreenCapture::SaveCurrentFrame(name);
	}
	ScreenCapture::SaveCurrentFrame(embeddedNul);
	ScreenCapture::SaveCurrentFrameTo(U"");
	ScreenCapture::SaveCurrentFrameTo(embeddedNul);
	REQUIRE(System::Update());
	CHECK_FALSE(ScreenCapture::HasNewFrame());
	CHECK_FALSE(FileSystem::Exists(directory));

	// Memory-only capture remains explicit and does not create a directory.
	ScreenCapture::RequestCurrentFrame();
	REQUIRE(System::Update());
	CHECK(ScreenCapture::HasNewFrame());
	CHECK_FALSE(ScreenCapture::GetFrame().isEmpty());
	CHECK_FALSE(FileSystem::Exists(directory));
	REQUIRE(System::Update());
	CHECK_FALSE(ScreenCapture::HasNewFrame());
}

TEST_CASE("ScreenCapture.failed_save_does_not_redirect_or_block_other_requests")
{
	const ScopedCaptureSettings settings;
	const FilePath root = Test::OutputPath(U"screen-capture/failure/");
	ScreenCapture::SetScreenshotDirectory(root + U"fallback/");
	const FilePath blocked = (root + U"directory.png/");

	REQUIRE(System::Update());
	ScreenCapture::SaveCurrentFrameTo(blocked.substr(0, blocked.size() - 1));
	// Turn the destination into a directory after accepting the file path.
	CHECK(FileSystem::CreateDirectories(blocked));
	ScreenCapture::SaveCurrentFrameTo(root + U"unknown.unsupported-image-extension");
	ScreenCapture::SaveCurrentFrameTo(root + U"success.png");
	ScreenCapture::RequestCurrentFrame();
	REQUIRE(System::Update());
	CHECK(ScreenCapture::HasNewFrame());
	CheckSavedFrame(root + U"success.png");
	CHECK(FileSystem::IsDirectory(blocked));
	CHECK(FileSystem::IsEmptyDirectory(blocked));
	CHECK_FALSE(FileSystem::Exists(root + U"unknown.unsupported-image-extension"));
	CHECK_FALSE(FileSystem::Exists(root + U"fallback/"));
}

# if SIV3D_PLATFORM(WINDOWS)

TEST_CASE("ScreenCapture.D3D11.alternating_destinations_share_staging_texture")
{
	const auto& device = Test::RequireD3D11Renderer()->getDevice();
	const Size appSize{ 7, 3 };
	const Size otherSize{ 13, 5 };
	auto app = D3D11InternalTexture2D::CreateRenderTexture(device.getDevice(), appSize);
	auto other = D3D11InternalTexture2D::CreateRenderTexture(device.getDevice(), otherSize);
	app.clear(device.getContext(), Palette::Red);
	other.clear(device.getContext(), Palette::Green);
	D3D11ScreenCapture capture;
	capture.init(device);
	REQUIRE(capture.capture(app.getTexture(), appSize));
	const Color* const appPixels = capture.getImage().data();

	// Both destinations already have the right size. Only the staging size changes.
	Image destination{ otherSize, Palette::Black };
	const Color* const otherPixels = destination.data();
	REQUIRE(capture.capture(other.getTexture(), otherSize, destination));
	CHECK(destination.data() == otherPixels);
	CHECK((destination == Image{ otherSize, Palette::Green }));
	CHECK((capture.getImage() == Image{ appSize, Palette::Red }));

	app.clear(device.getContext(), Palette::Blue);
	REQUIRE(capture.capture(app.getTexture(), appSize));
	CHECK(capture.getImage().data() == appPixels);
	CHECK((capture.getImage() == Image{ appSize, Palette::Blue }));
	CHECK((destination == Image{ otherSize, Palette::Green }));

	// A different destination may also need resizing with the same staging texture.
	REQUIRE(capture.capture(app.getTexture(), appSize, destination));
	CHECK(destination == capture.getImage());
}

TEST_CASE("ScreenCapture.D3D11.failed_map_preserves_readback")
{
	// Exercise the same staging read as the immediate context without inducing device loss.
	struct Context
	{
		HRESULT result = E_FAIL;
		D3D11_MAPPED_SUBRESOURCE mapped{};
		int32 maps = 0;
		int32 unmaps = 0;

		HRESULT Map(ID3D11Resource*, UINT, D3D11_MAP, UINT, D3D11_MAPPED_SUBRESOURCE* out)
		{
			++maps;
			*out = mapped;
			return result;
		}

		void Unmap(ID3D11Resource*, UINT) noexcept
		{
			++unmaps;
		}
	} context;

	const Size size{ 2, 2 };
	const Size larger{ 7, 3 };
	Image image;
	const auto read = [&](const Size target, Image& destination)
	{
		return D3D11ScreenCapture::ReadStagingTexture(&context, nullptr, target, destination);
	};

	CHECK_FALSE(read(size, image));
	CHECK(image.isEmpty());
	CHECK(context.maps == 1);
	CHECK(context.unmaps == 0);

	// The last pixel in each row is padding. Source alpha must not be published.
	Color rows[2][3] = {
		{ Color{ 1, 2, 3, 4 }, Palette::Red, Palette::Black },
		{ Palette::Green, Palette::Blue, Palette::Black }
	};
	context.result = S_OK;
	context.mapped = { rows[0], sizeof(rows[0]), sizeof(rows) };
	REQUIRE(read(size, image));
	Image expected{ size };
	expected[0][0] = Color{ 1, 2, 3 };
	expected[0][1] = Palette::Red;
	expected[1][0] = Palette::Green;
	expected[1][1] = Palette::Blue;
	REQUIRE(image == expected);
	const Color* const pixels = image.data();

	context.result = E_FAIL;
	context.mapped = {};
	for (const Size target : { size, larger })
	{
		CAPTURE(target);
		CHECK_FALSE(read(target, image));
		CHECK(image.data() == pixels);
		CHECK(image == expected);
	}

	Image external{ 3, 1, Color{ 7, 5, 3, 1 } };
	const Image original = external;
	CHECK_FALSE(read(larger, external));
	CHECK(external == original);
	CHECK(context.maps == 5);
	CHECK(context.unmaps == 1);

	// A successful Map with no data still requires exactly one Unmap.
	context.result = S_OK;
	CHECK_FALSE(read(larger, image));
	CHECK(image == expected);
	CHECK(context.unmaps == 2);

	context.mapped = { expected.data(), static_cast<UINT>(expected.bytesPerRow()), 0 };
	REQUIRE(read(size, external));
	CHECK(external == expected);
	CHECK(context.maps == 7);
	CHECK(context.unmaps == 3);
}

TEST_CASE("ScreenCapture.D3D11.failed_staging_resize_preserves_readback")
{
	auto* renderer = Test::RequireD3D11Renderer();
	const auto& device = renderer->getDevice();
	const Size size{ 7, 3 };
	auto source = D3D11InternalTexture2D::CreateRenderTexture(device.getDevice(), size);
	source.clear(device.getContext(), Palette::Red);
	D3D11ScreenCapture capture;
	capture.init(device);
	REQUIRE(capture.capture(source.getTexture(), size));
	const Color* const pixels = capture.getImage().data();
	CHECK((capture.getImage() == Image{ size, Palette::Red }));

	// Texture creation must fail before the mismatched source can be copied.
	const Size unsupportedSize{ D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION + 1, 1 };
	CHECK_FALSE(capture.capture(source.getTexture(), unsupportedSize));
	CHECK(capture.getImage().data() == pixels);
	CHECK((capture.getImage() == Image{ size, Palette::Red }));

	// The old-size staging texture must still be usable after the failed resize.
	source.clear(device.getContext(), Palette::Blue);
	REQUIRE(capture.capture(source.getTexture(), size));
	CHECK(capture.getImage().data() == pixels);
	CHECK((capture.getImage() == Image{ size, Palette::Blue }));
}

TEST_CASE("ScreenCapture.windows_drive_and_root_relative_paths")
{
	const ScopedCaptureSettings settings;
	const FilePath root = Test::OutputPath(U"screen-capture/windows/");
	REQUIRE(FileSystem::CreateDirectories(root));
	REQUIRE(FileSystem::ChangeCurrentDirectory(root));
	ScreenCapture::SetScreenshotDirectory(root + U"unused/");
	// A checkout on a UNC share has no drive letter for these cases.
	if ((root.size() < 3) || (root[1] != U':'))
	{
		SKIP("Drive-relative paths require a checkout on a drive-letter volume");
	}

	REQUIRE(System::Update());
	ScreenCapture::SaveCurrentFrameTo((root + U"absolute.png").replaced(U'/', U'\\'));
	ScreenCapture::SaveCurrentFrameTo(root.substr(0, 2) + U"drive-relative.png");
	ScreenCapture::SaveCurrentFrameTo((root.substr(2) + U"root-relative.png").replaced(U'/', U'\\'));
	CHECK(FileSystem::ChangeCurrentDirectory(settings.currentDirectory));
	REQUIRE(System::Update());
	for (const FilePathView name : { U"absolute.png", U"drive-relative.png", U"root-relative.png" })
	{
		CheckSavedFrame(root + name);
	}
	CHECK_FALSE(FileSystem::Exists(root + U"unused/"));
}

# endif
