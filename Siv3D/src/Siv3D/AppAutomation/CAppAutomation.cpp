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
# include <Siv3D/Keyboard.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/Random.hpp>
# include <Siv3D/Time.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/WindowState.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Scene/IScene.hpp>
# include <Siv3D/Scene/SceneTime.hpp>
# include <Siv3D/ScreenCapture/IScreenCapture.hpp>
# include <Siv3D/Window/IWindow.hpp>

namespace s3d
{
	namespace
	{
		constinit bool g_automationEnabled = false;
		constinit Internal::AutomationVideoWriterFactory g_createVideoWriter = nullptr;

		struct RecordingRange
		{
			int32 start = 0;
			int32 count = 0;
			bool video = false;

			[[nodiscard]]
			bool contains(const int32 frame) const noexcept
			{
				return ((start <= frame) && (frame < (start + count)));
			}
		};

		// Only frames with edits need storage. Hold the complete sets as of each edit.
		struct InputChange
		{
			int32 frame = 0;
			std::bitset<256> keys;
			std::bitset<3> buttons;
			Vec2 cursor{ 0, 0 };
			double wheel = 0;
		};

		struct Playback
		{
			Array<InputChange> changes;
			size_t next = 0;
			AutomationInput input;
			Optional<int32> firstUnfocusedFrame;

			void prepare(const int32 frame)
			{
				input.frame = frame;
				input.wheel = 0;
				if ((next == changes.size()) || (changes[next].frame != frame))
				{
					return;
				}

				const InputChange& change = changes[next++];
				const auto apply = [frame](auto& held, const auto& requested, auto& downFrame)
				{
					const auto newlyPressed = (requested & ~held);
					if (newlyPressed.any())
					{
						for (size_t i = 0; i < newlyPressed.size(); ++i)
						{
							if (newlyPressed[i]) { downFrame[i] = frame; }
						}
					}
					held = requested;
				};

				apply(input.keys, change.keys, input.keyDownFrame);
				apply(input.buttons, change.buttons, input.buttonDownFrame);
				input.cursor = change.cursor;
				input.wheel = change.wheel;
			}
		};

		struct Plan
		{
			int32 version = 0;
			int32 frames = 0;
			int32 fixedFPS = 0;
			Optional<uint64> seed;
			Array<int32> capture;
			RecordingRange record;
			std::unique_ptr<Playback> playback;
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

		void ReadCodes(const JSON& values, auto& codes)
		{
			if (not values.isArray())
			{
				throw Error{ "Expected a list of input codes" };
			}

			codes.reset();
			for (const auto& value : values.arrayView())
			{
				const size_t code = ReadInteger(value);
				if ((codes.size() <= code) || codes[code])
				{
					throw Error{ "Invalid or duplicate input code" };
				}
				codes.set(code);
			}
		}

		[[nodiscard]]
		double ReadInputValue(const JSON& value)
		{
			if (value.isNumber())
			{
				const double number = value.get<double>();
				if (InRange(number, -32767.0, 32767.0))
				{
					return number;
				}
			}
			throw Error{ "Invalid cursor coordinate or wheel amount" };
		}

