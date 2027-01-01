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
# include <condition_variable>
# include <memory>
# include <mutex>
# include <thread>
# include <Siv3D/Array.hpp>
# include <Siv3D/Optional.hpp>

namespace s3d::detail
{
	class AudioStream;

	// ゲーム側で登録・解除する。同じ音源の補充は直列に保ち、全体で最大 2 本のスレッドを使う。
	class AudioStreamWorker
	{
	public:

		enum class Mode : uint8 { Serial, Parallel };

		enum class Readiness : uint8
		{
			Unregistered,
			Retiring,
			Buffering,
			Ready,
			Empty,
			Error,
		};

		explicit AudioStreamWorker(uint32 maxStreams, Mode mode = Mode::Parallel, uint32 batchFrames = 2048);

		~AudioStreamWorker();

		// 登録中はこのワーカーだけが prefetch() を呼ぶ。
		[[nodiscard]]
		bool attach(const std::shared_ptr<AudioStream>& stream, Optional<uint64> sourceFrame = none);

		// 再生前に 1 フレーム以上を確認する。必要量はバッファ容量または音源の終端まで。
		// Empty は終端まで消費済み。Retiring は解除手続き中で、まだシークできない。
		[[nodiscard]]
		Readiness readiness(const AudioStream& stream, uint32 minFrames) const;

		[[nodiscard]]
		bool ready(const AudioStream& stream, const uint32 minFrames) const
		{
			return (readiness(stream, minFrames) == Readiness::Ready);
		}

		// 補充対象から外す。復号中なら所有権を保って false を返すので、次の更新で再試行する。
		[[nodiscard]]
		bool tryDetach(AudioStream& stream)
		{
			return detachImpl(stream, WhenBusy::Retire);
		}

		// 先読み済みの登録をほかの曲に譲る。復号中なら登録を変更せず、別の候補を試せる。
		[[nodiscard]]
		bool tryDetachIdle(AudioStream& stream)
		{
			return detachImpl(stream, WhenBusy::Keep);
		}

		// この音源の復号が進行中ならその 1 回の完了を待つ。未再生の PCM は保持する。
		[[nodiscard]]
		bool detach(AudioStream& stream)
		{
			return detachImpl(stream, WhenBusy::Wait);
		}

	private:

		struct Slot
		{
			std::shared_ptr<AudioStream> stream;
			uint64 written = 0;
			uint64 round = 0;
			bool busy = false;
			bool retiring = false;
		};

		Array<Slot> m_slots;
		const uint32 m_batchFrames;
		Mode m_mode;
		mutable std::mutex m_mutex;
		std::condition_variable m_changed;
		uint64 m_round = 1;
		uint32 m_attached = 0;
		std::jthread m_thread;
		std::jthread m_helper;

		enum class WhenBusy : uint8 { Keep, Retire, Wait };

		[[nodiscard]]
		bool detachImpl(AudioStream& stream, WhenBusy whenBusy);

		void run(std::stop_token stop, uint32 minStreams);
	};
}
