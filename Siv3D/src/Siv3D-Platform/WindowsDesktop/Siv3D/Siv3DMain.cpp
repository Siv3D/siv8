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

# include <atomic>
# include <Siv3D/Common.hpp>
# include <Siv3D/AsyncTask.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/System/CSystem.hpp>
# include <Siv3D/Window/CWindow.hpp>
# include <Siv3D/CursorStyle/CCursorStyle.hpp>
# include <Siv3D/DragDrop/CDragDrop.hpp>
# include <Siv3D/TextInput/CTextInput.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Windows/Windows.hpp>
# include <Siv3D/FreestandingMessageBox/FreestandingMessageBox.hpp>
# include <Siv3D/System/ExitCode.hpp>
# include "Siv3DMainHelper.hpp"

// The window thread creates/destroys the HWND and pumps messages while the
// engine thread initializes Direct3D, runs Main(), and releases the engine.

namespace s3d
{
	namespace
	{
		thread_local bool g_inMain = false;

		// Only the engine thread submits commands, one at a time.
		// Unlike SendMessage, this handoff cannot reenter a nested Win32/OLE loop.
		HANDLE g_windowEvent = nullptr;
		std::atomic<WindowThreadCommand*> g_windowCommand = nullptr;

		template <class F>
		void RunOnWindowLoop(F function)
		{
			auto command = WindowThreadCommand::Make(function);
			g_windowCommand.store(&command);
			::SetEvent(g_windowEvent);
			command.wait();
			if (command.exception) { std::rethrow_exception(command.exception); }
		}

		////////////////////////////////////////////////////////////////
		//
		//	MainThread
		//
		////////////////////////////////////////////////////////////////

		static bool MainThread()
		{
			// An event with no command means the worker is done, including early failures.
			const ScopeExit finished{ [] { ::SetEvent(g_windowEvent); } };

			if (FAILED(::CoInitializeEx(nullptr, COINIT_MULTITHREADED)))
			{
				::OutputDebugStringW(L"CoInitializeEx() failed\n");
				FreestandingMessageBox::ShowError("CoInitializeEx() failed");
				return false;
			}

			ScopeExit coUninitialize = [] { ::CoUninitialize(); };

			try
			{
				Siv3DEngine engine;

				if (auto pCSystem = dynamic_cast<CSystem*>(SIV3D_ENGINE(System)))
				{
					pCSystem->preInit();
				}

				auto* dragDrop = static_cast<CDragDrop*>(SIV3D_ENGINE(DragDrop));
				const ScopeExit stopCallbacks{ [dragDrop]
				{
					dragDrop->requestShutdown();
					// Let a nested move, resize, menu or OLE loop unwind before
					// waiting for acknowledgment from the outer pump.
					if (const HWND hWnd = static_cast<HWND>(SIV3D_ENGINE(Window)->getHandle()))
					{
						::SendNotifyMessageW(hWnd, WM_CANCELMODE, 0, 0);
					}
					RunOnWindowLoop([dragDrop]
					{
						SetWindowCallbacksEnabled(false);
						static_cast<CTextInput*>(SIV3D_ENGINE(TextInput))->shutdownOnWindowThread();
						dragDrop->shutdownOnWindowThread();
						static_cast<CCursorStyle*>(SIV3D_ENGINE(CursorStyle))->shutdownOnWindowThread();
					});
				} };

				RunOnWindowLoop([dragDrop]
				{
					SIV3D_ENGINE(Window)->init();
					static_cast<CTextInput*>(SIV3D_ENGINE(TextInput))->initOnWindowThread();
					dragDrop->initOnWindowThread();
				});

				SIV3D_ENGINE(System)->init();
				RunOnWindowLoop([] { SetWindowCallbacksEnabled(true); });
				g_inMain = true;
				const ScopeExit leaveMain{ [] { g_inMain = false; } };
				MainSEH();
				return true;
			}
			catch (const std::exception& error)
			{
				::OutputDebugStringW((Unicode::ToWstring(error.what()) + L'\n').c_str());
				FreestandingMessageBox::ShowError(error.what());
				return false;
			}
		}
	}

	bool RunModalOnWindowLoop(const FunctionRef<void()> show)
	{
		if (not g_inMain)
		{
			return false;
		}

		RunOnWindowLoop(show);
		return true;
	}

	void RequestWindowDestruction(CWindow& window)
	{
		// A native menu may have opened while the renderer was shutting down.
		::SendNotifyMessageW(static_cast<HWND>(window.getHandle()), WM_CANCELMODE, 0, 0);
		RunOnWindowLoop([&window] { window.destroy(); });
	}

	namespace detail::init
	{
		void InitCommandLines(int32 argc, char** argv);
	}
}

////////////////////////////////////////////////////////////////
//
//	WinMain
//
////////////////////////////////////////////////////////////////

// Windows アプリケーションのエントリーポイント | Entry point for Windows applications
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	using namespace s3d;

	detail::init::InitCommandLines(__argc, __argv);

	SetWorkingDirectory();

	if (not WinMainInit())
	{
		return -1;
	}

	ScopeExit cleanup = [] { WinMainExit(); };

	g_windowEvent = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
	if (not g_windowEvent)
	{
		::OutputDebugStringW(L"CreateEventW() failed\n");
		return -1;
	}
	const ScopeExit closeEvent{ [] { ::CloseHandle(g_windowEvent); } };
	AsyncTask<bool> mainThread = Async(MainThread);

	// DXGI may send synchronous messages during both initialization and teardown.
	// MWMO_INPUTAVAILABLE also wakes for the remainder of a bounded pump batch.
	for (;;)
	{
		DWORD result = ::MsgWaitForMultipleObjectsEx(1, &g_windowEvent, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
		if (result == WAIT_FAILED)
		{
			// Keep servicing the worker even if USER32 cannot wait on the queue.
			result = ::WaitForSingleObject(g_windowEvent, 1);
		}
		if (result == WAIT_OBJECT_0)
		{
			auto* command = g_windowCommand.exchange(nullptr);
			if (not command) { break; }
			command->execute();
			command->complete();
		}
		else
		{
			PumpMessages();
			ProcessPendingDrag();
		}
	}

	return (mainThread.get() ? GetExitCode() : -1);
}
