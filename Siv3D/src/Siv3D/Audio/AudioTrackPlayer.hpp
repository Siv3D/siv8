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

namespace s3d::detail
{
	class AudioPlaybackSystem;

	// ゲーム側で 1 つの再生位置を共有する。最後の参照を手放すと先読み・再生を取り消す。
	class AudioTrackPlayer
	{
	public:

		enum class State : uint8
		{
			Stopped, Starting, Playing, Paused, Seeking, Starved, Ended, Failed,
		};

		AudioTrackPlayer() = default;

		// stream はこのトラック専用。常駐音源には変換済みの 48 kHz PCM を渡す。
		AudioTrackPlayer(AudioPlaybackSystem& system, std::shared_ptr<AudioStream> stream);

		AudioTrackPlayer(AudioPlaybackSystem& system, std::shared_ptr<const Wave> wave);

		// 先読みだけを前倒しする。再生要求を受理した後はゲームの次の更新を待たずに開始できる。
		bool prepare() const;

		bool play() const;

		bool pause() const noexcept;

		bool stop() const noexcept;

		bool restart() const;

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
	};
}
