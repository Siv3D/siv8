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

# if SIV3D_PLATFORM(MACOS)

// Xcode compiles this file as Objective-C++ with NO_S3D_USING.
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D-Platform/macOS_Linux/Siv3D/Mouse/CMouse.hpp>
# include <Siv3D/TextInput/ITextInput.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/GLFW/GLFW.hpp>
# include <objc/runtime.h>
# import <QuartzCore/CAMetalLayer.h>

extern "C"
{
	const char* glfwGetKeysSiv3D(GLFWwindow* window);
	void glfwGetMonitorRect_Siv3D(GLFWmonitor* monitor, int* x, int* y, int* width, int* height);
	void glfwGetMonitorInfo_Siv3D(GLFWmonitor* monitor, uint32_t* displayID, uint32_t* unitNumber,
		int* x, int* y, int* width, int* height, int* workX, int* workY, int* workWidth, int* workHeight);
	int glfwIsCurrentMonitor_Siv3D(GLFWwindow* window, GLFWmonitor* monitor);
	void GLFW_Siv3D_ReportPenEnter(bool enter, bool isPen);
	void GLFW_Siv3D_ReportTabletPoint(double normalPressure, double tangentialPressure, double tiltX, double tiltY);
}

namespace s3d
{
	namespace
	{
		GLFWwindow* EngineWindow()
		{
			return static_cast<GLFWwindow*>(SIV3D_ENGINE(Window)->getHandle());
		}
	}

	TEST_CASE("GLFW.VersionAndTimer")
	{
		int major = 0, minor = 0, revision = 0;
		glfwGetVersion(&major, &minor, &revision);
		CHECK(major == 3);
		CHECK(minor == 5);
		CHECK(revision == 1);
		CHECK(major == GLFW_VERSION_MAJOR);
		CHECK(minor == GLFW_VERSION_MINOR);
		CHECK(revision == GLFW_VERSION_REVISION);
		CHECK(glfwGetPlatform() == GLFW_PLATFORM_COCOA);
		CHECK(glfwGetTimerFrequency() > 0);
		const uint64 before = glfwGetTimerValue();
		CHECK(glfwGetTimerValue() >= before);
	}

	TEST_CASE("GLFW.JISScancodes")
	{
		CHECK(glfwGetKeyScancode(SIV3D_KEY_JIS_YEN) == 0x5D);
		CHECK(glfwGetKeyScancode(SIV3D_KEY_JIS_UNDERSCORE) == 0x5E);
		CHECK(glfwGetKeyScancode(GLFW_KEY_PRINT_SCREEN) == 0x69);
		CHECK(glfwGetKeyScancode(GLFW_KEY_NUM_LOCK) == 0x47);
		CHECK(glfwGetKeyScancode(GLFW_KEY_BACKSLASH) == 0x2A);
		CHECK(glfwGetKeyScancode(GLFW_KEY_A) == 0x00);
	}

	TEST_CASE("GLFW.MouseCallbackLifetime")
	{
		GLFWwindow* window = EngineWindow();
		const auto button = glfwSetMouseButtonCallback(window, nullptr);
		const auto scroll = glfwSetScrollCallback(window, nullptr);
		const ScopeExit restore{ [=]
		{
			glfwSetMouseButtonCallback(window, button);
			glfwSetScrollCallback(window, scroll);
		} };
		REQUIRE(button);
		REQUIRE(scroll);

		std::unique_ptr<ISiv3DMouse> mouse{ ISiv3DMouse::Create() };
		SECTION("The window outlives the input service")
		{
			mouse->init();
			mouse.reset();
			CHECK(glfwSetMouseButtonCallback(window, nullptr) == nullptr);
			CHECK(glfwSetScrollCallback(window, nullptr) == nullptr);
		}

		SECTION("A later registration belongs to another receiver")
		{
			mouse->init();
			const GLFWmousebuttonfun otherButton = [](GLFWwindow*, int, int, int) {};
			const GLFWscrollfun otherScroll = [](GLFWwindow*, double, double) {};
			CHECK(glfwSetMouseButtonCallback(window, otherButton) == button);
			CHECK(glfwSetScrollCallback(window, otherScroll) == scroll);
			mouse.reset();
			CHECK(glfwSetMouseButtonCallback(window, nullptr) == otherButton);
			CHECK(glfwSetScrollCallback(window, nullptr) == otherScroll);
		}

		SECTION("Initialization stopped before Mouse")
		{
			glfwSetMouseButtonCallback(window, button);
			glfwSetScrollCallback(window, scroll);
			mouse.reset();
			CHECK(glfwSetMouseButtonCallback(window, nullptr) == button);
			CHECK(glfwSetScrollCallback(window, nullptr) == scroll);
		}
	}

