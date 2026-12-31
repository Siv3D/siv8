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

	// ゲーム側で 1 つの再生位置を共有する。最後の参照を手放すと先読み・再生を取り消す。
	class AudioTrackPlayer
	{
	public:

		using State = AudioTrack::State;

		AudioTrackPlayer() = default;

		// stream はこのトラック専用。48 kHz 以外の Wave は同じ先読み経路で反復後に変換する。
		AudioTrackPlayer(AudioPlaybackSystem& system, std::shared_ptr<AudioStream> stream);

		AudioTrackPlayer(AudioPlaybackSystem& system, std::shared_ptr<const Wave> wave);

		// 先読みだけを前倒しする。再生要求を受理した後はゲームの次の更新を待たずに開始できる。
		bool prepare() const;

		bool play() const;

		bool pause() const noexcept;

		bool stop() const noexcept;

		bool restart() const;

		// 再生中の変更もまとめて受理し、停止や再生位置の変更後も維持する。
		bool setOptions(const AudioPlaybackOptions& options) const noexcept;

		[[nodiscard]]
		AudioPlaybackOptions getOptions() const noexcept;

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

		[[nodiscard]]
		Optional<uint64> sourceFrameAt(Duration time) const noexcept;
	};
}
