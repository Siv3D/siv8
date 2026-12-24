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

# include "WindowProc.hpp"
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/UserAction.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Cursor/ICursor.hpp>
# include <Siv3D/CursorStyle/ICursorStyle.hpp>
# include <Siv3D/Mouse/CMouse.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/UserAction/IUserAction.hpp>
# include <Siv3D/Pentablet/IPentablet.hpp>
# include <Siv3D/DragDrop/CDragDrop.hpp>
# include "CWindow.hpp"
# include <windowsx.h>
# include <ThirdParty/Wintab/WINTAB.H>

namespace s3d
{
	namespace
	{
		// Owned by the HWND thread. The worker waits for this thread to leave
		// all nested message loops and disable callbacks before releasing components.
		bool g_callbacksEnabled = false;
		bool g_beginDragPending = false;
	}

	void SetWindowCallbacksEnabled(const bool enabled) noexcept
	{
		g_callbacksEnabled = enabled;
		g_beginDragPending = false;
	}

	void ProcessPendingDrag() noexcept
	{
		if (not std::exchange(g_beginDragPending, false))
		{
			return;
		}

		// Preparation can throw after the asynchronous request has been accepted.
		// Keep the pump alive so the worker can still shut down.
		try
		{
			static_cast<CDragDrop*>(SIV3D_ENGINE(DragDrop))->process();
		}
		catch (const std::exception& error)
		{
			::OutputDebugStringA(error.what());
		}
	}

