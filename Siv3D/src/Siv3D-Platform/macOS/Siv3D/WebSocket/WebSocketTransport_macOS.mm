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
# include <Foundation/Foundation.h>
# include <cerrno>
# include <mutex>
# include <utility>

namespace s3d::detail
{
	// 送受信は各 1 件ずつ。次の操作は通信スレッドが通知を回収してから発行する。
	struct MacWebSocketEvents
	{
		bool opened = false;
		NSString* protocol = nil;
		NSURLSessionWebSocketMessage* message = nil;
		bool sent = false;
		NSInteger redirect = 0;
		Optional<NSURLSessionWebSocketCloseCode> closeCode;
		NSData* reason = nil;
		bool completed = false;
		NSError* error = nil;
	};

	struct MacWebSocketQueue
	{
		explicit MacWebSocketQueue(std::weak_ptr<WebSocketWake> wake)
			: worker{ std::move(wake) } {}

		void post(auto write)
		{
			{
				const std::lock_guard lock{ mutex };
				write(events);
			}
			if (const auto target = worker.lock())
			{
				target->wake();
			}
		}

		MacWebSocketEvents take()
		{
			const std::lock_guard lock{ mutex };
			return std::exchange(events, {});
		}

		std::weak_ptr<WebSocketWake> worker;
		std::mutex mutex;
		MacWebSocketEvents events;
	};
}

@interface Siv3DWebSocketDelegate : NSObject <NSURLSessionWebSocketDelegate>
{
@public
	std::weak_ptr<s3d::detail::MacWebSocketQueue> _queue;
}
@end

@implementation Siv3DWebSocketDelegate

- (void)URLSession:(NSURLSession*)session task:(NSURLSessionTask*)task
	willPerformHTTPRedirection:(NSHTTPURLResponse*)response newRequest:(NSURLRequest*)request
	completionHandler:(void (^)(NSURLRequest*))completionHandler
{
	if (const auto queue = _queue.lock())
	{
		queue->post([&](auto& events) { events.redirect = response.statusCode; });
	}
	completionHandler(nil);
}

- (void)URLSession:(NSURLSession*)session webSocketTask:(NSURLSessionWebSocketTask*)task
	didOpenWithProtocol:(NSString*)protocol
{
	if (const auto queue = _queue.lock())
	{
		queue->post([&](auto& events)
		{
			events.opened = true;
			events.protocol = protocol;
		});
	}
}

- (void)URLSession:(NSURLSession*)session webSocketTask:(NSURLSessionWebSocketTask*)task
	didCloseWithCode:(NSURLSessionWebSocketCloseCode)code reason:(NSData*)reason
{
	if (const auto queue = _queue.lock())
	{
		queue->post([&](auto& events)
		{
			events.closeCode = code;
			events.reason = reason;
		});
	}
}

- (void)URLSession:(NSURLSession*)session task:(NSURLSessionTask*)task didCompleteWithError:(NSError*)error
{
	if (const auto queue = _queue.lock())
	{
		queue->post([&](auto& events)
		{
			events.completed = true;
			events.error = error;
		});
	}
}
@end

namespace s3d::detail
{
	namespace
	{
		using Code = WebSocketErrorCode;

		NSString* ToNSString(const std::string_view utf8)
		{
			return [[NSString alloc] initWithBytes:utf8.data() length:utf8.size() encoding:NSUTF8StringEncoding];
		}

		std::string_view Bytes(NSData* data)
		{
			return data.length ? std::string_view{ static_cast<const char*>(data.bytes), data.length } : std::string_view{};
		}

