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
# include <atomic>
# include <limits>
# include <span>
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

		// 同じミキサー内の 1 回の再生を識別する。終了後に別の再生を指すことはない。
		enum class VoiceID : uint64 { Invalid = 0 };

		enum class FadeOutAction : uint8 { KeepPlaying, Stop };

		enum class VoiceState : uint8
		{
			Pending, Scheduled, Playing, Paused, Seeking, Starved, Ended, Stopped, Failed,
		};

		struct Snapshot
		{
			VoiceState state = VoiceState::Pending;
			bool muted = false;
			uint32 sourceSampleRate = SampleRate;
			uint64 elapsedFrames = 0; // 再生開始または再スタートから消費した 48 kHz の PCM フレーム数
			uint64 sourceFrame = 0; // 次の原音フレーム。Seeking は要求位置、自然終了時は原音の終端
		};

		// 書き手、読み手、受け渡し用の 3 面。合成側は読み取り完了を待たない。
		struct Progress
		{
			std::atomic<bool> finished{ true };

			void publish(Snapshot value) noexcept;

			[[nodiscard]]
			Snapshot read() const noexcept;

		private:

			static constexpr uint8 Updated = 4;
			Snapshot m_values[3];
			mutable uint8 m_front = 0;
			mutable std::atomic<uint8> m_middle{ 1 };
			uint8 m_back = 2;
		};

		struct Playback
		{
			uint64 startFrame = 0;
			float gain = 1.0f;
			Optional<AudioLoop> loop = none;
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

		// 音源を検証してから呼ぶ。ストリームの予約と所有権は AudioPlayback が管理する。
		[[nodiscard]]
		VoiceID addVoice(WaveView source, AudioStream* stream, Playback playback, Progress* progress, uint64 syncGroup) noexcept;

		struct Gain
		{
			float from;
			float to;
			uint64 begin = 0;
			uint64 end = 0;
			double step = 0;

			// 区間内のゲインはブロックの分割位置によらず、開始からの経過フレームで求める。
			[[nodiscard]]
			float interpolate(const uint64 frame) const noexcept
			{
				return static_cast<float>(from + (step * static_cast<double>(frame - begin)));
			}

			[[nodiscard]]
			float at(uint64 frame) const noexcept;

			void hold(uint64 beginFrame, uint64 endFrame) noexcept;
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
			uint64 stop = Never;
			uint64 pauseAt = Never;
			uint64 resumeAt = Never;
			uint64 elapsed = 0;
			bool muted = false;
			bool detached = false;
			bool submitSeek = false;
			bool exitAfterSeek = false;
			uint64 seekTarget = Never;
			size_t cursor = 0;
			AudioLoop loop{ 0, none, 0 };
			size_t boundary = source.size();
			Optional<uint64> repeats = 0;

			void setCursor(size_t frame) noexcept;

			[[nodiscard]]
			Optional<Gain> planGain(float target, uint64 now, uint64 begin, uint64 end) const noexcept;

			[[nodiscard]]
			bool canTransition(uint64 now, uint64 begin, uint64 end) const noexcept;

			[[nodiscard]]
			uint64 pausedBetween(uint64 begin, uint64 end) const noexcept;

			[[nodiscard]]
			VoiceState mix(float* output, uint64 begin, uint64 end) noexcept;

			[[nodiscard]]
			VoiceState render(float* output, uint64 begin, uint64 end) noexcept;

			void publish(VoiceState state) const noexcept;

			// 合成区間の終端と、先読みが揃う位置のうち早い方まで消費する。
			[[nodiscard]]
			bool renderUntil(float* output, uint64 begin, uint64 end, uint64 limit) noexcept;
		};

		Array<Voice> m_voices;
		size_t m_maxVoices;
		uint64 m_position;
		uint64 m_lastID = 0;

		void stopVoice(Array<Voice>::iterator it, uint64 frame) noexcept;

		[[nodiscard]]
		bool renderGroup(std::span<Voice> voices, float* output, uint64 end) noexcept;
	};
}
