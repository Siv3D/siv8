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
# include <atomic>
# include <limits>
# include <memory>
# include <span>
# include <Siv3D/AudioFormat.hpp>
# include <Siv3D/IReader.hpp>
# include <Siv3D/StereoSampleFloat32.hpp>
# include "AudioLoop.hpp"
# include "../AudioFormat/AudioReadResult.hpp"

namespace s3d
{
	class Wave;
}

namespace s3d::detail
{
	// 1 再生分の復号器と先読み領域。復号側 1 スレッドから合成側 1 スレッドへ渡す。
	class AudioStream
	{
	public:

		// 48 kHz・4 倍速で 10 ms 分を消費して補充を始めても、さらに 150 ms 分を保持できる。
		static constexpr uint32 DefaultCapacity = 32'768;

		// capacity は変換後のステレオフレーム数。ループ位置は変換前の原音フレーム。
		[[nodiscard]]
		static std::shared_ptr<AudioStream> Open(std::unique_ptr<IReader> reader, AudioFormat format,
			uint32 capacity = DefaultCapacity, Optional<AudioLoop> loop = none);

		// 常駐の原音を所有し、ファイル入力と同じく反復してから連続してレートを変換する。
		[[nodiscard]]
		static std::shared_ptr<AudioStream> FromWave(std::shared_ptr<const Wave> wave,
			uint32 capacity = DefaultCapacity, Optional<AudioLoop> loop = none);

		~AudioStream();

		[[nodiscard]]
		uint32 capacity() const noexcept
		{
			return static_cast<uint32>(m_size - 1);
		}

		// 復号側専用。復号側も呼び出し中は所有権を保持する。
		// 呼び出し時点の空きと maxFrames の範囲で補充し、追加したフレーム数を返す。
		[[nodiscard]]
		uint32 prefetch(uint32 maxFrames) noexcept;

		// 復号側で補充の目安に使う。再生中は取得後に減ることがある。
		[[nodiscard]]
		uint32 bufferedFrames() const noexcept;

		// 再生開始前の判定。待機中は none、短い音源も未消費の PCM があれば Data。
		[[nodiscard]]
		Optional<AudioReadStatus> startupStatus(uint32 minFrames) const noexcept;

		// 先読み済みの音は維持し、復号側で次に判断する折り返しから末尾へ進む。
		void requestLoopExit() noexcept;

		// 再生枠の回収とワーカーの登録解除後に変更する。先読みは破棄し、次の補充で先頭に戻る。
		[[nodiscard]]
		bool setLoop(Optional<AudioLoop> loop) noexcept;

		// 設定時に省略した終端や回数も保持する。今回限りの解除には影響されない。
		[[nodiscard]]
		Optional<AudioLoop> loop() const noexcept;

		// ゲーム側で再生枠を回収し、復号を止めてから呼ぶ。成功時に反復回数も初期化する。
		[[nodiscard]]
		bool seekFrame(uint64 sourceFrame) noexcept;

		// 復号側の状態。End / Error でも公開済みの音は最後まで再生する。
		[[nodiscard]]
		AudioReadStatus status() const noexcept
		{
			return m_published.load(std::memory_order_acquire).status;
		}

		// シーク以降、実際に合成に使った 48 kHz フレーム数。ループしても累積する。
		[[nodiscard]]
		uint64 positionFrames() const noexcept
		{
			return m_position.load(std::memory_order_acquire);
		}

		[[nodiscard]]
		uint32 sourceSampleRate() const noexcept;

		// オープン時に確定した、レート変換と反復を行う前の原音の全フレーム数。
		[[nodiscard]]
		uint64 sourceFrameCount() const noexcept;

		// シークとループを反映した次の原音位置。端数は切り捨て、自然終了時は原音の末尾。
		[[nodiscard]]
		uint64 sourcePositionFrames(double fraction = 0) const noexcept;

		[[nodiscard]]
		uint64 underrunFrames() const noexcept
		{
			return m_underruns.load(std::memory_order_relaxed);
		}

	private:

		friend class AudioMixer;
		friend class AudioPlayback;
		friend class AudioStreamWorker;
		friend class AudioTrackPlayer;

		struct Decoder;

		enum class SeekResult : uint8 { Pending, Complete, Failed };

		// 末尾の PCM と終端を同じスナップショットで受け取る。
		struct Publication
		{
			uint32 write = 0;
			AudioReadStatus status = AudioReadStatus::Data;
		};

		static_assert(std::atomic<Publication>::is_always_lock_free);

		std::unique_ptr<Decoder> m_decoder;
		const size_t m_size;
		std::unique_ptr<StereoSampleFloat32[]> m_buffer;
		std::atomic<Publication> m_published{ Publication{} };
		std::atomic<uint64> m_position{ 0 };
		std::atomic<uint64> m_underruns{ 0 };
		// 停止時に終了通知より先に保存する。位置を指定せずに再利用するときだけ引き継ぐ。
		double m_resumeFraction = 0;

		// 合成側が移動先を上書きし、復号側が処理中の印と交換する。
		// 補充完了時に次の要求があればそのまま残す。同じ位置の再要求も区別する。
		static constexpr uint64 NoSeek = std::numeric_limits<uint64>::max();
		static constexpr uint64 Seeking = (NoSeek - 1);
		std::atomic<uint64> m_seek{ NoSeek };

		// ゲーム側のみ。複数の再生から同じ読み取り位置を使わせない。
		bool m_reserved = false;
		bool m_attached = false;

		AudioStream(std::unique_ptr<Decoder> decoder, uint32 capacity);

		[[nodiscard]]
		size_t available(size_t read, size_t write) const noexcept;

		[[nodiscard]]
		bool canSeek(uint64 sourceFrame) const noexcept;

		void requestSeek(uint64 sourceFrame, bool exitLoop = false) noexcept;

		[[nodiscard]]
		bool seekPending() const noexcept
		{
			return (m_seek.load(std::memory_order_acquire) != NoSeek);
		}

		[[nodiscard]]
		SeekResult resetDecoder(uint64 sourceFrame, uint64 maxSkip) noexcept;

		void clearBuffer() noexcept;

		[[nodiscard]]
		uint32 prefetchSeek(uint32 maxFrames, uint64 maxSkip) noexcept;

		[[nodiscard]]
		uint32 fill(uint32 maxFrames) noexcept;

		// 合成側専用。補間に使う次のフレームは解放せず、整数で進んだ分だけ返す。
		struct ReadBuffer
		{
			uint64 position;
			AudioReadStatus status;
			std::span<const StereoSampleFloat32> first, second;

			[[nodiscard]]
			size_t size() const noexcept
			{
				return (first.size() + second.size());
			}

			[[nodiscard]]
			const StereoSampleFloat32& operator [](const size_t index) const noexcept
			{
				return ((index < first.size()) ? first[index] : second[index - first.size()]);
			}
		};

		[[nodiscard]]
		ReadBuffer readBuffer() const noexcept;

		void consume(const ReadBuffer& buffer, size_t frames) noexcept;

		void countUnderrun(uint32 frames) noexcept;
	};
}