	TEST_CASE("GLFW.DialogDiscardsMouseButtonAndPendingTap")
	{
		// Input::down() reads the engine mouse even for a local mouse. Keep
		// the injected press from reporting a user action.
		auto& engineLeft = SIV3D_ENGINE(Mouse)->getInputState(0);
		const ScopeExit restore{ [&, saved = engineLeft] { engineLeft = saved; } };
		engineLeft.reset();
		CMouse mouse{};
		auto& left = mouse.getInputState(0);
		mouse.onScroll(1, 2);
		mouse.update();
		CHECK(mouse.wheel() == Vec2{ 1, 2 });
		left.update(true);
		mouse.onMouseButtonUpdated(0, true);
		mouse.onMouseButtonUpdated(0, false);
		mouse.onScroll(3, 4);
		mouse.onDialogClosed();
		CHECK_FALSE(left.pressed());
		CHECK(mouse.wheel() == Vec2{ 0, 0 });

		// A release after focus returns must not generate another click.
		mouse.onMouseButtonUpdated(0, false);
		mouse.update();
		CHECK(mouse.getAllInput().isEmpty());
		CHECK(mouse.wheel() == Vec2{ 0, 0 });
		mouse.onMouseButtonUpdated(0, true);
		mouse.update();
		CHECK(left.down());
	}

	TEST_CASE("Shutdown.glfw_pen_events_during_window_close", "[.shutdown]")
	{
		System::Exit();
		GLFW_Siv3D_ReportPenEnter(true, false);
		GLFW_Siv3D_ReportTabletPoint(0.75, 0.25, 0.5, 0.0);
		const auto& pen = Pentablet::GetState();
		CHECK(pen.inProximity);
		CHECK(pen.isEraser);
		CHECK(pen.normalPressure == 0.75);
		CHECK(pen.altitude < 0.0);

		// The same calls must be harmless after Pentablet is gone. Window closes
		// after Catch returns, so this case also requires a clean process exit.
		__block __weak id observer = nil;
		observer = [NSNotificationCenter.defaultCenter addObserverForName:NSWindowWillCloseNotification
			object:glfwGetCocoaWindow(EngineWindow()) queue:nil usingBlock:^(NSNotification*)
			{
				[NSNotificationCenter.defaultCenter removeObserver:observer];
				GLFW_Siv3D_ReportPenEnter(false, false);
				GLFW_Siv3D_ReportTabletPoint(0.0, 0.0, 0.0, 0.0);
				LOG_INFO("GLFW pen callbacks returned during window close");
			}];
		REQUIRE(observer != nil);
	}

