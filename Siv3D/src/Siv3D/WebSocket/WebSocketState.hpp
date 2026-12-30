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
# include <chrono>
# include <deque>
# include <mutex>
# include "WebSocketTransport.hpp"

namespace s3d::detail
{
	struct WebSocketState final : WebSocketSink
	{
		using Clock = std::chrono::steady_clock;
		using TimePoint = Clock::time_point;

		explicit WebSocketState(WebSocketOptions&& settings)
			: options{ std::move(settings) } {}

		WebSocketOptions options;
		std::weak_ptr<WebSocketWake> worker;

		mutable std::mutex mutex;
		WebSocketStatus status = WebSocketStatus::Connecting;
		TimePoint deadline = TimePoint::max();

		// 先頭は送信完了までキューに残す。通知 2 件はメッセージの件数・バイト制限の対象外。
		std::deque<std::shared_ptr<const WebSocketPayload>> outgoing;
		size_t sendBytes = 0;
		bool sending = false;
		Optional<WebSocketOpened> opening;
		std::deque<WebSocketPayload> incoming;
		size_t receiveBytes = 0;
		Optional<WebSocketClosed> terminal;
		Optional<WebSocketClosed> peer;

		[[nodiscard]]
		Optional<WebSocketEvent> poll();

		[[nodiscard]]
		Result<void, WebSocketErrorCode> enqueue(WebSocketPayload&& message);

		void requestClose(bool cancel) noexcept;

		bool opened(String protocol) override;
		bool received(WebSocketPayload&& message) override;
		void sent() override;
		void peerClosing(Optional<uint16> code, String reason) override;
		void closed() override;
		void failed(WebSocketErrorCode error, Optional<HTTPStatusCode> http = none) override;

	private:

		void wake() const noexcept;

		// 呼び出し側が mutex を保持していること。
		void finish(WebSocketClosed&& end) noexcept;
	};
}
