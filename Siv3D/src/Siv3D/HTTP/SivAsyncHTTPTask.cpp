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

# include "HTTPTask.hpp"

namespace s3d
{
	void detail::HTTPTaskState::publish(HTTPResult&& value)
	{
		{
			// 結果の確定と中止の受理を同じロックで直列化する。
			const std::lock_guard lock{ mutex };
			if (canceled)
			{
				if (value)
				{
					result.emplace(unexpect, HTTPError{ HTTPErrorCode::Canceled, HTTPErrorStage::Transfer, value->getStatusCode(), std::move(value->m_headers) });
				}
				else
				{
					value.error().code = HTTPErrorCode::Canceled;
					result.emplace(std::move(value));
				}
			}
			else
			{
				result.emplace(std::move(value));
			}
		}

		ready.notify_one();
	}

	void detail::HTTPTaskState::publishFile(HTTPResult&& value, FilePath&& path, const Optional<HTTPErrorCode> error, const std::error_code cleanupError)
	{
		if (value && error)
		{
			value = Err{ HTTPError{ *error, HTTPErrorStage::Output, value->getStatusCode(), std::move(value->m_headers) } };
		}
		if (value)
		{
			value->m_savedPath = std::move(path);
		}
		else
		{
			value.error().cleanupError = cleanupError;
		}
		publish(std::move(value));
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	AsyncHTTPTask::~AsyncHTTPTask()
	{
		cancel();
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	AsyncHTTPTask& AsyncHTTPTask::operator =(AsyncHTTPTask&& other) noexcept
	{
		if (this != &other)
		{
			cancel();
			m_state = std::move(other.m_state);
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isValid
	//
	////////////////////////////////////////////////////////////////

	bool AsyncHTTPTask::isValid() const noexcept
	{
		return static_cast<bool>(m_state);
	}

	////////////////////////////////////////////////////////////////
	//
	//	status
	//
	////////////////////////////////////////////////////////////////

	AsyncTaskStatus AsyncHTTPTask::status() const noexcept
	{
		if (not m_state)
		{
			return AsyncTaskStatus::Invalid;
		}

		const std::lock_guard lock{ m_state->mutex };
		return (m_state->result ? AsyncTaskStatus::Ready : AsyncTaskStatus::Running);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isReady
	//
	////////////////////////////////////////////////////////////////

	bool AsyncHTTPTask::isReady() const noexcept
	{
		return (status() == AsyncTaskStatus::Ready);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getProgress
	//
	////////////////////////////////////////////////////////////////

	HTTPProgress AsyncHTTPTask::getProgress() const noexcept
	{
		if (not m_state)
		{
			return {};
		}

		const std::lock_guard lock{ m_state->mutex };
		return m_state->progress;
	}

	////////////////////////////////////////////////////////////////
	//
	//	cancel
	//
	////////////////////////////////////////////////////////////////

	void AsyncHTTPTask::cancel() noexcept
	{
		if (not m_state)
		{
			return;
		}

		{
			const std::lock_guard lock{ m_state->mutex };
			if (m_state->result || m_state->committing || m_state->canceled.exchange(true))
			{
				return;
			}
		}

		if (const auto worker = m_state->worker.lock())
		{
			worker->wake();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	get
	//
	////////////////////////////////////////////////////////////////

	HTTPResult AsyncHTTPTask::get()
	{
		if (not m_state)
		{
			return Err{ HTTPError{ HTTPErrorCode::InvalidRequest, HTTPErrorStage::Request } };
		}

		const auto state = std::move(m_state);
		std::unique_lock lock{ state->mutex };
		state->ready.wait(lock, [&] { return state->result.has_value(); });
		return std::move(*state->result);
	}
}