	TEST_CASE("GLFW.CocoaGameKeysAndTextInput")
	{
		@autoreleasepool
		{
			GLFWwindow* window = EngineWindow();
			NSView<NSTextInputClient>* view = glfwGetCocoaView(window);
			const char* keys = glfwGetKeysSiv3D(window);
			REQUIRE(keys != nullptr);
			REQUIRE(glfwGetInputMode(window, GLFW_STICKY_KEYS) == GLFW_FALSE);
			REQUIRE_FALSE([view hasMarkedText]);
			CHECK(view.inputContext == nil);

			// Observe dispatch without sending synthetic input to the user's IME.
			const SEL selector = @selector(interpretKeyEvents:);
			Method method = class_getInstanceMethod(object_getClass(view), selector);
			REQUIRE(method);
			const IMP original = method_getImplementation(method);
			__block NSUInteger interpreted = 0;
			const IMP probe = imp_implementationWithBlock(^(id receiver, NSArray<NSEvent*>* events)
			{
				if (receiver == view)
				{
					interpreted += events.count;
					return;
				}
				reinterpret_cast<void(*)(id, SEL, NSArray*)>(original)(receiver, selector, events);
			});
			REQUIRE(probe);
			method_setImplementation(method, probe);
			const ScopeExit restoreMethod{ [=]
			{
				method_setImplementation(method, original);
				imp_removeBlock(probe);
			} };

			const auto event = [=](NSEventType type, BOOL repeat)
			{
				return [NSEvent keyEventWithType:type location:NSZeroPoint modifierFlags:0 timestamp:0
					windowNumber:view.window.windowNumber context:nil characters:@"w"
					charactersIgnoringModifiers:@"w" isARepeat:repeat keyCode:0x0D];
			};
			NSEvent* press = event(NSEventTypeKeyDown, NO);
			NSEvent* repeat = event(NSEventTypeKeyDown, YES);
			NSEvent* release = event(NSEventTypeKeyUp, NO);
			REQUIRE(press != nil);
			REQUIRE(repeat != nil);
			REQUIRE(release != nil);
			const int32 previousState = keys[GLFW_KEY_W];
			const GLFWkeyfun previousCallback = glfwSetKeyCallback(window, nullptr);
			const ScopeExit restore{ [=]
			{
				glfwSetTextInputEnabled_Siv3D(window, GLFW_FALSE);
				[view keyUp:release];
				if (previousState == GLFW_PRESS) { [view keyDown:press]; }
				glfwSetKeyCallback(window, previousCallback);
			} };

			const auto holdW = [=]
			{
				[view keyDown:press];
				CHECK(keys[GLFW_KEY_W] == GLFW_PRESS);
				[view keyDown:repeat];
				CHECK(keys[GLFW_KEY_W] == GLFW_PRESS);
				[view keyUp:release];
				CHECK(keys[GLFW_KEY_W] == GLFW_RELEASE);
			};

			// After losing focus to a dialog, the first event arriving in
			// the game can be a repeat of a key pressed in the dialog.
			[view keyUp:release];
			[view keyDown:repeat];
			CHECK(keys[GLFW_KEY_W] == GLFW_RELEASE);
			holdW();
			CHECK(interpreted == 0);

			glfwSetTextInputEnabled_Siv3D(window, GLFW_TRUE);
			CHECK(view.inputContext != nil);
			holdW();
			CHECK(interpreted == 2);
			[view setMarkedText:@"かな" selectedRange:NSMakeRange(2, 0) replacementRange:NSMakeRange(NSNotFound, 0)];
			REQUIRE([view hasMarkedText]);

			glfwSetTextInputEnabled_Siv3D(window, GLFW_FALSE);
			CHECK(view.inputContext == nil);
			CHECK_FALSE([view hasMarkedText]);
			holdW();
			CHECK(interpreted == 2);

			// Returning from a dialog while editing must not turn an orphan
			// repeat into either a new physical press or a text edit.
			std::unique_ptr<ISiv3DTextInput> input{ ISiv3DTextInput::Create() };
			REQUIRE(input->start());
			glfwSetTextInputEnabled_Siv3D(window, GLFW_TRUE);
			[view keyDown:repeat];
			CHECK(keys[GLFW_KEY_W] == GLFW_RELEASE);
			CHECK(interpreted == 2);
			holdW();
			CHECK(interpreted == 4);
		}
	}

