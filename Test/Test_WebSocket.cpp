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

# include "Siv3DTest.hpp"
# include "WebSocketServer.hpp"
# include <Siv3D/WebSocket/WebSocketState.hpp>

namespace
{
	using Test::WebSocketServer;
	using Code = WebSocketErrorCode;
	using Origin = WebSocketCloseOrigin;
	using Status = WebSocketStatus;
	using namespace std::chrono_literals;

	const WebSocketOptions Local{ .allowWS = true };

	template <class T>
	concept BorrowsTemporary = requires(T&& t) { std::move(t).opened(); }
		|| requires(T&& t) { std::move(t).textUTF8(); }
		|| requires(T&& t) { std::move(t).binary(); }
		|| requires(T&& t) { std::move(t).closed(); };

	static_assert(not BorrowsTemporary<WebSocketEvent>);
	static_assert(not std::is_copy_constructible_v<WebSocket>);
	static_assert(not std::is_copy_assignable_v<WebSocket>);
	static_assert(std::is_nothrow_move_constructible_v<WebSocket>);
	static_assert(std::is_nothrow_move_assignable_v<WebSocket>);

	bool WaitUntil(auto predicate)
	{
		const auto deadline = (std::chrono::steady_clock::now() + 5s);
		while (not predicate())
		{
			if (deadline <= std::chrono::steady_clock::now())
			{
				return false;
			}
			std::this_thread::sleep_for(1ms);
		}
		return true;
	}

	WebSocketEvent Next(WebSocket& ws)
	{
		Optional<WebSocketEvent> event;
		REQUIRE(WaitUntil([&] { return (event = ws.pollEvent()).has_value(); }));
		return std::move(*event);
	}

	void CheckOpened(WebSocket& ws, const Optional<String>& protocol = none)
	{
		const auto event = Next(ws);
		REQUIRE(event.opened());
		CHECK(event.opened()->protocol == protocol);
		CHECK_FALSE(event.textUTF8());
		CHECK_FALSE(event.binary());
		CHECK_FALSE(event.closed());
	}

	WebSocketClosed CheckClosed(WebSocket& ws, const Origin origin)
	{
		const auto event = Next(ws);
		REQUIRE(event.closed());
		const auto& end = *event.closed();
		CHECK(end.origin == origin);
		CHECK(end.error.has_value() == (origin == Origin::Error));
		if (origin != Origin::Peer)
		{
			CHECK_FALSE(end.code);
			CHECK(end.reason.isEmpty());
		}
		CHECK(ws.status() == Status::Closed);
		CHECK_FALSE(ws.isOpen());
		CHECK(ws.pendingSendBytes() == 0);
		ws.cancel();
		ws.close();
		CHECK_FALSE(ws.pollEvent());
		return end;
	}

	void CheckFailure(WebSocket& ws, const Code expected)
	{
		const auto end = CheckClosed(ws, Origin::Error);
		CHECK(end.error == expected);
	}

	void CheckSendError(Result<void, Code> result, const Code expected)
	{
		REQUIRE_FALSE(result);
		CHECK(result.error() == expected);
	}

	std::string Frame(const uint8 opcode, const std::string_view payload = {}, const bool final = true)
	{
		REQUIRE(payload.size() <= 125);
		std::string frame{ static_cast<char>(opcode | (final ? 0x80 : 0)), static_cast<char>(payload.size()) };
		frame.append(payload);
		return frame;
	}
}

