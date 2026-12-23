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

# if SIV3D_PLATFORM(WINDOWS)

# include <latch>
# include <thread>

// Keep the Windows SDK's "typedef struct Color Color" from finding s3d::Color via the test PCH.
namespace ABI::Windows::UI { struct Color; }

# include <Siv3D/Notifications/NotificationHandler.hpp>

TEST_CASE("Notifications.Windows.responses")
{
	const auto queue = std::make_shared<s3d::detail::NotificationResponseQueue>();
	const s3d::detail::NotificationHandler handler{ queue, 42, { U"open", U"dismiss" } };
	const s3d::detail::NotificationHandler noActions{ queue, 43, {} };

	handler.toastActivated();
	handler.toastActivated(0);
	handler.toastActivated(1);
	handler.toastActivated(-1);
	handler.toastActivated(2);
	handler.toastActivated(L"reply");
	noActions.toastActivated(0);
	noActions.toastDismissed(WinToastLib::IWinToastHandler::UserCanceled);
	noActions.toastFailed();

	const auto responses = queue->extract();
	REQUIRE(responses.size() == 9);
	CHECK(queue->extract().isEmpty());
	CHECK(responses[0].id == 42);
	CHECK(responses[0].type == NotificationResponseType::DefaultActivated);
	CHECK(responses[1].type == NotificationResponseType::ActionActivated);
	CHECK(responses[1].actionID == U"open");
	CHECK(responses[2].type == NotificationResponseType::ActionActivated);
	CHECK(responses[2].actionID == U"dismiss");
	for (size_t i = 3; i <= 6; ++i)
	{
		CHECK(responses[i].type == NotificationResponseType::DefaultActivated);
		CHECK(responses[i].actionID.isEmpty());
	}
	CHECK(responses[6].id == 43);
	CHECK(responses[7].type == NotificationResponseType::Dismissed);
	CHECK(responses[8].type == NotificationResponseType::Failed);
}

TEST_CASE("Notifications.Windows.delayed_callbacks")
{
	auto queue = std::make_shared<s3d::detail::NotificationResponseQueue>();
	const std::weak_ptr lifetime = queue;
	const s3d::detail::NotificationHandler oldHandler{ queue, 1, { U"open" } };

	// WinToast still owns the old handler after the engine drops its queue.
	std::latch activated{ 1 };
	std::latch deliver{ 1 };
	std::jthread callback{ [&]
	{
		oldHandler.toastActivated(0);
		activated.count_down();
		deliver.wait();
		oldHandler.toastActivated();
		oldHandler.toastActivated(0);
		oldHandler.toastActivated(L"reply");
		oldHandler.toastDismissed(WinToastLib::IWinToastHandler::ApplicationHidden);
		oldHandler.toastFailed();
	} };

	activated.wait();
	const auto responses = queue->extract();
	queue.reset();
	deliver.count_down();
	callback.join();

	REQUIRE(responses.size() == 1);
	CHECK(responses[0].actionID == U"open");
	CHECK(lifetime.expired());
}

# endif
