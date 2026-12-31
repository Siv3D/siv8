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

# include "AudioStreamWorker.hpp"
# include "AudioStream.hpp"
# include <chrono>

namespace s3d::detail
{
	AudioStreamWorker::AudioStreamWorker(const uint32 maxStreams, const uint32 batchFrames)
		: m_slots(maxStreams)
		, m_batchFrames{ batchFrames }
		, m_thread{ [this](const std::stop_token stop) { run(stop); } } {}

	AudioStreamWorker::~AudioStreamWorker()
	{
		{
			const std::lock_guard lock{ m_mutex };
			m_thread.request_stop();
		}
		m_changed.notify_one();
		m_thread.join();

		for (auto& slot : m_slots)
		{
			if (slot.stream)
			{
				slot.stream->m_attached = false;
			}
		}
	}

	bool AudioStreamWorker::attach(const std::shared_ptr<AudioStream>& stream, const Optional<uint64> sourceFrame)
	{
		if ((not stream) || stream->m_attached || (not m_batchFrames) || (stream->status() == AudioReadStatus::Error)
			|| (sourceFrame && (stream->m_reserved || (not stream->canSeek(*sourceFrame)))))
		{
			return false;
		}

		const std::lock_guard lock{ m_mutex };
		for (auto& slot : m_slots)
		{
			if (not slot.stream)
			{
				if (sourceFrame)
				{
					stream->requestSeek(*sourceFrame);
				}
				// 引き継いだ PCM を含め、折り返しに依存しない累積出力位置を管理する。
				const uint64 read = stream->positionFrames();
				const size_t write = stream->m_published.load(std::memory_order_relaxed).write;
				slot = { stream, (read + stream->available((read % stream->m_size), write)) };
				stream->m_attached = true;
				m_changed.notify_one();
				return true;
			}
		}
		return false;
	}

	AudioStreamWorker::Readiness AudioStreamWorker::readiness(const AudioStream& stream, const uint32 minFrames) const
	{
		const std::lock_guard lock{ m_mutex };
		for (const auto& slot : m_slots)
		{
			if (slot.stream.get() == &stream)
			{
				if (slot.retiring)
				{
					return Readiness::Retiring;
				}
				if (stream.seekPending())
				{
					return Readiness::Buffering;
				}
				const auto status = stream.status();
				if (status == AudioReadStatus::Error)
				{
					return Readiness::Error;
				}

				const uint64 read = stream.positionFrames();
				// 末尾の PCM の公開と written の更新の間は、空と断定できない。
				if ((status == AudioReadStatus::End) && (m_active != &stream))
				{
					return ((read < slot.written) ? Readiness::Ready : Readiness::Empty);
				}

				// 合成側が進行中の補充を先に消費していることもある。
				const bool filled = ((read < slot.written) && (Min(minFrames, stream.capacity()) <= (slot.written - read)));
				return (filled ? Readiness::Ready : Readiness::Buffering);
			}
		}
		return Readiness::Unregistered;
	}

	bool AudioStreamWorker::detachImpl(AudioStream& stream, const WhenBusy whenBusy)
	{
		std::unique_lock lock{ m_mutex };
		for (auto& slot : m_slots)
		{
			if (slot.stream.get() == &stream)
			{
				if (m_active == &stream)
				{
					if (whenBusy == WhenBusy::Keep)
					{
						return false;
					}
					slot.retiring = true;
					if (whenBusy == WhenBusy::Retire)
					{
						return false;
					}
					m_changed.wait(lock, [&] { return (m_active != &stream); });
				}

				// 最後の参照はロックを外してからゲーム側で解放する。
				const auto owner = std::move(slot.stream);
				stream.m_attached = false;
				lock.unlock();
				return true;
			}
		}
		return false;
	}

	void AudioStreamWorker::run(const std::stop_token stop)
	{
		std::unique_lock lock{ m_mutex };
		uint64 round = 1;
		while (not stop.stop_requested())
		{
			// 1 巡につき各音源を最大 1 回、残りの再生時間が短いものから補充する。
			Slot* next = nullptr;
			uint32 least = 0;
			bool pending = false;
			bool poll = false;
			for (auto& slot : m_slots)
			{
				if ((not slot.stream) || slot.retiring)
				{
					continue;
				}
				// 全曲を先読み済みでも、合成側からのシーク要求を受け付ける。
				poll = true;
				const bool seeking = slot.stream->seekPending();
				if ((not seeking) && (slot.stream->status() != AudioReadStatus::Data))
				{
					continue;
				}
				const uint32 buffered = (seeking ? 0 : slot.stream->bufferedFrames());
				if (buffered == slot.stream->capacity())
				{
					continue;
				}
				if (slot.round == round)
				{
					pending = true;
				}
				else if ((not next) || (buffered < least))
				{
					next = &slot;
					least = buffered;
				}
			}

			if (next)
			{
				next->round = round;
				m_active = next->stream.get();
				// written を初期化した回だけシークを処理する。通常の補充中に届いた要求は次の巡回に回す。
				const bool seeking = m_active->seekPending();
				if (seeking)
				{
					next->written = 0;
				}
				lock.unlock();
				const uint32 written = (seeking ? m_active->prefetchSeek(m_batchFrames, m_batchFrames) : m_active->fill(m_batchFrames));
				lock.lock();
				next->written += written;
				m_active = nullptr;
				if (next->retiring)
				{
					m_changed.notify_one();
				}
			}
			else if (pending)
			{
				++round;
			}
			else if (poll)
			{
				// 合成側からの通知を不要にする。補充待ちの間は空きとシークを定期的に確認する。
				m_changed.wait_for(lock, std::chrono::milliseconds{ 2 });
			}
			else
			{
				m_changed.wait(lock);
			}
		}
	}
}