		Code ErrorCode(NSError* error, const bool opened)
		{
			if ([error.domain isEqualToString:NSPOSIXErrorDomain] && (error.code == EMSGSIZE))
			{
				return Code::MessageTooLarge;
			}
			if ([error.domain isEqualToString:NSURLErrorDomain])
			{
				switch (error.code)
				{
				case NSURLErrorTimedOut:
					return Code::Timeout;
				case NSURLErrorSecureConnectionFailed:
				case NSURLErrorServerCertificateHasBadDate:
				case NSURLErrorServerCertificateUntrusted:
				case NSURLErrorServerCertificateHasUnknownRoot:
				case NSURLErrorServerCertificateNotYetValid:
				case NSURLErrorClientCertificateRejected:
				case NSURLErrorClientCertificateRequired:
					return Code::TLSFailed;
				case NSURLErrorDataLengthExceedsMaximum:
					return Code::MessageTooLarge;
				case NSURLErrorBadServerResponse:
				case NSURLErrorCannotParseResponse:
					return (opened ? Code::ProtocolError : Code::HandshakeFailed);
				}
			}
			return (opened ? Code::ConnectionLost : Code::ConnectionFailed);
		}

		class MacWebSocketTransport final : public WebSocketTransport
		{
		public:

			MacWebSocketTransport(WebSocketSink& sink, std::weak_ptr<WebSocketWake> wake)
				: m_sink{ sink }
				, m_queue{ std::make_shared<MacWebSocketQueue>(std::move(wake)) } {}

			~MacWebSocketTransport() override
			{
				@autoreleasepool
				{
					m_queue.reset();
					[m_session invalidateAndCancel];
					m_task = nil;
					m_session = nil;
				}
			}

			void start(const WebSocketEndpoint& endpoint, const WebSocketOptions& options) override
			{
				@autoreleasepool
				{
					NSURL* url = [NSURL URLWithString:ToNSString(Unicode::ToUTF8(endpoint.url)) encodingInvalidCharacters:NO];
					if (not url)
					{
						m_sink.failed(Code::InvalidURL);
						return;
					}

					NSMutableURLRequest* request = [NSMutableURLRequest requestWithURL:url];
					for (const auto& [name, value] : options.headers)
					{
						[request setValue:ToNSString(Unicode::ToUTF8(value)) forHTTPHeaderField:ToNSString(Unicode::ToUTF8(name))];
					}
					if (not options.protocols.isEmpty())
					{
						NSMutableArray<NSString*>* protocols = [NSMutableArray arrayWithCapacity:options.protocols.size()];
						for (const auto& protocol : options.protocols)
						{
							[protocols addObject:ToNSString(Unicode::ToUTF8(protocol))];
						}
						[request setValue:[protocols componentsJoinedByString:@", "] forHTTPHeaderField:@"Sec-WebSocket-Protocol"];
					}

					NSURLSessionConfiguration* config = [NSURLSessionConfiguration ephemeralSessionConfiguration];
					config.HTTPShouldSetCookies = NO;
					config.HTTPCookieStorage = nil;
					config.URLCredentialStorage = nil;
					config.URLCache = nil;

					Siv3DWebSocketDelegate* delegate = [[Siv3DWebSocketDelegate alloc] init];
					delegate->_queue = m_queue;
					m_session = [NSURLSession sessionWithConfiguration:config delegate:delegate delegateQueue:nil];
					m_task = [m_session webSocketTaskWithRequest:request];
					if (not m_task)
					{
						m_sink.failed(Code::InitializationFailed);
						return;
					}
					m_task.maximumMessageSize = static_cast<NSInteger>(options.maxMessageBytes);
					[m_task resume];
					receive();
				}
			}

			void update() override
			{
				@autoreleasepool
				{
					const auto events = m_queue->take();
					if (events.redirect)
					{
						m_sink.failed(Code::HandshakeFailed, static_cast<HTTPStatusCode>(events.redirect));
						return;
					}
					if (events.opened)
					{
						m_opened = true;
						if (not m_sink.opened(Unicode::FromUTF8(Bytes([events.protocol dataUsingEncoding:NSUTF8StringEncoding]))))
						{
							return;
						}
					}
					if (events.sent)
					{
						m_sink.sent();
					}
					if (events.message && (not deliver(events.message)))
					{
						return;
					}
					if (events.closeCode && (not m_localClose))
					{
						const auto native = *events.closeCode;
						const auto reason = Bytes(events.reason);
						if ((not Unicode::ValidateUTF8(reason)) || (native == NSURLSessionWebSocketCloseCodeAbnormalClosure)
							|| (native == NSURLSessionWebSocketCloseCodeTLSHandshakeFailure))
						{
							m_sink.failed(Code::ProtocolError);
							return;
						}
						Optional<uint16> code;
						if ((native != NSURLSessionWebSocketCloseCodeInvalid) && (native != NSURLSessionWebSocketCloseCodeNoStatusReceived))
						{
							code = static_cast<uint16>(native);
						}
						m_peerClose = true;
						m_sink.peerClosing(code, Unicode::FromUTF8(reason));
					}
					if (events.completed)
					{
						complete(events.error);
					}
					else if (events.message && (not m_peerClose) && (not m_localClose))
					{
						receive();
					}
				}
			}

