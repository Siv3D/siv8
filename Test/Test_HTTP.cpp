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
# include "HTTPServer.hpp"

namespace
{
	using Test::HTTPServer;
	using namespace std::chrono_literals;

	const HTTPOptions Local{ .timeout = 10s, .allowHTTP = true };

	template <class T>
	concept BorrowsTemporary = requires(T&& t) { std::move(t).bodyReader(); }
		|| requires(T&& t) { std::move(t).headers(); }
		|| requires(T&& t) { std::move(t).first("Location"); }
		|| requires(T&& t) { std::move(t).all("Location"); };

	static_assert(not BorrowsTemporary<HTTPResponse>);
	static_assert(not BorrowsTemporary<HTTPHeaders>);
	static_assert(std::same_as<decltype(std::declval<HTTPResponse&&>().body()), Blob>);
	static_assert(not std::is_copy_constructible_v<AsyncHTTPTask>);
	static_assert(std::is_nothrow_move_constructible_v<AsyncHTTPTask>);
	static_assert(std::is_nothrow_move_assignable_v<AsyncHTTPTask>);

	std::string Reply(const std::string& body, const std::string& status = "200 OK")
	{
		return ("HTTP/1.1 " + status + "\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
	}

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

	void CheckError(const HTTPResult& result, const HTTPErrorCode code)
	{
		REQUIRE_FALSE(result);
		CHECK(result.error().code == code);
	}
}

TEST_CASE("HTTP.validation")
{
	HTTPServer server{ Reply("unexpected") };
	const URL url = server.url();
	auto task = SimpleHTTP::GetAsync(url);
	CheckError(task.get(), HTTPErrorCode::InvalidURL);
	CheckError(SimpleHTTP::Get(U"/relative", Local), HTTPErrorCode::InvalidURL);
	CheckError(SimpleHTTP::Get(server.url().insert(7, U"guest@"), Local), HTTPErrorCode::InvalidURL);
	CheckError(SimpleHTTP::Get(url + StringView{ U"a\0b", 3 }, Local), HTTPErrorCode::InvalidURL);
	CheckError(SimpleHTTP::Get(U"file:///no-http", Local), HTTPErrorCode::InvalidURL);
	CheckError(SimpleHTTP::Get(U"https://127.0.0.1/", { .headers = { { U"Authorization", U"test" } }, .bearerToken = U"test" }), HTTPErrorCode::InvalidHeader);
	CheckError(SimpleHTTP::Get(U"https://127.0.0.1/", { .bearerToken = U"token\r\n" }), HTTPErrorCode::InvalidHeader);

	for (const auto* name : { U"Host", U"content-LENGTH", U"Transfer-Encoding", U"Connection", U"Expect",
		U"Proxy-Authorization", U"Authorization", U"Cookie", U"Bad Name" })
	{
		CheckError(SimpleHTTP::Get(url, { .headers = { { name, U"test" } }, .allowHTTP = true }), HTTPErrorCode::InvalidHeader);
	}

	for (const auto& value : { String{ U"a\r\nX-Test: b" }, String{ U"a\0b", 3 } })
	{
		CheckError(SimpleHTTP::Get(url, { .headers = { { U"X-Test", value } }, .allowHTTP = true }), HTTPErrorCode::InvalidHeader);
	}

	CheckError(SimpleHTTP::Get(url, { .bearerToken = U"dummy", .allowHTTP = true }), HTTPErrorCode::InvalidHeader);
	CheckError(SimpleHTTP::Get(url, { .connectTimeout = 0s, .allowHTTP = true }), HTTPErrorCode::InvalidRequest);
	CheckError(SimpleHTTP::Get(url, { .timeout = -1s, .allowHTTP = true }), HTTPErrorCode::InvalidRequest);
	CheckError(SimpleHTTP::Get(url, { .headers = { { U"X-Test", String(65536, U'a') } }, .allowHTTP = true }), HTTPErrorCode::TooLarge);
	CheckError(SimpleHTTP::Send({ .url = url, .body = Blob{ "x", 1 }, .options = Local }), HTTPErrorCode::InvalidBody);

	JSON nested = JSON::Parse(R"({"items":[null]})");
	REQUIRE_FALSE(nested["items"][0].parse("["));
	CheckError(SimpleHTTP::PostJSON(url, nested, Local), HTTPErrorCode::InvalidBody);
	nested["items"][0] = std::string{ "\xFF" };
	CheckError(SimpleHTTP::PostJSON(url, nested, Local), HTTPErrorCode::InvalidBody);
	CheckError(SimpleHTTP::PostJSON(url, JSON{}, { .headers = { { U"Content-Type", U"text/plain" } }, .allowHTTP = true }), HTTPErrorCode::InvalidHeader);
	CHECK(Format(HTTPErrorCode::InvalidHeader) == U"InvalidHeader");
	CHECK(server.requests().empty());
}

TEST_CASE("HTTP.json")
{
	const JSON payload = JSON::Parse(U"[\"こんにちは\",42]");
	const std::string utf8 = payload.formatUTF8Minified();
	HTTPServer server{
		Reply(utf8, "201 Created"),
		Reply("null", "401 Unauthorized"),
		Reply("\"\xFF\"", "503 Service Unavailable"),
		Reply(std::string{ "null\0x", 6 }),
		"HTTP/1.1 204 No Content\r\n\r\n",
	};

	AsyncHTTPTask task;
	CHECK_FALSE(task.isValid());
	task.cancel();
	CheckError(task.get(), HTTPErrorCode::InvalidRequest);
	{
		const JSON source = payload;
		task = SimpleHTTP::PostJSONAsync(server.url(U"/score"), source,
			{ .headers = { { U"X-Name", U"score" } }, .timeout = 10s, .allowHTTP = true });
	}

	REQUIRE(task.isValid());
	REQUIRE(WaitUntil([&] { return task.isReady(); }));
	CHECK(task.status() == AsyncTaskStatus::Ready);
	CHECK(task.isReady());
	task.cancel();
	auto result = task.get();
	CHECK_FALSE(task.isReady());
	CHECK(task.status() == AsyncTaskStatus::Invalid);
	REQUIRE(result);
	CHECK(result->getStatusCode() == HTTPStatusCode::Created);
	CHECK(result->isSuccessful());
	CHECK_FALSE(result->isOK());
	auto parsed = result->getAsJSON();
	REQUIRE(parsed);
	CHECK(*parsed == payload);
	CHECK(Blob{ result->bodyReader() } == result->body());
	CHECK(std::move(*result).body() == Blob{ utf8.data(), utf8.size() });

	const auto requests = server.requests();
	REQUIRE(requests.size() == 1);
	const auto& sent = requests.front();
	CHECK(sent.method == "POST");
	CHECK(sent.target == "/score");
	CHECK(sent.headers.first("Content-Type") == "application/json");
	CHECK(sent.headers.first("X-Name") == "score");
	CHECK(sent.body == utf8);

	auto unauthorized = SimpleHTTP::Get(server.url(), Local);
	REQUIRE(unauthorized);
	CHECK(unauthorized->isClientError());
	const auto null = unauthorized->getAsJSON();
	REQUIRE(null);
	CHECK(null->isNull());

	for (const int code : { 503, 200, 204 })
	{
		auto response = SimpleHTTP::Get(server.url(), Local);
		REQUIRE(response);
		CHECK(response->getStatusCodeInt() == code);
		CHECK(response->isServerError() == (code == 503));
		const auto json = response->getAsJSON();
		REQUIRE_FALSE(json);
		CHECK(json.error() == ((code == 204) ? HTTPBodyError::Empty : HTTPBodyError::InvalidJSON));
	}
}

TEST_CASE("HTTP.final_headers_and_binary_body")
{
	HTTPServer server{
		"HTTP/1.1 103 Early Hints\r\nX-Header: early\r\n\r\n"
		"HTTP/1.1 299 Custom\r\nSet-Cookie: x=1\r\nsEt-CoOkIe: y=2\r\nTransfer-Encoding: chunked\r\n\r\n"
		"2\r\nnu\r\n2\r\nll\r\n0\r\nX-Header: late\r\n\r\n",
		"HTTP/1.1 429 Too Many Requests\r\nRetry-After: 5\r\nContent-Length: 2\r\n\r\n{}",
		"HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nContent-Length: 9\r\n\r\n",
		Reply(std::string{ "a\0b", 3 }),
		"HTTP/1.1 304 Not Modified\r\nContent-Encoding: gzip\r\n\r\n",
	};

	const auto result = SimpleHTTP::Get(server.url(), Local);
	REQUIRE(result);
	CHECK(result->getStatusCodeInt() == 299);
	CHECK(result->isSuccessful());
	CHECK_FALSE(result->headers().first("X-Header"));
	CHECK(result->headers().first("SET-cookie") == "x=1");
	CHECK(result->headers().all("set-cookie") == Array<std::string_view>{ "x=1", "y=2" });
	CHECK(result->body() == Blob{ "null", 4 });

	const auto busy = SimpleHTTP::Get(server.url(), Local);
	REQUIRE(busy);
	CHECK(busy->getStatusCodeInt() == 429);
	CHECK(busy->headers().first("retry-after") == "5");
	CHECK(busy->body() == Blob{ "{}", 2 });

	const auto head = SimpleHTTP::Send({ .method = HTTPMethod::Head, .url = server.url(), .options = Local });
	REQUIRE(head);
	CHECK(head->isOK());
	CHECK(head->headers().first("Content-Encoding") == "gzip");
	CHECK(head->body().isEmpty());

	const Blob binary{ "a\0b", 3 };
	auto put = SimpleHTTP::SendAsync({ .method = HTTPMethod::Put, .url = server.url(), .body = binary, .options = Local });
	const auto saved = put.get();
	REQUIRE(saved);
	CHECK(saved->body() == binary);
	const auto requests = server.requests();
	REQUIRE(requests.size() == 4);
	CHECK(requests[2].method == "HEAD");
	CHECK(requests[3].method == "PUT");
	CHECK(requests[3].body == std::string{ "a\0b", 3 });
	CHECK(requests[3].headers.first("Content-Type") == "application/octet-stream");
	const auto cached = SimpleHTTP::Get(server.url(), Local);
	REQUIRE(cached);
	CHECK(cached->getStatusCode() == HTTPStatusCode::NotModified);
	CHECK(cached->body().isEmpty());
}

TEST_CASE("HTTP.methods_and_headers")
{
	HTTPServer server{ Reply(""), Reply("") };
	const HTTPOptions options{ .headers = { { U"X-Entry", U"a" }, { U"X-Entry", U"b" }, { U"Content-Type", U"text/plain" } },
		.timeout = 5s, .allowHTTP = true };
	for (const auto method : { HTTPMethod::Patch, HTTPMethod::Delete })
	{
		auto task = SimpleHTTP::SendAsync({ method, server.url(), Blob{ "data", 4 }, options });
		REQUIRE(WaitUntil([&] { return task.isReady(); }));
		CHECK(task.getProgress().downloadTotalBytes == 0);
		task.cancel();
		REQUIRE(task.get());
		CheckError(task.get(), HTTPErrorCode::InvalidRequest);
	}

	const auto requests = server.requests();
	REQUIRE(requests.size() == 2);
	CHECK(requests[0].method == "PATCH");
	CHECK(requests[1].method == "DELETE");
	for (const auto& request : requests)
	{
		CHECK(request.body == "data");
		CHECK(request.headers.all("X-Entry").size() == 2);
		CHECK(request.headers.first("Content-Type") == "text/plain");
		CHECK(request.headers.first("Accept-Encoding") == "identity");
	}
}

TEST_CASE("HTTP.transfer_limits")
{
	HTTPServer server{
		Reply(""),
		Reply("1"),
		Reply("1234"),
		Reply("12345"),
		"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\n123\r\n2\r\n45\r\n0\r\n\r\n",
		"HTTP/1.1 200 OK\r\nContent-Length: 4\r\nX-Reason: short\r\nConnection: close\r\n\r\n123",
		"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\nConnection: close\r\n\r\n3\r\n123\r\n",
		"HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nContent-Length: 1\r\n\r\nX",
		"HTTP/1.1 200 OK\r\nX-Large: " + std::string(65536, 'a') + "\r\nContent-Length: 0\r\n\r\n",
	};

	const HTTPOptions noBody{ .timeout = 10s, .maxResponseBytes = 0, .allowHTTP = true };
	REQUIRE(SimpleHTTP::Get(server.url(), noBody));
	CheckError(SimpleHTTP::Get(server.url(), noBody), HTTPErrorCode::TooLarge);

	const HTTPOptions options{ .timeout = 10s, .maxResponseBytes = 4, .allowHTTP = true };
	auto get = [&] { return SimpleHTTP::Get(server.url(), options); };
	const auto exact = get();
	REQUIRE(exact);
	CHECK(exact->body().size() == 4);

	for (int i = 0; i < 2; ++i)
	{
		const auto excess = get();
		CheckError(excess, HTTPErrorCode::TooLarge);
		CHECK(excess.error().statusCode == HTTPStatusCode::Ok);
	}

	const auto truncated = get();
	CheckError(truncated, HTTPErrorCode::TransferFailed);
	CHECK(truncated.error().statusCode == HTTPStatusCode::Ok);
	CHECK(truncated.error().headers.first("x-reason") == "short");
	CheckError(get(), HTTPErrorCode::TransferFailed);
	CheckError(get(), HTTPErrorCode::UnsupportedEncoding);
	CheckError(get(), HTTPErrorCode::TooLarge);
}

TEST_CASE("HTTP.reuse_and_post_once")
{
	HTTPServer server{ Reply("1"), Reply("2"), "", Reply("not retried") };
	REQUIRE(SimpleHTTP::Get(server.url(), Local));
	REQUIRE(SimpleHTTP::Get(server.url(), Local));
	auto task = SimpleHTTP::PostAsync(server.url(), Blob{ "abc\0xyz", 7 }, Local);
	REQUIRE_FALSE(task.get());

	const auto requests = server.requests();
	REQUIRE(requests.size() == 3);
	CHECK(requests[0].connection == requests[1].connection);
	CHECK(requests[1].connection != requests[2].connection);
	CHECK(requests[2].method == "POST");
	CHECK(requests[2].body == std::string{ "abc\0xyz", 7 });
}

TEST_CASE("HTTP.post_without_expect")
{
	// Larger than the size at which the client library may add Expect: 100-continue.
	constexpr size_t Size = ((1024 * 1024) + 1);
	HTTPServer server{ Reply("", "417 Expectation Failed"), Reply("not retried") };
	const auto result = SimpleHTTP::Post(server.url(), Blob{ Size }, Local);
	REQUIRE(result);
	CHECK(result->getStatusCode() == HTTPStatusCode::ExpectationFailed);
	const auto requests = server.requests();
	REQUIRE(requests.size() == 1);
	CHECK(requests.front().headers.all("Expect").empty());
	CHECK(requests.front().body.size() == Size);
}

TEST_CASE("HTTP.redirect_URL")
{
	const auto redirect = [](const std::string& location)
	{
		return HTTPResponse{ HTTPStatusCode::SeeOther, { { { "Location", location } } }, {}, U"https://example.com/start/send" };
	};

	const auto relative = redirect("../result?id=42").getRedirectURL(U"https://EXAMPLE.com:443");
	CHECK(relative == U"https://example.com/result?id=42");
	const auto external = redirect("https://cdn.example.com/path").getRedirectURL(U"https://cdn.example.com");
	CHECK(external == U"https://cdn.example.com/path");
	CHECK_FALSE(redirect("http://example.com/path").getRedirectURL(U"http://example.com"));
	for (const auto* location : { "https://example.com.evil/path", "//example.com:444", "//user@example.com", "http://example.com" })
	{
		CHECK_FALSE(redirect(location).getRedirectURL(U"https://example.com"));
	}

	const HTTPHeaders multiple{ { { "Location", "/first" }, { "location", "/second" } } };
	const HTTPResponse ambiguous{ HTTPStatusCode::Found, multiple, {}, U"https://example.com" };
	CHECK_FALSE(ambiguous.getRedirectURL(U"https://example.com"));
}

TEST_CASE("HTTP.redirect_policy")
{
	const HTTPOptions follow{ .timeout = 10s, .redirects = HTTPRedirect::SameOrigin, .allowHTTP = true };
	const std::string redirect = "HTTP/1.1 302 Found\r\nLocation: ../result\r\nContent-Length: 3\r\n\r\nold";
	HTTPServer other{ Reply("unexpected") };
	HTTPServer server{
		redirect, redirect, Reply("new"),
		"HTTP/1.1 302 Found\r\nLocation: " + other.url().toUTF8() + "\r\nContent-Length: 0\r\n\r\n",
		"HTTP/1.1 307 Temporary Redirect\r\nLocation: /result\r\nContent-Length: 0\r\n\r\n",
		"HTTP/1.1 301 Moved Permanently\r\nLocation: /loop\r\nContent-Length: 0\r\n\r\n",
	};

	const auto initial = SimpleHTTP::Get(server.url(U"/start/send"), Local);
	REQUIRE(initial);
	CHECK(initial->isRedirect());
	CHECK(initial->body() == Blob{ "old", 3 });
	const auto final = SimpleHTTP::Get(server.url(U"/start/send"), follow);
	REQUIRE(final);
	CHECK(final->isOK());
	CHECK(final->body() == Blob{ "new", 3 });
	CHECK_FALSE(final->headers().first("Location"));

	const auto cross = SimpleHTTP::Get(server.url(), follow);
	REQUIRE(cross);
	CHECK(cross->getStatusCode() == HTTPStatusCode::Found);
	CHECK(other.requests().empty());
	const auto post = SimpleHTTP::Post(server.url(), {}, follow);
	REQUIRE(post);
	CHECK(post->getStatusCode() == HTTPStatusCode::TemporaryRedirect);
	const auto loop = SimpleHTTP::Get(server.url(U"/loop"), follow);
	REQUIRE(loop);
	CHECK(loop->getStatusCode() == HTTPStatusCode::MovedPermanently);

	const auto requests = server.requests();
	REQUIRE(requests.size() == 6);
	CHECK(requests[2].target == "/result");
	CHECK(requests[4].method == "POST");
	CHECK(requests[4].body.empty());
}

TEST_CASE("HTTP.cancel_and_release")
{
	const std::string stalled = "HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\nabc";
	HTTPServer server{ stalled, stalled, stalled, "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n" };
	auto start = [&]
	{
		auto task = SimpleHTTP::GetAsync(server.url(), Local);
		REQUIRE(WaitUntil([&] { return (task.getProgress().downloadedBytes == 3); }));
		CHECK(task.status() == AsyncTaskStatus::Running);
		return task;
	};

	auto task = start();
	CHECK(task.getProgress().downloadTotalBytes == 10);
	AsyncHTTPTask moved{ std::move(task) };
	CHECK_FALSE(task.isValid());
	moved.cancel();
	moved.cancel();
	REQUIRE(WaitUntil([&] { return moved.isReady(); }));
	CheckError(moved.get(), HTTPErrorCode::Canceled);
	REQUIRE(server.waitForDisconnects(1));

	{
		auto replacing = start();
		replacing = start();
		REQUIRE(server.waitForDisconnects(2));
		CHECK_FALSE(replacing.isReady());
	}
	REQUIRE(server.waitForDisconnects(3));

	{
		auto chunked = start();
		CHECK_FALSE(chunked.getProgress().downloadTotalBytes);
	}
	CHECK(server.waitForDisconnects(4));
}

TEST_CASE("HTTP.deadlines_and_per_origin_limit")
{
	const std::string stalled = "HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\nabc";
	const HTTPOptions brief{ .timeout = 200ms, .allowHTTP = true };
	HTTPServer other{ Reply("ok"), stalled };
	HTTPServer busy{ stalled, stalled, stalled, stalled, Reply("over limit") };
	std::array<AsyncHTTPTask, 4> active;
	for (auto& task : active)
	{
		task = SimpleHTTP::GetAsync(busy.url(), Local);
	}
	for (const auto& task : active)
	{
		REQUIRE(WaitUntil([&] { return (task.getProgress().downloadedBytes == 3); }));
	}

	auto queued = SimpleHTTP::GetAsync(busy.url(), brief);
	REQUIRE(SimpleHTTP::Get(other.url(), Local));
	CheckError(queued.get(), HTTPErrorCode::Timeout);
	CHECK(busy.requests().size() == 4);

	CheckError(SimpleHTTP::Get(other.url(), brief), HTTPErrorCode::Timeout);
	std::array<AsyncHTTPTask, 64> waiting;
	for (auto& task : waiting)
	{
		task = SimpleHTTP::GetAsync(busy.url(), Local);
	}
	auto overflow = SimpleHTTP::GetAsync(busy.url(), Local);
	REQUIRE(overflow.isReady());
	CheckError(overflow.get(), HTTPErrorCode::QueueFull);
	for (auto& task : waiting)
	{
		task.cancel();
		CheckError(task.get(), HTTPErrorCode::Canceled);
	}
	CHECK(busy.requests().size() == 4);
	for (auto& task : active)
	{
		task.cancel();
		CheckError(task.get(), HTTPErrorCode::Canceled);
	}
}
