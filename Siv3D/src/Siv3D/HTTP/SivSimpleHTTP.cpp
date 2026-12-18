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
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/Resource.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/JSON/JSONValidation.hpp>
# include "IHTTP.hpp"

namespace s3d::detail
{
	// 受付時に相対パスを固定する。FullPath() でリンクを解決せず、保存先の検査は保存時に行う。
	[[nodiscard]]
	static bool PrepareSavePath(FilePath& path)
	{
		if (path.isEmpty() || path.contains(U'\0') || (not Unicode::ValidateUTF32(path.str())))
		{
			return false;
		}

	# if SIV3D_PLATFORM(WINDOWS)
		// NativePath() はドライブ相対パスにも対応し、リソースには空の文字列を返す。
		path = Unicode::FromWstring(FileSystem::NativePath(path)).replace(U'\\', U'/');
		return (not path.isEmpty());
	# else
		if (not path.starts_with(U'/'))
		{
			auto directory = FileSystem::CurrentDirectory();
			if (directory.isEmpty())
			{
				return false;
			}
			path = (std::move(directory) + path);
		}
		return (not path.starts_with(Resource(U"")));
	# endif
	}

	struct HTTPTaskFactory
	{
		[[nodiscard]]
		static AsyncHTTPTask Reject(const HTTPErrorCode code)
		{
			AsyncHTTPTask task;
			task.m_state = std::make_shared<HTTPTaskState>();
			task.m_state->publish(Err{ HTTPError{ code, HTTPErrorStage::Request } });
			return task;
		}

		[[nodiscard]]
		static AsyncHTTPTask Start(HTTPRequest&& request, Optional<std::string> json = none)
		{
			auto& options = request.options;
			constexpr Duration MaxTimeout{ Milliseconds{ 2'147'483'647 } };
			if (not ((Duration::zero() < options.timeout) && (options.timeout <= MaxTimeout)
				&& (Duration::zero() < options.connectTimeout) && (options.connectTimeout <= MaxTimeout)))
			{
				return Reject(HTTPErrorCode::InvalidRequest);
			}
			if (options.saveTo && ((request.method == HTTPMethod::Head) || (not PrepareSavePath(*options.saveTo))))
			{
				return Reject(HTTPErrorCode::InvalidRequest);
			}

			AsyncHTTPTask task;
			task.m_state = std::make_shared<HTTPTaskState>();
			if (auto* service = (Siv3DEngine::isNull() ? nullptr : SIV3D_ENGINE(HTTP)))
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
	//	Save, SaveAsync
	//
	////////////////////////////////////////////////////////////////

	HTTPResult Save(const URLView url, const FilePathView path, HTTPOptions options)
	{
		return SaveAsync(url, path, std::move(options)).get();
	}

	AsyncHTTPTask SaveAsync(const URLView url, const FilePathView path, HTTPOptions options)
	{
		if (options.saveTo)
		{
			return detail::HTTPTaskFactory::Reject(HTTPErrorCode::InvalidRequest);
		}
		options.saveTo.emplace(path);
		return GetAsync(url, std::move(options));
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
			return detail::HTTPTaskFactory::Reject(HTTPErrorCode::InvalidBody);
		}
		return detail::HTTPTaskFactory::Start({ HTTPMethod::Post, URL{ url }, {}, std::move(options) }, std::move(bytes));
	}
}
