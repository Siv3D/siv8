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
// Original author: YASAI03
//-----------------------------------------------

# include "IHTTP.hpp"
# include "CurlRequest.hpp"
# include <Siv3D/Utility.hpp>
# include <algorithm>
# include <list>
# include <thread>

namespace s3d
{
	namespace
	{
		using namespace detail;
		using Clock = std::chrono::steady_clock;
		using Requests = std::list<CurlRequest>;
		using Code = HTTPErrorCode;
		using Stage = HTTPErrorStage;

		constexpr size_t MaxActive = 8;
		constexpr std::ptrdiff_t MaxPerOrigin = 4;
		constexpr size_t MaxWaiting = 64;

		struct HTTPQueue final : HTTPWake
		{
			std::mutex mutex;
			std::condition_variable available;
			HTTPBodyBudget budget;
			Requests incoming;
			std::atomic<size_t> waiting{ 0 };
			std::atomic<bool> stopping{ false };
			CURLM* multi = nullptr;

			// 他スレッドから許可する唯一の multi 操作。終了時の切り離しと直列化する。
			void wake() noexcept override
			{
				const std::lock_guard lock{ mutex };
				notify();
			}

			void notify() const noexcept
			{
				if (multi)
				{
					curl_multi_wakeup(multi);
				}
			}
		};

		class HTTPWorker
		{
		public:

			explicit HTTPWorker(HTTPQueue& queue)
				: m_queue{ queue }
				, m_files{ queue, queue.stopping } {}

			void run()
			{
				const CurlRuntime runtime;
				Code reason = Code::InitializationFailed;
				if (runtime.initialized && initialize())
				{
					{
						const std::lock_guard lock{ m_queue.mutex };
						m_queue.multi = m_multi;
					}
					reason = Code::TransferFailed;
					try
					{
						while (receive())
						{
							if (not pump())
							{
								break;
							}
						}
					}
					catch (...)
					{
						// 受付済みの要求を残したままワーカーを終了しない。
					}
				}

				{
					const std::lock_guard lock{ m_queue.mutex };
					if (m_queue.stopping)
					{
						reason = Code::Canceled;
					}
					m_queue.multi = nullptr;
					m_queue.stopping = true;
					m_pending.splice(m_pending.end(), m_queue.incoming);
				}
				for (auto& request : m_active)
				{
					if (request.easy)
					{
						curl_multi_remove_handle(m_multi, request.easy.get());
					}
				}
				if (m_multi)
				{
					curl_multi_cleanup(m_multi);
				}

				for (auto& request : m_active)
				{
					if (not request.file)
					{
						request.job.state->publish(request.fail(reason, Stage::Transfer));
					}
					else if (request.easy)
					{
						request.easy.reset();
						request.file->finish(request.fail(reason, Stage::Transfer));
					}
				}
				for (auto& request : m_pending)
				{
					request.job.state->publish(request.fail(reason, Stage::Queue));
				}
				m_files.join();
				m_active.clear();
				m_pending.clear();
			}

		private:

			HTTPQueue& m_queue;
			HTTPFileQueue m_files;
			CURLM* m_multi = nullptr;
			Requests m_pending;
			Requests m_active;

			bool initialize()
			{
				const auto* info = curl_version_info(CURLVERSION_NOW);
				constexpr int32 Required = (CURL_VERSION_SSL | CURL_VERSION_ASYNCHDNS | CURL_VERSION_THREADSAFE);
				if ((not info) || ((info->features & Required) != Required))
				{
					return false;
				}

				m_multi = curl_multi_init();
				return m_multi
					&& (curl_multi_setopt(m_multi, CURLMOPT_MAX_TOTAL_CONNECTIONS, static_cast<long>(MaxActive)) == CURLM_OK)
					&& (curl_multi_setopt(m_multi, CURLMOPT_MAX_HOST_CONNECTIONS, static_cast<long>(MaxPerOrigin)) == CURLM_OK)
					# if SIV3D_PLATFORM(WINDOWS) && (LIBCURL_VERSION_NUM >= 0x081400)
					&& (curl_multi_setopt(m_multi, CURLMOPT_RESOLVE_THREADS_MAX, 4L) == CURLM_OK)
					# endif
					&& (curl_multi_setopt(m_multi, CURLMOPT_MAXCONNECTS, 16L) == CURLM_OK);
			}

			bool receive()
			{
				std::unique_lock lock{ m_queue.mutex };
				if (m_active.empty() && m_pending.empty())
				{
					m_queue.available.wait(lock, [&] { return (m_queue.stopping || (not m_queue.incoming.empty())); });
				}

				m_pending.splice(m_pending.end(), m_queue.incoming);
				return (not m_queue.stopping);
			}

			Optional<Code> start(CurlRequest& request)
			{
				if (not request.setup(m_files))
				{
					return Code::InitializationFailed;
				}
				if (request.job.state->canceled)
				{
					return Code::Canceled;
				}
				if (request.job.deadline <= Clock::now())
				{
					return Code::Timeout;
				}
				if (curl_multi_add_handle(m_multi, request.easy.get()) != CURLM_OK)
				{
					return Code::InitializationFailed;
				}
				return none;
			}

			// 先頭のオリジンが満杯でも、別のオリジンの要求は開始できる。
			void schedule()
			{
				for (auto it = m_pending.begin(); it != m_pending.end();)
				{
					auto current = it++;
					auto& request = *current;
					auto& job = request.job;
					auto stage = Stage::Queue;
					Optional<Code> error;
					if (job.state->canceled)
					{
						error = Code::Canceled;
					}
					else if (job.deadline <= Clock::now())
					{
						error = Code::Timeout;
					}
					else if (not request.target.handle)
					{
						stage = Stage::Request;
						error = request.prepare();
					}
					if (not error)
					{
						if ((MaxActive <= m_active.size()) || (MaxPerOrigin <= std::count_if(m_active.begin(), m_active.end(),
							[&](const auto& other) { return (request.target.origin == other.target.origin); })))
						{
							continue;
						}
						error = start(request);
					}

					--m_queue.waiting;
					if (error)
					{
						job.state->publish(request.fail(*error, stage));
						m_pending.erase(current);
					}
					else
					{
						m_active.splice(m_active.end(), m_pending, current);
					}
				}
			}