	LRESULT CALLBACK WindowProc(const HWND hWnd, const UINT message, const WPARAM wParam, LPARAM lParam)
	{
		auto* pWindow = reinterpret_cast<CWindow*>(::GetWindowLongPtrW(hWnd, GWLP_USERDATA));
		if (message == WM_NCCREATE)
		{
			pWindow = static_cast<CWindow*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
			::SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pWindow));
			pWindow->attach(hWnd);
		}

		// Do not wrap WM_SYSCOMMAND/DefWindowProc's modal move/size loop:
		// each notification in that loop must remain available to the next frame.
		const bool stateUpdate = (pWindow && ((message == WM_WINDOWPOSCHANGED) || (message == WM_MOVE) || (message == WM_SIZE)
			|| (message == WM_DPICHANGED) || (message == WM_SETFOCUS) || (message == WM_KILLFOCUS)
			|| (message == WM_ENTERSIZEMOVE) || (message == WM_EXITSIZEMOVE)));
		if (stateUpdate) { pWindow->beginStateUpdate(); }
		const ScopeExit finishStateUpdate{ [=]
		{
			if (stateUpdate) { pWindow->endStateUpdate(); }
		} };

		if ((message == WindowThreadMessage) && pWindow)
		{
			pWindow->dispatchCommand(*reinterpret_cast<WindowThreadCommand*>(lParam));
			return TRUE; // Accepted, possibly deferred until the outer state update commits.
		}
		if (message == WM_NCDESTROY)
		{
			::SetWindowLongPtrW(hWnd, GWLP_USERDATA, 0);
		}

		const bool engineAvailable = (pWindow && g_callbacksEnabled);

		switch (message)
		{
		case BeginDragMessage:
			{
				// A nested Win32 loop may dispatch this message while a window
				// command is still on the stack. Start DoDragDrop at the outer pump.
				g_beginDragPending = engineAvailable;
				return 0;
			}
		case WM_DESTROY:
			{
				LOG_DEBUG("WM_DESTROY");

				::PostQuitMessage(0);

				return 0;
			}
		case WM_MOVE:
			{
				LOG_DEBUG("WM_MOVE");

				if (pWindow)
				{
					pWindow->onBoundsUpdate();
				}

				return 0;
			}
		case WM_SIZE:
			{
				LOG_DEBUG("WM_SIZE");

				if (pWindow)
				{
					pWindow->onBoundsUpdate();

					const bool minimized = (wParam == SIZE_MINIMIZED);
					const bool maximized = ((wParam == SIZE_MAXIMIZED) || (pWindow->getOSState().maximized && (wParam != SIZE_RESTORED)));
					pWindow->onResize(minimized, maximized);

					const Size frameBufferSize{ LOWORD(lParam), HIWORD(lParam) };
					pWindow->onFrameBufferResize(frameBufferSize);
				}

				return 0;
			}
		case WM_ACTIVATEAPP:
			{
				if (engineAvailable && (not wParam) && pWindow->isShowingMessageBox() && ::IsWindowVisible(hWnd))
				{
					SIV3D_ENGINE(UserAction)->reportUserActions(UserAction::WindowDeactivated);
				}

				break;
			}
		case WM_SETFOCUS:
			{
				LOG_DEBUG("WM_SETFOCUS");

				if (engineAvailable)
				{
					pWindow->onFocus(true);
				}

				break;
			}
		case WM_KILLFOCUS:
			{
				LOG_DEBUG("WM_KILLFOCUS");

				if (engineAvailable)
				{
					pWindow->onFocus(false);
				}

				break;
			}
		case WM_CLOSE:
			{
				LOG_DEBUG("WM_CLOSE");

				if (engineAvailable)
				{
					SIV3D_ENGINE(UserAction)->reportUserActions(UserAction::CloseButtonClicked);
				}

				return 0; // WM_DESTROY を発生させない
			}
		case WM_ERASEBKGND:
			{
				return true;
			}
		case WM_SETCURSOR:
		{
			if (engineAvailable)
			{
				if (const uint32 hitTest = (lParam & 0xFFFF);
					(hitTest == HTCLIENT))
				{
					if (pWindow->isShowingMessageBox())
					{
						::SetCursor(::LoadCursorW(nullptr, IDC_ARROW));
					}
					else
					{
						SIV3D_ENGINE(CursorStyle)->onSetCursor();
					}

					return 1;
				}
			}

			break;
		}
		case WM_GETMINMAXINFO:
			{
				if (pWindow)
				{
					const Size minSize = pWindow->getMinTrackSize();
					
					LPMINMAXINFO pMinMaxInfo = reinterpret_cast<LPMINMAXINFO>(lParam);
					pMinMaxInfo->ptMinTrackSize.x = minSize.x;
					pMinMaxInfo->ptMinTrackSize.y = minSize.y;
				}

				break;
			}
		case WM_SYSKEYDOWN:
			{
				if (pWindow && (wParam == VK_RETURN) && (HIWORD(lParam) & KF_ALTDOWN))
				{
					if (not (HIWORD(lParam) & KF_REPEAT))
					{
						pWindow->requestToggleFullscreen();
					}
					return 0;
				}

				break;
			}
		case WM_SYSKEYUP:
			{
				break;
			}
		//case WM_KEYDOWN:
		//	{
		//		LOG_VERBOSE(U"WM_KEYDOWN");

				//if (engineAvailable)
				//{
				//	const bool repeatFlag = ((HIWORD(lParam) & KF_REPEAT) == KF_REPEAT);

				//	if (not repeatFlag)
				//	{
				//		static_cast<CKeyboard*>(SIV3D_ENGINE(Keyboard))->onKeyEvent(static_cast<uint8>(wParam), true, false);
				//	}
				//}

		//		break;
		//	}
		//case WM_KEYUP:
		//	{
				//if (engineAvailable)
				//{
				//	static_cast<CKeyboard*>(SIV3D_ENGINE(Keyboard))->onKeyEvent(static_cast<uint8>(wParam), false, true);
				//}

		//		break;
		//	}
		case WM_SYSCOMMAND:
			{
				LOG_DEBUG("WM_SYSCOMMAND");

				switch (wParam & 0xffF0)
				{
				case SC_SCREENSAVE:
				case SC_MONITORPOWER:
				case SC_KEYMENU:
					return 0;
				}

				break;
			}
		case WM_DISPLAYCHANGE:
			{
				LOG_DEBUG("WM_DISPLAYCHANGE");

				return true;
			}
		//case WM_CHAR:
		//	{
		//		LOG_DEBUG("WM_CHAR");
	
				//if (engineAvailable)
				//{
				//	if (auto p = SIV3D_ENGINE(TextInput))
				//	{
				//		p->pushChar(static_cast<uint32>(wParam));
				//	}
				//}

		//		return 0;
		//	}
		//case WM_UNICHAR:
		//	{
		//		LOG_DEBUG("WM_UNICHAR");

		//		if (wParam == UNICODE_NOCHAR)
		//		{
		//			return true;
		//		}

				//if (engineAvailable)
				//{
				//	if (auto p = SIV3D_ENGINE(TextInput))
				//	{
				//		p->pushChar(static_cast<uint32>(wParam));
				//	}
				//}
			
		//		return 0;
		//	}
		case WM_DEVICECHANGE:
			{
				LOG_DEBUG(fmt::format("WM_DEVICECHANGE {:#X}", wParam));

				//if (engineAvailable)
				//{
				//	if (wParam == DBT_DEVICEARRIVAL)
				//	{
				//		LOG_DEBUG("WM_DEVICECHANGE (DBT_DEVICEARRIVAL)");

				//		if (CSystem* system = static_cast<CSystem*>(SIV3D_ENGINE(System)))
				//		{
				//			system->onDeviceChange();
				//		}

				//		const DEV_BROADCAST_HDR* dbh = reinterpret_cast<DEV_BROADCAST_HDR*>(lParam);

				//		if (dbh && (dbh->dbch_devicetype == DBT_DEVTYP_DEVICEINTERFACE))
				//		{
				//			static_cast<CGamepad*>(SIV3D_ENGINE(Gamepad))->detectJoystickConnection();
				//		}
				//	}
				//	else if (wParam == DBT_DEVICEREMOVECOMPLETE)
				//	{
				//		LOG_DEBUG("WM_DEVICECHANGE (DBT_DEVICEREMOVECOMPLETE)");

				//		if (CSystem* system = static_cast<CSystem*>(SIV3D_ENGINE(System)))
				//		{
				//			system->onDeviceChange();
				//		}

				//		const DEV_BROADCAST_HDR* dbh = reinterpret_cast<DEV_BROADCAST_HDR*>(lParam);

				//		if (dbh && (dbh->dbch_devicetype == DBT_DEVTYP_DEVICEINTERFACE))
				//		{
				//			static_cast<CGamepad*>(SIV3D_ENGINE(Gamepad))->detectJoystickDisconnection();
				//		}
				//	}
				//}

				break;
			}
		case WM_MOUSEMOVE:
			{
				if (engineAvailable)
				{
					const Point rawClientPos{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
					SIV3D_ENGINE(Cursor)->updateHighTemporalResolutionCursorPos(rawClientPos);
				}
				
				break;
			}
		case WM_MOUSEWHEEL:
			{
				if (engineAvailable)
				{
					SIV3D_ENGINE(Mouse)->onScroll(0, static_cast<short>(HIWORD(wParam)) / -double(WHEEL_DELTA));
				}
		
				return 0;
			}
		case WM_MOUSEHWHEEL:
			{
				if (engineAvailable)
				{
					SIV3D_ENGINE(Mouse)->onScroll(static_cast<short>(HIWORD(wParam)) / double(WHEEL_DELTA), 0);
				}

				return 0;
			}
		case WM_ENTERSIZEMOVE:
			{
				LOG_DEBUG("WM_ENTERSIZEMOVE");
		
				if (pWindow)
				{
					pWindow->onEnterSizeMove();
				}

				break;
			}
		case WM_EXITSIZEMOVE:
			{
				LOG_DEBUG("WM_EXITSIZEMOVE");

				if (pWindow)
				{
					pWindow->onExitSizeMove();
				}

				break;
			}
		case WM_TOUCH:
			{
				if (engineAvailable)
				{
					if (const size_t num_inputs = LOWORD(wParam))
					{
						Array<TOUCHINPUT> touchInputs(num_inputs);

						if (::GetTouchInputInfo(reinterpret_cast<HTOUCHINPUT>(lParam),
							static_cast<uint32>(touchInputs.size()), touchInputs.data(),
							sizeof(TOUCHINPUT)))
						{
							if (auto pMouse = static_cast<CMouse*>(SIV3D_ENGINE(Mouse)))
							{
								pMouse->onTouchInput(touchInputs);
							}

							::CloseTouchInputHandle(reinterpret_cast<HTOUCHINPUT>(lParam));

							return 0;
						}
					}
				}

				break;
			}
		case WM_DPICHANGED:
			{
				LOG_DEBUG("WM_DPICHANGED");
				
				if (pWindow)
				{
					const uint32 newDPI = HIWORD(wParam);
					const RECT* rect = reinterpret_cast<const RECT*>(lParam);
					pWindow->onDPIChange(newDPI, Point{ rect->left, rect->top });
				}

				return true;
			}
		case WT_PROXIMITY:
			{
				LOG_DEBUG("WT_PROXIMITY");

				if (const bool hwProxChanged = (HIWORD(lParam) != 0))
				{
					const bool inProximity = (LOWORD(lParam) != 0);

					if (engineAvailable)
					{
						SIV3D_ENGINE(Pentablet)->onProximity(inProximity, unspecified);
					}
				}

				break;
			}
		}

		return ::DefWindowProcW(hWnd, message, wParam, lParam);
	}
}
