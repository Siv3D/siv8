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

# include <Siv3D/SimpleHTTP.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/JSON/JSONValidation.hpp>
# include "IHTTP.hpp"

namespace s3d::detail
{
	struct HTTPTaskFactory
	{
		[[nodiscard]]
		static AsyncHTTPTask InvalidBody()
		{
			AsyncHTTPTask task;
			task.m_state = std::make_shared<HTTPTaskState>();
			task.m_state->publish(Err{ HTTPError{ HTTPErrorCode::InvalidBody, HTTPErrorStage::Request } });
			return task;
		}

		[[nodiscard]]
		static AsyncHTTPTask Start(HTTPRequest&& request, Optional<std::string> json = none)
		{
			AsyncHTTPTask task;
			task.m_state = std::make_shared<HTTPTaskState>();
			const auto& options = request.options;
			constexpr Duration MaxTimeout{ Milliseconds{ 2'147'483'647 } };
			if (not ((Duration::zero() < options.timeout) && (options.timeout <= MaxTimeout)
				&& (Duration::zero() < options.connectTimeout) && (options.connectTimeout <= MaxTimeout)))
			{
				task.m_state->publish(Err{ HTTPError{ HTTPErrorCode::InvalidRequest, HTTPErrorStage::Request } });
			}
			else if (auto* service = (Siv3DEngine::isNull() ? nullptr : SIV3D_ENGINE(HTTP)))
			{
				const auto deadline = (std::chrono::steady_clock::now() + std::chrono::ceil<Milliseconds>(options.timeout));
				service->submit({ std::move(request), std::move(json), task.m_state, deadline });
			}
			else
			{
				task.m_state->publish(Err{ HTTPError{ HTTPErrorCode::InitializationFailed, HTTPErrorStage::Queue } });
			}

			return task;
		}
	};
}

namespace s3d::SimpleHTTP
{
	////////////////////////////////////////////////////////////////
	//
	//	Send, SendAsync
	//
	////////////////////////////////////////////////////////////////

	HTTPResult Send(HTTPRequest request)
	{
		return SendAsync(std::move(request)).get();
	}

	AsyncHTTPTask SendAsync(HTTPRequest request)
	{
		return detail::HTTPTaskFactory::Start(std::move(request));
	}

	////////////////////////////////////////////////////////////////
	//
	//	Get, GetAsync
	//
	////////////////////////////////////////////////////////////////

	HTTPResult Get(const URLView url, HTTPOptions options)
	{
		return GetAsync(url, std::move(options)).get();
	}

	AsyncHTTPTask GetAsync(const URLView url, HTTPOptions options)
	{
		return SendAsync({ HTTPMethod::Get, URL{ url }, {}, std::move(options) });
	}

	////////////////////////////////////////////////////////////////
	//
	//	Post, PostAsync
	//
	////////////////////////////////////////////////////////////////

	HTTPResult Post(const URLView url, Blob body, HTTPOptions options)
	{
		return PostAsync(url, std::move(body), std::move(options)).get();
	}

	AsyncHTTPTask PostAsync(const URLView url, Blob body, HTTPOptions options)
	{
		return SendAsync({ HTTPMethod::Post, URL{ url }, std::move(body), std::move(options) });
	}

	////////////////////////////////////////////////////////////////
	//
	//	PostJSON, PostJSONAsync
	//
	////////////////////////////////////////////////////////////////

	HTTPResult PostJSON(const URLView url, const JSON& json, HTTPOptions options)
	{
		return PostJSONAsync(url, json, std::move(options)).get();
	}

	AsyncHTTPTask PostJSONAsync(const URLView url, const JSON& json, HTTPOptions options)
	{
		auto bytes = detail::SerializeJSON(json);
		if (not bytes)
		{
			return detail::HTTPTaskFactory::InvalidBody();
		}
		return detail::HTTPTaskFactory::Start({ HTTPMethod::Post, URL{ url }, {}, std::move(options) }, std::move(bytes));
	}
}
