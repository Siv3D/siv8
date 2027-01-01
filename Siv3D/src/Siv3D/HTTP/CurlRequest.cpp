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
// Original author: YASAI03
//-----------------------------------------------

# include "CurlRequest.hpp"
# include "HTTPURL.hpp"
# include <algorithm>
# include <charconv>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d
{
	namespace
	{
		using detail::CurlURL;
		using Code = HTTPErrorCode;
		using Stage = HTTPErrorStage;
		constexpr size_t HeaderLimit = (64 * 1024);

		[[nodiscard]]
		std::string Lower(std::string value)
		{
			for (auto& ch : value)
			{
				if (('A' <= ch) && (ch <= 'Z'))
				{
					ch += ('a' - 'A');
				}
			}
			return value;
		}

		[[nodiscard]]
		std::string URLPart(CURLU* url, const CURLUPart part, const uint32 flags = 0)
		{
			char* value = nullptr;
			if (curl_url_get(url, part, &value, flags) != CURLUE_OK)
			{
				return {};
			}
			const std::unique_ptr<char, decltype(&curl_free)> holder{ value, curl_free };
			return value;
		}

		[[nodiscard]]
		Optional<CurlURL> ParseURL(const std::string& input, const bool allowHTTP, const CurlURL* base = nullptr)
		{
			if (input.empty() || (HeaderLimit < input.size()) || std::ranges::any_of(input, [](const uint8 c)
				{ return (c <= 0x20) || (c == 0x7F) || (c == '\\'); }))
			{
				return none;
			}

			const auto separator = input.find_first_of(":/?#");
			if ((not base) || ((separator != std::string::npos) && (input[separator] == ':')))
			{
				if ((separator == std::string::npos) || (input.compare(separator, 3, "://") != 0)
					|| (input.size() <= (separator + 3)) || (input[separator + 3] == '/'))
				{
					return none;
				}
			}

			CurlURL result;
			result.handle.reset(base ? curl_url_dup(base->handle.get()) : curl_url());
			auto* url = result.handle.get();
			if ((not url) || (curl_url_set(url, CURLUPART_URL, input.c_str(), CURLU_DISALLOW_USER) != CURLUE_OK)
				|| (curl_url_set(url, CURLUPART_FRAGMENT, nullptr, 0) != CURLUE_OK))
			{
				return none;
			}

			const auto scheme = Lower(URLPart(url, CURLUPART_SCHEME));
			const auto host = Lower(URLPart(url, CURLUPART_HOST));
			const auto port = URLPart(url, CURLUPART_PORT, CURLU_DEFAULT_PORT);
			if (((scheme != "https") && ((not allowHTTP) || (scheme != "http")))
				|| host.empty() || port.empty() || (port == "0") || (not URLPart(url, CURLUPART_ZONEID).empty())
				|| std::ranges::any_of(host, [](const uint8 c) { return (c >= 0x7F) || (c <= 0x20); }))
			{
				return none;
			}

			result.origin = (scheme + "://" + host + ":" + port);
			result.url = URLPart(url, CURLUPART_URL, CURLU_NO_DEFAULT_PORT);
			if (result.url.empty() || (HeaderLimit < result.url.size()))
			{
				return none;
			}
			return result;
		}

		[[nodiscard]]
		Optional<CurlURL> Redirect(const HTTPStatusCode status, const HTTPHeaders& headers, const CurlURL& base, const std::string& origin)
		{
			switch (static_cast<int32>(status))
			{
			case 301:
			case 302:
			case 303:
			case 307:
			case 308:
				break;
			default:
				return none;
			}

			const auto values = headers.all("Location");
			if (values.size() != 1)
			{
				return none;
			}

			auto next = ParseURL(std::string{ values.front() }, true, &base);
			if ((not next) || (next->origin != origin))
			{
				return none;
			}
			return next;
		}

		[[nodiscard]]
		Code TransferError(const CURLcode code)
		{
			switch (code)
			{
			case CURLE_COULDNT_RESOLVE_HOST:
				return Code::DNSFailed;
			case CURLE_COULDNT_CONNECT:
				return Code::ConnectionFailed;
			case CURLE_SSL_CONNECT_ERROR:
			case CURLE_PEER_FAILED_VERIFICATION:
			case CURLE_SSL_CACERT_BADFILE:
			case CURLE_SSL_CERTPROBLEM:
			case CURLE_SSL_ISSUER_ERROR:
			case CURLE_SSL_CIPHER:
				return Code::TLSFailed;
			case CURLE_OPERATION_TIMEDOUT:
				return Code::Timeout;
			case CURLE_WEIRD_SERVER_REPLY:
			case CURLE_UNSUPPORTED_PROTOCOL:
				return Code::ProtocolError;
			case CURLE_URL_MALFORMAT:
				return Code::InvalidURL;
			default:
				return Code::TransferFailed;
			}
		}
	}

	Optional<URL> HTTPResponse::getRedirectURL(const URLView allowedOrigin) const
	{
		const detail::CurlRuntime runtime;
		if (not runtime.initialized)
		{
			return none;
		}

		const auto allowed = Unicode::ToUTF8(allowedOrigin);
		const auto path = allowed.find_first_of("/?#", std::string_view{ "https://" }.size());
		if ((path != std::string::npos) && (allowed.substr(path) != "/"))
		{
			return none;
		}

		const auto origin = ParseURL(allowed, false);
		const auto base = ParseURL(m_url.toUTF8(), true);
		if (origin && base)
		{
			if (const auto next = Redirect(m_statusCode, m_headers, *base, origin->origin))
			{
				return Unicode::FromUTF8(next->url);
			}
		}
		return none;
	}

	namespace detail
	{
		[[nodiscard]]
		bool IsHTTPToken(const std::string_view s)
		{
			return (not s.empty()) && std::ranges::all_of(s, [](const char ch)
			{
				constexpr std::string_view Symbols = "!#$%&'*+-.^_`|~";
				return (('a' <= ch) && (ch <= 'z')) || (('A' <= ch) && (ch <= 'Z'))
					|| (('0' <= ch) && (ch <= '9')) || (Symbols.find(ch) != std::string_view::npos);
			});
		}

		Optional<HTTPAuthority> ParseHTTPAuthority(const std::string_view authority, const bool secure)
		{
			if (authority.empty() || authority.ends_with(':') || (authority.find_first_of("/?#@%") != std::string_view::npos))
			{
				return none;
			}

			const CurlRuntime runtime;
			if (not runtime.initialized)
			{
				return none;
			}

			auto parsed = ParseURL(std::string{ secure ? "https://" : "http://" }.append(authority), true);
			if (not parsed)
			{
				return none;
			}

			const auto port = URLPart(parsed->handle.get(), CURLUPART_PORT, CURLU_DEFAULT_PORT);
			HTTPAuthority result{ URLPart(parsed->handle.get(), CURLUPART_HOST), 0 };
			const auto [ptr, error] = std::from_chars(port.data(), (port.data() + port.size()), result.port);
			if ((error != std::errc{}) || (ptr != (port.data() + port.size())) || (result.port == 0))
			{
				return none;
			}
			return result;
		}

		CurlRequest::~CurlRequest()
		{
			easy.reset();
			curl_slist_free_all(m_requestHeaders);
			m_budget.remaining += (job.uploadSize() + (file ? 0 : m_bodyBytes));
		}

		Optional<HTTPErrorCode> CurlRequest::prepare()
		{
			const auto& request = job.request;
			const auto& options = request.options;
			const bool read = ((request.method == HTTPMethod::Get) || (request.method == HTTPMethod::Head));
			if ((HTTPMethod::Delete < request.method) || (HTTPRedirect::SameOrigin < options.redirects))
			{
				return Code::InvalidRequest;
			}
			if (read && job.uploadSize())
			{
				return Code::InvalidBody;
			}

			auto parsed = ParseURL(request.url.toUTF8(), options.allowHTTP);
			if (not parsed)
			{
				return Code::InvalidURL;
			}
			target = std::move(*parsed);
			const bool secure = target.origin.starts_with("https://");
			size_t remaining = HeaderLimit;
			curl_slist** tail = &m_requestHeaders;
			Optional<Code> error;
			const auto append = [&](const std::string& line)
			{
				if (error)
				{
					return;
				}
				if (remaining < (line.size() + 2))
				{
					error = Code::TooLarge;
					return;
				}
				remaining -= (line.size() + 2);
				// 末尾から追加し、多数の短いヘッダでもリスト全体を毎回走査しない。
				if (auto* node = curl_slist_append(nullptr, line.c_str()))
				{
					*tail = node;
					tail = &node->next;
				}
				else
				{
					error = Code::InitializationFailed;
				}
			};

			bool hasType = false;
			bool hasAuthorization = false;
			for (const auto& [key, value] : options.headers)
			{
				const auto rawName = key.toUTF8();
				const auto name = Lower(rawName);
				const auto bytes = value.toUTF8();
				if ((not IsHTTPToken(name)) || std::ranges::any_of(bytes, [](const uint8 c) { return (c < 0x20) || (c == 0x7F); }))
				{
					return Code::InvalidHeader;
				}

				constexpr std::string_view Reserved[] = { "host", "content-length", "transfer-encoding", "connection",
					"keep-alive", "upgrade", "te", "trailer", "expect", "accept-encoding", "proxy-authorization", "proxy-connection" };
				if (std::ranges::contains(Reserved, name))
				{
					return Code::InvalidHeader;
				}
				if (name == "authorization")
				{
					if ((not secure) || hasAuthorization || options.bearerToken)
					{
						return Code::InvalidHeader;
					}
					hasAuthorization = true;
				}
				if ((not secure) && ((name == "cookie") || (name == "cookie2")))
				{
					return Code::InvalidHeader;
				}
				if (name == "content-type")
				{
					if (hasType || (job.json && (Lower(bytes) != "application/json")))
					{
						return Code::InvalidHeader;
					}
					hasType = true;
				}

				append(bytes.empty() ? (rawName + ";") : (rawName + ": " + bytes));
				if (error)
				{
					return error;
				}
			}

			if (options.bearerToken)
			{
				const auto token = options.bearerToken->toUTF8();
				constexpr std::string_view Alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._~+/";
				const auto padding = token.find_first_not_of(Alphabet);
				if ((not secure) || token.empty() || (padding == 0)
					|| ((padding != std::string::npos) && (token.find_first_not_of('=', padding) != std::string::npos)))
				{
					return Code::InvalidHeader;
				}
				append("Authorization: Bearer " + token);
			}
			append("Accept-Encoding: identity");
			if (not read)
			{
				// 417 応答後に libcurl が要求を再送しないよう、Expect: 100-continue の自動付与を抑える。
				append("Expect:");
				if (not hasType)
				{
					append(job.json ? "Content-Type: application/json" : "Content-Type: application/octet-stream");
				}
			}
			return error;
		}

		bool CurlRequest::setup(HTTPFileQueue& files)
		{
			m_files = &files;
			const auto& options = job.request.options;
			m_limit = options.maxResponseBytes.value_or(16ull * 1024 * 1024);
			if (options.saveTo)
			{
				m_limit = Min<uint64>(m_limit, (256 * 1024));
			}
			easy.reset(curl_easy_init());
			if (not easy)
			{
				return false;
			}

			const auto& request = job.request;
			const auto timeout = std::chrono::ceil<Milliseconds>(job.deadline - std::chrono::steady_clock::now()).count();
			const auto connect = std::chrono::ceil<Milliseconds>(request.options.connectTimeout).count();
			const auto set = [this](const CURLoption option, auto value)
			{
				return (curl_easy_setopt(easy.get(), option, value) == CURLE_OK);
			};
			if (not (set(CURLOPT_CURLU, target.handle.get())
				&& set(CURLOPT_PROTOCOLS_STR, (request.options.allowHTTP ? "http,https" : "https"))
				&& set(CURLOPT_HTTP_VERSION, static_cast<long>(CURL_HTTP_VERSION_1_1))
				&& set(CURLOPT_PROXY, "")
				&& set(CURLOPT_NOSIGNAL, 1L)
				&& set(CURLOPT_SSL_VERIFYPEER, 1L)
				&& set(CURLOPT_SSL_VERIFYHOST, 2L)
				&& set(CURLOPT_SSLVERSION, static_cast<long>(CURL_SSLVERSION_TLSv1_2))
				&& set(CURLOPT_FOLLOWLOCATION, 0L)
				&& set(CURLOPT_HTTP_CONTENT_DECODING, 0L)
				&& set(CURLOPT_TIMEOUT_MS, static_cast<long>(Max<int64>(1, timeout)))
				&& set(CURLOPT_CONNECTTIMEOUT_MS, static_cast<long>(connect))
				&& set(CURLOPT_HTTPHEADER, m_requestHeaders)
				&& set(CURLOPT_HEADERFUNCTION, &Header)
				&& set(CURLOPT_HEADERDATA, this)
				&& set(CURLOPT_WRITEFUNCTION, &Write)
				&& set(CURLOPT_WRITEDATA, this)
				&& set(CURLOPT_NOPROGRESS, 0L)
				&& set(CURLOPT_XFERINFOFUNCTION, &Progress)
				&& set(CURLOPT_XFERINFODATA, this)))
			{
				return false;
			}

			if (request.method == HTTPMethod::Get)
			{
				return true;
			}
			if (request.method == HTTPMethod::Head)
			{
				return set(CURLOPT_NOBODY, 1L);
			}

			// 再利用接続で応答が途切れた場合の暗黙の再送を避ける。
			const char* data = (job.json ? job.json->data() : reinterpret_cast<const char*>(request.body.data()));
			if (not (set(CURLOPT_FRESH_CONNECT, 1L)
				&& set(CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(job.uploadSize()))
				&& set(CURLOPT_POSTFIELDS, (job.uploadSize() ? data : ""))))
			{
				return false;
			}

			switch (request.method)
			{
			case HTTPMethod::Post: return true;
			case HTTPMethod::Put: return set(CURLOPT_CUSTOMREQUEST, "PUT");
			case HTTPMethod::Patch: return set(CURLOPT_CUSTOMREQUEST, "PATCH");
			case HTTPMethod::Delete: return set(CURLOPT_CUSTOMREQUEST, "DELETE");
			default: return false;
			}
		}

		Optional<HTTPErrorCode> CurlRequest::prepareFile()
		{
			// 接続の切断だけでは、意図した EOF と途中切断を区別できない。
			const auto lengths = m_headers.all("Content-Length");
			const auto encodings = m_headers.all("Transfer-Encoding");
			if (lengths.empty() && encodings.empty())
			{
				return Code::OutputFailed;
			}
			if ((lengths.size() + encodings.size()) != 1)
			{
				return Code::ProtocolError;
			}
			m_limit = job.request.options.maxResponseBytes.value_or(512ull * 1024 * 1024);
			if (not lengths.empty())
			{
				const auto length = lengths.front();
				uint64 bytes = 0;
				const auto end = (length.data() + length.size());
				const auto parsed = std::from_chars(length.data(), end, bytes);
				if ((parsed.ec != std::errc{}) || (parsed.ptr != end))
				{
					return Code::ProtocolError;
				}
				if (m_limit < bytes)
				{
					return Code::TooLarge;
				}
				m_contentLength = bytes;
			}
			file = std::make_unique<HTTPFile>(*m_files, job);
			return none;
		}

		Optional<HTTPErrorCode> CurlRequest::pollFile()
		{
			switch (file->poll())
			{
			case HTTPFile::Action::Failed:
				return Code::OutputFailed;
			case HTTPFile::Action::Resume:
				// 再開中に Write が再入してもよいよう、キューのロックは解放済み。
				if (curl_easy_pause(easy.get(), CURLPAUSE_CONT) != CURLE_OK)
				{
					return m_failure.value_or(Code::TransferFailed);
				}
				break;
			case HTTPFile::Action::None:
				break;
			}
			return none;
		}

		Optional<HTTPErrorCode> CurlRequest::onHeader(std::string_view line)
		{
			if ((HeaderLimit - m_headerBytes) < line.size())
			{
				return Code::TooLarge;
			}
			m_headerBytes += line.size();

			// 最終ヘッダの空行より後は trailer。サイズには含める。
			if (m_headersComplete)
			{
				return none;
			}

			if (line.ends_with('\n'))
			{
				line.remove_suffix(1);
			}
			if (line.ends_with('\r'))
			{
				line.remove_suffix(1);
			}

			if (line.starts_with("HTTP/"))
			{
				const size_t space = line.find(' ');
				if ((space == std::string_view::npos) || (line.size() < (space + 4)))
				{
					return Code::ProtocolError;
				}

				const char* start = (line.data() + space + 1);
				int32 status = 0;
				const auto parsed = std::from_chars(start, (start + 3), status);
				if ((parsed.ptr != (start + 3)) || ((space + 4 < line.size()) && (start[3] != ' '))
					|| (status < 100) || (599 < status) || (status == 101))
				{
					return Code::ProtocolError;
				}
				if (200 <= status)
				{
					m_status = static_cast<HTTPStatusCode>(status);
				}
				return none;
			}

			// 100 Continue / 103 Early Hints のヘッダを最終応答と混ぜない。
			if (not m_status)
			{
				return none;
			}
			const bool bodyless = ((job.request.method == HTTPMethod::Head)
				|| (*m_status == HTTPStatusCode::NotModified) || (*m_status == HTTPStatusCode::NoContent));
			if (line.empty())
			{
				m_headersComplete = true;
				if (bodyless || (m_headers.first("Content-Length") == "0"))
				{
					const std::lock_guard lock{ job.state->mutex };
					job.state->progress.downloadTotalBytes = 0;
				}
				if (job.request.options.saveTo && (*m_status == HTTPStatusCode::Ok) && (not m_headers.first("Content-Range")))
				{
					return prepareFile();
				}
				return none;
			}

			const auto colon = line.find(':');
			if ((colon == std::string_view::npos) || (not IsHTTPToken(line.substr(0, colon))))
			{
				return Code::ProtocolError;
			}
			const auto key = line.substr(0, colon);
			line.remove_prefix(colon + 1);
			while (line.starts_with(' ') || line.starts_with('\t'))
			{
				line.remove_prefix(1);
			}
			while (line.ends_with(' ') || line.ends_with('\t'))
			{
				line.remove_suffix(1);
			}
			m_headers.fields.emplace_back(key, line);
			// HEAD や 304 の Content-Encoding は表現のメタデータで、復号する本文はない。
			if (bodyless)
			{
				return none;
			}
			const auto& [name, value] = m_headers.fields.back();
			const auto field = Lower(name);
			if (((field == "content-encoding") && (Lower(value) != "identity"))
				|| ((field == "transfer-encoding") && (Lower(value) != "chunked")))
			{
				return Code::UnsupportedEncoding;
			}
			return none;
		}

		size_t CurlRequest::Header(char* data, const size_t size, const size_t count, void* context) noexcept
		{
			auto& request = *static_cast<CurlRequest*>(context);
			try
			{
				request.m_failure = request.onHeader({ data, (size * count) });
				return (request.m_failure ? 0 : (size * count));
			}
			catch (...)
			{
				request.m_failure = Code::TransferFailed;
				return 0;
			}
		}

		size_t CurlRequest::Write(char* data, const size_t size, const size_t count, void* context) noexcept
		{
			auto& request = *static_cast<CurlRequest*>(context);
			const size_t bytes = (size * count);
			if (not bytes)
			{
				return 0;
			}
			if ((request.m_limit - request.m_bodyBytes) < bytes)
			{
				request.m_failure = Code::TooLarge;
				return 0;
			}
			if (request.file)
			{
				static_assert(CURL_MAX_WRITE_SIZE <= (HTTPFile::Capacity / 2));
				switch (request.file->append(data, bytes))
				{
				case HTTPFile::WriteResult::Pause:
					return CURL_WRITEFUNC_PAUSE;
				case HTTPFile::WriteResult::Failed:
					request.m_failure = Code::OutputFailed;
					return 0;
				case HTTPFile::WriteResult::Accepted:
					request.m_bodyBytes += bytes;
					return bytes;
				}
			}
			if (not request.m_budget.reserve(bytes))
			{
				request.m_failure = Code::TooLarge;
				return 0;
			}

			request.m_bodyBytes += bytes;
			try
			{
				request.m_body.append(data, bytes);
				return bytes;
			}
			catch (...)
			{
				request.m_failure = Code::TransferFailed;
				return 0;
			}
		}

		int CurlRequest::Progress(void* context, const curl_off_t total, const curl_off_t received, const curl_off_t uploadTotal, const curl_off_t sent) noexcept
		{
			const auto& request = *static_cast<CurlRequest*>(context);
			auto& state = *request.job.state;
			const std::lock_guard lock{ state.mutex };
			state.progress.downloadedBytes = received;
			state.progress.uploadedBytes = sent;
			if ((0 < total) && (request.job.request.method != HTTPMethod::Head))
			{
				state.progress.downloadTotalBytes = total;
			}
			if (0 < uploadTotal)
			{
				state.progress.uploadTotalBytes = uploadTotal;
			}
			return state.canceled;
		}

		HTTPResult CurlRequest::fail(const HTTPErrorCode code, const HTTPErrorStage stage)
		{
			return Err{ HTTPError{ code, stage, m_status, std::move(m_headers) } };
		}

		Optional<HTTPResult> CurlRequest::complete(const CURLcode code)
		{
			if (m_failure)
			{
				return fail(*m_failure, (*m_failure == Code::OutputFailed) ? Stage::Output : Stage::Transfer);
			}
			if (job.deadline <= std::chrono::steady_clock::now())
			{
				return fail(Code::Timeout, Stage::Transfer);
			}
			if (code != CURLE_OK)
			{
				const auto error = TransferError(code);
				const bool connecting = ((error == Code::TLSFailed) || (error == Code::DNSFailed) || (error == Code::ConnectionFailed));
				return fail(error, (connecting ? Stage::Connect : Stage::Transfer));
			}

			long status = 0;
			if ((not m_status) || (not m_headersComplete) || (curl_easy_getinfo(easy.get(), CURLINFO_RESPONSE_CODE, &status) != CURLE_OK)
				|| (status != static_cast<long>(*m_status)))
			{
				return fail(Code::ProtocolError, Stage::Transfer);
			}
			if (m_contentLength && (*m_contentLength != m_bodyBytes))
			{
				return fail(Code::TransferFailed, Stage::Transfer);
			}

			const auto& request = job.request;
			if ((request.options.redirects == HTTPRedirect::SameOrigin) && (m_visited.size() < 5)
				&& ((request.method == HTTPMethod::Get) || (request.method == HTTPMethod::Head)))
			{
				auto next = Redirect(*m_status, m_headers, target, target.origin);
				if (next && (next->url != target.url) && (not std::ranges::contains(m_visited, next->url)))
				{
					easy.reset();
					m_visited.push_back(std::move(target.url));
					target = std::move(*next);
					m_status.reset();
					m_headers = {};
					m_headersComplete = false;
					m_body = Blob{};
					m_budget.remaining += std::exchange(m_bodyBytes, 0);
					const std::lock_guard lock{ job.state->mutex };
					job.state->progress = {};
					return none;
				}
			}
			return HTTPResponse{ *m_status, std::move(m_headers), std::move(m_body), Unicode::FromUTF8(target.url) };
		}
	}
}