		[[nodiscard]]
		std::unique_ptr<Playback> ReadPlayback(const JSON& values, const int32 frames, const int32 fixedFPS)
		{
			if ((not fixedFPS) || (not values.isArray()) || (values.size() == 0))
			{
				throw Error{ "Playback requires fixedFPS and a non-empty input array" };
			}

			auto playback = std::make_unique<Playback>();
			playback->input.fixedFPS = fixedFPS;
			playback->changes.reserve(values.size());
			InputChange change;
			for (const auto& item : values.arrayView())
			{
				if ((not item.isObject()) || (not item.contains("frame")))
				{
					throw Error{ "Expected an input change with a frame number" };
				}
				const int32 frame = ReadInteger(item["frame"]);
				if ((frames <= frame) || (playback->changes && (frame <= change.frame)))
				{
					throw Error{ "Input frames must be strictly increasing and less than frames" };
				}

				change.frame = frame;
				change.wheel = 0;
				size_t fields = 1;
				if (item.contains("keys"))
				{
					ReadCodes(item["keys"], change.keys);
					const auto combine = [&](const Input either, const Input left, const Input right)
					{
						if (change.keys[left.code()] || change.keys[right.code()]) { change.keys.set(either.code()); }
					};
					combine(KeyShift, KeyLShift, KeyRShift);
					combine(KeyControl, KeyLControl, KeyRControl);
					combine(KeyAlt, KeyLAlt, KeyRAlt);
					combine(KeyCommand, KeyLeftCommand, KeyRightCommand);
					++fields;
				}
				if (item.contains("buttons"))
				{
					ReadCodes(item["buttons"], change.buttons);
					++fields;
				}
				if (item.contains("cursor"))
				{
					const JSON cursor = item["cursor"];
					if ((not cursor.isArray()) || (cursor.size() != 2))
					{
						throw Error{ "Expected a cursor position [x, y]" };
					}
					change.cursor = Vec2{ ReadInputValue(cursor[0]), ReadInputValue(cursor[1]) };
					++fields;
				}
				if (item.contains("wheel"))
				{
					change.wheel = ReadInputValue(item["wheel"]);
					++fields;
				}
				if ((fields == 1) || (fields != item.size()))
				{
					throw Error{ "Empty input change or unknown input field" };
				}
				playback->changes.push_back(change);
			}
			return playback;
		}

		[[nodiscard]]
		Plan LoadPlan(const FilePathView path)
		{
			const JSON json = JSON::Load(path);
			if (not FileSystem::Remove(path))
			{
				throw Error{ "Failed to consume plan.json" };
			}

			const bool recording = json.contains("record");
			const bool replaying = json.contains("input");
			const bool seeded = json.contains("seed");
			const int32 version = (seeded ? 4 : (replaying ? 3 : (recording ? 2 : 1)));
			if ((not json.isObject()) || (not json.contains("version")) || (ReadInteger(json["version"]) != version)
				|| (not json.contains("frames")) || (not json.contains("capture")) || (not json["capture"].isArray()))
			{
				throw Error{ "Invalid or unsupported plan.json" };
			}

			Plan plan;
			plan.version = version;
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

			if (seeded)
			{
				if (not json["seed"].isUint())
				{
					throw Error{ "seed must be an unsigned 64-bit integer" };
				}
				plan.seed = json["seed"].get<uint64>();
			}

			if (replaying)
			{
				plan.playback = ReadPlayback(json["input"], plan.frames, plan.fixedFPS);
			}

			if (recording)
			{
				const JSON record = json["record"];
				if ((not plan.fixedFPS) || (not record.isObject()) || (not record.contains("start"))
					|| (not record.contains("count")) || (not record.contains("format")))
				{
					throw Error{ "Recording requires fixedFPS, start, count and format" };
				}

				auto& range = plan.record;
				range.start = ReadInteger(record["start"]);
				range.count = ReadInteger(record["count"]);
				if ((range.count == 0) || ((plan.frames - range.start) < range.count))
				{
					throw Error{ "Recording range must fit in the completed frames" };
				}

				range.video = (record["format"] == "mp4");
				if ((not range.video) && (record["format"] != "png"))
				{
					throw Error{ "Unknown recording format" };
				}
				if (range.video && (not g_createVideoWriter))
				{
					throw Error{ "No MP4 writer linked for this run" };
				}
			}

			for (const auto& value : json["capture"].arrayView())
			{
				const int32 frame = ReadInteger(value);
				if ((frame >= plan.frames) || (plan.capture && (frame <= plan.capture.back())))
				{
					throw Error{ "Capture indices must be strictly increasing and less than frames" };
				}
				plan.capture.push_back(frame);
			}
			return plan;
		}