			void send(std::shared_ptr<const WebSocketPayload> message) override
			{
				@autoreleasepool
				{
					NSURLSessionWebSocketMessage* native = nil;
					if (const auto* text = std::get_if<std::string>(message.get()))
					{
						native = [[NSURLSessionWebSocketMessage alloc] initWithString:ToNSString(*text)];
					}
					else
					{
						const auto& blob = std::get<Blob>(*message);
						// 不変の NSData が送信バッファの所有権を共有する。
						NSData* data = blob.isEmpty() ? [NSData data] :
							[[NSData alloc] initWithBytesNoCopy:const_cast<Byte*>(blob.data()) length:blob.size()
								deallocator:^(void*, NSUInteger) { (void)message; }];
						native = [[NSURLSessionWebSocketMessage alloc] initWithData:data];
					}
					const std::weak_ptr weak{ m_queue };
					[m_task sendMessage:native completionHandler:^(NSError* error)
					{
						if (const auto queue = weak.lock(); queue && (not error))
						{
							queue->post([](auto& events) { events.sent = true; });
						}
					}];
				}
			}

			void close() override
			{
				@autoreleasepool
				{
					m_localClose = true;
					[m_task cancelWithCloseCode:NSURLSessionWebSocketCloseCodeNormalClosure reason:nil];
				}
			}

		private:

			WebSocketSink& m_sink;
			std::shared_ptr<MacWebSocketQueue> m_queue;
			NSURLSession* m_session = nil;
			NSURLSessionWebSocketTask* m_task = nil;
			bool m_opened = false;
			bool m_localClose = false;
			bool m_peerClose = false;

			void receive()
			{
				const std::weak_ptr weak{ m_queue };
				[m_task receiveMessageWithCompletionHandler:^(NSURLSessionWebSocketMessage* message, NSError*)
				{
					// 正常な Close の直前にも受信エラーが来る。失敗はタスクの完了時に判定する。
					if (const auto queue = weak.lock(); queue && message)
					{
						queue->post([&](auto& events) { events.message = message; });
					}
				}];
			}

			bool deliver(NSURLSessionWebSocketMessage* message)
			{
				if (message.type == NSURLSessionWebSocketMessageTypeString)
				{
					NSData* data = [message.string dataUsingEncoding:NSUTF8StringEncoding];
					if (not data)
					{
						m_sink.failed(Code::ProtocolError);
						return false;
					}
					return m_sink.received(std::string{ Bytes(data) });
				}
				NSData* data = message.data;
				return m_sink.received(Blob{ data.bytes, data.length });
			}

			void complete(NSError* error)
			{
				if (not m_opened)
				{
					NSURLResponse* response = m_task.response;
					if ([response isKindOfClass:NSHTTPURLResponse.class])
					{
						const NSInteger status = static_cast<NSHTTPURLResponse*>(response).statusCode;
						if ((200 <= status) && (status <= 599))
						{
							m_sink.failed(Code::HandshakeFailed, static_cast<HTTPStatusCode>(status));
							return;
						}
					}
				}
				if (m_peerClose || (m_localClose && (not error)))
				{
					m_sink.closed();
				}
				else
				{
					m_sink.failed(ErrorCode(error, m_opened));
				}
			}
		};
	}

	std::unique_ptr<WebSocketTransport> CreateWebSocketTransport(WebSocketSink& sink, std::weak_ptr<WebSocketWake> wake)
	{
		return std::make_unique<MacWebSocketTransport>(sink, std::move(wake));
	}
}
