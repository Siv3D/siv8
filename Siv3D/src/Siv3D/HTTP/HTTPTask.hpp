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
# include <atomic>
# include <chrono>
# include <condition_variable>
# include <mutex>
# include <Siv3D/AsyncHTTPTask.hpp>
# include <Siv3D/HTTPRequest.hpp>

namespace s3d::detail
{
	// タスクはサービスを延命しない。終了後も結果だけを取り出せる。
	struct HTTPWake
	{
		virtual ~HTTPWake() = default;
		virtual void wake() noexcept = 0;
	};

	struct HTTPTaskState
	{
		std::mutex mutex;
		std::condition_variable ready;
		std::weak_ptr<HTTPWake> worker;
		std::atomic<bool> canceled{ false };
		bool committing = false;
		HTTPProgress progress;
		Optional<HTTPResult> result;

		void publish(HTTPResult&& value);

		void publishFile(HTTPResult&& value, FilePath&& path, Optional<HTTPErrorCode> error, std::error_code cleanupError);
	};

	struct HTTPJob
	{
		HTTPRequest request;
		Optional<std::string> json;
		std::shared_ptr<HTTPTaskState> state;
		std::chrono::steady_clock::time_point deadline;

		[[nodiscard]]
		size_t uploadSize() const noexcept
		{
			return (json ? json->size() : request.body.size());
		}
	};
}
