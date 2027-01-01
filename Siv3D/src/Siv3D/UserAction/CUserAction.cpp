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

# include "CUserAction.hpp"
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	namespace
	{
		static void LogTermination(const uint32 triggeredActions)
		{
			if (triggeredActions & UserAction::CloseButtonClicked)
			{
				LOG_INFO("🚪 System::Update(): `UserAction::CloseButtonClicked` has occurred");
			}
			else if (triggeredActions & UserAction::EscapeKeyDown)
			{
				LOG_INFO("🚪 System::Update(): `UserAction::EscapeKeyDown` has occurred");
			}
			else if (triggeredActions & UserAction::WindowDeactivated)
			{
				LOG_INFO("🚪 System::Update(): `UserAction::WindowDeactivated` has occurred");
			}
			else if (triggeredActions & UserAction::AnyKeyDown)
			{
				LOG_INFO("🚪 System::Update(): `UserAction::AnyKeyDown` has occurred");
			}
			else if (triggeredActions & UserAction::MouseButtonDown)
			{
				LOG_INFO("🚪 System::Update(): `UserAction::MouseButtonDown` has occurred");
			}
			else if (triggeredActions & UserAction::SystemExitCalled)
			{
				LOG_INFO("🚪 System::Update(): System::Exit() has called");
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTerminationTriggers
	//
	////////////////////////////////////////////////////////////////

	void CUserAction::setTerminationTriggers(const uint32 userActionFlags) noexcept
	{
		m_terminationTriggers = userActionFlags;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getTerminationTriggers
	//
	////////////////////////////////////////////////////////////////

	uint32 CUserAction::getTerminationTriggers() noexcept
	{
		return m_terminationTriggers;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getPreviousUserActions
	//
	////////////////////////////////////////////////////////////////

	uint32 CUserAction::getPreviousUserActions() noexcept
	{
		return m_previousUserActions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	reportUserActions
	//
	////////////////////////////////////////////////////////////////

	void CUserAction::reportUserActions(const uint32 userActions) noexcept
	{
		m_currentUserActions.fetch_or(userActions);
	}

	////////////////////////////////////////////////////////////////
	//
	//	pollTermination
	//
	////////////////////////////////////////////////////////////////

	TerminationAction CUserAction::pollTermination(const bool textInputActive) noexcept
	{
		m_previousUserActions = m_currentUserActions.exchange(UserAction::NoAction);

		const uint32 ignored = (textInputActive ? (UserAction::AnyKeyDown | UserAction::EscapeKeyDown) : 0u);
		const uint32 triggeredActions = (m_previousUserActions & (UserAction::SystemExitCalled | (m_terminationTriggers & ~ignored)));

		if (not triggeredActions)
		{
			return TerminationAction::None;
		}

		LogTermination(triggeredActions);

		// 明示的な終了と同時にウィンドウを閉じた場合などは、従来どおり直ちに終了する。
		return ((triggeredActions == UserAction::SystemExitCalled) ? TerminationAction::AfterFrame : TerminationAction::Immediate);
	}
}
