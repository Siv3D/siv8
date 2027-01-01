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
# include <Siv3D/Format.hpp>
# include <Siv3D/HTTPResponse.hpp>
# include <array>
# include <atomic>
# include <charconv>
# include <condition_variable>
# include <mutex>
# include <stdexcept>
# include <thread>
# include <utility>
# include <vector>

# if SIV3D_PLATFORM(WINDOWS)
	# include <Siv3D/Windows/MinWindows.hpp>
	# include <WinSock2.h>
# else
	# include <cerrno>
	# include <fcntl.h>
	# include <netinet/in.h>
	# include <poll.h>
	# include <sys/socket.h>
	# include <unistd.h>
# endif

namespace s3d::Test
{
	// Script raw responses in request order. An empty response closes the connection.
	// A short body without Connection: close stalls until the client disconnects.
	class HTTPServer
	{
	public:

		struct Request
		{
			size_t connection;
			std::string method, target;
			HTTPHeaders headers;
			std::string body;
		};

		// Optional final bytes of the first reply are withheld until resume().
		explicit HTTPServer(std::initializer_list<std::string> replies, std::string tail = {})
			: m_replies{ replies }
			, m_tail{ std::move(tail) }
		{
			sockaddr_in address{};
			address.sin_family = AF_INET;
			address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
			auto* endpoint = reinterpret_cast<sockaddr*>(&address);
			AddressSize size = sizeof(address);
			const auto socket = m_listener.socket;
			if ((socket == Invalid) || (not Configure(socket)) || (::bind(socket, endpoint, size) != 0)
				|| (::getsockname(socket, endpoint, &size) != 0) || (::listen(socket, SOMAXCONN) != 0))
			{
				throw std::runtime_error("Failed to start the loopback HTTP server");
			}

			m_port = ntohs(address.sin_port);
			m_worker = std::jthread{ [this](std::stop_token stop) { serve(stop); } };
		}

		URL url(URLView path = U"/") const
		{
			return Format(U"http://127.0.0.1:", m_port, path);
		}

		void resume()
		{
			m_resumed = true;
		}

		std::vector<Request> requests() const
		{
			const std::lock_guard lock{ m_mutex };
			return m_requests;
		}

		bool waitForDisconnects(const size_t count)
		{
			std::unique_lock lock{ m_mutex };
			return m_changed.wait_for(lock, std::chrono::seconds{ 5 }, [&] { return (count <= m_closed); });
		}

	private:

		# if SIV3D_PLATFORM(WINDOWS)
			using Socket = SOCKET;
			using AddressSize = int;
			static constexpr Socket Invalid = INVALID_SOCKET;

			struct Winsock
			{
				Winsock()
				{
					WSADATA data{};
					if (::WSAStartup(MAKEWORD(2, 2), &data) != 0)
					{
						throw std::runtime_error("WSAStartup failed");
					}
				}

				~Winsock() { ::WSACleanup(); }
			} m_winsock;

			static void Close(Socket socket) { ::closesocket(socket); }
			static bool WouldBlock() { return (::WSAGetLastError() == WSAEWOULDBLOCK); }

			static bool Configure(Socket socket)
			{
				u_long nonBlocking = 1;
				return (::ioctlsocket(socket, FIONBIO, &nonBlocking) == 0);
			}
		# else
			using Socket = int;
			using AddressSize = socklen_t;
			static constexpr Socket Invalid = -1;

			static void Close(Socket socket) { ::close(socket); }
			static bool WouldBlock() { return ((errno == EAGAIN) || (errno == EWOULDBLOCK) || (errno == EINTR)); }

