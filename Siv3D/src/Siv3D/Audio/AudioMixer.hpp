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
		// finished を渡す場合は false で用意し、終了通知かミキサーの破棄まで保持する。
		[[nodiscard]]
		VoiceID play(WaveView source, Playback playback, std::atomic<bool>* finished = nullptr) noexcept;

		// frame 以降は合成しない。開始以前なら予約を取り消す。複数回の指定は最も早い停止を優先する。
		[[nodiscard]]
		bool stop(VoiceID id, uint64 frame) noexcept;

		// 次の折り返しを行わず末尾まで再生する。ストリームでは先読み済みの音を維持する。
		[[nodiscard]]
		bool exitLoop(VoiceID id) noexcept;

		// [begin, end) で線形に変化し end で target に達する。同時刻なら即座に切り替える。
		// 1 再生につき予約は 1 区間。現在位置からなら進行中の変化を上書きできる。
		[[nodiscard]]
		bool setGain(VoiceID id, float target, uint64 begin, uint64 end) noexcept;

		// 音源と重ならない左右交互の Float32 出力を、無音区間も含めて上書きする。
		void render(float* output, uint32 frames) noexcept;

	private:

		friend class AudioPlayback;

		// 先読みバッファの読み取りは 1 再生に限る。AudioPlayback が予約と所有権を管理する。
		[[nodiscard]]
		VoiceID playStream(AudioStream& stream, uint64 start, float gain, std::atomic<bool>* finished) noexcept;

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
		};

		struct Voice
		{
			VoiceID id;
			WaveView source;
			uint64 start;
			uint64 stop;
			Gain gain;
			std::atomic<bool>* finished;
			AudioStream* stream = nullptr;
			size_t cursor = 0;
			size_t loopBegin = 0;
			size_t boundary = source.size();
			Optional<uint64> repeats = 0;

			void playToEnd(uint64 frame) noexcept;

			void mix(float* output, uint64 begin, uint64 end) noexcept;

			void finish() const noexcept
			{
				if (finished)
				{
					finished->store(true, std::memory_order_release);
				}
			}
		};

		Array<Voice> m_voices;
		size_t m_maxVoices;
		uint64 m_position;
		uint64 m_lastID = 0;
	};
}
