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

# include <Siv3D/WebSocket/WebSocketTransport.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Windows/Windows.hpp>
# include <winhttp.h>
# include <array>
# include <cassert>
# include <mutex>
# include <type_traits>
# include <utility>

namespace s3d::detail
{
	namespace
	{
		using Code = WebSocketErrorCode;
		using Handle = std::unique_ptr<void, decltype(&::WinHttpCloseHandle)>;

		struct Completion
		{
			DWORD status;
			DWORD error = NO_ERROR;
			WINHTTP_WEB_SOCKET_STATUS read{};
		};

		// 同時に発行する操作は、接続時は 1 件、開通後は受信と送信（または Shutdown）各 1 件。
		struct Completions
		{
			std::array<Completion, 2> items{};
			size_t count = 0;
		};

		struct AsyncIO
		{
			std::weak_ptr<WebSocketWake> wake;
			std::mutex mutex;
			Completions ready;

			// 中止時はハンドルを閉じたあとも WinHTTP がバッファを参照し得る。
			std::shared_ptr<const WebSocketPayload> sending;
			std::array<char, 16 * 1024> buffer;
			DWORD unusedBytes = 0;
			WINHTTP_WEB_SOCKET_BUFFER_TYPE unusedType{};
		};

		using Context = std::shared_ptr<AsyncIO>;

		void CALLBACK OnStatus(HINTERNET, DWORD_PTR context, DWORD status, void* info, DWORD) noexcept
		{
			if (not context)
			{
				return;
			}

			// 要求と WebSocket の各ハンドルがそれぞれ 1 参照を保持する。最後の通知でのみ解放。
			auto* owner = reinterpret_cast<Context*>(context);
			if (status == WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING)
			{
				delete owner;
				return;
			}

			const auto io = *owner;
			Completion event{ status };
			switch (status)
			{
			case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
				event.read = *static_cast<const WINHTTP_WEB_SOCKET_STATUS*>(info);
				break;
			case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
				// WINHTTP_WEB_SOCKET_ASYNC_RESULT も先頭に WINHTTP_ASYNC_RESULT を持つ。
				event.error = static_cast<const WINHTTP_ASYNC_RESULT*>(info)->dwError;
				break;
			case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
			case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
			case WINHTTP_CALLBACK_STATUS_WRITE_COMPLETE:
			case WINHTTP_CALLBACK_STATUS_SHUTDOWN_COMPLETE:
			case WINHTTP_CALLBACK_STATUS_CLOSE_COMPLETE:
				break;
			default:
				return;
			}

			{
				const std::lock_guard lock{ io->mutex };
				assert(io->ready.count < io->ready.items.size());
				io->ready.items[io->ready.count++] = event;
			}
			if (const auto wake = io->wake.lock())
			{
				wake->wake();
			}
		}

		[[nodiscard]]
		bool SetOption(HINTERNET handle, const DWORD option, DWORD value)
		{
			return (::WinHttpSetOption(handle, option, &value, sizeof(value)) != FALSE);
		}

