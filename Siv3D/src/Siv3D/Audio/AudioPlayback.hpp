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
# include "AudioMixer.hpp"
# include <memory>
# include <span>
# include <Siv3D/AudioMixer.hpp>
# include <Siv3D/AudioPlaybackOptions.hpp>
# include <Siv3D/Optional.hpp>

namespace s3d::detail
{
	// ゲーム側 1 スレッドから合成側 1 スレッドへ指示を送る。各側の操作は再入不可。
	// 時刻は AudioMixer と共通。再生と出力は区間の終端まで uint64 で表せる範囲を指定する。
	// render() の呼び出しがすべて終了した後にゲーム側で破棄する。
	class AudioPlayback
	{
	public:

		using VoiceState = AudioMixer::VoiceState;
		using Snapshot = AudioMixer::Snapshot;
		using FadeOutAction = AudioMixer::FadeOutAction;

		// wave / stream の一方を指定する。ストリームのループは復号側で指定済み。
		struct Track
		{
			std::shared_ptr<const Wave> wave;
			std::shared_ptr<AudioStream> stream;
			float gain = 1.0f;
			Optional<AudioLoop> loop = none;
			AudioMixer::Controls controls{};

			[[nodiscard]]
			bool isValid(bool allowPendingSeek = false) const noexcept;
		};

		struct VoiceID
		{
			uint32 slot = 0;
			uint64 generation = 0;

			bool operator ==(const VoiceID&) const noexcept = default;
		};

		explicit AudioPlayback(uint32 maxVoices, uint32 maxCommands);

		// 以下はゲーム側専用。登録から再生終了まで音源を別の参照からも変更しない。
		// 戻り値はキューへの登録結果。失敗時はそれまでに登録した指示を維持する。
		[[nodiscard]]
		Optional<VoiceID> queuePlay(const std::shared_ptr<const Wave>& source, AudioMixer::Playback playback = {}) noexcept;

		// 同じストリームの同時再生は不可。ループは復号側で設定する。
		[[nodiscard]]
		Optional<VoiceID> queueStream(const std::shared_ptr<AudioStream>& stream, uint64 startFrame = 0, float gain = 1.0f,
			AudioMixer::Controls controls = {}) noexcept;

		// 全音源を同じフレームから再生する。失敗時はキュー、既存の予約、出力 ID を変更しない。
		[[nodiscard]]
		bool queueSynchronized(std::span<const Track> tracks, uint64 startFrame, std::span<VoiceID> ids) noexcept;

		// 同期中の 1 声を指定し、離脱していない全員を 1 コマンドで操作する。
		[[nodiscard]]
		bool queuePauseGroup(VoiceID member, uint64 frame = 0) noexcept;

		[[nodiscard]]
		bool queueResumeGroup(VoiceID member, uint64 frame = 0) noexcept;

		[[nodiscard]]
		bool queueStopGroup(VoiceID member, uint64 frame = 0) noexcept;

		// 2 声のゲイン変更と任意の送出側停止を 1 コマンドで適用する。
		[[nodiscard]]
		bool queueCrossfade(VoiceID outgoing, VoiceID incoming, uint64 begin, uint64 end,
			float targetGain = 1.0f, FadeOutAction action = FadeOutAction::KeepPlaying) noexcept;

		// 次の合成ブロックで原音フレームへ移動する。一時停止と累積時間を維持する。
		[[nodiscard]]
		bool queueSeek(VoiceID id, uint64 sourceFrame) noexcept;

		// 先頭に戻し、一時停止と累積時間を解除する。ゲイン・ミュート・停止予約は維持する。
		[[nodiscard]]
		bool queueRestart(VoiceID id) noexcept;

		// 一時停止は再生位置とフェードを保持する。ミュート中は両方を進める。
		[[nodiscard]]
		bool queuePause(VoiceID id, uint64 frame = 0) noexcept;

		[[nodiscard]]
		bool queueResume(VoiceID id, uint64 frame = 0) noexcept;

		[[nodiscard]]
		bool queueMute(VoiceID id, bool muted) noexcept;

		[[nodiscard]]
		bool queueStop(VoiceID id, uint64 frame = 0) noexcept;

		// 次の合成ブロックでループの解除を要求する。先読み済みの音はそのまま再生する。
		[[nodiscard]]
		bool queueExitLoop(VoiceID id) noexcept;

		[[nodiscard]]
		bool queueGain(VoiceID id, float target, uint64 begin, uint64 end) noexcept;

		// 音量とパンはゲインのフェードと独立。次の合成ブロックの先頭から適用する。
		[[nodiscard]]
		bool queueVolume(VoiceID id, float volume) noexcept;

		[[nodiscard]]
		bool queuePan(VoiceID id, float pan) noexcept;

		// 同期中はグループ全体の速度を変更する。
		[[nodiscard]]
		bool queueSpeed(VoiceID id, float speed) noexcept;

