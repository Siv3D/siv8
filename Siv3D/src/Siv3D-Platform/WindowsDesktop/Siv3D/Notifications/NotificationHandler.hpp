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
# include <mutex>
# include <utility>
# include <Siv3D/Array.hpp>
# include <Siv3D/NotificationResponse.hpp>
# include <Siv3D/Windows/Windows.hpp>
# include <ThirdParty/WinToast/wintoastlib.h>

namespace s3d::detail
{
	class NotificationResponseQueue
	{
	public:

		void push(NotificationResponse response)
		{
			std::lock_guard lock{ m_mutex };
			m_responses.push_back(std::move(response));
		}

		[[nodiscard]]
		Array<NotificationResponse> extract()
		{
			std::lock_guard lock{ m_mutex };
			return std::exchange(m_responses, {});
		}

	private:

		std::mutex m_mutex;
		Array<NotificationResponse> m_responses;
	};

	// WinToast can retain the handler past engine shutdown. Callbacks must not use engine services, including Logger.
	class NotificationHandler final : public WinToastLib::IWinToastHandler
	{
	public:

		NotificationHandler(const std::shared_ptr<NotificationResponseQueue>& queue, const NotificationID id, Array<String> actionIDs)
			: m_queue{ queue }
			, m_id{ id }
			, m_actionIDs{ std::move(actionIDs) } {}

		void toastActivated() const override
		{
			enqueue(NotificationResponseType::DefaultActivated);
		}

		void toastActivated(const int actionIndex) const override
		{
			if ((0 <= actionIndex) && (static_cast<size_t>(actionIndex) < m_actionIDs.size()))
			{
				enqueue(NotificationResponseType::ActionActivated, m_actionIDs[actionIndex]);
			}
			else
			{
				toastActivated();
			}
		}

		void toastActivated(std::wstring) const override
		{
			toastActivated();
		}

		void toastDismissed(WinToastDismissalReason) const override
		{
			enqueue(NotificationResponseType::Dismissed);
		}

		void toastFailed() const override
		{
			enqueue(NotificationResponseType::Failed);
		}

	private:

		std::weak_ptr<NotificationResponseQueue> m_queue;
		NotificationID m_id;
		Array<String> m_actionIDs;

		void enqueue(const NotificationResponseType type, const String& actionID = {}) const
		{
			if (const auto queue = m_queue.lock())
			{
				queue->push({ m_id, type, actionID });
			}
		}
	};
}
