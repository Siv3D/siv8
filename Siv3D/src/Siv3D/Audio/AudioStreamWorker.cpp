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

	bool AudioStreamWorker::attach(const std::shared_ptr<AudioStream>& stream)
	{
		if ((not stream) || stream->m_attached || (not m_batchFrames) || (stream->status() == AudioReadStatus::Error))
		{
			return false;
		}

		const std::lock_guard lock{ m_mutex };
		for (auto& slot : m_slots)
		{
			if (not slot.stream)
			{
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

	bool AudioStreamWorker::ready(const AudioStream& stream, const uint32 minFrames) const
	{
		const std::lock_guard lock{ m_mutex };
		for (const auto& slot : m_slots)
		{
			if (slot.stream.get() == &stream)
			{
				// 進行中の補充を合成側が先に消費していることもある。
				const uint64 read = stream.positionFrames();
				const auto status = stream.status();
				return ((read < slot.written) && (status != AudioReadStatus::Error)
					&& ((status == AudioReadStatus::End) || (Min(minFrames, stream.capacity()) <= (slot.written - read))));
			}
		}
		return false;
	}

	bool AudioStreamWorker::detach(AudioStream& stream)
	{
		std::unique_lock lock{ m_mutex };
		for (auto& slot : m_slots)
		{
			if (slot.stream.get() == &stream)
			{
				// 次の補充候補から外し、復号側の参照が切れるまではゲーム側で保持する。
				const auto owner = std::move(slot.stream);
				m_changed.wait(lock, [&] { return (m_active != &stream); });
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
				if ((not slot.stream) || (slot.stream->status() != AudioReadStatus::Data))
				{
					continue;
				}
				poll = true;
				const uint32 buffered = slot.stream->bufferedFrames();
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
				lock.unlock();
				const uint32 written = m_active->prefetch(m_batchFrames);
				lock.lock();
				next->written += written;
				m_active = nullptr;
				if (not next->stream)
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
				// 合成側からの通知を不要にする。全て満杯の間だけ空きを定期的に確認する。
				m_changed.wait_for(lock, std::chrono::milliseconds{ 2 });
			}
			else
			{
				m_changed.wait(lock);
			}
		}
	}
}
