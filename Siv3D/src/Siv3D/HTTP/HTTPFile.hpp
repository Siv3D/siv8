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
# include <list>
# include <thread>
# include "HTTPTask.hpp"
# include "../FileSystem/AtomicFileWriter.hpp"

namespace s3d::detail
{
	class HTTPFile;

	// 遅いディスクへの書き込みで他の通信を止めないよう、保存は専用スレッドで行う。
	// 通信ワーカーが所有し、最初の保存時だけスレッドを起動する。
	class HTTPFileQueue
	{
	public:

		HTTPFileQueue(HTTPWake& network, const std::atomic<bool>& stopping)
			: m_network{ network }
			, m_stopping{ stopping } {}

		// 全転送の finish() 後、HTTPJob を解放する前に呼ぶ。
		void join();

	private:

		friend class HTTPFile;

		HTTPWake& m_network;
		const std::atomic<bool>& m_stopping;
		std::mutex m_mutex;
		std::condition_variable m_available;
		std::list<HTTPFile*> m_files;
		bool m_shutdown = false;
		std::thread m_thread;

		void run();
	};

	class HTTPFile
	{
	public:

		static constexpr size_t Capacity = (256 * 1024);
		enum class WriteResult { Accepted, Pause, Failed };
		enum class Action { None, Resume, Failed };

		HTTPFile(HTTPFileQueue& queue, HTTPJob& job);

		[[nodiscard]]
		WriteResult append(const char* data, size_t bytes);

		[[nodiscard]]
		Action poll();

		void finish(HTTPResult&& result);

		[[nodiscard]]
		bool done() const noexcept
		{
			return m_done.load();
		}

	private:

		friend class HTTPFileQueue;

		HTTPFileQueue& m_queue;
		HTTPJob& m_job;
		AtomicFileWriter m_writer;

		// 書き込み中の区間も m_size に含める。I/O 中はロックを持たない。
		char m_buffer[Capacity];
		size_t m_head = 0;
		size_t m_size = 0;
		bool m_paused = false;
		bool m_failed = false;
		Optional<HTTPResult> m_completion;
		std::atomic<bool> m_done{ false };

		[[nodiscard]]
		bool open();

		[[nodiscard]]
		Optional<HTTPErrorCode> interruption() const noexcept;

		[[nodiscard]]
		Optional<HTTPErrorCode> commit();

		void finalize();
	};
}
