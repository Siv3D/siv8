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
# include <set>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/HTTP/HTTPURL.hpp>
# include <Siv3D/JSON/JSONValidation.hpp>
# include "IWebSocket.hpp"
# include "WebSocketState.hpp"

namespace s3d
{
	namespace
	{
		using Code = WebSocketErrorCode;
		using Status = WebSocketStatus;
		constexpr size_t RequestLimit = (64 * 1024);

		[[nodiscard]]
		bool IsPrintable(const char32 ch) noexcept
		{
			return ((0x20 <= ch) && (ch <= 0x7E));
		}

		[[nodiscard]]
		bool ValidOptions(const WebSocketOptions& options)
		{
			constexpr Duration MaxTimeout{ Milliseconds{ 2'147'483'647 } };
			if (not ((Duration::zero() < options.connectTimeout) && (options.connectTimeout <= MaxTimeout)
				&& (Duration::zero() < options.closeTimeout) && (options.closeTimeout <= MaxTimeout)
				&& (0 < options.maxMessageBytes) && (options.maxMessageBytes <= options.maxQueuedBytes)
				&& (options.maxQueuedBytes <= (128 * 1024 * 1024))
				&& (0 < options.maxQueuedMessages) && (options.maxQueuedMessages <= 65'536)))
			{
				return false;
			}

			size_t remaining = RequestLimit;
			std::set<std::string> names;
			for (const auto& [name, value] : options.headers)
			{
				const size_t length = (name.size() + value.size() + 4);
				if ((remaining < length) || (not std::ranges::all_of(value, IsPrintable)))
				{
					return false;
				}
				remaining -= length;
				auto key = name.toUTF8();
				if (not detail::IsHTTPToken(key))
				{
					return false;
				}
				for (auto& ch : key)
				{
					if (('A' <= ch) && (ch <= 'Z'))
					{
						ch += ('a' - 'A');
					}
				}
				if ((key == "host") || (key == "connection") || (key == "upgrade") || (key == "cookie")
					|| (key == "authorization") || (key == "www-authenticate") || (key == "content-length") || (key == "transfer-encoding")
					|| (key == "expect") || (key == "keep-alive") || (key == "te") || (key == "trailer")
					|| key.starts_with("sec-websocket-") || key.starts_with("proxy-") || (not names.insert(key).second))
				{
					return false;
				}
			}
			names.clear();
			for (const auto& protocol : options.protocols)
			{
				if (remaining < (protocol.size() + 2))
				{
					return false;
				}
				remaining -= (protocol.size() + 2);
				const auto token = protocol.toUTF8();
				if ((not detail::IsHTTPToken(token)) || (not names.insert(token).second))
				{
					return false;
				}
			}
			return true;
		}

		[[nodiscard]]
		Optional<detail::WebSocketEndpoint> ParseEndpoint(const URLView url, const bool allowWS)
		{
			if ((RequestLimit < url.size()) || (not std::ranges::all_of(url, IsPrintable)))
			{
				return none;
			}

			const bool secure = (url.substr(0, 6).case_insensitive_compare(U"wss://") == 0);
			const auto input = Unicode::ToUTF8(url);
			if (((not secure) && ((not allowWS) || (url.substr(0, 5).case_insensitive_compare(U"ws://") != 0)))
				|| (input.find_first_of(" #\\\"<>^`{|}") != std::string::npos))
			{
				return none;
			}

			std::string_view rest{ input };
			rest.remove_prefix(secure ? 6 : 5);
			const auto authority = rest.substr(0, rest.find_first_of("/?"));
			auto parsed = detail::ParseHTTPAuthority(authority, secure);
			if (not parsed)
			{
				return none;
			}
			rest.remove_prefix(authority.size());
			for (size_t i = rest.find('%'); i != std::string_view::npos; i = rest.find('%', (i + 3)))
			{
				constexpr std::string_view Hex = "0123456789ABCDEFabcdef";
				if (((i + 2) >= rest.size()) || (Hex.find(rest[i + 1]) == std::string_view::npos)
					|| (Hex.find(rest[i + 2]) == std::string_view::npos))
				{
					return none;
				}
			}

			// パス・クエリはデコードも二重エスケープもしない。
			std::string target = (rest.starts_with('/') ? "" : "/");
			target.append(rest);
			std::string normalized = (secure ? "wss://" : "ws://");
			normalized += parsed->host;
			if (parsed->port != (secure ? 443 : 80))
			{
				normalized += (":" + std::to_string(parsed->port));
			}
			normalized += target;
			std::string_view host = parsed->host;
			if (host.starts_with('[') && host.ends_with(']'))
			{
				host = host.substr(1, (host.size() - 2));
			}
			return detail::WebSocketEndpoint{ Unicode::FromUTF8(normalized), Unicode::FromUTF8(host),
				Unicode::FromUTF8(target), parsed->port, secure };
		}

		[[nodiscard]]
		size_t PayloadSize(const detail::WebSocketPayload& message) noexcept
		{
			return std::visit([](const auto& data) { return data.size(); }, message);
		}
	}

	namespace detail
	{
		Optional<WebSocketEvent> WebSocketState::poll()
		{
			const std::lock_guard lock{ mutex };
			if (opening)
			{
				return WebSocketEvent{ std::move(*std::exchange(opening, none)) };
			}
			if (not incoming.empty())
			{
				auto& message = incoming.front();
				receiveBytes -= PayloadSize(message);
				auto event = std::visit([](auto&& data) { return WebSocketEvent{ std::move(data) }; }, message);
				incoming.pop_front();
				return event;
			}
			if (terminal)
			{
				return WebSocketEvent{ std::move(*std::exchange(terminal, none)) };
			}
			return none;
		}

		Result<void, Code> WebSocketState::enqueue(WebSocketPayload&& message)
		{
			const size_t bytes = PayloadSize(message);
			{
				const std::lock_guard lock{ mutex };
				if (status != Status::Open)
				{
					return Err{ Code::NotOpen };
				}
				if (options.maxMessageBytes < bytes)
				{
					return Err{ Code::MessageTooLarge };
				}
				if ((options.maxQueuedMessages <= outgoing.size()) || ((options.maxQueuedBytes - sendBytes) < bytes))
				{
					return Err{ Code::SendQueueFull };
				}

				outgoing.push_back(std::make_shared<const WebSocketPayload>(std::move(message)));
				sendBytes += bytes;
			}
			wake();
			return {};
		}

		void WebSocketState::wake() const noexcept
		{
			if (const auto target = worker.lock())
			{
				target->wake();
			}
		}

		void WebSocketState::requestClose(const bool cancel) noexcept
		{
			{
				const std::lock_guard lock{ mutex };
				if ((status == Status::Closed) || ((status == Status::Closing) && (not cancel)))
				{
					return;
				}
				if (cancel || (status == Status::Connecting))
				{
					finish({ .origin = WebSocketCloseOrigin::Canceled });
				}
				else
				{
					status = Status::Closing;
					deadline = (Clock::now() + std::chrono::ceil<Milliseconds>(options.closeTimeout));
				}
			}
			wake();
		}

		void WebSocketState::finish(WebSocketClosed&& end) noexcept
		{
			if (status == Status::Closed)
			{
				return;
			}
			status = Status::Closed;
			sendBytes = 0;
			terminal = std::move(end);
		}

		bool WebSocketState::opened(String protocol)
		{
			const std::lock_guard lock{ mutex };
			if (status != Status::Connecting)
			{
				return false;
			}
			if (deadline <= Clock::now())
			{
				finish({ .origin = WebSocketCloseOrigin::Error, .error = Code::Timeout });
				return false;
			}
			if (options.protocols.isEmpty() ? (not protocol.isEmpty()) : (not options.protocols.contains(protocol)))
			{
				finish({ .origin = WebSocketCloseOrigin::Error, .error = Code::HandshakeFailed });
				return false;
			}
			opening.emplace();
			if (not protocol.isEmpty())
			{
				opening->protocol = std::move(protocol);
			}
			status = Status::Open;
			deadline = TimePoint::max();
			return true;
		}

		bool WebSocketState::received(WebSocketPayload&& message)
		{
			const auto bytes = PayloadSize(message);
			if (options.maxMessageBytes < bytes)
			{
				failed(Code::MessageTooLarge);
				return false;
			}
			if (const auto* text = std::get_if<std::string>(&message); text && (not Unicode::ValidateUTF8(*text)))
			{
				failed(Code::ProtocolError);
				return false;
			}

			const std::lock_guard lock{ mutex };
			if ((status != Status::Open) && (status != Status::Closing))
			{
				return false;
			}
			if ((options.maxQueuedMessages <= incoming.size()) || ((options.maxQueuedBytes - receiveBytes) < bytes))
			{
				finish({ .origin = WebSocketCloseOrigin::Error, .error = Code::ReceiveQueueFull });
				return false;
			}
			incoming.push_back(std::move(message));
			receiveBytes += bytes;
			return true;
		}

		void WebSocketState::sent()
		{
			const std::lock_guard lock{ mutex };
			if ((status != Status::Closed) && sending)
			{
				sendBytes -= PayloadSize(*outgoing.front());
				outgoing.pop_front();
				sending = false;
			}
		}

		void WebSocketState::peerClosing(const Optional<uint16> code, String reason)
		{
			const std::lock_guard lock{ mutex };
			if (status == Status::Open)
			{
				status = Status::Closing;
				deadline = (Clock::now() + std::chrono::ceil<Milliseconds>(options.closeTimeout));
			}
			peer = WebSocketClosed{ .origin = WebSocketCloseOrigin::Peer, .code = code, .reason = std::move(reason) };
		}

		void WebSocketState::closed()
		{
			const std::lock_guard lock{ mutex };
			finish(peer ? std::move(*peer) : WebSocketClosed{});
		}

		void WebSocketState::failed(const Code error, const Optional<HTTPStatusCode> http)
		{
			const std::lock_guard lock{ mutex };
			finish({ .origin = WebSocketCloseOrigin::Error, .error = error, .httpStatus = http });
		}
	}

	void Formatter(FormatData& formatData, const WebSocketErrorCode value)
	{
		switch (value)
		{
		case Code::InvalidURL: formatData.string.append(U"InvalidURL"); break;
		case Code::InvalidOptions: formatData.string.append(U"InvalidOptions"); break;
		case Code::InitializationFailed: formatData.string.append(U"InitializationFailed"); break;
		case Code::ConnectionLimit: formatData.string.append(U"ConnectionLimit"); break;
		case Code::ConnectionFailed: formatData.string.append(U"ConnectionFailed"); break;
		case Code::TLSFailed: formatData.string.append(U"TLSFailed"); break;
		case Code::HandshakeFailed: formatData.string.append(U"HandshakeFailed"); break;
		case Code::Timeout: formatData.string.append(U"Timeout"); break;
		case Code::ProtocolError: formatData.string.append(U"ProtocolError"); break;
		case Code::ConnectionLost: formatData.string.append(U"ConnectionLost"); break;
		case Code::MessageTooLarge: formatData.string.append(U"MessageTooLarge"); break;
		case Code::ReceiveQueueFull: formatData.string.append(U"ReceiveQueueFull"); break;
		case Code::NotOpen: formatData.string.append(U"NotOpen"); break;
		case Code::InvalidText: formatData.string.append(U"InvalidText"); break;
		case Code::InvalidJSON: formatData.string.append(U"InvalidJSON"); break;
		case Code::SendQueueFull: formatData.string.append(U"SendQueueFull"); break;
		}
	}

	Optional<String> WebSocketEvent::text() const
	{
		if (const auto view = textUTF8())
		{
			return Unicode::FromUTF8(*view);
		}
		return none;
	}

	WebSocket& WebSocket::operator =(WebSocket&& other) noexcept
	{
		if (this != &other)
		{
			cancel();
			m_state = std::move(other.m_state);
		}
		return *this;
	}

	WebSocket::~WebSocket()
	{
		cancel();
	}

	WebSocket WebSocket::ConnectAsync(const URLView url, WebSocketOptions options)
	{
		WebSocket socket;
		auto& state = socket.m_state;
		state = std::make_shared<detail::WebSocketState>(std::move(options));
		if (not ValidOptions(state->options))
		{
			state->failed(Code::InvalidOptions);
		}
		else if (auto endpoint = ParseEndpoint(url, state->options.allowWS))
		{
			if (auto* service = (Siv3DEngine::isNull() ? nullptr : SIV3D_ENGINE(WebSocket)))
			{
				state->deadline = (detail::WebSocketState::Clock::now() + std::chrono::ceil<Milliseconds>(state->options.connectTimeout));
				service->submit(state, std::move(*endpoint));
			}
			else
			{
				state->failed(Code::InitializationFailed);
			}
		}
		else
		{
			state->failed(Code::InvalidURL);
		}
		return socket;
	}

	WebSocketStatus WebSocket::status() const noexcept
	{
		if (not m_state)
		{
			return Status::Invalid;
		}
		const std::lock_guard lock{ m_state->mutex };
		return m_state->status;
	}

	Optional<WebSocketEvent> WebSocket::pollEvent()
	{
		return (m_state ? m_state->poll() : none);
	}

	Result<void, WebSocketErrorCode> WebSocket::sendText(const StringView text)
	{
		if (not isOpen())
		{
			return Err{ Code::NotOpen };
		}
		if (m_state->options.maxMessageBytes < text.size())
		{
			return Err{ Code::MessageTooLarge };
		}
		if (not Unicode::ValidateUTF32(text))
		{
			return Err{ Code::InvalidText };
		}
		return m_state->enqueue(Unicode::ToUTF8(text));
	}

	Result<void, WebSocketErrorCode> WebSocket::sendBinary(const std::span<const Byte> bytes)
	{
		if (not isOpen())
		{
			return Err{ Code::NotOpen };
		}
		if (m_state->options.maxMessageBytes < bytes.size())
		{
			return Err{ Code::MessageTooLarge };
		}
		return m_state->enqueue(Blob{ bytes });
	}

	Result<void, WebSocketErrorCode> WebSocket::sendJSON(const JSON& value)
	{
		if (not isOpen())
		{
			return Err{ Code::NotOpen };
		}
		if (auto bytes = detail::SerializeJSON(value))
		{
			return m_state->enqueue(std::move(*bytes));
		}
		return Err{ Code::InvalidJSON };
	}

	size_t WebSocket::pendingSendBytes() const noexcept
	{
		if (not m_state)
		{
			return 0;
		}
		const std::lock_guard lock{ m_state->mutex };
		return m_state->sendBytes;
	}

	void WebSocket::close() noexcept
	{
		if (m_state)
		{
			m_state->requestClose(false);
		}
	}

	void WebSocket::cancel() noexcept
	{
		if (m_state)
		{
			m_state->requestClose(true);
		}
	}
}
