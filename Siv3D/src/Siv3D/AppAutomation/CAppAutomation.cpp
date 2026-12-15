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

# include "CAppAutomation.hpp"
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/Image.hpp>
# include <Siv3D/ImageFormat/PNGEncoder.hpp>
# include <Siv3D/JSON.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Scene/IScene.hpp>
# include <Siv3D/Scene/SceneTime.hpp>
# include <Siv3D/ScreenCapture/IScreenCapture.hpp>

namespace s3d
{
	namespace
	{
		constinit bool g_automationEnabled = false;

		struct Plan
		{
			int32 frames = 0;
			int32 fixedFPS = 0;
			Array<int32> capture;
		};

		[[nodiscard]]
		int32 ReadInteger(const JSON& value)
		{
			if (value.isUint())
			{
				const uint64 number = value.get<uint64>();
				if (number <= INT32_MAX)
				{
					return static_cast<int32>(number);
				}
			}

			throw Error{ "Expected a non-negative 32-bit integer in plan.json" };
		}

		[[nodiscard]]
		Plan LoadPlan(const FilePathView path)
		{
			const JSON json = JSON::Load(path);
			if (not FileSystem::Remove(path))
			{
				throw Error{ "Failed to consume plan.json" };
			}

			if ((not json.isObject()) || (not json.contains("version")) || (ReadInteger(json["version"]) != 1)
				|| (not json.contains("frames")) || (not json.contains("capture")) || (not json["capture"].isArray()))
			{
				throw Error{ "Invalid or unsupported plan.json" };
			}

			Plan plan;
			plan.frames = ReadInteger(json["frames"]);
			if (plan.frames == 0)
			{
				throw Error{ "frames must be positive" };
			}

			if (json.contains("fixedFPS"))
			{
				plan.fixedFPS = ReadInteger(json["fixedFPS"]);
				if (plan.fixedFPS == 0)
				{
					throw Error{ "fixedFPS must be positive" };
				}
			}

			const JSON capture = json["capture"];
			for (size_t i = 0; i < capture.size(); ++i)
			{
				const int32 frame = ReadInteger(capture[i]);
				if ((frame >= plan.frames) || (plan.capture && (frame <= plan.capture.back())))
				{
					throw Error{ "Capture indices must be strictly increasing and less than frames" };
				}
				plan.capture.push_back(frame);
			}
			return plan;
		}

		void SaveFile(const FilePath& path, const auto& write)
		{
			const FilePath temp = (path + U".tmp");
			if (FileSystem::Exists(path) || FileSystem::Exists(temp) || (not write(temp)) || (not FileSystem::Rename(temp, path)))
			{
				throw Error{ fmt::format("Failed to save \"{}\"", path) };
			}
		}
	}

