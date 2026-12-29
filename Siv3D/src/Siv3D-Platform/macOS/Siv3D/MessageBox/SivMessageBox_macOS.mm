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

# include <Siv3D/MessageBox/MessageBoxDetail.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/UserAction.hpp>
# include <Siv3D/CursorStyle/ICursorStyle.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Keyboard/CKeyboard.hpp>
# include <Siv3D/Mouse/CMouse.hpp>
# include <Siv3D/UserAction/IUserAction.hpp>
# include <Siv3D/Window/CWindow.hpp>
# import <AppKit/AppKit.h>

namespace s3d
{
	namespace
	{
		using detail::MessageBoxButtons;

		[[nodiscard]]
		NSModalResponse RunModal(NSAlert* alert)
		{
			if (NSApp.active)
			{
				return [alert runModal];
			}

			// At startup the first panel can precede application activation.
			// Request it once from the modal loop, never on subsequent app switches.
			NSTimer* activate = [NSTimer timerWithTimeInterval:0 repeats:NO
				block:^(NSTimer*) { [NSApp activate]; }];
			[NSRunLoop.mainRunLoop addTimer:activate forMode:NSModalPanelRunLoopMode];
			const ScopeExit cancel{ [activate] { [activate invalidate]; } };
			return [alert runModal];
		}

		void PositionAlert(NSWindow* panel, NSWindow* owner)
		{
			// AppKit positions the alert when it becomes key. Correct a different
			// display using live desktop points, including after display changes.
			NSScreen* screen = owner.screen;
			if (not screen)
			{
				screen = NSScreen.mainScreen;
			}
			if (not screen)
			{
				[NSApp stopModalWithCode:NSModalResponseAbort];
				return;
			}

			const NSRect area = screen.visibleFrame;
			if ((panel.screen != screen) || (not NSContainsRect(area, panel.frame)))
			{
				const NSPoint origin = NSMakePoint((NSMidX(area) - NSWidth(panel.frame) / 2),
					(NSMidY(area) - NSHeight(panel.frame) / 2));
				[panel setFrameOrigin:origin];
			}
		}

		[[nodiscard]]
		NSModalResponse ShowAlert(NSAlert* alert)
		{
			auto* window = (Siv3DEngine::isAvailable() ? static_cast<CWindow*>(SIV3D_ENGINE(Window)) : nullptr);
			auto* handle = (window ? static_cast<GLFWwindow*>(window->getHandle()) : nullptr);
			if (not handle)
			{
				// FreestandingMessageBox can run before GLFW or the engine exists.
				return RunModal(alert);
			}

			NSWindow* owner = ::glfwGetCocoaWindow(handle);
			NSWindow* panel = alert.window;
			if ((not owner) || owner.miniaturized || NSApp.modalWindow)
			{
				return NSModalResponseAbort;
			}

			const int32 autoIconify = ::glfwGetWindowAttrib(handle, GLFW_AUTO_ICONIFY);
			::glfwSetWindowAttrib(handle, GLFW_AUTO_ICONIFY, GLFW_FALSE);
			window->beginMessageBox();
			::glfwSetCursor(handle, nullptr);
			[[NSCursor arrowCursor] set];

			NSNotificationCenter* center = NSNotificationCenter.defaultCenter;
			id focus = [center addObserverForName:NSWindowDidBecomeKeyNotification object:panel queue:nil
				usingBlock:^(NSNotification*) { PositionAlert(panel, owner); }];
			id screens = [center addObserverForName:NSApplicationDidChangeScreenParametersNotification object:NSApp queue:nil
				usingBlock:^(NSNotification*) { PositionAlert(panel, owner); }];
			id deactivate = [center addObserverForName:NSApplicationDidResignActiveNotification object:NSApp queue:nil
				usingBlock:^(NSNotification*)
			{
				SIV3D_ENGINE(UserAction)->reportUserActions(UserAction::WindowDeactivated);
			}];
			// Avoid leaving Main() waiting for a modal response while the game window is minimized.
			id minimize = [center addObserverForName:NSWindowDidMiniaturizeNotification object:owner queue:nil
				usingBlock:^(NSNotification*) { [NSApp stopModalWithCode:NSModalResponseAbort]; }];

			// The Quit menu item is disabled in the nested AppKit event loop.
			// Leave the close flag for CWindow::update(), including native Quit requests.
			const auto previousClose = ::glfwSetWindowCloseCallback(handle, [](GLFWwindow*)
			{
				[NSApp stopModalWithCode:NSModalResponseAbort];
			});
			id quit = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event)
			{
				const auto modifiers = (NSEventModifierFlagCommand | NSEventModifierFlagControl
					| NSEventModifierFlagOption | NSEventModifierFlagShift);
				if ((NSApp.modalWindow == panel) && ((event.modifierFlags & modifiers) == NSEventModifierFlagCommand)
					&& [event.charactersIgnoringModifiers.lowercaseString isEqualToString:@"q"])
				{
					::glfwSetWindowShouldClose(handle, GLFW_TRUE);
					[NSApp stopModalWithCode:NSModalResponseAbort];
					return nil;
				}
				return event;
			}];

