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

# pragma once
# include "AudioLoop.hpp"
# include <array>
# include <atomic>
# include <limits>
# include <memory>
# include <span>
# include <Siv3D/AudioFadeCurve.hpp>
# include <Siv3D/AudioPlaybackOptions.hpp>
# include <Siv3D/Wave.hpp>

namespace s3d::detail
{
	class AudioStream;

	// すべての操作を合成側の 1 スレッドで行う。時刻はミキサーの絶対フレーム。
	// 再生と出力は区間の終端まで uint64 で表せる範囲を指定する。
	class AudioMixer
	{
	public:

		static constexpr uint32 SampleRate = Wave::DefaultSampleRate;
		static constexpr uint32 BusCount = 8;
		static constexpr uint32 MasterBus = BusCount;
		static constexpr float MaxSpeed = 4.0f;
		static constexpr uint32 MinSpeedBuffer = static_cast<uint32>(MaxSpeed); // 最大速度で 1 出力フレーム分の入力

		// 同じミキサー内の 1 回の再生を識別する。終了後に別の再生を指すことはない。
		enum class VoiceID : uint64 { Invalid = 0 };

		enum class FadeOutAction : uint8 { KeepPlaying, Stop };

		enum class VoiceState : uint8
		{
			Pending, Scheduled, Playing, Paused, Seeking, Starved, Ended, Stopped, Failed,
		};

		struct Controls
		{
			float volume = 1.0f;
			float pan = 0.0f; // -1 は左、+1 は右。中央は原音のまま
			float speed = 1.0f; // 0.25～4 倍。音程も変化する
			uint32 bus = 0;

			[[nodiscard]]
			bool isValid() const noexcept;

			// 音量・パン・速度の一括変更は、別に設定した出力先を維持する。
			void applyOptions(const Controls& options) noexcept
			{
				volume = options.volume;
				pan = options.pan;
				speed = options.speed;
			}
		};

		struct Snapshot
		{
			VoiceState state = VoiceState::Pending;
			bool muted = false;
			uint32 sourceSampleRate = SampleRate;
			uint64 elapsedFrames = 0; // 再生開始または再スタートから実際に合成した出力フレーム数
			uint64 sourceFrame = 0; // 次の原音フレーム。Seeking は要求位置、自然終了時は原音の終端
			Controls controls{};
			uint64 fadeSerial = 0;
			uint64 volumeSerial = 0;
			uint64 layerSerial = 0;
			bool fading = false;
			bool stopping = false; // 合成側で曲交代による停止が始まった場合も含む
		};

		// 書き手 1 つ、読み手 1 つ、受け渡し用の 3 面。m_middle の交換で公開と読み終えた面の返却を行う。
		// 途中の値は上書きされるため、毎回必要な状態をまとめて渡す。順序が必要な操作はキューを使う。
		template <class Value>
		class Latest
		{
		public:

			void publish(const Value& value) noexcept
			{
				m_values[m_back] = value;
				m_back = (m_middle.exchange((m_back | Updated), std::memory_order_acq_rel) & ~Updated);
			}

			[[nodiscard]]
			Value read() const noexcept
			{
				(void)readUpdate();
				return m_values[m_front];
			}

			// 変更があったときだけ読み取る。参照は次の読み取りまで有効。
			[[nodiscard]]
			const Value* readUpdate() const noexcept
			{
				if (not (m_middle.load(std::memory_order_acquire) & Updated))
				{
					return nullptr;
				}
				m_front = (m_middle.exchange(m_front, std::memory_order_acq_rel) & ~Updated);
				return &m_values[m_front];
			}

		private:

			static constexpr uint8 Updated = 4;
			Value m_values[3];
			mutable uint8 m_front = 0;
			mutable std::atomic<uint8> m_middle{ 1 };
			uint8 m_back = 2;
		};