		[[nodiscard]]
		bool SetTLS(HINTERNET session)
		{
			// Windows 10 の TLS 1.3 非対応環境でも、下限を 1.2 に保つ。
			return SetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS, (WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3))
				|| ((::GetLastError() == ERROR_INVALID_PARAMETER)
					&& SetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS, WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2));
		}

		[[nodiscard]]
		std::wstring MakeHeaders(const WebSocketOptions& options)
		{
			std::wstring result;
			for (const auto& [name, value] : options.headers)
			{
				result.append(name.toWstr()).append(L": ").append(value.toWstr()).append(L"\r\n");
			}
			if (not options.protocols.empty())
			{
				result.append(L"Sec-WebSocket-Protocol: ");
				for (size_t i = 0; i < options.protocols.size(); ++i)
				{
					if (i)
					{
						result.append(L", ");
					}
					result.append(options.protocols[i].toWstr());
				}
				result.append(L"\r\n");
			}
			return result;
		}

		[[nodiscard]]
		bool QueryProtocol(HINTERNET request, String& protocol)
		{
			DWORD bytes = 0;
			const auto query = [&](DWORD index, void* buffer)
			{
				return ::WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, L"Sec-WebSocket-Protocol", buffer, &bytes, &index);
			};
			if (query(0, nullptr))
			{
				return false;
			}
			const DWORD error = ::GetLastError();
			if (error == ERROR_WINHTTP_HEADER_NOT_FOUND)
			{
				return true;
			}
			if (error != ERROR_INSUFFICIENT_BUFFER)
			{
				return false;
			}
			std::wstring value((bytes / sizeof(wchar_t)), L'\0');
			if ((not query(0, value.data())) || (bytes == 0))
			{
				return false;
			}
			protocol = Unicode::FromWstring(std::wstring_view{ value.data(), (bytes / sizeof(wchar_t)) });
			bytes = 0;
			return ((not query(1, nullptr)) && (::GetLastError() == ERROR_WINHTTP_HEADER_NOT_FOUND));
		}

		class WinHTTPTransport final : public WebSocketTransport
		{
		public:

			WinHTTPTransport(WebSocketSink& sink, std::weak_ptr<WebSocketWake> wake)
				: m_sink{ sink }
			{
				m_io->wake = std::move(wake);
			}

			void start(const WebSocketEndpoint& endpoint, const WebSocketOptions& options) override
			{
				m_limit = options.maxMessageBytes;
				m_session.reset(::WinHttpOpen(nullptr, WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME,
					WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC));
				constexpr DWORD Notifications = (WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS | WINHTTP_CALLBACK_FLAG_HANDLES
					| WINHTTP_CALLBACK_STATUS_SHUTDOWN_COMPLETE | WINHTTP_CALLBACK_STATUS_CLOSE_COMPLETE);
				// 接続と終了の期限は共通側で監視し、通常の受信待ちに HTTP の期限を適用しない。
				if ((not m_session) || (not ::WinHttpSetTimeouts(m_session.get(), 0, 0, 0, 0))
					|| (endpoint.secure && (not SetTLS(m_session.get())))
					|| (::WinHttpSetStatusCallback(m_session.get(), OnStatus, Notifications, 0) == WINHTTP_INVALID_STATUS_CALLBACK))
				{
					return fail(Code::InitializationFailed);
				}

				m_connection.reset(::WinHttpConnect(m_session.get(), endpoint.host.toWstr().c_str(), endpoint.port, 0));
				if (not m_connection)
				{
					return fail(Code::ConnectionFailed);
				}
				const DWORD flags = (WINHTTP_FLAG_ESCAPE_DISABLE | (endpoint.secure ? WINHTTP_FLAG_SECURE : 0));
				m_request.reset(::WinHttpOpenRequest(m_connection.get(), L"GET", endpoint.target.toWstr().c_str(),
					L"HTTP/1.1", WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
				const auto request = m_request.get();
				constexpr DWORD Disabled = (WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION | WINHTTP_DISABLE_REDIRECTS);
				if ((not request) || (not SetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, Disabled))
					|| (endpoint.secure && (not SetOption(request, WINHTTP_OPTION_ENABLE_FEATURE, WINHTTP_ENABLE_SSL_REVOCATION)))
					|| (not ::WinHttpSetOption(request, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0)))
				{
					return fail(Code::InitializationFailed);
				}

				const auto headers = MakeHeaders(options);
				if ((not headers.empty()) && (not ::WinHttpAddRequestHeaders(request, headers.c_str(),
					static_cast<DWORD>(headers.size()), WINHTTP_ADDREQ_FLAG_ADD)))
				{
					return fail(Code::InvalidOptions);
				}

				// SendRequest の即時失敗時にも、登録済みの参照を HANDLE_CLOSING で回収する。
				auto owner = std::make_unique<Context>(m_io);
				auto context = reinterpret_cast<DWORD_PTR>(owner.get());
				if (not ::WinHttpSetOption(request, WINHTTP_OPTION_CONTEXT_VALUE, &context, sizeof(context)))
				{
					return fail(Code::InitializationFailed);
				}
				(void)owner.release();
				if (not ::WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, context))
				{
					failOperation(::GetLastError());
				}
			}

			void update() override
			{
				Completions batch;
				{
					const std::lock_guard lock{ m_io->mutex };
					batch = std::exchange(m_io->ready, {});
				}
				for (size_t i = 0; (i < batch.count) && (not m_stopped); ++i)
				{
					dispatch(batch.items[i]);
				}
			}

			void send(std::shared_ptr<const WebSocketPayload> message) override
			{
				m_io->sending = std::move(message);
				std::visit([this]<class Data>(const Data& data)
				{
					constexpr auto type = (std::is_same_v<Data, std::string>
						? WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE : WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE);
					// WinHTTP は長さ 0 で非 NULL のバッファを渡すと ERROR_INVALID_PARAMETER を返す。
					const void* bytes = (data.empty() ? nullptr : data.data());
					check(::WinHttpWebSocketSend(m_socket.get(), type, const_cast<void*>(bytes), static_cast<DWORD>(data.size())));
				}, *m_io->sending);
			}

			void close() override
			{
				m_localClose = true;
				check(::WinHttpWebSocketShutdown(m_socket.get(), WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, nullptr, 0));
			}

		private:

			WebSocketSink& m_sink;
			const Context m_io = std::make_shared<AsyncIO>();
			Handle m_session{ nullptr, ::WinHttpCloseHandle };
			Handle m_connection{ nullptr, ::WinHttpCloseHandle };
			Handle m_request{ nullptr, ::WinHttpCloseHandle };
			Handle m_socket{ nullptr, ::WinHttpCloseHandle };
			size_t m_limit = 0;
			Optional<WebSocketPayload> m_message;
			bool m_stopped = false;
			bool m_localClose = false;
			bool m_shutdownComplete = false;
			bool m_peerClose = false;

			void fail(const Code error, const Optional<HTTPStatusCode> status = none)
			{
				m_stopped = true;
				m_sink.failed(error, status);
			}

			void failOperation(const DWORD error)
			{
				switch (error)
				{
				case ERROR_WINHTTP_TIMEOUT:
					return fail(Code::Timeout);
				case ERROR_WINHTTP_SECURE_FAILURE:
				case ERROR_WINHTTP_SECURE_CHANNEL_ERROR:
				case ERROR_WINHTTP_CLIENT_AUTH_CERT_NEEDED:
					return fail(Code::TLSFailed);
				case ERROR_WINHTTP_INVALID_SERVER_RESPONSE:
					return fail(m_socket ? Code::ProtocolError : Code::HandshakeFailed);
				default:
					return fail(m_socket ? Code::ConnectionLost : Code::ConnectionFailed);
				}
			}

			void check(const DWORD error)
			{
				if ((error != NO_ERROR) && (error != ERROR_IO_PENDING))
				{
					failOperation(error);
				}
			}

			void dispatch(const Completion& event)
			{
				switch (event.status)
				{
				case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
					return failOperation(event.error);
				case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
					if (not ::WinHttpReceiveResponse(m_request.get(), nullptr))
					{
						failOperation(::GetLastError());
					}
					break;
				case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
					upgrade();
					break;
				case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
					receive(event.read);
					break;
				case WINHTTP_CALLBACK_STATUS_WRITE_COMPLETE:
					m_io->sending.reset();
					m_sink.sent();
					if (m_peerClose)
					{
						answerClose();
					}
					break;
				case WINHTTP_CALLBACK_STATUS_SHUTDOWN_COMPLETE:
					m_shutdownComplete = true;
					if (not m_peerClose)
					{
						break;
					}
					[[fallthrough]];
				case WINHTTP_CALLBACK_STATUS_CLOSE_COMPLETE:
					m_stopped = true;
					m_sink.closed();
					break;
				}
			}

			void upgrade()
			{
				DWORD status = 0, bytes = sizeof(status);
				if (not ::WinHttpQueryHeaders(m_request.get(), (WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER),
					WINHTTP_HEADER_NAME_BY_INDEX, &status, &bytes, WINHTTP_NO_HEADER_INDEX))
				{
					return fail(Code::HandshakeFailed);
				}
				if (status != 101)
				{
					return fail(Code::HandshakeFailed, static_cast<HTTPStatusCode>(status));
				}
				String protocol;
				if (not QueryProtocol(m_request.get(), protocol))
				{
					return fail(Code::HandshakeFailed);
				}

				auto owner = std::make_unique<Context>(m_io);
				m_socket.reset(::WinHttpWebSocketCompleteUpgrade(m_request.get(), reinterpret_cast<DWORD_PTR>(owner.get())));
				if (not m_socket)
				{
					return fail(Code::HandshakeFailed);
				}
				(void)owner.release();
				m_request.reset();
				if (not m_sink.opened(std::move(protocol)))
				{
					m_stopped = true;
					return;
				}
				read();
			}

			void read()
			{
				check(::WinHttpWebSocketReceive(m_socket.get(), m_io->buffer.data(), static_cast<DWORD>(m_io->buffer.size()),
					&m_io->unusedBytes, &m_io->unusedType));
			}

			void receive(const WINHTTP_WEB_SOCKET_STATUS& event)
			{
				switch (event.eBufferType)
				{
				case WINHTTP_WEB_SOCKET_UTF8_FRAGMENT_BUFFER_TYPE:
				case WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE:
					return append<std::string>(event.dwBytesTransferred, (event.eBufferType == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE));
				case WINHTTP_WEB_SOCKET_BINARY_FRAGMENT_BUFFER_TYPE:
				case WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE:
					return append<Blob>(event.dwBytesTransferred, (event.eBufferType == WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE));
				case WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE:
					return peerClose();
				}
				fail(Code::ProtocolError);
			}

			template <class Data>
			void append(const size_t bytes, const bool last)
			{
				if (not m_message)
				{
					m_message.emplace(std::in_place_type<Data>);
				}
				auto* data = std::get_if<Data>(&*m_message);
				if (not data)
				{
					return fail(Code::ProtocolError);
				}
				if ((m_limit - data->size()) < bytes)
				{
					return fail(Code::MessageTooLarge);
				}
				data->append(m_io->buffer.data(), bytes);
				if (last)
				{
					if (not m_sink.received(std::move(*m_message)))
					{
						m_stopped = true;
						return;
					}
					m_message.reset();
				}
				read();
			}

			void peerClose()
			{
				m_peerClose = true;
				if (m_localClose)
				{
					// Shutdown 完了と相手の Close 受信はどちらが先でもよい。
					if (m_shutdownComplete)
					{
						m_stopped = true;
						m_sink.closed();
					}
					return;
				}

				USHORT code = 0;
				char buffer[WINHTTP_WEB_SOCKET_MAX_CLOSE_REASON_LENGTH];
				DWORD bytes = 0;
				if (::WinHttpWebSocketQueryCloseStatus(m_socket.get(), &code, buffer, sizeof(buffer), &bytes) != NO_ERROR)
				{
					return fail(Code::ConnectionLost);
				}
				const std::string_view reason{ buffer, bytes };
				if ((not Unicode::ValidateUTF8(reason)) || (code == WINHTTP_WEB_SOCKET_ABORTED_CLOSE_STATUS)
					|| (code == WINHTTP_WEB_SOCKET_SECURE_HANDSHAKE_ERROR_CLOSE_STATUS))
				{
					return fail(Code::ProtocolError);
				}
				Optional<uint16> status;
				if (code != WINHTTP_WEB_SOCKET_EMPTY_CLOSE_STATUS)
				{
					status = code;
				}
				m_sink.peerClosing(status, Unicode::FromUTF8(reason));
				if (not m_io->sending)
				{
					answerClose();
				}
			}

			void answerClose()
			{
				check(::WinHttpWebSocketClose(m_socket.get(), WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, nullptr, 0));
			}
		};
	}

	std::unique_ptr<WebSocketTransport> CreateWebSocketTransport(WebSocketSink& sink, std::weak_ptr<WebSocketWake> wake)
	{
		return std::make_unique<WinHTTPTransport>(sink, std::move(wake));
	}
}
