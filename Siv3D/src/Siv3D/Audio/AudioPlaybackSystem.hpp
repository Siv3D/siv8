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
# include "AudioDevice.hpp"
# include "AudioPlayback.hpp"
# include "AudioStreamWorker.hpp"
# include "AudioTrackPlayer.hpp"
# include <chrono>

namespace s3d
{
	class AudioTrack;
	class SoundEffect;
}

namespace s3d::detail
{
	struct AudioPlaybackContext;

	// 1 つの共有出力に対するゲーム側の操作。機器の再接続をまたいでミキサーと先読みを保つ。
	class AudioPlaybackSystem
	{
	public:

		using VoiceState = AudioMixer::VoiceState;
		using Snapshot = AudioMixer::Snapshot;

		using VoiceID = AudioPlayback::VoiceID;
		using Track = AudioPlayback::Track;
		using FadeOutAction = AudioPlayback::FadeOutAction;
		using Readiness = AudioStreamWorker::Readiness;
		using Clock = std::chrono::steady_clock;

		struct Config
		{
			uint32 maxVoices = 128;
			uint32 maxCommands = 1024;
			uint32 maxStreams = 8;
			// 4 倍速では 1 回の補充 (2,048 フレーム) が約 10.7 ms で尽きる。
			// 開始・シーク復帰では 2 回分を目安にし、短い末尾は残りが揃えば再生する。
			uint32 startupFrames = 4096;
			AudioStreamWorker::Mode decodeMode = AudioStreamWorker::Mode::Parallel;
		};

		AudioPlaybackSystem() noexcept;

		explicit AudioPlaybackSystem(Config config) noexcept;

		~AudioPlaybackSystem();

		// init はコンテキストだけを作成する。prepareOutput は初回の機器オープンを前倒しする。
		[[nodiscard]]
		ma_result init(Optional<ma_backend> backend = none, const ma_context_config* config = nullptr);

		[[nodiscard]]
		Array<MicrophoneInfo> enumerateMicrophones() const;

		[[nodiscard]]
		AudioDevice::State state() const;

		[[nodiscard]]
		ma_result prepareOutput();

		// この出力を効果音の再生先にする。素材の構築時には機器を開かない。
		void bindSoundEffect(SoundEffect& effect) const noexcept;

		// この出力にトラックを結び付ける。ストリームはトラック専用とする。
		[[nodiscard]]
		AudioTrack makeTrack(std::shared_ptr<const Wave> wave);

		[[nodiscard]]
		AudioTrack makeTrack(std::shared_ptr<AudioStream> stream);

		// 先読みは再生予約と独立。Ready を確認してから同時に開始したい音をまとめて予約する。
		// 原音位置を指定すると復号側で移動してから先読みし、省略時は未再生の PCM を引き継ぐ。
		[[nodiscard]]
		bool prepareStream(const std::shared_ptr<AudioStream>& stream, Optional<uint64> sourceFrame = none);

		[[nodiscard]]
		Readiness readiness(const AudioStream& stream) const;

		// 再生に使わない準備を取り消す。再生予約後は discard / 停止 / 終了時に自動回収する。
		[[nodiscard]]
		bool cancelPreparation(AudioStream& stream);

		// 1 回分をその場で送信する。未送信の別バッチには混ぜない。
		Optional<VoiceID> playOneShot(const std::shared_ptr<const Wave>& source, AudioMixer::Controls controls = {});

		[[nodiscard]]
		Optional<VoiceID> queuePlay(const std::shared_ptr<const Wave>& source, AudioMixer::Playback playback = {});

		[[nodiscard]]
		Optional<VoiceID> queueStream(const std::shared_ptr<AudioStream>& stream, uint64 startFrame = 0, float gain = 1.0f,
			AudioMixer::Controls controls = {});

		// すべてのストリームの先読みが揃ってから一括予約する。失敗時は準備中の音源も予約済みの音も維持する。
		[[nodiscard]]
		bool queueSynchronized(std::span<const Track> tracks, uint64 startFrame, std::span<VoiceID> ids);

		// 同期中の 1 声を指定し、離脱していない全員を 1 コマンドで操作する。
		[[nodiscard]]
		bool queuePauseGroup(VoiceID member, uint64 frame = 0) noexcept;

