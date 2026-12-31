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
# include "AudioPlayback.hpp"
# include <Siv3D/AudioTrack.hpp>

namespace s3d::detail
{
	class AudioPlaybackSystem;

	// ゲーム側で 1 つの再生位置を共有する。停止フェードは最後の参照を手放したあとも完了まで続ける。
	class AudioTrackPlayer
	{
	public:

		using State = AudioTrack::State;
		class Group;

		AudioTrackPlayer() = default;

		// stream はこのトラック専用。48 kHz 以外の Wave は同じ先読み経路で反復後に変換する。
		AudioTrackPlayer(AudioPlaybackSystem& system, std::shared_ptr<AudioStream> stream);

		AudioTrackPlayer(AudioPlaybackSystem& system, std::shared_ptr<const Wave> wave);

		// 先読みだけを前倒しする。再生要求を受理した後はゲームの次の更新を待たずに開始できる。
		bool prepare() const;

		bool play(Duration fade = {}) const;

		bool pause(Duration fade = {}) const noexcept;

		bool stop(Duration fade = {}) const noexcept;

		bool restart(Duration fade = {}) const;

		bool crossfadeTo(const AudioTrackPlayer& next, Duration fade, AudioFadeCurve curve) const;

		[[nodiscard]]
		bool isFading() const noexcept;

		bool setVolume(double volume, Duration fade = {}) const noexcept;

		bool setPan(double pan) const noexcept;

		bool setSpeed(double speed) const noexcept;

		// 再生中の変更もまとめて受理し、停止や再生位置の変更後も維持する。
		bool setOptions(const AudioPlaybackOptions& options) const noexcept;

		[[nodiscard]]
		AudioPlaybackOptions getOptions() const noexcept;

		bool setBus(AudioBus bus) const noexcept;

		[[nodiscard]]
		AudioBus getBus() const noexcept;

		// 位置・区間は変換前のステレオフレーム単位。停止中のシークは次回の開始位置を指定する。
		[[nodiscard]]
		uint32 sourceSampleRate() const noexcept;

		[[nodiscard]]
		uint64 sourceFrameCount() const noexcept;

		[[nodiscard]]
		uint64 sourcePositionFrames() const noexcept;

		// 反復を含め、実際に合成した 48 kHz 出力フレーム数。
		[[nodiscard]]
		uint64 elapsedFrames() const noexcept;

		[[nodiscard]]
		Duration duration() const noexcept;

		[[nodiscard]]
		Duration position() const noexcept;

		[[nodiscard]]
		Duration elapsed() const noexcept;

		bool seekFrame(uint64 sourceFrame) const;

		bool seek(Duration position) const;

		// 再生・先読みを開始する前に設定する。exitLoop は今回の再生だけが対象。
		bool setLoop(Optional<AudioLoop> loop) const noexcept;

		bool setLoop(Duration begin, Optional<Duration> end, Optional<uint64> repeats = none) const noexcept;

		[[nodiscard]]
		Optional<AudioLoop> loop() const noexcept;

		bool exitLoop() const noexcept;

		[[nodiscard]]
		bool isReady() const;

		[[nodiscard]]
		State state() const noexcept;

		[[nodiscard]]
		bool isPlaying() const noexcept;

		[[nodiscard]]
		bool isPaused() const noexcept
		{
			return (state() == State::Paused);
		}

	private:

		friend class AudioPlaybackSystem;

		struct Context;
		struct Detail;
		std::shared_ptr<Detail> m_detail;

		AudioTrackPlayer(AudioPlaybackSystem& system, AudioPlayback::Track track);

		bool changeOptions(const AudioPlaybackOptions& options, Optional<uint64> volumeFrames) const noexcept;

		[[nodiscard]]
		Optional<uint64> sourceFrameAt(Duration time) const noexcept;
	};

	class AudioTrackPlayer::Group
	{
	public:

		explicit Group(Array<AudioTrackPlayer> tracks);
		~Group();
		Group(const Group&) = delete;
		Group& operator =(const Group&) = delete;

		explicit operator bool() const noexcept { return (not m_tracks.empty()); }

		bool prepare() const;
		bool play(Duration fade) const;
		bool play(const AudioTrackPlayer& initial, Duration fade) const;
		bool pause(Duration fade) const;
		bool stop(Duration fade) const;
		bool restart(Duration fade) const;
		bool crossfadeTo(const AudioTrackPlayer& next, Duration fade, AudioFadeCurve curve) const;
		bool seek(Duration time) const;
		bool setVolume(double volume) const;
		bool setSpeed(double speed) const;

		[[nodiscard]] bool isReady() const;
		[[nodiscard]] State state() const noexcept;
		[[nodiscard]] bool isPlaying() const noexcept;
		[[nodiscard]] bool isPaused() const noexcept { return (state() == State::Paused); }
		[[nodiscard]] bool isFading() const noexcept;
		[[nodiscard]] Duration position() const noexcept;
		[[nodiscard]] Duration elapsed() const noexcept;
		[[nodiscard]] double getVolume() const noexcept { return m_volume; }
		[[nodiscard]] double getSpeed() const noexcept { return m_speed; }

	private:

		using Control = AudioMixer::TrackControl;
		Array<AudioTrackPlayer> m_tracks;
		uint64 m_id = 0; // 同じグループの再生間でも変わらない、ゲーム側の識別子
		mutable std::shared_ptr<Control::Group> m_group;
		mutable bool m_staged = false;
		mutable Optional<Duration> m_startTime; // 停止中にグループ全体へ明示した開始時刻
		mutable double m_volume = 1;
		mutable double m_speed = 1;

		[[nodiscard]] size_t index(const AudioTrackPlayer& track) const noexcept;
		[[nodiscard]] bool active() const noexcept;
		[[nodiscard]] bool allLinked() const noexcept;
		[[nodiscard]] static uint64 StartFrame(const AudioTrackPlayer& track, Optional<Duration> time) noexcept;
		[[nodiscard]] bool makeRoomForStreams(AudioPlaybackSystem& system, Optional<Duration> seekTime = none) const;
		bool start(size_t selected, uint64 frames, Optional<Duration> time) const;
		bool changeMode(Control::Mode mode, uint64 frames) const noexcept;
	};
}