	void Internal::EnableAppAutomation() noexcept
	{
		g_automationEnabled = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Session
	//
	////////////////////////////////////////////////////////////////

	struct CAppAutomation::Session
	{
		FilePath directory;
		SceneTime& scene;
		ISiv3DRenderer& renderer;
		Plan plan;
		Image scratch;
		JSON captures = JSON::EmptyArray();

		void checkStep(const int32 nextFrame) const
		{
			if (not plan.fixedFPS)
			{
				return;
			}

			const Hertz frequency{ plan.fixedFPS };
			const auto step = scene.getFixedDeltaTime();
			if ((not step) || (*step != frequency.period()))
			{
				throw Error{ fmt::format("Frame {} requires {} Hz, app fixed step is {}", nextFrame, plan.fixedFPS,
					(step ? fmt::format("{} s", step->count()) : "disabled")) };
			}

			// 初回の差分は 0 秒。最初に時間を進めるまでに上限を広げればよい。
			if ((nextFrame > 0) && (scene.getMaxDeltaTimeSec() < step->count()))
			{
				throw Error{ fmt::format("Frame {} requires {} Hz, MaxDeltaTime ({} s) is shorter than the requested step",
					nextFrame, plan.fixedFPS, scene.getMaxDeltaTimeSec()) };
			}

			// 初回に上限が効くと 2 コマ目に固定区間が始まる。秒数で再指定されても i / F を保つ。
			if (nextFrame <= 1)
			{
				scene.setFixedDeltaTime(frequency);
			}
		}

		void saveFrame(const int32 frame, const ScreenCaptureResult appCapture)
		{
			if ((appCapture == ScreenCaptureResult::Failed)
				|| ((appCapture == ScreenCaptureResult::NotRequested) && (not renderer.captureScreenshot(scratch))))
			{
				throw Error{ fmt::format("Failed to read frame {}", frame) };
			}

			const Image& image = ((appCapture == ScreenCaptureResult::Captured) ? renderer.getScreenCapture() : scratch);
			const FilePath name = U"frame-{:06}.png"_fmt(frame);
			SaveFile(FileSystem::PathAppend(directory, name), [&](FilePathView path) { return PNGEncoder{}.save(image, path); });

			JSON item;
			item["frame"] = frame;
			item["appTime"] = scene.getAppTimeSec();
			item["sceneTime"] = scene.getTimeSec();
			item["width"] = image.width();
			item["height"] = image.height();
			item["file"] = name;
			captures.push_back(item);
		}

		AutomationAction advance(const ScreenCaptureResult appCapture, const bool exitAfterFrame)
		{
			const int32 completed = scene.getFrameCount();
			// 初回の present は Main のループに入る前の準備描画。
			if (completed && (captures.size() < plan.capture.size()) && (plan.capture[captures.size()] == (completed - 1)))
			{
				saveFrame((completed - 1), appCapture);
			}

			if (completed == plan.frames)
			{
				JSON result;
				result["version"] = 1;
				result["completedFrames"] = completed;
				result["captures"] = std::move(captures);
				SaveFile(FileSystem::PathAppend(directory, U"result.json"), [&](FilePathView path) { return result.save(path); });
				return AutomationAction::Stop;
			}

			if (exitAfterFrame)
			{
				throw Error{ fmt::format("App exited after {} of {} frames", completed, plan.frames) };
			}

			checkStep(completed);
			return AutomationAction::Continue;
		}
	};

	CAppAutomation::CAppAutomation() = default;

	CAppAutomation::~CAppAutomation() = default;

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CAppAutomation::init()
	{
		if (g_automationEnabled)
		{
			const FilePath parent = FileSystem::ParentPath(FileSystem::GetExecutablePath());
			init(FileSystem::PathAppend(parent, U"siv8-capture"), SIV3D_ENGINE(Scene)->getSceneTime(), *SIV3D_ENGINE(Renderer));
		}
	}

	void CAppAutomation::init(const FilePathView directory, SceneTime& scene, ISiv3DRenderer& renderer)
	{
		const FilePath path = FileSystem::PathAppend(directory, U"plan.json");
		if (not FileSystem::Exists(path)) // 生成済みアプリの再起動
		{
			return;
		}

		m_session = std::make_unique<Session>(FilePath{ directory }, scene, renderer);
		try
		{
			if (not FileSystem::IsFile(path))
			{
				throw Error{ "Expected a regular file for plan.json" };
			}

			m_session->plan = LoadPlan(path);
			if (m_session->plan.fixedFPS)
			{
				scene.setFixedDeltaTime(Hertz{ m_session->plan.fixedFPS });
			}
		}
		catch (const std::exception& e)
		{
			LOG_FAIL(fmt::format("AppAutomation: {}", e.what()));
			m_session->plan.frames = 0;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	onFrameBoundary
	//
	////////////////////////////////////////////////////////////////

	AutomationAction CAppAutomation::onFrameBoundary(const ScreenCaptureResult appCapture, const bool exitAfterFrame)
	{
		if (not m_session)
		{
			return AutomationAction::Continue;
		}

		if (m_session->plan.frames)
		{
			try
			{
				return m_session->advance(appCapture, exitAfterFrame);
			}
			catch (const std::exception& e)
			{
				LOG_FAIL(fmt::format("AppAutomation: {}", e.what()));
			}
		}
		return AutomationAction::Stop;
	}
}
