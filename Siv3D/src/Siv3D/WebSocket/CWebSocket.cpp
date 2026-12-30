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

# include <algorithm>
# include <condition_variable>
# include <list>
# include <thread>
# include "IWebSocket.hpp"
# include "WebSocketState.hpp"

namespace s3d
{
	namespace
	{
		using Code = WebSocketErrorCode;
		using Status = WebSocketStatus;
		using State = detail::WebSocketState;
		using TimePoint = State::TimePoint;

		// 送受信各キューと組み立て中の 1 通に対する予約量。OS 内部のバッファは含まない。
		[[nodiscard]]
		size_t Reservation(const WebSocketOptions& options) noexcept
		{
			return (options.maxQueuedBytes * 2 + options.maxMessageBytes);
		}

		struct Connection
		{
			std::shared_ptr<State> state;
			detail::WebSocketEndpoint endpoint;
			std::unique_ptr<detail::WebSocketTransport> transport;
			bool closeStarted = false;

			void update()
			{
				{
					const std::lock_guard lock{ state->mutex };
					if (state->status == Status::Closed)
					{
						return;
					}
					if (state->deadline <= State::Clock::now())
					{
						return;
					}
				}

				// OS 呼び出しは再入し得るため、状態・キューのロックを一切保持しない。
				if (not transport)
				{
					transport = detail::CreateWebSocketTransport(*state, state->worker);
					transport->start(endpoint, state->options);
					endpoint = {};
					state->options.headers.release();
				}
				transport->update();

				std::shared_ptr<const detail::WebSocketPayload> message;
				{
					const std::lock_guard lock{ state->mutex };
					if (((state->status != Status::Open) && (state->status != Status::Closing))
						|| state->sending || state->peer || closeStarted)
					{
						return;
					}

					if (not state->outgoing.empty())
					{
						message = state->outgoing.front();
						state->sending = true;
					}
					else if (state->status == Status::Closing)
					{
						closeStarted = true;
					}
				}
				if (message)
				{
					transport->send(std::move(message));
				}
				else if (closeStarted)
				{
					transport->close();
				}
			}

			[[nodiscard]]
			bool advance(TimePoint& next)
			{
				try
				{
					update();
				}
				catch (...)
				{
					state->failed(Code::InitializationFailed);
				}

				{
					const std::lock_guard lock{ state->mutex };
					if (state->status == Status::Closed)
					{
						return false;
					}
					if (State::Clock::now() < state->deadline)
					{
						next = std::min(next, state->deadline);
						return true;
					}
				}
				state->failed(Code::Timeout);
				return false;
			}
		};

		struct WebSocketQueue final : detail::WebSocketWake
		{
			std::mutex mutex;
			std::condition_variable available;
			std::list<Connection> incoming;
			size_t connections = 0;
			size_t reserved = 0;
			bool changed = false;
			bool stopping = false;

			void wake() noexcept override
			{
				{
					const std::lock_guard lock{ mutex };
					changed = true;
				}
				available.notify_one();
			}

			void run()
			{
				std::list<Connection> active;
				TimePoint next = TimePoint::max();
				for (;;)
				{
					{
						std::unique_lock lock{ mutex };
						const auto ready = [this] { return (changed || stopping || (not incoming.empty())); };
						if (next == TimePoint::max())
						{
							available.wait(lock, ready);
						}
						else
						{
							available.wait_until(lock, next, ready);
						}
						active.splice(active.end(), incoming);
						if (stopping)
						{
							break;
						}
						changed = false;
					}

					next = TimePoint::max();
					for (auto it = active.begin(); it != active.end();)
					{
						if (it->advance(next))
						{
							++it;
							continue;
						}

						// 終了後は新たな enqueue は成功しない。大きな送信キューの解放も通信スレッドで行う。
						const auto bytes = Reservation(it->state->options);
						it->state->outgoing.clear();
						it = active.erase(it);
						const std::lock_guard lock{ mutex };
						--connections;
						reserved -= bytes;
					}
				}

				for (auto& connection : active)
				{
					connection.state->requestClose(true);
					connection.state->outgoing.clear();
				}
			}
		};

		class CWebSocket final : public ISiv3DWebSocket
		{
		public:

			~CWebSocket() override
			{
				if (m_worker.joinable())
				{
					{
						const std::lock_guard lock{ m_queue->mutex };
						m_queue->stopping = true;
					}
					m_queue->available.notify_one();
					m_worker.join();
				}
			}

			void submit(const std::shared_ptr<State>& state, detail::WebSocketEndpoint&& endpoint) override
			{
				constexpr size_t MaxConnections = 32;
				constexpr size_t MaxReserved = (384 * 1024 * 1024);
				const size_t bytes = Reservation(state->options);
				auto& queue = *m_queue;
				const std::lock_guard lock{ queue.mutex };
				if ((MaxConnections <= queue.connections) || ((MaxReserved - queue.reserved) < bytes))
				{
					state->failed(Code::ConnectionLimit);
					return;
				}
				if (not m_worker.joinable())
				{
					try
					{
						m_worker = std::thread{ [&queue] { queue.run(); } };
					}
					catch (const std::system_error&)
					{
						state->failed(Code::InitializationFailed);
						return;
					}
				}
				state->worker = m_queue;
				queue.incoming.push_back({ state, std::move(endpoint), nullptr });
				++queue.connections;
				queue.reserved += bytes;
				queue.available.notify_one();
			}

		private:

			std::shared_ptr<WebSocketQueue> m_queue = std::make_shared<WebSocketQueue>();
			std::thread m_worker;
		};
	}

	ISiv3DWebSocket* ISiv3DWebSocket::Create()
	{
		return new CWebSocket;
	}
}