		struct Progress : Latest<Snapshot>
		{
			// 効果音の操作だけはゲーム側から合成側へ渡す。開始・停止は通常のキューで順序を保つ。
			Latest<Controls> effectChanges;
			std::atomic<bool> finished{ true };
			// 合成側専用。再生枠を再利用しても、直前の曲の自然終了を切り替え先が確認できる。
			VoiceID voice = VoiceID::Invalid;
			VoiceID lastNaturalEnd = VoiceID::Invalid;
			uint64 lastNaturalEndSerial = 0;
		};

		// 次の合成までに複数の音量変更が届いても、最後の即時変更をフェードの始点として残す。
		struct VolumeChange
		{
			uint64 serial = 0;
			uint64 stepSerial = 0;
			uint64 frames = 0;
			float step = 1.0f;

			void set(const float target, const uint64 duration) noexcept
			{
				++serial;
				frames = duration;
				if (not frames)
				{
					stepSerial = serial;
					step = target;
				}
			}
		};

		// 出力の開始前から設定できる。通常の再生コマンドや未送信の予約とは独立。
		struct BusControl
		{
			struct Request
			{
				VolumeChange volume;
				uint64 muteSerial = 0;
				float target = 1.0f;
				bool muted = false;
			};

			struct Applied
			{
				uint64 volumeSerial = 0;
				uint64 end = 0;
			};

			double volume = 1.0; // ゲーム側で受理した精度を保つ
			Request desired;
			Latest<Request> requests;
			Latest<Applied> applied;
		};

		using BusControls = std::array<BusControl, MasterBus + 1>;

		// キューの空きにかかわらず、単独トラックの位置と一時停止を同じ境界で適用する。
		struct TrackControl
		{
			enum class Mode : uint8 { Play, Pause, Stop };

			struct Request
			{
				uint64 frame = 0;
				uint64 seekSerial = 0; // 同じ位置への再要求も区別する
				uint64 restartSerial = 0; // restart の直後に seek しても経過時間をリセットする
				Mode mode = Mode::Play;
				bool exitLoop = false;
				Controls controls{};
				uint64 fadeSerial = 0;
				uint64 fadeFrames = 0;
				VolumeChange volume;
			};

			// 全員の操作をブロックの先頭で一度だけ読む。各音の音量、パン、出力先は独立。
			struct GroupRequest
			{
				Request transport;
				Duration position{};
				size_t selected = 0;
				uint64 layerSerial = 0;
				uint64 layerFrames = 0;
				AudioFadeCurve curve = AudioFadeCurve::Linear;
			};

			struct Group
			{
				Latest<GroupRequest> requests;
				GroupRequest desired; // ゲーム側専用
				uint64 id = 0;
			};

			struct Transition
			{
				const Progress* source;
				uint64 fadeSerial;
				uint64 frames;
				AudioFadeCurve curve;
			};

			Latest<Request> requests;
			std::shared_ptr<Group> group;
			size_t layer = 0;
			Optional<Transition> transition;
			uint32 startupFrames = 0;
			uint64 initialFrame = 0; // 予約から回収まで不変
			uint64 appliedSeek = 0; // 合成側で最後に受け取った移動
			bool confirmSeek = false;
			bool exited = false;
			std::atomic<uint64> confirmedSeek{ 0 }; // 移動後の位置を公開済み
			Snapshot last{ VoiceState::Stopped }; // ゲーム側で再生枠を解放するときに保存
		};

		struct Playback
		{
			uint64 startFrame = 0;
			float gain = 1.0f;
			Optional<AudioLoop> loop = none;
			Controls controls{};
		};

		explicit AudioMixer(size_t maxVoices, uint64 firstFrame = 0);

		AudioMixer(const AudioMixer&) = delete;
		AudioMixer& operator =(const AudioMixer&) = delete;

		// 次に合成するフレーム。機器での発音位置や復号位置とは独立。
		[[nodiscard]]
		uint64 positionFrames() const noexcept
		{
			return m_position;
		}

