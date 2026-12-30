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
# include <memory>
# include <variant>
# include <Siv3D/WebSocket.hpp>

namespace s3d::detail
{
	struct WebSocketEndpoint
	{
		URL url;
		String host; // IPv6 は角括弧なし
		String target; // パスとクエリ
		uint16 port;
		bool secure;
	};

	using WebSocketPayload = std::variant<std::string, Blob>;

	struct WebSocketWake
	{
		virtual ~WebSocketWake() = default;
		virtual void wake() noexcept = 0;
	};

	// 通信スレッド上からのみ呼び出す。false が返ったら以降の受信を止める。
	struct WebSocketSink
	{
		virtual ~WebSocketSink() = default;
		virtual bool opened(String protocol) = 0;
		virtual bool received(WebSocketPayload&& message) = 0;
		virtual void sent() = 0;
		virtual void peerClosing(Optional<uint16> code, String reason) = 0;
		virtual void closed() = 0;
		virtual void failed(WebSocketErrorCode error, Optional<HTTPStatusCode> status = none) = 0;
	};

	// 接続ごとに作成。デストラクタは未完了の操作を中止する。OS の通知から直接 sink に触れない。
	struct WebSocketTransport
	{
		virtual ~WebSocketTransport() = default;
		virtual void start(const WebSocketEndpoint& endpoint, const WebSocketOptions& options) = 0;
		virtual void update() = 0;
		virtual void send(std::shared_ptr<const WebSocketPayload> message) = 0;
		virtual void close() = 0;
	};

	std::unique_ptr<WebSocketTransport> CreateWebSocketTransport(WebSocketSink& sink, std::weak_ptr<WebSocketWake> wake);
}