			static bool Configure(Socket socket)
			{
				# if defined(SO_NOSIGPIPE)
					const int enabled = 1;
					if (::setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)) != 0)
					{
						return false;
					}
				# endif
				return (::fcntl(socket, F_SETFL, O_NONBLOCK) == 0);
			}
		# endif

		struct Listener
		{
			const Socket socket = ::socket(AF_INET, SOCK_STREAM, 0);

			~Listener()
			{
				if (socket != Invalid)
				{
					Close(socket);
				}
			}
		} m_listener;

		struct Client
		{
			size_t id = 0;
			std::string input;
			std::string_view output;
			std::string_view tail;
			bool close = false;
		};

		const std::vector<std::string> m_replies;
		const std::string m_tail;
		std::atomic<bool> m_resumed{ false };
		uint16 m_port = 0;
		mutable std::mutex m_mutex;
		std::condition_variable m_changed;
		std::vector<Request> m_requests;
		size_t m_closed = 0;
		std::jthread m_worker; // Join before destroying the listener or shared state.

		// The client under test sends one HTTP/1.1 request at a time with a known body length.
		bool receive(Client& client, const Socket socket)
		{
			char buffer[16384];
			const auto n = ::recv(socket, buffer, sizeof(buffer), 0);
			if (n <= 0)
			{
				return ((n < 0) && WouldBlock());
			}
			client.input.append(buffer, static_cast<size_t>(n));
			const std::string_view input{ client.input };
			const auto end = input.find("\r\n\r\n");
			if (end == std::string_view::npos)
			{
				return (input.size() <= 128 * 1024);
			}

			const auto first = input.find("\r\n");
			const auto line = input.substr(0, first);
			const auto space = line.find(' ');
			if ((space == std::string_view::npos) || (space == line.rfind(' ')))
			{
				return false;
			}
			Request request{};
			request.connection = client.id;
			request.method = line.substr(0, space);
			request.target = line.substr((space + 1), (line.rfind(' ') - space - 1));
			for (size_t pos = (first + 2); pos < end;)
			{
				const auto next = input.find("\r\n", pos);
				auto field = input.substr(pos, (next - pos));
				const auto colon = field.find(':');
				if (colon == std::string_view::npos)
				{
					return false;
				}
				const auto key = field.substr(0, colon);
				field.remove_prefix(colon + 1);
				while (field.starts_with(' ') || field.starts_with('\t'))
				{
					field.remove_prefix(1);
				}
				request.headers.fields.emplace_back(key, field);
				pos = (next + 2);
			}

			size_t length = 0;
			if (const auto value = request.headers.first("Content-Length"))
			{
				const char* last = (value->data() + value->size());
				const auto result = std::from_chars(value->data(), last, length);
				if ((result.ec != std::errc{}) || (result.ptr != last) || (32 * 1024 * 1024 < length))
				{
					return false;
				}
			}
			const auto body = input.substr(end + 4);
			if (body.size() < length)
			{
				return true;
			}
			request.body = body;
			client.input.clear();

			size_t index;
			{
				const std::lock_guard lock{ m_mutex };
				index = m_requests.size();
				m_requests.push_back(std::move(request));
			}
			if ((m_replies.size() <= index) || m_replies[index].empty())
			{
				return false;
			}

			client.output = m_replies[index];
			if (index == 0)
			{
				client.tail = m_tail;
			}
			client.close = client.output.contains("\r\nConnection: close\r\n");
			return true;
		}

		static bool sendReply(Client& client, const Socket socket)
		{
			# if defined(MSG_NOSIGNAL)
				constexpr int32 flags = MSG_NOSIGNAL;
			# else
				constexpr int32 flags = 0;
			# endif
			const auto n = ::send(socket, client.output.data(), static_cast<int32>(client.output.size()), flags);
			if (n <= 0)
			{
				return ((n < 0) && WouldBlock());
			}
			client.output.remove_prefix(static_cast<size_t>(n));
			return ((not client.output.empty()) || (not client.tail.empty()) || (not client.close));
		}

		void serve(const std::stop_token stop)
		{
			// One listener and up to eight active transfers. Bound idle waits for shutdown.
			std::array<pollfd, 9> sockets{};
			std::array<Client, 9> clients{};
			sockets[0] = { m_listener.socket, POLLRDNORM, 0 };
			size_t count = 1;
			size_t nextID = 0;
			while (not stop.stop_requested())
			{
				if (m_resumed)
				{
					for (size_t i = 1; i < count; ++i)
					{
						auto& client = clients[i];
						if (client.output.empty() && (not client.tail.empty()))
						{
							client.output = std::exchange(client.tail, {});
							sockets[i].events = POLLWRNORM;
						}
					}
				}

				# if SIV3D_PLATFORM(WINDOWS)
					const auto ready = ::WSAPoll(sockets.data(), static_cast<ULONG>(count), 10);
				# else
					const auto ready = ::poll(sockets.data(), static_cast<nfds_t>(count), 10);
				# endif
				if (ready <= 0)
				{
					if ((ready < 0) && (not WouldBlock()))
					{
						break;
					}
					continue;
				}

				for (size_t i = (count - 1); 0 < i; --i)
				{
					auto& socket = sockets[i];
					auto& client = clients[i];
					if (not socket.revents)
					{
						continue;
					}
					if (client.output.empty() ? receive(client, socket.fd) : sendReply(client, socket.fd))
					{
						socket.events = (client.output.empty() ? POLLRDNORM : POLLWRNORM);
						continue;
					}

					Close(socket.fd);
					--count;
					if (i != count)
					{
						socket = sockets[count];
						client = std::move(clients[count]);
					}
					{
						const std::lock_guard lock{ m_mutex };
						++m_closed;
					}
					m_changed.notify_all();
				}

				if (sockets[0].revents)
				{
					const auto fd = ::accept(m_listener.socket, nullptr, nullptr);
					if (fd != Invalid)
					{
						if ((count == sockets.size()) || (not Configure(fd)))
						{
							Close(fd);
							continue;
						}
						sockets[count] = { fd, POLLRDNORM, 0 };
						clients[count] = {};
						clients[count++].id = nextID++;
					}
				}
			}

			for (size_t i = 1; i < count; ++i)
			{
				Close(sockets[i].fd);
			}
		}
	};
}