		// 収録中の画像をため込まず、最初の 1 枚で画面サイズを確定する。
		struct Recording
		{
			Size size{ 0, 0 };
			int32 written = 0;
			FilePath temp;
			std::unique_ptr<IAutomationVideoWriter> writer;

			int64 begin = 0, elapsed = 0;
			int64 readback = 0, png = 0, video = 0, finalize = 0;
			int32 shared = 0;

			~Recording()
			{
				writer.reset();
				if (temp && FileSystem::IsFile(temp))
				{
					FileSystem::Remove(temp);
				}
			}

			void checkFrame(const RecordingRange& range, const int32 frame, const Image& image)
			{
				if (frame != (range.start + written))
				{
					throw Error{ "Non-contiguous recording" };
				}
				if (not written)
				{
					size = image.size();
				}
				else if (size != image.size())
				{
					throw Error{ fmt::format("Resolution changed from {}x{} to {}x{} during recording",
						size.x, size.y, image.width(), image.height()) };
				}
			}

			void append(const Plan& plan, const FilePath& directory, const Image& image)
			{
				if (plan.record.video)
				{
					const int64 start = Time::GetNanosec();
					if (not writer)
					{
						const FilePath path = FileSystem::PathAppend(directory, U"recording.tmp.mp4");
						if (FileSystem::Exists(path) || FileSystem::Exists(FileSystem::PathAppend(directory, U"recording.mp4")))
						{
							throw Error{ "Recording output already exists" };
						}
						temp = path;
						writer = g_createVideoWriter(Unicode::ToUTF8(temp), size.x, size.y, plan.fixedFPS);
						if (not writer)
						{
							throw Error{ "Failed to create MP4 writer" };
						}
					}

					writer->write(image.data(), written);
					video += (Time::GetNanosec() - start);
				}

				if (++written == plan.record.count)
				{
					const int64 start = Time::GetNanosec();
					if (writer)
					{
						writer->finish();
						writer.reset();
						finalize = (Time::GetNanosec() - start);
					}
					elapsed = (Time::GetNanosec() - begin);
				}
			}

			[[nodiscard]]
			JSON publish(const Plan& plan, const FilePath& directory)
			{
				if (written != plan.record.count)
				{
					throw Error{ "Incomplete recording" };
				}
				JSON result;
				result["format"] = (plan.record.video ? "mp4" : "png");
				result["start"] = plan.record.start;
				result["count"] = written;
				result["fps"] = plan.fixedFPS;
				result["width"] = size.x;
				result["height"] = size.y;
				if (plan.record.video)
				{
					const FilePath path = FileSystem::PathAppend(directory, U"recording.mp4");
					if (FileSystem::Exists(path) || (not FileSystem::Rename(temp, path)))
					{
						throw Error{ "Failed to publish recording.mp4" };
					}
					temp.clear();
					result["file"] = "recording.mp4";
				}

				// 指定区間にかかった実時間。GPU の単独実行時間とは異なる。
				JSON timing;
				timing["elapsedSeconds"] = (elapsed / 1e9);
				timing["readbackSeconds"] = (readback / 1e9);
				timing["sharedFrames"] = shared;
				timing["pngSeconds"] = (png / 1e9);
				timing["videoSeconds"] = (video / 1e9);
				timing["finalizeSeconds"] = (finalize / 1e9);
				result["timing"] = std::move(timing);
				return result;
			}
		};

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

