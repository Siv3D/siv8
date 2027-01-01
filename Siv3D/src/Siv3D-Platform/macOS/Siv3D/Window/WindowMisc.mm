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

# include "WindowMisc.hpp"
# include <Siv3D/Math.hpp>
# include <Siv3D/GLFW/GLFW.hpp>

namespace s3d::WindowMisc
{
	void WindowedPlacement::save(GLFWwindow* window, const WindowState& state)
	{
		@autoreleasepool
		{
			bounds = state.bounds;
			titleBarHeight = state.titleBarHeight;
			NSWindow* native = ::glfwGetCocoaWindow(window);
			displayID = [native.screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
		}
	}

	void WindowedPlacement::restore(GLFWwindow* window, const bool fitToScreen) const
	{
		@autoreleasepool
		{
			// GLFW still lists the removed display during disconnect. The original
			// windowed display can also disappear while fullscreen on another one.
			NSArray<NSScreen*>* screens = NSScreen.screens;
			const double desktopTop = NSHeight(screens.firstObject.frame);
			const NSRect saved = NSMakeRect(bounds.x, (desktopTop - bounds.y - bounds.h), bounds.w, bounds.h);
			NSScreen* original = nil;
			for (NSScreen* screen in screens)
			{
				// After a reconnect only the previous windowed bounds are available.
				if (displayID ? ([screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue] == displayID)
					: NSContainsRect(screen.frame, saved))
				{
					original = screen;
					break;
				}
			}

			Rect rect = bounds;
			if (screens.count && (fitToScreen || (not original) || (not NSIntersectsRect(saved, original.frame))))
			{
				NSScreen* target = (original ? original : screens.firstObject);
				const NSRect visible = target.visibleFrame;
				const Rect area{
					Math::Round(Vec2{ NSMinX(visible), (desktopTop - NSMaxY(visible)) }).asPoint(),
					Math::Round(Vec2{ NSWidth(visible), NSHeight(visible) }).asPoint() };
				rect.w = Min(bounds.w, area.w);
				rect.h = Min(bounds.h, area.h);
				if ((not original) || (not area.contains(rect)))
				{
					rect.pos = (area.pos + (area.size - rect.size) / 2);
				}
			}
			::glfwSetWindowMonitor(window, nullptr, rect.x, (rect.y + titleBarHeight),
				rect.w, Max(1, (rect.h - titleBarHeight)), GLFW_DONT_CARE);
		}
	}

	void UpdateGeometry(GLFWwindow* glfwWindow, WindowState& state)
	{
		@autoreleasepool
		{
			NSWindow* window = ::glfwGetCocoaWindow(glfwWindow);
			const NSRect frameRect = [window frame];
			const NSRect contentRect = [window contentRectForFrameRect:frameRect];
			const NSSize clientSize = [::glfwGetCocoaView(glfwWindow) frame].size;
			const double desktopTop = [[[NSScreen screens] firstObject] frame].size.height;
			state.bounds = Rect{
				Math::Round(Vec2{ frameRect.origin.x, (desktopTop - NSMaxY(frameRect)) }).asPoint(),
				Math::Round(Vec2{ frameRect.size.width, frameRect.size.height }).asPoint() };
			state.virtualSize = Math::Round(Vec2{ clientSize.width, clientSize.height }).asPoint();
			state.titleBarHeight = static_cast<int32>(Math::Round(NSMaxY(frameRect) - NSMaxY(contentRect)));
			::glfwGetFramebufferSize(glfwWindow, &state.frameBufferSize.x, &state.frameBufferSize.y);
			state.scaling = [window backingScaleFactor];
		}
	}

	void SetPos(GLFWwindow* glfwWindow, const Point pos)
	{
		@autoreleasepool
		{
			NSWindow* window = ::glfwGetCocoaWindow(glfwWindow);
			const double desktopTop = [[[NSScreen screens] firstObject] frame].size.height;
			[window setFrameTopLeftPoint:NSMakePoint(pos.x, (desktopTop - pos.y))];
		}
	}

	Size GetFullscreenResolution(GLFWmonitor* monitor)
	{
		@autoreleasepool
		{
			const CGDirectDisplayID displayID = ::glfwGetCocoaMonitor(monitor);
			for (NSScreen* screen in [NSScreen screens])
			{
				if ([screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue] == displayID)
				{
					const NSSize size = [screen convertRectToBacking:screen.frame].size;
					return Math::Round(Vec2{ size.width, size.height }).asPoint();
				}
			}
			return{ 0, 0 };
		}
	}
}
