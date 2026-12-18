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

# pragma once
# include "HTTPFile.hpp"
# include <curl/curl.h>

namespace s3d::detail
{
	struct CurlRuntime
	{
		const bool initialized = (curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK);

		CurlRuntime() = default;
		CurlRuntime(const CurlRuntime&) = delete;
		CurlRuntime& operator =(const CurlRuntime&) = delete;

		~CurlRuntime()
		{
			if (initialized)
			{
				curl_global_cleanup();
			}
		}
	};

	struct HTTPBodyBudget
	{
		std::atomic<size_t> remaining{ 128 * 1024 * 1024 };

		[[nodiscard]]
		bool reserve(const size_t bytes) noexcept
		{
			auto available = remaining.load();
			while (bytes <= available)
			{
				if (remaining.compare_exchange_weak(available, (available - bytes)))
				{
					return true;
				}
			}

			return false;
		}
	};

	struct CurlURL
	{
		std::unique_ptr<CURLU, decltype(&curl_url_cleanup)> handle{ nullptr, curl_url_cleanup };
		std::string origin;
		std::string url;
	};

	// multi から外すまでアドレスを固定し、コールバックが参照する資源を保持する。
	class CurlRequest
	{
	public:

		HTTPJob job;
		CurlURL target;
		std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> easy{ nullptr, curl_easy_cleanup };
		std::unique_ptr<HTTPFile> file;

		CurlRequest(HTTPJob&& input, HTTPBodyBudget& budget)
			: job{ std::move(input) }
			, m_budget{ budget } {}

		~CurlRequest();

		[[nodiscard]]
		Optional<HTTPErrorCode> prepare();

		[[nodiscard]]
		bool setup(HTTPFileQueue& files);

		[[nodiscard]]
		Optional<HTTPErrorCode> pollFile();

		// none は同一オリジンの次の転送を開始する場合のみ。
		[[nodiscard]]
		Optional<HTTPResult> complete(CURLcode code);

		[[nodiscard]]
		HTTPResult fail(HTTPErrorCode code, HTTPErrorStage stage);

	private:

		HTTPBodyBudget& m_budget;
		HTTPFileQueue* m_files = nullptr;
		curl_slist* m_requestHeaders = nullptr;
		Array<std::string> m_visited;
		size_t m_headerBytes = 0;
		size_t m_bodyBytes = 0;
		uint64 m_limit = 0;
		Optional<uint64> m_contentLength;
		Optional<HTTPStatusCode> m_status;
		HTTPHeaders m_headers;
		bool m_headersComplete = false;
		Blob m_body;
		Optional<HTTPErrorCode> m_failure;

		[[nodiscard]]
		Optional<HTTPErrorCode> onHeader(std::string_view line);

		[[nodiscard]]
		Optional<HTTPErrorCode> prepareFile();

		static size_t Header(char* data, size_t size, size_t count, void* context) noexcept;
		static size_t Write(char* data, size_t size, size_t count, void* context) noexcept;
		static int Progress(void* context, curl_off_t total, curl_off_t received, curl_off_t uploadTotal, curl_off_t sent) noexcept;
	};
}