	TEST_CASE("GLFW.CocoaTextInputStartsUnfocused")
	{
		@autoreleasepool
		{
			// Use a non-key window without moving focus away from the game.
			glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
			GLFWwindow* window = glfwCreateWindow(64, 64, "Text input", nullptr, nullptr);
			glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);
			REQUIRE(window);
			const ScopeExit destroy{ [=] { glfwDestroyWindow(window); } };
			NSView<NSTextInputClient>* view = glfwGetCocoaView(window);
			REQUIRE_FALSE(view.window.isKeyWindow);

			int32 calls = 0;
			glfwSetTextInputCallback_Siv3D(window, &calls, [](void* receiver, CFStringRef, CFRange)
			{
				++*static_cast<int32*>(receiver);
			});
			const NSRange current = NSMakeRange(NSNotFound, 0);
			[view insertText:@"遅延" replacementRange:current];
			[view setMarkedText:@"仮" selectedRange:NSMakeRange(1, 0) replacementRange:current];
			CHECK_FALSE([view hasMarkedText]);
			CHECK(calls == 0);

			[view.window.delegate windowDidBecomeKey:
				[NSNotification notificationWithName:NSWindowDidBecomeKeyNotification object:view.window]];
			[view insertText:@"初" replacementRange:current];
			CHECK(calls == 1);

			// Detaching a receiver must precede any callbacks from cancellation.
			[view setMarkedText:@"仮" selectedRange:NSMakeRange(1, 0) replacementRange:current];
			CHECK(calls == 2);
			glfwSetTextInputCallback_Siv3D(window, nullptr, nullptr);
			CHECK_FALSE([view hasMarkedText]);
			CHECK(calls == 2);
		}
	}

	TEST_CASE("GLFW.CocoaTextInputClient")
	{
		@autoreleasepool
		{
			// Inject NSTextInputClient calls directly, without changing the user's IME.
			REQUIRE_FALSE(TextInput::IsActive());
			GLFWwindow* window = EngineWindow();
			NSView<NSTextInputClient>* view = glfwGetCocoaView(window);
			const NSRange current = NSMakeRange(NSNotFound, 0);
			std::unique_ptr<ISiv3DTextInput> input{ ISiv3DTextInput::Create() };
			REQUIRE(input->start());
			// Exercise direct client calls even if the test process is in the background.
			if (not view.window.isKeyWindow) { glfwSetTextInputEnabled_Siv3D(window, GLFW_TRUE); }

			SECTION("Marked range, selection and replacement use UTF-16 in AppKit")
			{
				[view setMarkedText:@"あ😀い" selectedRange:NSMakeRange(1, 2) replacementRange:current];
				input->update();
				CHECK(NSEqualRanges([view markedRange], NSMakeRange(0, 4)));
				CHECK(NSEqualRanges([view selectedRange], NSMakeRange(1, 2)));
				CHECK(input->getRawInput().isEmpty());
				CHECK(input->getEditingText() == U"あ😀い");
				CHECK(input->getEditingSelection() == TextRange{ 1, 2 });

				[view setMarkedText:[[NSAttributedString alloc] initWithString:@"好"]
					selectedRange:NSMakeRange(1, 0) replacementRange:NSMakeRange(3, 1)];
				input->update();
				CHECK(input->getEditingText() == U"あ😀好");
				CHECK(input->getEditingSelection() == TextRange{ 3, 3 });

				[view insertText:@"文字😀" replacementRange:current];
				[view unmarkText];
				input->update();
				CHECK_FALSE([view hasMarkedText]);
				CHECK(input->getEditingText().isEmpty());
				CHECK(input->getRawInput() == U"文字😀");

				[view setMarkedText:@"候補" selectedRange:NSMakeRange(0, 2) replacementRange:current];
				[view doCommandBySelector:@selector(cancelOperation:)];
				input->update();
				CHECK_FALSE([view hasMarkedText]);
				CHECK(input->getEditingText().isEmpty());
				CHECK(input->getRawInput().isEmpty());
			}

			SECTION("A committed prefix leaves the remaining clause marked")
			{
				[view setMarkedText:@"東京へ" selectedRange:NSMakeRange(2, 1) replacementRange:current];
				[view insertText:@"東京" replacementRange:NSMakeRange(0, 2)];
				input->update();
				CHECK(input->getRawInput() == U"東京");
				CHECK(input->getEditingText() == U"へ");
				CHECK(input->getEditingSelection() == TextRange{ 0, 1 });
				[view unmarkText];
				input->update();
				CHECK(input->getRawInput() == U"へ");
				CHECK(input->getEditingText().isEmpty());
			}

			SECTION("Unmark accepts, focus loss and stop discard")
			{
				[view setMarkedText:@"字" selectedRange:NSMakeRange(1, 0) replacementRange:current];
				[view unmarkText];
				[view doCommandBySelector:@selector(insertNewline:)];
				[view doCommandBySelector:@selector(deleteBackward:)];
				[view doCommandBySelector:@selector(deleteForward:)];
				[view doCommandBySelector:@selector(insertTab:)];
				[view doCommandBySelector:@selector(cancelOperation:)];
				input->update();
				CHECK(input->getRawInput() == U"字\r\b\x7F\t\x1B");

				[view setMarkedText:@"仮" selectedRange:NSMakeRange(1, 0) replacementRange:current];
				glfwSetTextInputEnabled_Siv3D(window, GLFW_FALSE);
				[view insertText:@"遅延" replacementRange:current];
				glfwSetTextInputEnabled_Siv3D(window, GLFW_TRUE);
				input->update();
				CHECK(input->getRawInput().isEmpty());
				CHECK(input->getEditingText().isEmpty());

				[view setMarkedText:@"未確定" selectedRange:NSMakeRange(3, 0) replacementRange:current];
				REQUIRE(input->stop());
				CHECK_FALSE([view hasMarkedText]);
				CHECK(view.inputContext == nil);
				REQUIRE(input->start());
				input->update();
				CHECK(input->getRawInput().isEmpty());
				CHECK(input->getEditingText().isEmpty());
			}

			SECTION("The caret uses client backing pixels from the top left")
			{
				glfwSetTextInputRect_Siv3D(window, 22, 40, 1, 32);
				NSRange actual = current;
				const NSRect screen = [view firstRectForCharacterRange:NSMakeRange(0, 0) actualRange:&actual];
				const NSRect local = [view convertRect:[view.window convertRectFromScreen:screen] fromView:nil];
				const NSRect pixels = [view convertRectToBacking:local];
				const NSRect bounds = [view convertRectToBacking:view.bounds];
				CHECK(NSEqualRanges(actual, NSMakeRange(0, 0)));
				CHECK(NSMinX(pixels) - NSMinX(bounds) == 22);
				CHECK(NSMaxY(bounds) - NSMaxY(pixels) == 40);
				CHECK(NSWidth(pixels) == 0);
				CHECK(NSHeight(pixels) == 32);
				CHECK([view windowLevel] == view.window.level);
			}
		}
	}

	TEST_CASE("GLFW.CocoaShortcutsUpdateSiv3DKeyBuffer")
	{
		@autoreleasepool
		{
			GLFWwindow* window = EngineWindow();
			NSView* view = glfwGetCocoaView(window);
			const char* keys = glfwGetKeysSiv3D(window);
			REQUIRE(keys != nullptr);
			REQUIRE(glfwGetInputMode(window, GLFW_STICKY_KEYS) == GLFW_FALSE);
			const GLFWkeyfun previousCallback = glfwSetKeyCallback(window, nullptr);
			const ScopeExit restoreCallback{ [=] { glfwSetKeyCallback(window, previousCallback); } };

			struct Shortcut
			{
				int32 key;
				uint16 scancode;
				NSEventModifierFlags modifiers;
			};
			const Shortcut shortcuts[] = {
				{ GLFW_KEY_TAB, 0x30, NSEventModifierFlagControl },
				{ GLFW_KEY_ESCAPE, 0x35, NSEventModifierFlagControl },
				{ GLFW_KEY_PERIOD, 0x2F, NSEventModifierFlagCommand },
			};

			for (const auto& shortcut : shortcuts)
			{
				CAPTURE(shortcut.key);
				const auto event = [&](NSEventType type, BOOL repeat)
				{
					return [NSEvent keyEventWithType:type
						location:NSZeroPoint modifierFlags:shortcut.modifiers timestamp:0
						windowNumber:view.window.windowNumber context:nil characters:@""
						charactersIgnoringModifiers:@"" isARepeat:repeat keyCode:shortcut.scancode];
				};
				NSEvent* press = event(NSEventTypeKeyDown, NO);
				NSEvent* repeat = event(NSEventTypeKeyDown, YES);
				NSEvent* release = event(NSEventTypeKeyUp, NO);
				REQUIRE(press != nil);
				REQUIRE(repeat != nil);
				REQUIRE(release != nil);
				const int32 previousState = keys[shortcut.key];
				const ScopeExit restoreKey{ [=]
				{
					[view keyUp:release];
					if (previousState == GLFW_PRESS)
					{
						[view performKeyEquivalent:press];
					}
				} };

				[view keyUp:release];
				CHECK([view performKeyEquivalent:repeat] == YES);
				CHECK(keys[shortcut.key] == GLFW_RELEASE);
				CHECK([view performKeyEquivalent:press] == YES);
				CHECK(keys[shortcut.key] == GLFW_PRESS);
				CHECK(glfwGetKey(window, shortcut.key) == GLFW_PRESS);
				CHECK([view performKeyEquivalent:press] == YES);
				CHECK(keys[shortcut.key] == GLFW_PRESS);
				[view keyUp:release];
				CHECK(keys[shortcut.key] == GLFW_RELEASE);
				CHECK(glfwGetKey(window, shortcut.key) == GLFW_RELEASE);
				CHECK(glfwGetKeysSiv3D(window) == keys);
			}
		}
	}

	TEST_CASE("GLFW.FullscreenRequests")
	{
		@autoreleasepool
		{
			GLFWwindow* window = EngineWindow();
			NSWindow* nativeWindow = glfwGetCocoaWindow(window);
			NSView* view = glfwGetCocoaView(window);
			const bool enabled = Window::IsToggleFullscreenEnabled();
			const ScopeExit restore{ [=]
			{
				Window::SetToggleFullscreenEnabled(false);
				Window::SetToggleFullscreenEnabled(enabled);
			} };
			const auto state = Window::GetState();
			NSMenuItem* item = [[NSMenuItem alloc] initWithTitle:@"" action:@selector(toggleFullScreen:)
				keyEquivalent:@"f"];
			const auto shortcut = [&](const bool repeat, const NSEventModifierFlags modifiers)
			{
				return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint
					modifierFlags:modifiers timestamp:0 windowNumber:nativeWindow.windowNumber
					context:nil characters:@"f" charactersIgnoringModifiers:@"f" isARepeat:repeat keyCode:0x03];
			};
			const NSEventModifierFlags modifiers = (NSEventModifierFlagControl | NSEventModifierFlagCommand);
			Window::SetToggleFullscreenEnabled(false);
			CHECK_FALSE(Window::IsToggleFullscreenEnabled());
			CHECK_FALSE([nativeWindow validateMenuItem:item]);
			CHECK([view performKeyEquivalent:shortcut(false, modifiers)]);
			[nativeWindow toggleFullScreen:nil];
			Window::SetToggleFullscreenEnabled(true);
			CHECK_FALSE(glfwTakeFullscreenToggleRequest_Siv3D(window));
			CHECK(Window::IsToggleFullscreenEnabled());
			CHECK([nativeWindow validateMenuItem:item]);
			CHECK([item.title isEqualToString:(state.fullscreen ? @"Exit Full Screen" : @"Enter Full Screen")]);
			CHECK((nativeWindow.collectionBehavior & NSWindowCollectionBehaviorFullScreenNone) != 0);
			CHECK((nativeWindow.collectionBehavior & NSWindowCollectionBehaviorFullScreenPrimary) == 0);

			// Reapplying enabled preserves a request, and repeated UI actions coalesce.
			[nativeWindow toggleFullScreen:nil];
			[nativeWindow toggleFullScreen:nil];
			Window::SetToggleFullscreenEnabled(true);
			CHECK(glfwTakeFullscreenToggleRequest_Siv3D(window));
			CHECK_FALSE(glfwTakeFullscreenToggleRequest_Siv3D(window));
			CHECK([view performKeyEquivalent:shortcut(true, modifiers)]);
			CHECK_FALSE(glfwTakeFullscreenToggleRequest_Siv3D(window));
			const char* keys = glfwGetKeysSiv3D(window);
			const int32 previousF = keys[GLFW_KEY_F];
			CHECK([view performKeyEquivalent:shortcut(false, modifiers)]);
			CHECK(keys[GLFW_KEY_F] == previousF);
			Window::SetToggleFullscreenEnabled(false);
			Window::SetToggleFullscreenEnabled(true);
			CHECK_FALSE(glfwTakeFullscreenToggleRequest_Siv3D(window));
			CHECK([view performKeyEquivalent:shortcut(false, modifiers)]);
			CHECK(glfwTakeFullscreenToggleRequest_Siv3D(window));
			// Other modifier combinations must not enqueue fullscreen.
			const NSEventModifierFlags otherModifiers[] = { NSEventModifierFlagCommand, NSEventModifierFlagControl,
				(modifiers | NSEventModifierFlagShift), (modifiers | NSEventModifierFlagOption) };
			for (const auto other : otherModifiers)
			{
				[view performKeyEquivalent:shortcut(false, other)];
				CHECK_FALSE(glfwTakeFullscreenToggleRequest_Siv3D(window));
			}
			CHECK(Window::GetState().fullscreen == state.fullscreen);
			CHECK(Window::GetState().bounds == state.bounds);
			CHECK((nativeWindow.styleMask & NSWindowStyleMaskFullScreen) == 0);
		}
	}

	TEST_CASE("GLFW.Siv3DWindowMoveNotifications")
	{
		GLFWwindow* window = EngineWindow();
		NSWindow* nativeWindow = glfwGetCocoaWindow(window);
		Array<Point> notifications;
		void* previousUserPointer = glfwGetWindowUserPointer(window);
		const GLFWwindowposfun previousCallback = glfwSetWindowPosCallback(window,
			[](GLFWwindow* sender, int x, int y)
			{
				static_cast<Array<Point>*>(glfwGetWindowUserPointer(sender))->emplace_back(x, y);
			});
		const ScopeExit restore{ [=]
		{
			glfwSetWindowPosCallback(window, previousCallback);
			glfwSetWindowUserPointer(window, previousUserPointer);
		} };
		glfwSetWindowUserPointer(window, &notifications);
		[nativeWindow.delegate windowWillMove:
			[NSNotification notificationWithName:NSWindowWillMoveNotification object:nativeWindow]];
		[nativeWindow.delegate windowDidMove:
			[NSNotification notificationWithName:NSWindowDidMoveNotification object:nativeWindow]];
		CHECK(notifications == Array<Point>{ Point{ 1, 0 }, Point{ 0, 0 } });
	}

	TEST_CASE("GLFW.Siv3DMonitorAndWindowCoordinates")
	{
		GLFWwindow* window = EngineWindow();
		NSWindow* nativeWindow = glfwGetCocoaWindow(window);
		int count = 0;
		GLFWmonitor** monitors = glfwGetMonitors(&count);
		REQUIRE(monitors != nullptr);
		REQUIRE(count > 0);
		bool foundCurrentMonitor = false;
		for (int32 i = 0; i < count; ++i)
		{
			uint32 displayID = 0, unitNumber = 0;
			int x = 0, y = 0, width = 0, height = 0, workWidth = 0, workHeight = 0;
			glfwGetMonitorInfo_Siv3D(monitors[i], &displayID, &unitNumber,
				&x, &y, &width, &height, nullptr, nullptr, &workWidth, &workHeight);
			CHECK(displayID == glfwGetCocoaMonitor(monitors[i]));
			CHECK(unitNumber == CGDisplayUnitNumber(displayID));
			const CGRect bounds = CGDisplayBounds(displayID);
			CHECK(Rect(x, y, width, height) == Rect(bounds.origin.x, bounds.origin.y,
				bounds.size.width, bounds.size.height));
			CHECK(workWidth > 0);
			CHECK(workHeight > 0);
			int rectX = 0, rectY = 0, rectWidth = 0, rectHeight = 0;
			glfwGetMonitorRect_Siv3D(monitors[i], &rectX, &rectY, &rectWidth, &rectHeight);
			CHECK(Rect(rectX, rectY, rectWidth, rectHeight) == Rect(x, y, width, height));
			glfwGetMonitorInfo_Siv3D(monitors[i], nullptr, nullptr,
				nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
			const uint32 currentDisplay = [nativeWindow.screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
			const bool isCurrent = (glfwIsCurrentMonitor_Siv3D(window, monitors[i]) != 0);
			CHECK(isCurrent == (displayID == currentDisplay));
			foundCurrentMonitor |= isCurrent;
		}
		CHECK(foundCurrentMonitor);

		// Siv3D uses the outer frame in backing pixels, including the title bar.
		REQUIRE(nativeWindow.screen != nil);
		const NSRect frame = [nativeWindow.screen convertRectToBacking:nativeWindow.frame];
		const double top = NSScreen.screens[0].frame.size.height * nativeWindow.backingScaleFactor;
		int x = 0, y = 0;
		glfwGetWindowPos(window, &x, &y);
		CHECK(x == static_cast<int32>(std::round(frame.origin.x)));
		CHECK(y == static_cast<int32>(std::round(top - NSMaxY(frame))));
		CHECK(glfwGetWindowAttrib(window, GLFW_CLIENT_API) == GLFW_NO_API);
		CHECK([nativeWindow.contentView.layer isKindOfClass:[CAMetalLayer class]]);
	}
}

# endif
