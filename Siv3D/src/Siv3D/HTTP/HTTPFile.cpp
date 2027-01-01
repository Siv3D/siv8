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

# include "HTTPFile.hpp"
# include <Siv3D/Utility.hpp>
# include <algorithm>
# include <cstring>

namespace s3d::detail
{
	using Clock = std::chrono::steady_clock;

	HTTPFile::HTTPFile(HTTPFileQueue& queue, HTTPJob& job)
		: m_queue{ queue }
		, m_job{ job }
	{
		const std::lock_guard lock{ queue.m_mutex };
		if (not queue.m_thread.joinable())
		{
			queue.m_thread = std::thread{ [&queue] { queue.run(); } };
		}
		queue.m_files.push_back(this);
	}

	HTTPFile::WriteResult HTTPFile::append(const char* const data, const size_t bytes)
	{
		const std::lock_guard lock{ m_queue.m_mutex };
		if (m_failed || (Capacity < bytes))
		{
			return WriteResult::Failed;
		}
		if ((Capacity - m_size) < bytes)
		{
			m_paused = true;
			return WriteResult::Pause;
		}

		const size_t tail = ((m_head + m_size) % Capacity);
		const size_t first = Min(bytes, (Capacity - tail));
		std::memcpy((m_buffer + tail), data, first);
		if (first < bytes)
		{
			std::memcpy(m_buffer, (data + first), (bytes - first));
		}
		m_size += bytes;
		if (m_size == bytes)
		{
			m_queue.m_available.notify_one();
		}
		return WriteResult::Accepted;
	}

	HTTPFile::Action HTTPFile::poll()
	{
		const std::lock_guard lock{ m_queue.m_mutex };
		if (m_failed)
		{
			return Action::Failed;
		}
		if (m_paused && (m_size <= (Capacity / 2)))
		{
			m_paused = false;
			return Action::Resume;
		}
		return Action::None;
	}

	void HTTPFile::finish(HTTPResult&& result)
	{
		const std::lock_guard lock{ m_queue.m_mutex };
		m_completion.emplace(std::move(result));
		m_queue.m_available.notify_one();
	}

	bool HTTPFile::open()
	{
		const auto& options = m_job.request.options;
		return (m_writer.isOpen() || m_writer.open(*options.saveTo, options.overwrite, ParentLinks::Reject));
	}

	Optional<HTTPErrorCode> HTTPFile::interruption() const noexcept
	{
		if (m_job.state->canceled || m_queue.m_stopping)
		{
			return HTTPErrorCode::Canceled;
		}
		if (m_job.deadline <= Clock::now())
		{
			return HTTPErrorCode::Timeout;
		}
		return none;
	}

	Optional<HTTPErrorCode> HTTPFile::commit()
	{
		if (const auto error = interruption())
		{
			return error;
		}
		// 本文が空でも、長さが確定した 200 なら空ファイルを作る。
		if (m_failed || (not open()) || (not m_writer.prepareCommit()))
		{
			return HTTPErrorCode::OutputFailed;
		}

		{
			// 中止要求と改名開始のどちらか一方だけを受理する。改名中もフレームを止めない。
			auto& state = *m_job.state;
			const std::lock_guard lock{ state.mutex };
			if (const auto error = interruption())
			{
				return error;
			}
			state.committing = true;
		}
		if (not m_writer.commit())
		{
			return HTTPErrorCode::OutputFailed;
		}
		return none;
	}

	void HTTPFile::finalize()
	{
		Optional<HTTPErrorCode> error;
		if (*m_completion)
		{
			try
			{
				error = commit();
			}
			catch (...)
			{
				error = HTTPErrorCode::OutputFailed;
			}
		}
		if (error || (not *m_completion))
		{
			m_writer.cancel();
		}
		m_job.state->publishFile(std::move(*m_completion), std::move(*m_job.request.options.saveTo), error, m_writer.cleanupError());
	}

	void HTTPFileQueue::run()
	{
		std::unique_lock lock{ m_mutex };
		for (;;)
		{
			const auto it = std::find_if(m_files.begin(), m_files.end(), [](const HTTPFile* file)
			{
				return (file->m_completion || (file->m_size && (not file->m_failed)));
			});
			if (it == m_files.end())
			{
				if (m_shutdown)
				{
					return;
				}
				m_available.wait(lock);
				continue;
			}

			auto& file = **it;
			if (file.m_completion && ((not *file.m_completion) || (not file.m_size) || file.m_failed || file.interruption()))
			{
				m_files.erase(it);
				lock.unlock();
				file.finalize();
				// 以降、通信側でこのファイルと要求を解放できる。
				file.m_done = true;
				m_network.wake();
				lock.lock();
				continue;
			}

			// 同時に保存する他の要求にも、連続領域ごとに順番を回す。
			m_files.splice(m_files.end(), m_files, it);
			const size_t bytes = Min(file.m_size, (HTTPFile::Capacity - file.m_head));
			lock.unlock();
			bool written = false;
			try
			{
				written = (file.open() && (file.m_writer.write((file.m_buffer + file.m_head), bytes) == static_cast<int64>(bytes)));
			}
			catch (...)
			{
				// ファイルを開けない場合も、通信側で転送を終了してから後始末する。
			}
			lock.lock();
			file.m_failed = (not written);
			file.m_head = ((file.m_head + bytes) % HTTPFile::Capacity);
			file.m_size -= bytes;
			if (file.m_failed || (file.m_paused && (file.m_size <= (HTTPFile::Capacity / 2))))
			{
				lock.unlock();
				m_network.wake();
				lock.lock();
			}
		}
	}

	void HTTPFileQueue::join()
	{
		if (m_thread.joinable())
		{
			{
				const std::lock_guard lock{ m_mutex };
				m_shutdown = true;
			}
			m_available.notify_one();
			m_thread.join();
		}
	}
}
