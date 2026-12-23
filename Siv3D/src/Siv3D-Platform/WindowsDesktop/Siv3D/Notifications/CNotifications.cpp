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

# include "CNotifications.hpp"
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/EngineLog.hpp>
# include "NotificationHandler.hpp"

namespace s3d
{
	struct NotificationAction
	{
		// アクションの識別子
		String id;

		// アクションの表示名
		String label;
	};

	static const std::array<Array<NotificationAction>, 11> NotificationActionCategoryDefinitions =
	{{
		{{}},
		{ { U"open", U"Open" } },
		{ { U"open", U"Open" }, { U"dismiss", U"Dismiss" } },
		{ { U"ok", U"OK" } },
		{ { U"ok", U"OK" }, { U"cancel", U"Cancel" } },
		{ { U"yes", U"Yes" }, { U"no", U"No" } },
		{ { U"yes", U"Yes" }, { U"no", U"No" }, { U"cancel", U"Cancel" } },
		{ { U"accept", U"Accept" }, { U"decline", U"Decline" } },
		{ { U"accept", U"Accept" }, { U"decline", U"Decline" }, { U"later", U"Later" } },
		{ { U"retry", U"Retry" }, { U"cancel", U"Cancel" } },
		{ { U"view", U"View" }, { U"dismiss", U"Dismiss" } },
	}};

	using namespace WinToastLib;

	CNotifications::CNotifications()
		: m_responseQueue{ std::make_shared<detail::NotificationResponseQueue>() } {}

	CNotifications::~CNotifications()
	{
		LOG_SCOPED_DEBUG("CNotifications::~CNotifications()");

		// clear() does not wait for callbacks already in progress.
		m_responseQueue.reset();

		// Avoid initializing WinToast for the first time during shutdown.
		if (m_availability == NotificationAvailability::Available)
		{
			WinToast::instance()->clear();
		}
	}

	void CNotifications::init()
	{
		LOG_SCOPED_DEBUG("CNotifications::init()");
	}

	NotificationAvailability CNotifications::getAvailability()
	{
		if (not m_availability)
		{
			if (WinToast::isCompatible())
			{
				const std::wstring appName = FileSystem::BaseName(FileSystem::GetExecutablePath()).toWstr();
				WinToast::instance()->setAppName(appName);

				const auto aumi = WinToast::configureAUMI(L"Siv3D", appName, L"app");
				WinToast::instance()->setAppUserModelId(aumi);

				if (WinToast::instance()->initialize(nullptr))
				{
					m_availability = NotificationAvailability::Available;
				}
				else
				{
					m_availability = NotificationAvailability::Unavailable;
				}
			}
			else
			{
				m_availability = NotificationAvailability::Unavailable;
			}
		}

		return *m_availability;
	}

	void CNotifications::requestPermission() {}

	Optional<NotificationID> CNotifications::show(const NotificationRequest& request)
	{
		if (getAvailability() != NotificationAvailability::Available)
		{
			return none;
		}

		WinToastTemplate templ = WinToastTemplate(WinToastTemplate::ImageAndText02);

		if (request.imagePath && FileSystem::Exists(request.imagePath))
		{
			templ.setImagePath(Unicode::ToWstring(FileSystem::FullPath(request.imagePath)));
		}

		templ.setTextField(Unicode::ToWstring(request.title), WinToastTemplate::FirstLine);
		templ.setTextField(Unicode::ToWstring(request.body), WinToastTemplate::SecondLine);

		const auto& actions = NotificationActionCategoryDefinitions[FromEnum(request.actionCategory)];
		for (const auto& action : actions)
		{
			templ.addAction(Unicode::ToWstring(action.label));
		}

		templ.setAudioOption(request.playSound
			? WinToastLib::WinToastTemplate::AudioOption::Default
			: WinToastLib::WinToastTemplate::AudioOption::Silent);

		const NotificationID id = m_nextID.fetch_add(1);

		WinToast::WinToastError error = WinToast::NoError;
		auto* handler = new detail::NotificationHandler{ m_responseQueue, id,
			actions.map([](const NotificationAction& action) { return action.id; }) };

		const int64 platformID = WinToast::instance()->showToast(templ, handler, &error); // handler の所有権は WinToast に移る
		if (platformID == -1)
		{
			LOG_FAIL(fmt::format("Failed to display the notification. WinToast returned an error: {}", Unicode::FromWstring(WinToast::strerror(error))));
			return none;
		}

		{
			std::lock_guard lock{ m_mutex };
			m_entries.emplace(id, Entry{ .platformID = platformID });
		}

		return id;
	}

	void CNotifications::dismiss(const NotificationID id)
	{
		if (getAvailability() != NotificationAvailability::Available)
		{
			return;
		}

		int64 platformID = -1;
		{
			std::lock_guard lock{ m_mutex };

			if (const auto it = m_entries.find(id);
				it != m_entries.end())
			{
				platformID = it->second.platformID;
			}
			else
			{
				return;
			}
		}

		WinToast::instance()->hideToast(platformID);
	}

	void CNotifications::dismissAll()
	{
		if (getAvailability() != NotificationAvailability::Available)
		{
			return;
		}

		WinToast::instance()->clear();
	}

	Array<NotificationResponse> CNotifications::extractResponses()
	{
		return m_responseQueue->extract();
	}
}