TEST_CASE("WebSocket.validation")
{
	WebSocket empty;
	CHECK(empty.status() == Status::Invalid);
	CHECK_FALSE(empty.isOpen());
	CHECK_FALSE(empty.pollEvent());
	CHECK(empty.pendingSendBytes() == 0);
	CheckSendError(empty.sendText(U"x"), Code::NotOpen);
	CheckSendError(empty.sendBinary({}), Code::NotOpen);
	CheckSendError(empty.sendJSON(JSON{}), Code::NotOpen);
	empty.close();
	empty.cancel();
	CHECK(empty.status() == Status::Invalid);

	WebSocketServer server;
	const URL url = server.url();
	const auto reject = [](URLView target, WebSocketOptions options, const Code expected)
	{
		auto ws = WebSocket::ConnectAsync(target, std::move(options));
		CheckFailure(ws, expected);
	};
	reject(url, {}, Code::InvalidURL);
	reject(U"/relative", Local, Code::InvalidURL);
	reject(U"https://127.0.0.1/", Local, Code::InvalidURL);
	reject(U"wss://127.0.0.1:65536/", {}, Code::InvalidURL);
	reject(U"wss://127.0.0.1:0/", {}, Code::InvalidURL);
	reject(U"wss://127.0.0.1:/", {}, Code::InvalidURL);
	reject(U"wss://[::1", {}, Code::InvalidURL);
	reject(url + U"a%b", Local, Code::InvalidURL);
	reject(url + U"%xz", Local, Code::InvalidURL);
	reject(server.url().insert(5, U"user@"), Local, Code::InvalidURL);
	reject(url + U"#fragment", Local, Code::InvalidURL);
	reject(url + StringView{ U"a\0b", 3 }, Local, Code::InvalidURL);

	for (const auto* name : { U"Host", U"Connection", U"Upgrade", U"sEc-WebSocket-Test", U"Authorization", U"Cookie", U"WWW-Authenticate", U"bad name" })
	{
		reject(url, { .headers = { { name, U"value" } }, .allowWS = true }, Code::InvalidOptions);
	}
	reject(url, { .headers = { { U"X-Name", U"a" }, { U"x-name", U"b" } }, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .headers = { { U"X-Name", U"one\r\ntwo" } }, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .protocols = { U"" }, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .protocols = { U"one,two" }, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .protocols = { U"v1", U"v1" }, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .connectTimeout = 0s, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .closeTimeout = -1s, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .maxMessageBytes = 0, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .maxMessageBytes = 5, .maxQueuedBytes = 4, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .maxQueuedMessages = 0, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .maxQueuedMessages = 65'537, .allowWS = true }, Code::InvalidOptions);
	reject(url, { .maxQueuedBytes = (129 * 1024 * 1024), .allowWS = true }, Code::InvalidOptions);
}

TEST_CASE("WebSocket.send_queue")
{
	// Drive completion by hand so that the OS cannot drain the queue between calls.
	s3d::detail::WebSocketState state{ WebSocketOptions{ .maxMessageBytes = 4, .maxQueuedBytes = 4, .maxQueuedMessages = 2 } };
	REQUIRE(state.opened({}));
	REQUIRE(state.enqueue(std::string{ "abcd" }));
	state.sending = true;
	CheckSendError(state.enqueue(Blob{ 1 }), Code::SendQueueFull);
	REQUIRE(state.enqueue(Blob{}));
	CheckSendError(state.enqueue(std::string{}), Code::SendQueueFull);
	CHECK(state.sendBytes == 4);
	state.sent();
	CHECK(state.sendBytes == 0);
	REQUIRE(state.enqueue(Blob{ 4 }));
	state.requestClose(false);
	CheckSendError(state.enqueue(std::string{}), Code::NotOpen);
	state.requestClose(true);
	state.sent();
	state.closed();
	state.failed(Code::ConnectionLost);
	CHECK(state.sendBytes == 0);
	REQUIRE(state.poll());
	const auto last = state.poll();
	REQUIRE(last);
	REQUIRE(last->closed());
	CHECK(last->closed()->origin == Origin::Canceled);
	CHECK_FALSE(state.poll());
}

TEST_CASE("WebSocket.handshake_failure")
{
	for (const bool redirect : { false, true })
	{
		const std::string reply = (redirect ? "302 Found\r\nLocation: /other" : "403 Forbidden");
		Test::HTTPServer server{ "HTTP/1.1 " + reply + "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n" };
		auto ws = WebSocket::ConnectAsync(server.url().replace(U"http:", U"ws:"), Local);
		const auto end = CheckClosed(ws, Origin::Error);
		if (end.httpStatus)
		{
			CHECK(*end.httpStatus == (redirect ? HTTPStatusCode::Found : HTTPStatusCode::Forbidden));
		}
		CHECK(server.requests().size() == 1);
	}

	for (const auto protocol : { "", "other" })
	{
		WebSocketServer server;
		auto ws = WebSocket::ConnectAsync(server.url(), { .protocols = { U"board.v1" }, .allowWS = true });
		server.handshake(protocol);
		CheckClosed(ws, Origin::Error);
	}
}

TEST_CASE("WebSocket.connecting")
{
	// Leave each HTTP response incomplete so that the upgrade cannot race the test.
	const std::string stalled = "HTTP/1.1 101 Switching Protocols\r\n";
	Test::HTTPServer server{ stalled, stalled, stalled, stalled };
	const URL url = server.url().replace(U"http:", U"ws:");
	auto ws = WebSocket::ConnectAsync(url, Local);
	REQUIRE(WaitUntil([&] { return (server.requests().size() == 1); }));
	CHECK(ws.status() == Status::Connecting);
	CheckSendError(ws.sendText(U"x"), Code::NotOpen);
	ws.close();
	CheckClosed(ws, Origin::Canceled);
	REQUIRE(server.waitForDisconnects(1));
	{
		auto discarded = WebSocket::ConnectAsync(url, Local);
		REQUIRE(WaitUntil([&] { return (server.requests().size() == 2); }));
	}
	REQUIRE(server.waitForDisconnects(2));
	ws = WebSocket::ConnectAsync(url, Local);
	REQUIRE(WaitUntil([&] { return (server.requests().size() == 3); }));
	ws = WebSocket::ConnectAsync(url, { .connectTimeout = 250ms, .allowWS = true });
	CheckFailure(ws, Code::Timeout);
	REQUIRE(server.waitForDisconnects(3));
}

TEST_CASE("WebSocket.receive")
{
	WebSocketServer server;
	auto source = WebSocket::ConnectAsync(server.url(U"/room/a%2Fb?x=1%202&y=z"), {
		.headers = { { U"X-Test", U"room" } }, .protocols = { U"board.v1", U"board.v2" }, .allowWS = true });
	auto ws = std::move(source);
	CHECK(source.status() == Status::Invalid);
	CHECK_FALSE(source.pollEvent());
	const auto request = server.handshake("board.v2");
	CHECK(request.target == "/room/a%2Fb?x=1%202&y=z");
	CHECK(request.headers.first("X-Test") == "room");
	REQUIRE(WaitUntil([&] { return ws.isOpen(); }));

	const String text{ U"猫\0x", 3 };
	const std::string utf8 = text.toUTF8();
	const std::string bytes{ "\xFF\0", 2 };
	// Split a UTF-8 sequence, alternate message types, and close immediately after the last message.
	server.write(Frame(1, utf8.substr(0, 1), false) + Frame(0, utf8.substr(1)) + Frame(2, bytes)
		+ Frame(1) + Frame(2) + Frame(1, "last") + Frame(8, "\x0F\xA1" "done"));
	server.finishClose();
	REQUIRE(WaitUntil([&] { return (ws.status() == Status::Closed); }));
	CheckOpened(ws, String{ U"board.v2" });
	const auto first = Next(ws);
	CHECK(first.textUTF8() == utf8);
	CHECK(first.text() == text);
	CHECK_FALSE(first.binary());
	const auto second = Next(ws);
	REQUIRE(second.binary());
	CHECK(*second.binary() == Blob{ bytes.data(), bytes.size() });
	CHECK_FALSE(second.textUTF8());
	CHECK_FALSE(second.text());
	const auto emptyText = Next(ws);
	CHECK(emptyText.textUTF8() == "");
	CHECK(emptyText.text() == String{});
	const auto emptyBinary = Next(ws);
	REQUIRE(emptyBinary.binary());
	CHECK(emptyBinary.binary()->isEmpty());
	const auto last = Next(ws);
	CHECK(last.text() == String{ U"last" });
	const auto end = CheckClosed(ws, Origin::Peer);
	CHECK(end.code == 4001);
	CHECK(end.reason == U"done");
}

TEST_CASE("WebSocket.send_and_close")
{
	WebSocketServer server;
	auto ws = WebSocket::ConnectAsync(server.url(), { .maxMessageBytes = 12, .allowWS = true });
	server.handshake();
	CheckOpened(ws);
	CHECK(ws.status() == Status::Open);
	CHECK_FALSE(ws.pollEvent());

	JSON invalid = JSON::Parse("[0]");
	REQUIRE_FALSE(invalid[0].parse("["));
	CheckSendError(ws.sendJSON(invalid), Code::InvalidJSON);
	CheckSendError(ws.sendText(String{ static_cast<char32>(0xD800) }), Code::InvalidText);
	CheckSendError(ws.sendText(U"猫猫猫猫x"), Code::MessageTooLarge);
	const Blob oversized{ 13 };
	CheckSendError(ws.sendBinary(oversized), Code::MessageTooLarge);
	CHECK(ws.pendingSendBytes() == 0);

	REQUIRE(ws.sendText(U"猫猫猫猫"));
	Blob packet{ "a\0b", 3 };
	REQUIRE(ws.sendBinary(packet));
	packet[0] = Byte{ 0 };
	REQUIRE(ws.sendText(StringView{ U"x\0y", 3 }));
	REQUIRE(ws.sendJSON(JSON::Parse(U"[\"猫\",7]")));
	REQUIRE(ws.sendText(U""));
	REQUIRE(ws.sendBinary({}));
	ws.close();
	ws.close();
	CHECK_FALSE(ws.isOpen());
	CheckSendError(ws.sendText(U"late"), Code::NotOpen);
	CHECK(server.readFrame(1) == Unicode::ToUTF8(U"猫猫猫猫"));
	CHECK(server.readFrame(2) == std::string{ "a\0b", 3 });
	CHECK(server.readFrame(1) == std::string{ "x\0y", 3 });
	CHECK(server.readFrame(1) == Unicode::ToUTF8(U"[\"猫\",7]"));
	CHECK(server.readFrame(1).empty());
	CHECK(server.readFrame(2).empty());
	CHECK(server.readFrame(8) == "\x03\xE8");
	server.write(Frame(8, "\x03\xE8"));
	CheckClosed(ws, Origin::Local);
}

TEST_CASE("WebSocket.receive_limits")
{
	for (const bool fragmented : { false, true })
	{
		CAPTURE(fragmented);
		WebSocketServer server;
		auto ws = WebSocket::ConnectAsync(server.url(), { .maxMessageBytes = 4, .allowWS = true });
		server.handshake();
		CheckOpened(ws);
		for (const size_t size : { 3u, 4u, 5u })
		{
			CAPTURE(size);
			const std::string bytes(size, 'a');
			server.write(fragmented ? Frame(2, "a", false) + Frame(0, bytes.substr(1)) : Frame(2, bytes));
			if (size <= 4)
			{
				const auto message = Next(ws);
				REQUIRE(message.binary());
				CHECK(*message.binary() == Blob{ bytes.data(), size });
			}
			else
			{
				CheckFailure(ws, Code::MessageTooLarge);
			}
		}
	}
}

TEST_CASE("WebSocket.concurrent_connections")
{
	WebSocketServer left, right;
	const WebSocketOptions options{ .maxQueuedBytes = (80 * 1024 * 1024), .allowWS = true };
	auto a = WebSocket::ConnectAsync(left.url(), options);
	auto b = WebSocket::ConnectAsync(right.url(), options);
	right.handshake();
	CheckOpened(b);
	left.handshake();
	CheckOpened(a);

	auto extra = WebSocket::ConnectAsync(right.url(), options);
	CheckFailure(extra, Code::ConnectionLimit);
	a.cancel();
	CheckClosed(a, Origin::Canceled);

	// One complete frame larger than the WinHTTP read buffer, followed by another type.
	const std::string data(32768, 'b');
	right.write(std::string{ "\x82\x7E\x80\0", 4 } + data + Frame(1, "ok"));
	const auto bytes = Next(b);
	REQUIRE(bytes.binary());
	CHECK(*bytes.binary() == Blob{ data.data(), data.size() });
	const auto text = Next(b);
	CHECK(text.textUTF8() == "ok");
	REQUIRE(b.sendText(U"continue"));
	CHECK(right.readFrame(1) == "continue");
	b.cancel();
	CheckClosed(b, Origin::Canceled);
}

TEST_CASE("WebSocket.receive_queue")
{
	for (const bool empty : { false, true })
	{
		CAPTURE(empty);
		WebSocketServer server;
		auto ws = WebSocket::ConnectAsync(server.url(), {
			.maxMessageBytes = 4, .maxQueuedBytes = 4, .maxQueuedMessages = (empty ? 1u : 2u), .allowWS = true });
		server.handshake();
		const std::string first = (empty ? "" : "1234");
		server.write(Frame(1, first) + Frame(2, (empty ? "" : "1")));
		REQUIRE(WaitUntil([&] { return (ws.status() == Status::Closed); }));
		CheckOpened(ws);
		const auto message = Next(ws);
		CHECK(message.textUTF8() == first);
		CheckFailure(ws, Code::ReceiveQueueFull);
	}
}

TEST_CASE("WebSocket.termination")
{
	WebSocket ws;
	SECTION("Peer Close without a code")
	{
		WebSocketServer server;
		ws = WebSocket::ConnectAsync(server.url(), Local);
		server.handshake();
		CheckOpened(ws);
		server.write(Frame(8));
		server.finishClose();
		const auto end = CheckClosed(ws, Origin::Peer);
		CHECK_FALSE(end.code);
		CHECK(end.reason.isEmpty());
	}
	SECTION("Cancellation keeps published events")
	{
		WebSocketServer server;
		ws = WebSocket::ConnectAsync(server.url(), Local);
		server.handshake();
		REQUIRE(WaitUntil([&] { return ws.isOpen(); }));
		ws.cancel();
		ws.cancel();
		CheckOpened(ws);
		CheckClosed(ws, Origin::Canceled);
	}
	SECTION("Disconnected without a Close frame")
	{
		{
			WebSocketServer server;
			ws = WebSocket::ConnectAsync(server.url(), Local);
			server.handshake();
			CheckOpened(ws);
		}
		CheckClosed(ws, Origin::Error);
	}
	SECTION("No reply to local Close")
	{
		WebSocketServer server;
		ws = WebSocket::ConnectAsync(server.url(), { .closeTimeout = 500ms, .allowWS = true });
		server.handshake();
		CheckOpened(ws);
		ws.close();
		CHECK(server.readFrame(8) == "\x03\xE8");
		// The OS may complete the local Close before receiving any reply.
		const auto event = Next(ws);
		REQUIRE(event.closed());
		const auto& end = *event.closed();
		CHECK_FALSE(end.code);
		CHECK(end.reason.isEmpty());
		CHECK(((end.origin == Origin::Local) || ((end.origin == Origin::Error) && (end.error == Code::Timeout))));
		CHECK_FALSE(ws.pollEvent());
	}
}