		// 開始前の予約も含む。
		[[nodiscard]]
		size_t voiceCount() const noexcept
		{
			return m_voices.size();
		}

		[[nodiscard]]
		bool contains(VoiceID id) const noexcept;

		// 予約から終了まで source の内容と記憶領域を維持する。ループ位置はビューの先頭を 0 とする。
		// 空、レート不一致、不正なループ範囲、過去の開始時刻、空き不足では Invalid を返す。
		// progress を渡す場合は finished を false で用意し、終了通知かミキサーの破棄まで保持する。
		[[nodiscard]]
		VoiceID play(WaveView source, Playback playback, Progress* progress = nullptr) noexcept;

		// frame 以降は合成しない。開始以前なら予約を取り消す。複数回の指定は最も早い停止を優先する。
		[[nodiscard]]
		bool stop(VoiceID id, uint64 frame) noexcept;

		// 1 再生につき 1 区間を予約。停止時刻は一時停止の影響を受けない。
		[[nodiscard]]
		bool pause(VoiceID id, uint64 frame) noexcept;

		[[nodiscard]]
		bool resume(VoiceID id, uint64 frame) noexcept;

		[[nodiscard]]
		bool mute(VoiceID id, bool muted) noexcept;

		// 個別音量と左右のバランスはフェードやミュートに影響しない。
		[[nodiscard]]
		bool setVolume(VoiceID id, float volume) noexcept;

		[[nodiscard]]
		bool setPan(VoiceID id, float pan) noexcept;

		// 同期中はグループ全体を変更する。再生位置の端数を維持する。
		[[nodiscard]]
		bool setSpeed(VoiceID id, float speed) noexcept;

		[[nodiscard]]
		bool setBus(VoiceID id, uint32 bus) noexcept;

		// バス 0～BusCount-1 の合成後、最後に MasterBus を適用する。
		[[nodiscard]]
		bool setBusGain(uint32 bus, float target, uint64 begin, uint64 end) noexcept;

		[[nodiscard]]
		bool muteBus(uint32 bus, bool muted) noexcept;

		[[nodiscard]]
		static Optional<uint64> FadeFrames(Duration duration) noexcept;

		// 公開 API の double はミキサー用の float に丸める前に同じ範囲で検査する。
		[[nodiscard]]
		static constexpr bool ValidVolume(const auto volume) noexcept
		{
			return ((0 <= volume) && (volume <= std::numeric_limits<float>::max()));
		}

		[[nodiscard]]
		static constexpr bool ValidPan(const auto pan) noexcept
		{
			return ((-1 <= pan) && (pan <= 1));
		}

		[[nodiscard]]
		static constexpr bool ValidSpeed(const auto speed) noexcept
		{
			return ((0.25f <= speed) && (speed <= MaxSpeed));
		}

		[[nodiscard]]
		static constexpr Optional<Controls> MakeControls(const AudioPlaybackOptions& options) noexcept
		{
			if ((not ValidVolume(options.volume)) || (not ValidPan(options.pan)) || (not ValidSpeed(options.speed)))
			{
				return none;
			}

			return Controls{ static_cast<float>(options.volume), static_cast<float>(options.pan), static_cast<float>(options.speed) };
		}

		[[nodiscard]]
		static bool SupportsSpeed(const AudioStream* stream, const auto speed) noexcept
		{
			return ((speed == 1) || (not stream) || HasSpeedBuffer(*stream));
		}

		// 現在のブロックの先頭で原音位置を変更する。再スタート時は一時停止と累積時間もリセットする。
		[[nodiscard]]
		bool seek(VoiceID id, uint64 sourceFrame, bool restart = false) noexcept;

		// 次の折り返しを行わず末尾まで再生する。ストリームでは先読み済みの音を維持する。
		[[nodiscard]]
		bool exitLoop(VoiceID id) noexcept;