		[[nodiscard]]
		bool queueResumeGroup(VoiceID member, uint64 frame = 0) noexcept;

		[[nodiscard]]
		bool queueStopGroup(VoiceID member, uint64 frame = 0) noexcept;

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

		[[nodiscard]]
		bool queueExitLoop(VoiceID id) noexcept;

		[[nodiscard]]
		bool queueGain(VoiceID id, float target, uint64 begin, uint64 end) noexcept;

		[[nodiscard]]
		bool queueVolume(VoiceID id, float volume) noexcept;

		[[nodiscard]]
		bool queuePan(VoiceID id, float pan) noexcept;

		[[nodiscard]]
		bool queueSpeed(VoiceID id, float speed) noexcept;

		[[nodiscard]]
		bool queueBus(VoiceID id, uint32 bus) noexcept;

		// 初回の再生予約前にも設定できる。
		[[nodiscard]]
		bool queueBusGain(uint32 bus, float target, uint64 begin = 0, uint64 end = 0);

		[[nodiscard]]
		bool queueBusMute(uint32 bus, bool muted);

		// 公開 API のバス設定。ゲーム側で受理し、次の合成開始時に適用する。
		[[nodiscard]]
		bool setBusVolume(uint32 bus, double volume, Duration fadeTime = {}) noexcept;

		[[nodiscard]]
		double getBusVolume(uint32 bus) const noexcept;

		[[nodiscard]]
		bool setBusMuted(uint32 bus, bool muted) noexcept;

		[[nodiscard]]
		bool isBusMuted(uint32 bus) const noexcept;

		[[nodiscard]]
		bool isBusFading(uint32 bus) const noexcept;

		// 初回の開始失敗時は未送信のまま残す。再試行または discard() できる。
		[[nodiscard]]
		ma_result submit();

		void discard();

		// ゲーム側で直近の確定値を取得する。終了後も再生枠が再利用されるまでは有効。
		[[nodiscard]]
		Optional<Snapshot> snapshot(VoiceID id) const noexcept;

		[[nodiscard]]
		bool contains(VoiceID id) const noexcept;

		[[nodiscard]]
		uint64 positionFrames() const noexcept;

		[[nodiscard]]
		uint64 rejectedCommands() const noexcept;

		// ゲーム側で完了した再生を回収する。切断時は OS の自動復帰を待ってから再接続する。
		[[nodiscard]]
		ma_result update(Optional<Clock::time_point> now = none);

	private:

		friend class AudioTrackPlayer;
		friend struct AudioPlaybackContext;

		struct Registration
		{
			std::weak_ptr<AudioStream> stream; // 登録から解除完了までワーカーが所有
			Optional<VoiceID> voice;
			bool retiring = false;
			bool preload = false; // 単独トラックが明示的に先読み中。準備後はほかの再生に枠を譲れる

			[[nodiscard]]
			bool matches(const AudioStream* target) const noexcept
			{
				return (stream.lock().get() == target);
			}

			[[nodiscard]]
			bool canYield(uint32 startupFrames) const noexcept;
		};

		// 初回の出力開始までは効果音だけの再試行を制限する。開始後は切断中も Started のまま。
		enum class Startup : uint8 { Initial, RetryOneShot, DeferOneShots, Started };

		const Config m_config;
		AudioMixer::BusControls m_buses;
		std::unique_ptr<AudioPlayback> m_playback;
		std::unique_ptr<AudioStreamWorker> m_worker;
		Array<Registration> m_streams;
		std::shared_ptr<AudioTrackPlayer::Context> m_players;
		std::shared_ptr<AudioPlaybackContext> m_effects;
		std::atomic<AudioPlayback*> m_output{ nullptr };
		AudioDevice m_device;
		Startup m_startup = Startup::Initial;
		Optional<Clock::time_point> m_retryAt;

		[[nodiscard]]
		bool isWaitingForOutput() const;

		[[nodiscard]]
		AudioPlayback* ensurePlayback();

		// 同期再生では出力の開始に成功してから、未送信の曲の先読み位置を確定する。
		[[nodiscard]]
		ma_result startOutputIfNeeded();

		void publishBatch() noexcept;

		[[nodiscard]]
		Registration* availableStream(const AudioStream& stream);

		void collect();

		void updatePlayers();

		void initEffects();
	};
}
