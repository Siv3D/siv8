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
# include "HTTPServer.hpp"
# include <Siv3D/Base64Value.hpp>
# include <chrono>
# if SIV3D_PLATFORM(WINDOWS)
	# include <bcrypt.h>
# else
	# include <CommonCrypto/CommonDigest.h>
# endif

namespace s3d::Test
{
	// Single peer driven by the test thread. The client runs independently.
	class WebSocketServer
	{
	public:

		WebSocketServer()
		{
			sockaddr_in address{};
			address.sin_family = AF_INET;
			address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
			auto* endpoint = reinterpret_cast<sockaddr*>(&address);
			AddressSize size = sizeof(address);
			m_listener.fd = ::socket(AF_INET, SOCK_STREAM, 0);
			Configure(m_listener.fd);
			if ((::bind(m_listener.fd, endpoint, size) != 0) || (::getsockname(m_listener.fd, endpoint, &size) != 0)
				|| (::listen(m_listener.fd, 1) != 0))
			{
				throw std::runtime_error("Cannot start the loopback WebSocket server");
			}
			m_port = ntohs(address.sin_port);
		}

		URL url(URLView path = U"/") const
		{
			return Format(U"ws://127.0.0.1:", m_port, path);
		}

		HTTPServer::Request handshake(std::string_view protocol = {})
		{
			const auto deadline = Deadline();
			Wait(m_listener.fd, POLLRDNORM, deadline);
			m_peer.fd = ::accept(m_listener.fd, nullptr, nullptr);
			Configure(m_peer.fd);

			std::string request;
			while (not request.ends_with("\r\n\r\n"))
			{
				if (65536 < request.size())
				{
					throw std::runtime_error("Oversized WebSocket handshake");
				}
				char data[4096];
				request.append(data, receive(data, sizeof(data), deadline));
			}

			HTTPServer::Request result{};
			std::string_view input{ request };
			const auto first = input.find("\r\n");
			const auto line = input.substr(0, first);
			if (not line.starts_with("GET ") || not line.ends_with(" HTTP/1.1"))
			{
				throw std::runtime_error("Unexpected WebSocket request line");
			}
			result.method = "GET";
			result.target = line.substr(4, (line.size() - 13));
			input.remove_prefix(first + 2);
			while (not input.starts_with("\r\n"))
			{
				const auto end = input.find("\r\n");
				const auto field = input.substr(0, end);
				const auto colon = field.find(':');
				if (colon == std::string_view::npos)
				{
					throw std::runtime_error("Invalid WebSocket request header");
				}
				auto value = field.substr(colon + 1);
				while (value.starts_with(' ') || value.starts_with('\t'))
				{
					value.remove_prefix(1);
				}
				result.headers.fields.emplace_back(field.substr(0, colon), value);
				input.remove_prefix(end + 2);
			}

			std::string reply = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ";
			reply += AcceptKey(result.headers.first("Sec-WebSocket-Key").value());
			if (not protocol.empty())
			{
				reply.append("\r\nSec-WebSocket-Protocol: ").append(protocol);
			}
			write(reply + "\r\n\r\n");
			return result;
		}

		void write(std::string_view bytes)
		{
			const auto deadline = Deadline();
			while (not bytes.empty())
			{
				Wait(m_peer.fd, POLLWRNORM, deadline);
				const auto n = ::send(m_peer.fd, bytes.data(), static_cast<int32>(bytes.size()), 0);
				if (n <= 0)
				{
					throw std::runtime_error("Cannot send WebSocket test data");
				}
				bytes.remove_prefix(static_cast<size_t>(n));
			}
		}

		void finishClose()
		{
			// The server owns the TCP teardown once both Close frames have been sent.
			(void)readFrame(8);
			Close(std::exchange(m_peer.fd, Invalid));
		}

		// Tests send only short, unfragmented messages from the client.
		std::string readFrame(const uint8 opcode)
		{
			const auto deadline = Deadline();
			const auto read = [&](char* dst, size_t size)
			{
				while (size)
				{
					const size_t n = receive(dst, size, deadline);
					dst += n;
					size -= n;
				}
			};
			char header[6];
			read(header, sizeof(header));
			const auto length = static_cast<uint8>(header[1]);
			if ((static_cast<uint8>(header[0]) != (0x80 | opcode)) || (length < 128) || (253 < length))
			{
				throw std::runtime_error("Expected a short masked client frame");
			}
			std::string payload(static_cast<size_t>(length & 127), '\0');
			read(payload.data(), payload.size());
			for (size_t i = 0; i < payload.size(); ++i)
			{
				payload[i] ^= header[2 + i % 4];
			}
			return payload;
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
		# else
			using Socket = int;
			using AddressSize = socklen_t;
			static constexpr Socket Invalid = -1;

			static void Close(Socket socket) { ::close(socket); }
		# endif

		struct Handle
		{
			Handle() = default;
			Handle(const Handle&) = delete;
			Handle& operator =(const Handle&) = delete;
			Socket fd = Invalid;
			~Handle()
			{
				if (fd != Invalid)
				{
					Close(fd);
				}
			}
		} m_listener, m_peer;

		uint16 m_port = 0;
		using Clock = std::chrono::steady_clock;

		static Clock::time_point Deadline()
		{
			return (Clock::now() + std::chrono::seconds{ 5 });
		}

		static void Configure(const Socket socket)
		{
			# if SIV3D_PLATFORM(WINDOWS)
				u_long yes = 1;
				const bool ok = (::ioctlsocket(socket, FIONBIO, &yes) == 0);
			# else
				const int yes = 1;
				const bool ok = ((::fcntl(socket, F_SETFL, O_NONBLOCK) == 0)
					&& (::setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof(yes)) == 0));
			# endif
			if (not ok)
			{
				throw std::runtime_error("Cannot configure the WebSocket test socket");
			}
		}

		static void Wait(const Socket fd, const short events, const Clock::time_point deadline)
		{
			pollfd socket{ fd, events, 0 };
			const auto timeout = std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now()).count();
			# if SIV3D_PLATFORM(WINDOWS)
				const bool ready = ((0 < timeout) && (0 < ::WSAPoll(&socket, 1, static_cast<int32>(timeout))));
			# else
				const bool ready = ((0 < timeout) && (0 < ::poll(&socket, 1, static_cast<int32>(timeout))));
			# endif
			if (not ready)
			{
				throw std::runtime_error("WebSocket test socket failed or timed out");
			}
		}

		size_t receive(char* dst, const size_t size, const Clock::time_point deadline)
		{
			Wait(m_peer.fd, POLLRDNORM, deadline);
			const auto n = ::recv(m_peer.fd, dst, static_cast<int32>(size), 0);
			if (n <= 0)
			{
				throw std::runtime_error("Cannot receive WebSocket test data");
			}
			return static_cast<size_t>(n);
		}

		static std::string AcceptKey(const std::string_view key)
		{
			std::string challenge{ key };
			challenge += "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
			uint8 digest[20];
			# if SIV3D_PLATFORM(WINDOWS)
				if (::BCryptHash(BCRYPT_SHA1_ALG_HANDLE, nullptr, 0, reinterpret_cast<PUCHAR>(challenge.data()),
					static_cast<ULONG>(challenge.size()), digest, sizeof(digest)) < 0)
				{
					throw std::runtime_error("Cannot create WebSocket server response");
				}
			# else
				::CC_SHA1(challenge.data(), static_cast<CC_LONG>(challenge.size()), digest);
			# endif
			return Base64Value::EncodeFromMemory(digest, sizeof(digest)).getBase64();
		}
	};
}