	void Internal::RegisterAutomationVideoWriter(const AutomationVideoWriterFactory factory) noexcept
	{
		g_createVideoWriter = factory;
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
		Recording recording;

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

		void saveFrame(const int32 frame, const ScreenCaptureResult appCapture, const bool snapshot, const bool record)
		{
			const int64 start = (record ? Time::GetNanosec() : 0);
			if ((appCapture == ScreenCaptureResult::Failed)
				|| ((appCapture == ScreenCaptureResult::NotRequested) && (not renderer.captureScreenshot(scratch))))
			{
				throw Error{ fmt::format("Failed to read frame {}", frame) };
			}

			const bool shared = (appCapture == ScreenCaptureResult::Captured);
			const Image& image = (shared ? renderer.getScreenCapture() : scratch);
			if (record)
			{
				if (shared)
				{
					++recording.shared;
				}
				else
				{
					recording.readback += (Time::GetNanosec() - start);
				}
				recording.checkFrame(plan.record, frame, image);
			}

			// 連番と単独の PNG は同じアプリ側の番号を使い、重複して保存しない。
			if (snapshot || (not plan.record.video))
			{
				const int64 pngStart = (record ? Time::GetNanosec() : 0);
				const FilePath name = U"frame-{:06}.png"_fmt(frame);
				SaveFile(FileSystem::PathAppend(directory, name), [&](const FilePathView path)
				{
					// 連番は圧縮率より速度を優先する。単発の撮影には標準設定を使う。
					if (record && (not plan.record.video))
					{
						return PNGEncoder{}.save(image, path, PNGFilter::None_, 1);
					}
					return PNGEncoder{}.save(image, path);
				});
				if (record)
				{
					recording.png += (Time::GetNanosec() - pngStart);
				}

				if (snapshot)
				{
					JSON item;
					item["frame"] = frame;
					item["appTime"] = scene.getAppTimeSec();
					item["sceneTime"] = scene.getTimeSec();
					item["width"] = image.width();
					item["height"] = image.height();
					item["file"] = name;
					captures.push_back(item);
				}
			}

			if (record)
			{
				recording.append(plan, directory, image);
			}
		}

		AutomationAction advance(const ScreenCaptureResult appCapture, const bool exitAfterFrame)
		{
			const int32 completed = scene.getFrameCount();
			// 初回の present は Main のループに入る前の準備描画。
			const int32 frame = (completed - 1);
			if (plan.playback && (0 <= frame) && (not plan.playback->firstUnfocusedFrame)
				&& (not SIV3D_ENGINE(Window)->getState().focused))
			{
				plan.playback->firstUnfocusedFrame = frame;
			}
			const bool snapshot = ((captures.size() < plan.capture.size()) && (plan.capture[captures.size()] == frame));
			const bool record = plan.record.contains(frame);
			if (snapshot || record)
			{
				saveFrame(frame, appCapture, snapshot, record);
			}

			if (completed == plan.frames)
			{
				JSON result;
				result["version"] = plan.version;
				result["completedFrames"] = completed;
				result["captures"] = std::move(captures);
				if (plan.seed)
				{
					result["seed"] = *plan.seed;
				}
				if (plan.playback && plan.playback->firstUnfocusedFrame)
				{
					result["firstUnfocusedFrame"] = *plan.playback->firstUnfocusedFrame;
				}
				if (plan.record.count)
				{
					result["record"] = recording.publish(plan, directory);
				}
				SaveFile(FileSystem::PathAppend(directory, U"result.json"), [&](FilePathView path) { return result.save(path); });
				return AutomationAction::Stop;
			}

			if (exitAfterFrame)
			{
				throw Error{ fmt::format("App exited after {} of {} frames", completed, plan.frames) };
			}

			checkStep(completed);
			if (plan.playback)
			{
				plan.playback->prepare(completed);
			}
			if (plan.record.count && (completed == plan.record.start))
			{
				recording.begin = Time::GetNanosec();
			}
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

		m_input = nullptr;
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
			if (m_session->plan.playback)
			{
				m_input = &m_session->plan.playback->input;
			}
			// Apply the validated plan once on the thread that will enter Main().
			if (m_session->plan.seed)
			{
				Reseed(uint64{ *m_session->plan.seed });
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
				LOG_FAIL(fmt::format("AppAutomation after {} frames: {}", m_session->scene.getFrameCount(), e.what()));
			}
		}
		return AutomationAction::Stop;
	}
}