			const ScopeExit restore{ [=]
			{
				[NSEvent removeMonitor:quit];
				::glfwSetWindowCloseCallback(handle, previousClose);
				[center removeObserver:minimize];
				[center removeObserver:deactivate];
				[center removeObserver:screens];
				[center removeObserver:focus];
				::glfwSetWindowAttrib(handle, GLFW_AUTO_ICONIFY, autoIconify);
				window->endMessageBox();
				static_cast<CKeyboard*>(SIV3D_ENGINE(Keyboard))->onDialogClosed();
				static_cast<CMouse*>(SIV3D_ENGINE(Mouse))->onDialogClosed();
			} };

			return RunModal(alert);
		}
	}

	void CWindow::beginMessageBox()
	{
		m_showingMessageBox = true;
		NSWindow* owner = ::glfwGetCocoaWindow(m_glfwWindow);
		if (::glfwGetWindowMonitor(m_glfwWindow) && (NSNormalWindowLevel < owner.level))
		{
			m_fullscreenLevelToRestore = owner.level;
			owner.level = NSNormalWindowLevel;
		}
	}

	void CWindow::endMessageBox()
	{
		NSWindow* owner = ::glfwGetCocoaWindow(m_glfwWindow);
		if (NSApp.active && owner.visible && (not owner.miniaturized))
		{
			[owner makeKeyAndOrderFront:nil];
			SIV3D_ENGINE(CursorStyle)->onSetCursor();
		}
		m_showingMessageBox = false;
		restoreFullscreenLevel();
	}

	void CWindow::restoreFullscreenLevel()
	{
		if (m_showingMessageBox || (not m_fullscreenLevelToRestore))
		{
			return;
		}

		// GLFW detaches a disconnected monitor. Never raise a restored window
		// or cover another application if the modal loop ended while inactive.
		if (not ::glfwGetWindowMonitor(m_glfwWindow))
		{
			m_fullscreenLevelToRestore = 0;
			return;
		}

		NSWindow* owner = ::glfwGetCocoaWindow(m_glfwWindow);
		if (owner.keyWindow)
		{
			owner.level = std::exchange(m_fullscreenLevelToRestore, 0);
		}
	}

	MessageBoxResult detail::ShowNativeMessageBox(const StringView title, const StringView text, const MessageBoxStyle style, const MessageBoxButtons buttons)
	{
		@autoreleasepool
		{
			if (not [NSThread isMainThread])
			{
				return MessageBoxResult::Failed;
			}

			// This path is also used for errors before the game window exists.
			[NSApplication sharedApplication];
			NSAlert* alert = [[[NSAlert alloc] init] autorelease];
			NSString* heading = [NSString stringWithUTF8String:Unicode::ToUTF8(title).c_str()];
			NSString* body = [NSString stringWithUTF8String:Unicode::ToUTF8(text).c_str()];

			if ((alert == nil) || (heading == nil) || (body == nil))
			{
				return MessageBoxResult::Failed;
			}

			[alert setMessageText:heading];
			[alert setInformativeText:body];

			switch (style)
			{
			case MessageBoxStyle::Default:
			case MessageBoxStyle::Info:
				[alert setAlertStyle:NSAlertStyleInformational];
				break;
			case MessageBoxStyle::Warning:
				[alert setAlertStyle:NSAlertStyleWarning];
				break;
			case MessageBoxStyle::Error:
				[alert setAlertStyle:NSAlertStyleCritical];
				break;
			}

			MessageBoxResult first = MessageBoxResult::Ok;
			MessageBoxResult second = MessageBoxResult::Failed;

			switch (buttons)
			{
			case MessageBoxButtons::Ok:
				[alert addButtonWithTitle:@"OK"];
				break;
			case MessageBoxButtons::OkCancel:
				[alert addButtonWithTitle:@"OK"];
				[alert addButtonWithTitle:@"Cancel"];
				second = MessageBoxResult::Cancel;
				break;
			case MessageBoxButtons::YesNo:
				[alert addButtonWithTitle:@"Yes"];
				[alert addButtonWithTitle:@"No"];
				first = MessageBoxResult::Yes;
				second = MessageBoxResult::No;
				break;
			}

			if ((alert.buttons.count != ((buttons == MessageBoxButtons::Ok) ? 1u : 2u)) || (not alert.window))
			{
				return MessageBoxResult::Failed;
			}

			switch (ShowAlert(alert))
			{
			case NSAlertFirstButtonReturn:
				return first;
			case NSAlertSecondButtonReturn:
				return second;
			default:
				return MessageBoxResult::Failed;
			}
		}
	}
}