			// multi から外した後も、保存と後始末が終わるまでは要求とその実行枠を保持する。
			void finish(const Requests::iterator it, HTTPResult&& result)
			{
				if (it->file)
				{
					it->easy.reset();
					it->file->finish(std::move(result));
				}
				else
				{
					it->job.state->publish(std::move(result));
					m_active.erase(it);
				}
			}

			bool pump()
			{
				for (auto it = m_active.begin(); it != m_active.end();)
				{
					auto current = it++;
					if (not current->easy)
					{
						if (current->file->done())
						{
							m_active.erase(current);
						}
						continue;
					}
					const auto& job = current->job;
					Optional<Code> error;
					if (job.state->canceled)
					{
						error = Code::Canceled;
					}
					else if (job.deadline <= Clock::now())
					{
						error = Code::Timeout;
					}
					else if (current->file)
					{
						error = current->pollFile();
					}
					if (error)
					{
						if (curl_multi_remove_handle(m_multi, current->easy.get()) != CURLM_OK)
						{
							return false;
						}
						finish(current, current->fail(*error, (*error == Code::OutputFailed) ? Stage::Output : Stage::Transfer));
					}
				}

				schedule();
				int running = 0;
				if (curl_multi_perform(m_multi, &running) != CURLM_OK)
				{
					return false;
				}

				bool changed = false;
				int remaining = 0;
				while (auto* message = curl_multi_info_read(m_multi, &remaining))
				{
					if (message->msg != CURLMSG_DONE)
					{
						continue;
					}
					const auto it = std::find_if(m_active.begin(), m_active.end(), [&](const auto& request)
					{
						return (request.easy.get() == message->easy_handle);
					});
					// remove 後は message の指す領域が無効になる。
					const auto result = message->data.result;
					if ((it == m_active.end()) || (curl_multi_remove_handle(m_multi, it->easy.get()) != CURLM_OK))
					{
						return false;
					}
					changed = true;
					if (auto response = it->complete(result))
					{
						finish(it, std::move(*response));
					}
					else if (auto error = start(*it))
					{
						finish(it, it->fail(*error, Stage::Connect));
					}
				}

				if (changed || m_active.empty())
				{
					return true;
				}

				auto until = (Clock::now() + Milliseconds{ 1000 });
				for (const auto& request : m_active)
				{
					if (request.easy)
					{
						until = Min(until, request.job.deadline);
					}
				}
				for (const auto& request : m_pending)
				{
					until = Min(until, request.job.deadline);
				}
				const auto wait = std::chrono::ceil<Milliseconds>(until - Clock::now()).count();
				return (wait <= 0) || (curl_multi_poll(m_multi, nullptr, 0, static_cast<int32>(wait), nullptr) == CURLM_OK);
			}
		};

		class CHTTP final : public ISiv3DHTTP
		{
		public:

			~CHTTP() override
			{
				if (m_worker.joinable())
				{
					{
						const std::lock_guard lock{ m_queue->mutex };
						m_queue->stopping = true;
						m_queue->notify();
					}
					m_queue->available.notify_one();
					m_worker.join();
				}
			}

			void submit(HTTPJob&& job) override
			{
				const auto& options = job.request.options;
				if (((32 * 1024 * 1024) < job.uploadSize()) || (65536 < job.request.url.size())
					|| (options.bearerToken && (65536 < options.bearerToken->size()))
					|| (options.saveTo && (65536 < options.saveTo->size())))
				{
					job.state->publish(Err{ HTTPError{ Code::TooLarge, Stage::Request } });
					return;
				}

				size_t remaining = 65536;
				for (const auto& [key, value] : options.headers)
				{
					const size_t length = (key.size() + value.size() + 3);
					if (remaining < length)
					{
						job.state->publish(Err{ HTTPError{ Code::TooLarge, Stage::Request } });
						return;
					}
					remaining -= length;
				}

				auto& queue = *m_queue;
				const std::lock_guard lock{ queue.mutex };
				if (queue.stopping)
				{
					job.state->publish(Err{ HTTPError{ Code::InitializationFailed, Stage::Queue } });
					return;
				}
				if (not m_worker.joinable())
				{
					try
					{
						m_worker = std::thread{ [&queue] { HTTPWorker{ queue }.run(); } };
					}
					catch (const std::system_error&)
					{
						job.state->publish(Err{ HTTPError{ Code::InitializationFailed, Stage::Queue } });
						return;
					}
				}
				const auto bytes = job.uploadSize();
				if ((MaxWaiting <= queue.waiting) || (not queue.budget.reserve(bytes)))
				{
					job.state->publish(Err{ HTTPError{ Code::QueueFull, Stage::Queue } });
					return;
				}
				job.state->worker = m_queue;
				try
				{
					queue.incoming.emplace_back(std::move(job), queue.budget);
				}
				catch (...)
				{
					queue.budget.remaining += bytes;
					throw;
				}
				++queue.waiting;
				queue.notify();
				queue.available.notify_one();
			}

		private:

			std::shared_ptr<HTTPQueue> m_queue = std::make_shared<HTTPQueue>();
			std::thread m_worker;
		};
	}

	ISiv3DHTTP* ISiv3DHTTP::Create()
	{
		return new CHTTP;
	}
}