		// begin から (end - begin) フレームかけて線形に変化する。変化中の一時停止時間は除く。
		// 1 再生につき予約は 1 区間。現在位置からなら進行中の変化を上書きできる。
		[[nodiscard]]
		bool setGain(VoiceID id, float target, uint64 begin, uint64 end) noexcept;

		// 両方のゲイン変更を適用できるときだけ、同じ区間で線形に切り替える。
		[[nodiscard]]
		bool crossfade(VoiceID outgoing, VoiceID incoming, uint64 begin, uint64 end,
			float targetGain = 1.0f, FadeOutAction action = FadeOutAction::KeepPlaying) noexcept;

		// 音源と重ならない左右交互の Float32 出力を、無音区間も含めて上書きする。
		void render(float* output, uint32 frames) noexcept;

	private:

		friend class AudioPlayback;

		[[nodiscard]]
		static bool ValidWave(WaveView source, const Optional<AudioLoop>& loop) noexcept;

		[[nodiscard]]
		static bool HasSpeedBuffer(const AudioStream& stream) noexcept;

		// 音源を検証してから呼ぶ。ストリームの予約と所有権は AudioPlayback が管理する。
		[[nodiscard]]
		VoiceID addVoice(WaveView source, AudioStream* stream, Playback playback, Progress* progress, uint64 syncGroup,
			TrackControl* control = nullptr) noexcept;

		[[nodiscard]]
		bool setGroupPaused(VoiceID member, uint64 frame, bool paused) noexcept;

		[[nodiscard]]
		bool stopGroup(VoiceID member, uint64 frame) noexcept;

		struct Gain
		{
			float from;
			float to;
			uint64 begin = 0;
			uint64 end = 0;
			double step = 0;
			AudioFadeCurve curve = AudioFadeCurve::Linear;

			// 区間内のゲインはブロックの分割位置によらず、開始からの経過フレームで求める。
			[[nodiscard]]
			float interpolate(uint64 frame) const noexcept;

			void fade(float target, uint64 now, uint64 duration, AudioFadeCurve shape = AudioFadeCurve::Linear) noexcept;

			bool applyVolume(const VolumeChange& change, float target, uint64 now, uint64& applied) noexcept;

			[[nodiscard]]
			float at(uint64 frame) const noexcept;

			[[nodiscard]]
			Optional<Gain> plan(float target, uint64 now, uint64 beginFrame, uint64 endFrame) const noexcept;

			void hold(uint64 beginFrame, uint64 endFrame) noexcept;
		};

		// 通常のコールバックは一度に合成し、より長い出力も固定容量で処理する。
		static constexpr uint32 BlockFrames = 512;

		struct Bus
		{
			Gain gain{ 1, 1 };
			uint64 volumeSerial = 0;
			uint64 muteSerial = 0;
			bool muted = false;
			bool active = false;

			void apply(float* output, const float* input, uint64 begin, uint32 frames) const noexcept;
		};

		struct Voice
		{
			static constexpr uint64 Never = std::numeric_limits<uint64>::max();

			VoiceID id;
			WaveView source;
			uint64 start;
			Gain gain;
			Progress* progress;
			AudioStream* stream = nullptr;
			uint64 syncGroup = 0;
			Controls controls{};
			TrackControl* control = nullptr;
			VoiceID outgoing = VoiceID::Invalid;
			Gain transport{ 1, 1 };
			Gain volume{ 1, 1 };
			float groupVolume = 1;
			TrackControl::Mode mode = TrackControl::Mode::Play;
			uint64 fadeSerial = 0;
			uint64 volumeSerial = 0;
			uint64 layerSerial = 0;
			bool transitionFailed = false;
			bool outgoingEnded = false;
			// 許容範囲の float 倍率を正確に表せる固定小数点。整数部は音源側のカーソル。
			static constexpr uint64 Unit = (uint64{ 1 } << 25);
			uint64 fraction = 0;
			uint64 stop = Never;
			uint64 pauseAt = Never;
			uint64 resumeAt = Never;
			uint64 elapsed = 0;
			bool muted = false;
			bool detached = false;
			bool groupPause = false;
			bool stopAfterFade = false;
			bool submitSeek = false;
			bool exitAfterSeek = false;
			uint64 seekTarget = Never;
			size_t cursor = 0;
			AudioLoop loop{ 0, none, 0 };
			size_t boundary = source.size();
			Optional<uint64> repeats = 0;