		[[nodiscard]]
		bool queueBus(VoiceID id, uint32 bus) noexcept;

		// バスのゲインとミュートは MasterBus にも指定できる。
		[[nodiscard]]
		bool queueBusGain(uint32 bus, float target, uint64 begin = 0, uint64 end = 0) noexcept;

		[[nodiscard]]
		bool queueBusMute(uint32 bus, bool muted) noexcept;

		// 未送信分をまとめて公開する。各指示の適用可否は合成側で個別に決まる。
		void submit() noexcept;

		[[nodiscard]]
		bool hasPending() const noexcept
		{
			return (m_write != m_published.load(std::memory_order_relaxed));
		}

		// 未送信分だけを取り消し、対応する音源と再生枠を解放する。
		void discard() noexcept;

		// ゲーム側で直近の確定値を取得する。終了後も再生枠が再利用されるまでは有効。
		[[nodiscard]]
		Optional<Snapshot> snapshot(VoiceID id) const noexcept;

		// 未送信・開始待ちを含み、合成側で終了通知済みのものは含まない。
		[[nodiscard]]
		bool contains(VoiceID id) const noexcept;

		// 終了した再生の音源を解放する。未回収の枠も次の queuePlay() で再利用できる。
		void collect() noexcept;

		// 直近の合成済み区間の終端。受信時に過去になった時刻は次の合成位置まで繰り下げる。
		[[nodiscard]]
		uint64 positionFrames() const noexcept
		{
			return m_position.load(std::memory_order_acquire);
		}

		// 送信後に再生が終了していた場合や、ゲインの予約が競合した場合などの累計。
		[[nodiscard]]
		uint64 rejectedCommands() const noexcept
		{
			return m_rejected.load(std::memory_order_relaxed);
		}

		// 合成側専用。ブロック先頭で公開済みの指示だけを取り込む。
		void render(float* output, uint32 frames, AudioMixer::BusControls* buses = nullptr) noexcept;

	private:

		friend class AudioTrackPlayer;
		friend struct AudioPlaybackContext;

		struct EffectSettings
		{
			AudioPlaybackOptions options;
			AudioBus bus;
		};

		struct Slot
		{
			~Slot();

			void release() noexcept;

			// ゲーム側だけが所有権と世代を操作し、合成側だけがミキサーの ID を操作する。
			Track track;
			// 効果音の受理済み設定。ゲーム側専用で、停止受理時に空にする。
			Optional<EffectSettings> effect;
			std::shared_ptr<AudioMixer::TrackControl> control;
			uint64 syncGroup = 0;
			uint64 generation = 0;
			AudioMixer::VoiceID voice = AudioMixer::VoiceID::Invalid;
			AudioMixer::Progress progress;
		};

		enum class Operation : uint8
		{
			Play,
			Seek,
			Restart,
			Pause,
			Resume,
			PauseGroup,
			ResumeGroup,
			StopGroup,
			Mute,
			Unmute,
			Stop,
			ExitLoop,
			Gain,
			Volume,
			Pan,
			Speed,
			Bus,
			BusGain,
			BusMute,
			BusUnmute,
			Crossfade,
			CrossfadeAndStop,
		};

		struct Command
		{
			Operation op;
			uint32 target; // 再生枠またはバス番号
			uint64 begin;
			uint64 end = 0;
			float value = 0;
			uint32 destination = 0; // クロスフェード先の再生枠または移動先のバス番号
		};

		std::unique_ptr<Slot[]> m_slots;
		const uint32 m_maxVoices;
		uint32 m_nextSlot = 0;
		uint64 m_lastGroup = 0;

		// 1 要素を空けて満杯と空を区別する。[read, published) は合成側、
		// [published, write) はゲーム側の未送信分。各区間は末尾で折り返す。
		std::unique_ptr<Command[]> m_commands;
		const size_t m_ringSize;
		size_t m_write = 0;
		std::atomic<size_t> m_published{ 0 };
		std::atomic<size_t> m_read{ 0 };
		std::atomic<uint64> m_position{ 0 };
		std::atomic<uint64> m_rejected{ 0 };
		AudioMixer m_mixer;

		[[nodiscard]]
		size_t next(size_t index) const noexcept
		{
			return ((index + 1 == m_ringSize) ? 0 : (index + 1));
		}

		[[nodiscard]]
		bool enqueue(const Command& command) noexcept;

		[[nodiscard]]
		bool canReserve(size_t count) const noexcept;

		[[nodiscard]]
		Optional<VoiceID> reserve(Track track, uint64 startFrame, uint64 syncGroup = 0,
			std::shared_ptr<AudioMixer::TrackControl> control = {}) noexcept;

		[[nodiscard]]
		bool apply(const Command& command) noexcept;
	};
}
