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

# include <Siv3D/Windows/Windows.hpp>
# include <CommCtrl.h>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Window/CWindow.hpp>
# include <Siv3D/Cursor/CCursor.hpp>
# include <Siv3D/CursorStyle/ICursorStyle.hpp>
# include <Siv3D/Keyboard/CKeyboard.hpp>
# include <Siv3D/Mouse/CMouse.hpp>
# include "../Siv3DMainHelper.hpp"

namespace s3d
{
	namespace
	{
		using detail::MessageBoxButtons;

		[[nodiscard]]
		MessageBoxResult RunTaskDialog(const HWND owner, const StringView title, const StringView text,
			const MessageBoxStyle style, const MessageBoxButtons buttons)
		{
			const std::wstring caption = Unicode::ToWstring(title);
			const std::wstring content = Unicode::ToWstring(text);

			TASKDIALOGCONFIG config{};
			config.cbSize = sizeof(config);
			config.hwndParent = owner;
			config.dwFlags = (owner ? TDF_POSITION_RELATIVE_TO_WINDOW : 0);
			config.pszWindowTitle = caption.c_str();
			config.pszContent = content.c_str();

			// With an empty caption TaskDialog supplies the executable name.
			if (caption.empty())
			{
				config.pfCallback = [](HWND dialog, UINT message, WPARAM, LPARAM, LONG_PTR) -> HRESULT
				{
					if (message == TDN_CREATED)
					{
						::SetWindowTextW(dialog, L"");
					}
					return S_OK;
				};
			}

			switch (style)
			{
			case MessageBoxStyle::Default: break;
			case MessageBoxStyle::Info:    config.pszMainIcon = TD_INFORMATION_ICON; break;
			case MessageBoxStyle::Warning: config.pszMainIcon = TD_WARNING_ICON; break;
			case MessageBoxStyle::Error:   config.pszMainIcon = TD_ERROR_ICON; break;
			}

			switch (buttons)
			{
			case MessageBoxButtons::Ok:
				config.dwCommonButtons = TDCBF_OK_BUTTON;
				config.dwFlags |= TDF_ALLOW_DIALOG_CANCELLATION;
				break;
			case MessageBoxButtons::OkCancel:
				config.dwCommonButtons = (TDCBF_OK_BUTTON | TDCBF_CANCEL_BUTTON);
				break;
			case MessageBoxButtons::YesNo:
				config.dwCommonButtons = (TDCBF_YES_BUTTON | TDCBF_NO_BUTTON);
				break;
			}

			int button = 0;
			if (FAILED(::TaskDialogIndirect(&config, &button, nullptr, nullptr)))
			{
				return MessageBoxResult::Failed;
			}

			switch (button)
			{
			case IDOK:     return MessageBoxResult::Ok;
			case IDCANCEL: return ((buttons == MessageBoxButtons::Ok) ? MessageBoxResult::Ok : MessageBoxResult::Cancel);
			case IDYES:    return MessageBoxResult::Yes;
			case IDNO:     return MessageBoxResult::No;
			default:       return MessageBoxResult::Failed;
			}
		}

		constexpr UINT ZOrderOnly = (SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	}

	void CWindow::restoreFullscreenTopmost()
	{
		// If another application is active, defer until the game regains focus.
		if (m_restoreTopmost && (not m_showingMessageBox) && m_osState.fullscreen
			&& (::GetForegroundWindow() == m_hWnd) && (not ::IsIconic(m_hWnd)))
		{
			m_restoreTopmost = (not ::SetWindowPos(m_hWnd, HWND_TOPMOST, 0, 0, 0, 0, ZOrderOnly));
		}
	}

	MessageBoxResult CWindow::showMessageBox(const StringView title, const StringView text,
		const MessageBoxStyle style, const MessageBoxButtons buttons)
	{
		// A restored game could cover a dialog opened without its minimized owner.
		if ((not ::IsWindow(m_hWnd)) || (not ::IsWindowEnabled(m_hWnd)) || ::IsIconic(m_hWnd))
		{
			return MessageBoxResult::Failed;
		}

		// A topmost owner also makes the dialog topmost over other applications.
		// Leave the fullscreen rectangle, saved placement and Scene untouched.
		if (m_osState.fullscreen && (::GetWindowLongW(m_hWnd, GWL_EXSTYLE) & WS_EX_TOPMOST))
		{
			if (not ::SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, ZOrderOnly))
			{
				return MessageBoxResult::Failed;
			}
			m_restoreTopmost = true;
		}

		auto* cursor = static_cast<CCursor*>(SIV3D_ENGINE(Cursor));
		m_showingMessageBox = true;
		const ScopeExit restore{ [this, cursor]
		{
			m_showingMessageBox = false;
			restoreFullscreenTopmost();
			cursor->restoreClipping();

			POINT pos{};
			RECT client{};
			if ((::GetForegroundWindow() == m_hWnd) && ::GetCursorPos(&pos)
				&& ::ScreenToClient(m_hWnd, &pos) && ::GetClientRect(m_hWnd, &client) && ::PtInRect(&client, pos))
			{
				SIV3D_ENGINE(CursorStyle)->onSetCursor();
			}
		} };

		cursor->suspendClipping();
		::SetCursor(::LoadCursorW(nullptr, IDC_ARROW));

		// Before the first frame keep the hidden game HWND out of the owner chain.
		const HWND owner = (::IsWindowVisible(m_hWnd) ? m_hWnd : nullptr);
		const auto result = RunTaskDialog(owner, title, text, style, buttons);
		if (result != MessageBoxResult::Failed)
		{
			static_cast<CKeyboard*>(SIV3D_ENGINE(Keyboard))->onDialogClosed();
			static_cast<CMouse*>(SIV3D_ENGINE(Mouse))->onDialogClosed();
		}
		return result;
	}

	MessageBoxResult detail::ShowNativeMessageBox(const StringView title, const StringView text,
		const MessageBoxStyle style, const MessageBoxButtons buttons)
	{
		MessageBoxResult result = MessageBoxResult::Failed;
		if (not RunModalOnWindowLoop([&]
		{
			result = static_cast<CWindow*>(SIV3D_ENGINE(Window))->showMessageBox(title, text, style, buttons);
		}))
		{
			return MessageBoxResult::Failed;
		}
		return result;
	}
}