			[[nodiscard]]
			uint64 linkedGroup() const noexcept
			{
				return (detached ? 0 : syncGroup);
			}

			// 明示的な停止は絶対時刻。同期フェードに伴う停止だけがフェードとともに移動する。
			[[nodiscard]]
			uint64 stopFrame() const noexcept
			{
				return (stopAfterFade ? Min(stop, gain.end) : stop);
			}

			void replaceGain(Gain next, bool stopAtEnd = false) noexcept;

			void detach() noexcept;

			[[nodiscard]]
			bool canPause(uint64 frame) const noexcept;

			void resume(uint64 now, uint64 frame) noexcept;

			void clearPause() noexcept;

			void setCursor(size_t frame) noexcept;

			void seek(uint64 sourceFrame, bool restart) noexcept;

			void applyTrack(uint64 now, const TrackControl::GroupRequest* group = nullptr) noexcept;

			void holdFades(uint64 from, uint64 to) noexcept;

			void submitStreamSeek() noexcept;

			void exitLoop() noexcept;

			[[nodiscard]]
			uint64 sourceOffset(uint64 frames) const noexcept;

			[[nodiscard]]
			uint32 outputFrames(size_t ready, uint32 requested, bool terminal) const noexcept;

			struct GroupFrames
			{
				uint32 count;
				bool ends = false; // 選択曲の末尾まで合成できる
			};

			[[nodiscard]]
			GroupFrames groupFrames(uint32 requested, bool selected) const noexcept;

			[[nodiscard]]
			Optional<Gain> planGain(float target, uint64 now, uint64 begin, uint64 end) const noexcept;

			[[nodiscard]]
			bool canTransition(uint64 now, uint64 begin, uint64 end) const noexcept;

			[[nodiscard]]
			uint64 pausedBetween(uint64 begin, uint64 end) const noexcept;

			[[nodiscard]]
			VoiceState mix(float* output, uint64 begin, uint64 end) noexcept;

			[[nodiscard]]
			VoiceState render(float* output, uint64 begin, uint64 limit) noexcept;

			void publish(VoiceState state, uint64 end) const noexcept;

			// 合成区間の終端と、先読みが揃う位置のうち早い方まで消費する。
			[[nodiscard]]
			bool renderUntil(float* output, uint64 begin, uint64 end, uint64 limit, bool groupEnds = false) noexcept;
		};

		Array<Voice> m_voices;
		void beginTransition(Voice& incoming) noexcept;

		[[nodiscard]]
		bool renderTrackGroup(std::span<Voice> voices, float* output, uint64 end) noexcept;
		size_t m_maxVoices;
		uint64 m_position;
		uint64 m_lastID = 0;
		std::array<Bus, BusCount + 1> m_buses{};
		// バス 0 は出力先を直接使う。ほかのバスは使用中のものだけを初期化・加算する。
		std::unique_ptr<float[]> m_busStorage;

		[[nodiscard]]
		float* busOutput(float* output, uint32 bus, uint32 frames) noexcept;

		void applyBusControls(BusControls& controls) noexcept;

		void renderBlock(float* output, uint32 frames) noexcept;

		void stopVoice(Array<Voice>::iterator it, uint64 frame) noexcept;

		[[nodiscard]]
		bool renderGroup(std::span<Voice> voices, float* output, uint64 end) noexcept;
	};
}
