//========================================================================
// GLFW 3.5 Cocoa - www.glfw.org
//------------------------------------------------------------------------
// Copyright (c) 2009-2019 Camilla Löwy <elmindreda@glfw.org>
//
// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.
//
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
//
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would
//    be appreciated but is not required.
//
// 2. Altered source versions must be plainly marked as such, and must not
//    be misrepresented as being the original software.
//
// 3. This notice may not be removed or altered from any source
//    distribution.
//
//========================================================================

//-----------------------------------------------
//
//	[Siv3D]
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

#include "internal.h"

#if defined(_GLFW_COCOA)

#import <QuartzCore/CAMetalLayer.h>

#include <float.h>
#include <string.h>
#include <assert.h>

// HACK: This enum value is missing from framework headers on OS X 10.11 despite
//       having been (according to documentation) added in Mac OS X 10.7
#define NSWindowCollectionBehaviorFullScreenNone (1 << 9)


//-----------------------------------------------
//
//	[Siv3D]
//
#include <math.h>
#include "GLFW_Siv3D_DragDropBridge.h"

void GLFW_Siv3D_ReportPenEnter(bool enter, bool isPen);

void GLFW_Siv3D_ReportTabletPoint(double normalPressure, double tangentialPressure, double tiltX, double tiltY);

GLFWAPI void glfwSetTextInputEnabled_Siv3D(GLFWwindow* handle, int enabled);

static void invalidateTextInputRect(_GLFWwindow* window)
{
    if (window->ns.onTextInput && !window->ns.suppressTextInput)
        [[window->ns.view inputContext] invalidateCharacterCoordinates];
}

enum
{
    SIV3D_FULLSCREEN_NATIVE,
    SIV3D_FULLSCREEN_DISABLED,
    SIV3D_FULLSCREEN_ENABLED,
    SIV3D_FULLSCREEN_REQUESTED
};

@interface GLFWWindow : NSWindow
{
    _GLFWwindow* window;
}
- (void)setGlfwWindow:(_GLFWwindow*)glfwWindow;
- (void)toggleFullscreen_Siv3D:(id)sender;
@end

static void configureFullscreenMenu(NSMenu* menu)
{
    for (NSInteger i = 0; i < [menu numberOfItems]; ++i)
    {
        NSMenuItem* item = [menu itemAtIndex:i];
        configureFullscreenMenu([item submenu]);
        if ([item action] == @selector(toggleFullScreen:))
        {
            // Replace the native fullscreen item: AppKit continues rewriting its
            // shortcut even after changing its action to an engine selector.
            NSMenuItem* replacement = [[NSMenuItem alloc] initWithTitle:[item title]
                action:@selector(toggleFullscreen_Siv3D:) keyEquivalent:@"f"];
            [replacement setKeyEquivalentModifierMask:NSEventModifierFlagControl | NSEventModifierFlagCommand];
            [menu removeItemAtIndex:i];
            [menu insertItem:replacement atIndex:i];
            [replacement release];
        }
    }
}

static void applyEngineFullscreenPolicy(_GLFWwindow* window)
{
    if (window->ns.fullscreenToggle == SIV3D_FULLSCREEN_NATIVE)
        return;

    // The engine owns fullscreen; never enter a separate Cocoa fullscreen Space.
    [window->ns.object setCollectionBehavior:NSWindowCollectionBehaviorManaged |
                                            NSWindowCollectionBehaviorFullScreenNone |
                                            NSWindowCollectionBehaviorFullScreenDisallowsTiling];
}
//
//-----------------------------------------------

// Returns whether the cursor is in the content area of the specified window
//
static GLFWbool cursorInContentArea(_GLFWwindow* window)
{
    const NSPoint pos = [window->ns.object mouseLocationOutsideOfEventStream];
    return [window->ns.view mouse:pos inRect:[window->ns.view frame]];
}

// Hides the cursor if not already hidden
//
static void hideCursor(_GLFWwindow* window)
{
    if (!_glfw.ns.cursorHidden)
    {
        [NSCursor hide];
        _glfw.ns.cursorHidden = GLFW_TRUE;
    }
}

// Shows the cursor if not already shown
//
static void showCursor(_GLFWwindow* window)
{
    if (_glfw.ns.cursorHidden)
    {
        [NSCursor unhide];
        _glfw.ns.cursorHidden = GLFW_FALSE;
    }
}

// Updates the cursor image according to its cursor mode
//
static void updateCursorImage(_GLFWwindow* window)
{
    if (window->cursorMode == GLFW_CURSOR_NORMAL)
    {
        showCursor(window);

        if (window->cursor)
            [(NSCursor*) window->cursor->ns.object set];
        else
            [[NSCursor arrowCursor] set];
    }
    else
        hideCursor(window);
}

// Apply chosen cursor mode to a focused window
//
static void updateCursorMode(_GLFWwindow* window)
{
    if (window->cursorMode == GLFW_CURSOR_DISABLED)
    {
        _glfw.ns.disabledCursorWindow = window;
        _glfwGetCursorPosCocoa(window,
                               &_glfw.ns.restoreCursorPosX,
                               &_glfw.ns.restoreCursorPosY);
        _glfwCenterCursorInContentArea(window);
        CGAssociateMouseAndMouseCursorPosition(false);
    }
    else if (_glfw.ns.disabledCursorWindow == window)
    {
        _glfw.ns.disabledCursorWindow = NULL;
        _glfwSetCursorPosCocoa(window,
                               _glfw.ns.restoreCursorPosX,
                               _glfw.ns.restoreCursorPosY);
        // NOTE: The matching CGAssociateMouseAndMouseCursorPosition call is
        //       made in _glfwSetCursorPosCocoa as part of a workaround
    }

    if (cursorInContentArea(window))
        updateCursorImage(window);
}

// Make the specified window and its video mode active on its monitor
//
static void acquireMonitor(_GLFWwindow* window)
{
    // [Siv3D] Also applies when restoring a minimized fullscreen window.
    if (!window->ns.preserveVideoMode)
        _glfwSetVideoModeCocoa(window->monitor, &window->videoMode);
    const CGRect bounds = CGDisplayBounds(window->monitor->ns.displayID);
    const NSRect frame = NSMakeRect(bounds.origin.x,
                                    _glfwTransformYCocoa(bounds.origin.y + bounds.size.height - 1),
                                    bounds.size.width,
                                    bounds.size.height);

    [window->ns.object setFrame:frame display:YES];

    _glfwInputMonitorWindow(window->monitor, window);
}

// Remove the window and restore the original video mode
//
static void releaseMonitor(_GLFWwindow* window)
{
    if (window->monitor->window != window)
        return;

    _glfwInputMonitorWindow(window->monitor, NULL);
    // [Siv3D] Do not restore a mode when this window never changed it.
    if (!window->ns.preserveVideoMode)
        _glfwRestoreVideoModeCocoa(window->monitor);
}

// Translates macOS key modifiers into GLFW ones
//
static int translateFlags(NSUInteger flags)
{
    int mods = 0;

    if (flags & NSEventModifierFlagShift)
        mods |= GLFW_MOD_SHIFT;
    if (flags & NSEventModifierFlagControl)
        mods |= GLFW_MOD_CONTROL;
    if (flags & NSEventModifierFlagOption)
        mods |= GLFW_MOD_ALT;
    if (flags & NSEventModifierFlagCommand)
        mods |= GLFW_MOD_SUPER;
    if (flags & NSEventModifierFlagCapsLock)
        mods |= GLFW_MOD_CAPS_LOCK;

    return mods;
}

// Translates a macOS keycode to a GLFW keycode
//
static int translateKey(unsigned int key)
{
    if (key >= sizeof(_glfw.ns.keycodes) / sizeof(_glfw.ns.keycodes[0]))
        return GLFW_KEY_UNKNOWN;

    return _glfw.ns.keycodes[key];
}

// [Siv3D] Losing focus releases all GLFW keys. A key held through a
// native dialog can then send repeats without a new press. Ignore them
// for both physical keys and text interpretation in Siv3D windows.
static GLFWbool inputKeyDown(_GLFWwindow* window, NSEvent* event, int key, int mods)
{
    if ((window->ns.suppressTextInput || window->ns.onTextInput) && key != GLFW_KEY_UNKNOWN &&
        window->keys[key] == GLFW_RELEASE && [event isARepeat])
    {
        return GLFW_FALSE;
    }

    _glfwInputKey(window, key, [event keyCode], GLFW_PRESS, mods);
    return GLFW_TRUE;
}

// Translate a GLFW keycode to a Cocoa modifier flag
//
static NSUInteger translateKeyToModifierFlag(int key)
{
    switch (key)
    {
        case GLFW_KEY_LEFT_SHIFT:
        case GLFW_KEY_RIGHT_SHIFT:
            return NSEventModifierFlagShift;
        case GLFW_KEY_LEFT_CONTROL:
        case GLFW_KEY_RIGHT_CONTROL:
            return NSEventModifierFlagControl;
        case GLFW_KEY_LEFT_ALT:
        case GLFW_KEY_RIGHT_ALT:
            return NSEventModifierFlagOption;
        case GLFW_KEY_LEFT_SUPER:
        case GLFW_KEY_RIGHT_SUPER:
            return NSEventModifierFlagCommand;
        case GLFW_KEY_CAPS_LOCK:
            return NSEventModifierFlagCapsLock;
    }

    return 0;
}

// Defines a constant for empty ranges in NSTextInputClient
//
static const NSRange kEmptyRange = { NSNotFound, 0 };


//------------------------------------------------------------------------
// Delegate for window related notifications
//------------------------------------------------------------------------

@interface GLFWWindowDelegate : NSObject
{
    _GLFWwindow* window;
}

- (instancetype)initWithGlfwWindow:(_GLFWwindow *)initWindow;

@end

@implementation GLFWWindowDelegate

- (instancetype)initWithGlfwWindow:(_GLFWwindow *)initWindow
{
    self = [super init];
    if (self != nil)
        window = initWindow;

    return self;
}

- (BOOL)windowShouldClose:(id)sender
{
    _glfwInputWindowCloseRequest(window);
    return NO;
}

- (void)windowDidResize:(NSNotification *)notification
{
    invalidateTextInputRect(window);

    if (window->context.source == GLFW_NATIVE_CONTEXT_API)
        [window->context.nsgl.object update];

    if (_glfw.ns.disabledCursorWindow == window)
        _glfwCenterCursorInContentArea(window);

    const int maximized = [window->ns.object isZoomed];
    if (window->ns.maximized != maximized)
    {
        window->ns.maximized = maximized;
        _glfwInputWindowMaximize(window, maximized);
    }

    const NSRect contentRect = [window->ns.view frame];
    const NSRect fbRect = [window->ns.view convertRectToBacking:contentRect];

    if (fbRect.size.width != window->ns.fbWidth ||
        fbRect.size.height != window->ns.fbHeight)
    {
        window->ns.fbWidth  = fbRect.size.width;
        window->ns.fbHeight = fbRect.size.height;
        _glfwInputFramebufferSize(window, fbRect.size.width, fbRect.size.height);
    }

    if (contentRect.size.width != window->ns.width ||
        contentRect.size.height != window->ns.height)
    {
        window->ns.width  = contentRect.size.width;
        window->ns.height = contentRect.size.height;
        _glfwInputWindowSize(window, contentRect.size.width, contentRect.size.height);
    }
}

//-----------------------------------------------
//
//	[Siv3D]
//
- (void)windowWillMove:(NSNotification *)notification
{
	_glfwInputWindowPos(window, 1, 0);
}

- (void)windowDidMove:(NSNotification *)notification
{
    invalidateTextInputRect(window);

    if (window->context.source == GLFW_NATIVE_CONTEXT_API)
        [window->context.nsgl.object update];

    if (_glfw.ns.disabledCursorWindow == window)
        _glfwCenterCursorInContentArea(window);

    _glfwInputWindowPos(window, 0, 0);
}
//
//-----------------------------------------------

- (void)windowDidMiniaturize:(NSNotification *)notification
{
    if (window->monitor)
        releaseMonitor(window);

    _glfwInputWindowIconify(window, GLFW_TRUE);
}

- (void)windowDidDeminiaturize:(NSNotification *)notification
{
    if (window->monitor)
        acquireMonitor(window);

    _glfwInputWindowIconify(window, GLFW_FALSE);
}

- (void)windowDidBecomeKey:(NSNotification *)notification
{
    // [Siv3D] Restore only the session that survived focus loss.
    if (window->ns.onTextInput)
        glfwSetTextInputEnabled_Siv3D((GLFWwindow*) window, GLFW_TRUE);

    if (_glfw.ns.disabledCursorWindow == window)
        _glfwCenterCursorInContentArea(window);

    _glfwInputWindowFocus(window, GLFW_TRUE);
    updateCursorMode(window);
}

- (void)windowDidResignKey:(NSNotification *)notification
{
    if (window->ns.onTextInput)
        glfwSetTextInputEnabled_Siv3D((GLFWwindow*) window, GLFW_FALSE);

    if (window->monitor && window->autoIconify)
        _glfwIconifyWindowCocoa(window);

    _glfwInputWindowFocus(window, GLFW_FALSE);
}

- (void)windowDidChangeOcclusionState:(NSNotification* )notification
{
    if ([window->ns.object respondsToSelector:@selector(occlusionState)])
    {
        if ([window->ns.object occlusionState] & NSWindowOcclusionStateVisible)
            window->ns.occluded = GLFW_FALSE;
        else
            window->ns.occluded = GLFW_TRUE;
    }
}

@end


//------------------------------------------------------------------------
// Content view class for the GLFW window
//------------------------------------------------------------------------

@interface GLFWContentView : NSView <NSTextInputClient>
{
    _GLFWwindow* window;
    NSTrackingArea* trackingArea;
    NSMutableAttributedString* markedText;
    // [Siv3D] The inline client owns only the current composition.
    NSRange markedSelection;
    NSRect textInputRect;
    BOOL interpretingMarkedKey;
}

- (instancetype)initWithGlfwWindow:(_GLFWwindow *)initWindow;

//-----------------------------------------------
//
//	[Siv3D]
//
- (NSInteger)s3d_detectDragItemType:(id<NSDraggingInfo>)sender;
- (NSPoint)s3d_rawClientPosFromDraggingInfo:(id<NSDraggingInfo>)sender;
- (NSDragOperation)s3d_updateDraggingState:(id<NSDraggingInfo>)sender;
- (void)s3d_setTextInputRect:(NSRect)rect;
- (void)s3d_discardMarkedText;
//
//-----------------------------------------------

@end

@implementation GLFWContentView

- (instancetype)initWithGlfwWindow:(_GLFWwindow *)initWindow
{
    self = [super init];
    if (self != nil)
    {
        window = initWindow;
        trackingArea = nil;
        markedText = [[NSMutableAttributedString alloc] init];

        [self updateTrackingAreas];

		//-----------------------------------------------
		//
		//	[Siv3D]
		//
		[self registerForDraggedTypes:@[
			NSPasteboardTypeURL,
			NSPasteboardTypeString
		]];
		//
		//-----------------------------------------------
    }

    return self;
}

- (void)dealloc
{
    [trackingArea release];
    [markedText release];
    [super dealloc];
}

- (BOOL)isOpaque
{
    return [window->ns.object isOpaque];
}

- (BOOL)canBecomeKeyView
{
    return YES;
}

- (BOOL)acceptsFirstResponder
{
    return YES;
}

- (BOOL)wantsUpdateLayer
{
    return YES;
}

- (void)updateLayer
{
    if (window->context.source == GLFW_NATIVE_CONTEXT_API)
        [window->context.nsgl.object update];

    _glfwInputWindowDamage(window);
}

- (void)cursorUpdate:(NSEvent *)event
{
    updateCursorImage(window);
}

- (BOOL)acceptsFirstMouse:(NSEvent *)event
{
    return YES;
}

- (void)mouseDown:(NSEvent *)event
{
	//-----------------------------------------------
	//
	//	[Siv3D]
	//
	[self handlePointerEvent:event];
	//
	//-----------------------------------------------
	
    _glfwInputMouseClick(window,
                         GLFW_MOUSE_BUTTON_LEFT,
                         GLFW_PRESS,
                         translateFlags([event modifierFlags]));
}

- (void)mouseDragged:(NSEvent *)event
{
    [self mouseMoved:event];
	//-----------------------------------------------
	//
	//	[Siv3D]
	//
    if (GLFW_Siv3D_DragDropProcessMouseDragged(window, self, event))
        return;
	//
	//-----------------------------------------------
}

- (void)mouseUp:(NSEvent *)event
{
	//-----------------------------------------------
	//
	//	[Siv3D]
	//
	[self handlePointerEvent:event];
	//
	//-----------------------------------------------
	
    _glfwInputMouseClick(window,
                         GLFW_MOUSE_BUTTON_LEFT,
                         GLFW_RELEASE,
                         translateFlags([event modifierFlags]));
}

- (void)mouseMoved:(NSEvent *)event
{
	//-----------------------------------------------
	//
	//	[Siv3D]
	//
	[self handlePointerEvent:event];
	//
	//-----------------------------------------------
	
    if (window->cursorMode == GLFW_CURSOR_DISABLED)
    {
        const double dx = [event deltaX] - window->ns.cursorWarpDeltaX;
        const double dy = [event deltaY] - window->ns.cursorWarpDeltaY;

        _glfwInputCursorPos(window,
                            window->virtualCursorPosX + dx,
                            window->virtualCursorPosY + dy);
    }
    else
    {
        const NSRect contentRect = [window->ns.view frame];
        // NOTE: The returned location uses base 0,1 not 0,0
        const NSPoint pos = [event locationInWindow];

        _glfwInputCursorPos(window, pos.x, contentRect.size.height - pos.y);
    }

    window->ns.cursorWarpDeltaX = 0;
    window->ns.cursorWarpDeltaY = 0;
}

- (void)rightMouseDown:(NSEvent *)event
{
    _glfwInputMouseClick(window,
                         GLFW_MOUSE_BUTTON_RIGHT,
                         GLFW_PRESS,
                         translateFlags([event modifierFlags]));
}

- (void)rightMouseDragged:(NSEvent *)event
{
    [self mouseMoved:event];
}

- (void)rightMouseUp:(NSEvent *)event
{
    _glfwInputMouseClick(window,
                         GLFW_MOUSE_BUTTON_RIGHT,
                         GLFW_RELEASE,
                         translateFlags([event modifierFlags]));
}

- (void)otherMouseDown:(NSEvent *)event
{
    _glfwInputMouseClick(window,
                         (int) [event buttonNumber],
                         GLFW_PRESS,
                         translateFlags([event modifierFlags]));
}

- (void)otherMouseDragged:(NSEvent *)event
{
    [self mouseMoved:event];
}

- (void)otherMouseUp:(NSEvent *)event
{
    _glfwInputMouseClick(window,
                         (int) [event buttonNumber],
                         GLFW_RELEASE,
                         translateFlags([event modifierFlags]));
}

- (void)mouseExited:(NSEvent *)event
{
    if (window->cursorMode == GLFW_CURSOR_HIDDEN)
        showCursor(window);

    _glfwInputCursorEnter(window, GLFW_FALSE);
}

- (void)mouseEntered:(NSEvent *)event
{
    if (window->cursorMode == GLFW_CURSOR_HIDDEN)
        hideCursor(window);

    _glfwInputCursorEnter(window, GLFW_TRUE);
}

//-----------------------------------------------
//
//	[Siv3D]
//
- (void)tabletPoint:(NSEvent *)event {
	[self handlePointerEvent:event];
}

- (void)tabletProximity:(NSEvent *)event {
	const bool enter = event.isEnteringProximity;
	const bool isPen = (event.pointingDeviceType != NSPointingDeviceTypeEraser);
	GLFW_Siv3D_ReportPenEnter(enter, isPen);
	[self handlePointerEvent:event];
}

- (void)handleTabletPointEvent:(NSEvent *)event {
	CGFloat normalPressure		= event.pressure; // 0.0 ... 1.0
	CGFloat tangentialPressure	= event.tangentialPressure; // 対応デバイスのみ
	NSPoint tilt				= event.tilt; // x, y は -1.0 ... 1.0
	GLFW_Siv3D_ReportTabletPoint(normalPressure, tangentialPressure, tilt.x, tilt.y);
}

- (void)handlePointerEvent:(NSEvent *)event {
	// ネイティブ tablet proximity
	if (event.type == NSEventTypeTabletProximity) {
		return;
	}

	// ネイティブ tablet point
	if (event.type == NSEventTypeTabletPoint) {
		[self handleTabletPointEvent:event];
		return;
	}

	// mouse event に tablet subtype が載っているケース
	switch (event.subtype) {
		case NSEventSubtypeTabletProximity:
			return;

		case NSEventSubtypeTabletPoint:
			[self handleTabletPointEvent:event];
			return;

		default:
			return;
	}
}

- (NSInteger)s3d_detectDragItemType:(id<NSDraggingInfo>)sender
{
    NSPasteboard* pasteboard = [sender draggingPasteboard];

    NSDictionary* urlOptions = @{ NSPasteboardURLReadingFileURLsOnlyKey:@YES };
    NSArray* urls = [pasteboard readObjectsForClasses:@[[NSURL class]]
                                              options:urlOptions];

    if ([urls count] > 0)
    {
        return GLFW_SIV3D_DRAG_ITEM_FILE_PATHS;
    }

    NSString* text = [pasteboard stringForType:NSPasteboardTypeString];

    if ((text != nil) && ([text length] > 0))
    {
        return GLFW_SIV3D_DRAG_ITEM_TEXT;
    }

    return GLFW_SIV3D_DRAG_ITEM_NONE;
}

- (NSPoint)s3d_rawClientPosFromDraggingInfo:(id<NSDraggingInfo>)sender
{
    const NSPoint pointInWindow = [sender draggingLocation];
    const NSPoint localPoint = [self convertPoint:pointInWindow fromView:nil];

    const NSRect pointRect = NSMakeRect(localPoint.x, localPoint.y, 0.0, 0.0);
    const NSRect backingPointRect = [self convertRectToBacking:pointRect];
    const NSRect backingBounds = [self convertRectToBacking:[self bounds]];

    return NSMakePoint((CGFloat) llround(backingPointRect.origin.x),
                       (CGFloat) llround(backingBounds.size.height - backingPointRect.origin.y));
}

- (NSDragOperation)s3d_updateDraggingState:(id<NSDraggingInfo>)sender
{
    const NSInteger itemType = [self s3d_detectDragItemType:sender];
    const NSPoint rawClientPos = [self s3d_rawClientPosFromDraggingInfo:sender];

    if ((itemType == GLFW_SIV3D_DRAG_ITEM_FILE_PATHS) &&
        GLFW_Siv3D_DragDropAcceptsFilePaths(window))
    {
        GLFW_Siv3D_DragDropSetDragOver(window,
                                       (int) rawClientPos.x,
                                       (int) rawClientPos.y,
                                       (int) itemType);
        return NSDragOperationCopy;
    }

    if ((itemType == GLFW_SIV3D_DRAG_ITEM_TEXT) &&
        GLFW_Siv3D_DragDropAcceptsText(window))
    {
        GLFW_Siv3D_DragDropSetDragOver(window,
                                       (int) rawClientPos.x,
                                       (int) rawClientPos.y,
                                       (int) itemType);
        return NSDragOperationCopy;
    }

    GLFW_Siv3D_DragDropClearDragOver(window);
    return NSDragOperationNone;
}

- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender
{
    return [self s3d_updateDraggingState:sender];
}

- (NSDragOperation)draggingUpdated:(id<NSDraggingInfo>)sender
{
    return [self s3d_updateDraggingState:sender];
}

- (void)draggingExited:(id<NSDraggingInfo>)sender
{
    GLFW_Siv3D_DragDropClearDragOver(window);
}

- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender
{
    const NSInteger itemType = [self s3d_detectDragItemType:sender];
    const NSPoint rawClientPos = [self s3d_rawClientPosFromDraggingInfo:sender];
    NSPasteboard* pasteboard = [sender draggingPasteboard];

    GLFW_Siv3D_DragDropClearDragOver(window);

    if ((itemType == GLFW_SIV3D_DRAG_ITEM_FILE_PATHS) &&
        GLFW_Siv3D_DragDropAcceptsFilePaths(window))
    {
        NSDictionary* urlOptions = @{ NSPasteboardURLReadingFileURLsOnlyKey:@YES };
        NSArray* urls = [pasteboard readObjectsForClasses:@[[NSURL class]]
                                                  options:urlOptions];
        const NSUInteger count = [urls count];

        if (count == 0)
        {
            return NO;
        }

        char** paths = _glfw_calloc(count, sizeof(char*));

        for (NSUInteger i = 0; i < count; ++i)
        {
            paths[i] = _glfw_strdup([urls[i] fileSystemRepresentation]);
        }

        GLFW_Siv3D_DragDropAppendFilePaths(window,
                                           (int) rawClientPos.x,
                                           (int) rawClientPos.y,
                                           (const char* const*) paths,
                                           (size_t) count);

        for (NSUInteger i = 0; i < count; ++i)
        {
            _glfw_free(paths[i]);
        }

        _glfw_free(paths);
        return YES;
    }

    if ((itemType == GLFW_SIV3D_DRAG_ITEM_TEXT) &&
        GLFW_Siv3D_DragDropAcceptsText(window))
    {
        NSString* text = [pasteboard stringForType:NSPasteboardTypeString];

        if ((text == nil) || ([text length] == 0))
        {
            return NO;
        }

        GLFW_Siv3D_DragDropAppendText(window,
                                      (int) rawClientPos.x,
                                      (int) rawClientPos.y,
                                      [text UTF8String]);
        return YES;
    }

    return NO;
}

- (NSDragOperation)draggingSession:(NSDraggingSession *)session
       sourceOperationMaskForDraggingContext:(NSDraggingContext)context
{
    return NSDragOperationCopy;
}

- (void)draggingSession:(NSDraggingSession *)session
            endedAtPoint:(NSPoint)screenPoint
               operation:(NSDragOperation)operation
{
    GLFW_Siv3D_DragDropSourceEnded(window);
}
//
//-----------------------------------------------

- (void)viewDidChangeBackingProperties
{
    invalidateTextInputRect(window);

    const NSRect contentRect = [window->ns.view frame];
    const NSRect fbRect = [window->ns.view convertRectToBacking:contentRect];
    const float xscale = fbRect.size.width / contentRect.size.width;
    const float yscale = fbRect.size.height / contentRect.size.height;

    if (xscale != window->ns.xscale || yscale != window->ns.yscale)
    {
        if (window->ns.scaleFramebuffer && window->ns.layer)
            [window->ns.layer setContentsScale:[window->ns.object backingScaleFactor]];

        window->ns.xscale = xscale;
        window->ns.yscale = yscale;
        _glfwInputWindowContentScale(window, xscale, yscale);
    }

    if (fbRect.size.width != window->ns.fbWidth ||
        fbRect.size.height != window->ns.fbHeight)
    {
        window->ns.fbWidth  = fbRect.size.width;
        window->ns.fbHeight = fbRect.size.height;
        _glfwInputFramebufferSize(window, fbRect.size.width, fbRect.size.height);
    }
}

- (void)drawRect:(NSRect)rect
{
    _glfwInputWindowDamage(window);
}

- (void)updateTrackingAreas
{
    if (trackingArea != nil)
    {
        [self removeTrackingArea:trackingArea];
        [trackingArea release];
    }

    const NSTrackingAreaOptions options = NSTrackingMouseEnteredAndExited |
                                          NSTrackingActiveInKeyWindow |
                                          NSTrackingEnabledDuringMouseDrag |
                                          NSTrackingCursorUpdate |
                                          NSTrackingInVisibleRect |
                                          NSTrackingAssumeInside;

    trackingArea = [[NSTrackingArea alloc] initWithRect:[self bounds]
                                                options:options
                                                  owner:self
                                               userInfo:nil];

    [self addTrackingArea:trackingArea];
    [super updateTrackingAreas];
}

- (void)keyDown:(NSEvent *)event
{
    const int key = translateKey([event keyCode]);
    const int mods = translateFlags([event modifierFlags]);

    if (!inputKeyDown(window, event, key, mods))
        return;

    // [Siv3D] Game keys still update GLFW, but must not start IME composition.
    if (!window->ns.suppressTextInput)
    {
        if (window->ns.onTextInput && [event isARepeat] &&
            (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER || key == GLFW_KEY_ESCAPE))
        {
            return;
        }

        // A commit may clear the marked range before the same key finishes.
        const BOOL previous = interpretingMarkedKey;
        interpretingMarkedKey = window->ns.onTextInput && [self hasMarkedText];
        [self interpretKeyEvents:@[event]];
        interpretingMarkedKey = previous;
    }
}

- (void)flagsChanged:(NSEvent *)event
{
    int action;
    const unsigned int modifierFlags =
        [event modifierFlags] & NSEventModifierFlagDeviceIndependentFlagsMask;
    const int key = translateKey([event keyCode]);
    const int mods = translateFlags(modifierFlags);
    const NSUInteger keyFlag = translateKeyToModifierFlag(key);

    if (keyFlag & modifierFlags)
    {
        if (window->keys[key] == GLFW_PRESS)
            action = GLFW_RELEASE;
        else
            action = GLFW_PRESS;
    }
    else
        action = GLFW_RELEASE;

    _glfwInputKey(window, key, [event keyCode], action, mods);
}

- (void)keyUp:(NSEvent *)event
{
    const int key = translateKey([event keyCode]);
    const int mods = translateFlags([event modifierFlags]);
    _glfwInputKey(window, key, [event keyCode], GLFW_RELEASE, mods);
}

- (BOOL)performKeyEquivalent:(NSEvent *)event
{
    // [Siv3D] Claim repeats and disabled shortcuts as well, without forwarding F
    // to the game or allowing AppKit to start its own fullscreen transition.
    const NSEventModifierFlags shortcutModifiers = NSEventModifierFlagControl | NSEventModifierFlagCommand;
    const NSEventModifierFlags modifiers = [event modifierFlags] &
        (shortcutModifiers | NSEventModifierFlagOption | NSEventModifierFlagShift);
    if (window->ns.fullscreenToggle != SIV3D_FULLSCREEN_NATIVE &&
        modifiers == shortcutModifiers &&
        [[[event charactersIgnoringModifiers] lowercaseString] isEqualToString:@"f"])
    {
        if (![event isARepeat])
            [window->ns.object toggleFullScreen:nil];
        return YES;
    }

    // HACK: Some key combinations are consumed before reaching keyDown:
    //       so we claim those events and emit them here
    const int key = translateKey([event keyCode]);
    const int mods = translateFlags([event modifierFlags]);

    if (mods & GLFW_MOD_CONTROL)
    {
        if (key == GLFW_KEY_TAB || key == GLFW_KEY_ESCAPE)
        {
            inputKeyDown(window, event, key, mods);
            return YES;
        }
    }

    if (mods & GLFW_MOD_SUPER)
    {
        if (key == GLFW_KEY_PERIOD)
        {
            inputKeyDown(window, event, key, mods);
            return YES;
        }
    }

    return [super performKeyEquivalent:event];
}

- (void)scrollWheel:(NSEvent *)event
{
    double deltaX = [event scrollingDeltaX];
    double deltaY = [event scrollingDeltaY];

    if ([event hasPreciseScrollingDeltas])
    {
        deltaX *= 0.1;
        deltaY *= 0.1;
    }

    if (fabs(deltaX) > 0.0 || fabs(deltaY) > 0.0)
        _glfwInputScroll(window, deltaX, deltaY);
}

//-----------------------------------------------
//
//	[Siv3D]
//
/*
- (NSDragOperation)draggingEntered:(id <NSDraggingInfo>)sender
{
    // HACK: We don't know what to say here because we don't know what the
    //       application wants to do with the paths
    return NSDragOperationGeneric;
}

- (BOOL)performDragOperation:(id <NSDraggingInfo>)sender
{
    const NSRect contentRect = [window->ns.view frame];
    // NOTE: The returned location uses base 0,1 not 0,0
    const NSPoint pos = [sender draggingLocation];
    _glfwInputCursorPos(window, pos.x, contentRect.size.height - pos.y);

    NSPasteboard* pasteboard = [sender draggingPasteboard];
    NSDictionary* options = @{NSPasteboardURLReadingFileURLsOnlyKey:@YES};
    NSArray* urls = [pasteboard readObjectsForClasses:@[[NSURL class]]
                                              options:options];
    const NSUInteger count = [urls count];
    if (count)
    {
        char** paths = _glfw_calloc(count, sizeof(char*));

        for (NSUInteger i = 0;  i < count;  i++)
            paths[i] = _glfw_strdup([urls[i] fileSystemRepresentation]);

        _glfwInputDrop(window, (int) count, (const char**) paths);

        for (NSUInteger i = 0;  i < count;  i++)
            _glfw_free(paths[i]);
        _glfw_free(paths);
    }

    return YES;
}
*/
//
//-----------------------------------------------

// [Siv3D] Dead keys can be pending in AppKit without any marked text.
// Let AppKit end the input context while the view handles only game keys.
- (NSTextInputContext*)inputContext
{
    if (window && window->ns.suppressTextInput)
        return nil;
    return [super inputContext];
}

- (BOOL)hasMarkedText
{
    return [markedText length] > 0;
}

- (NSRange)markedRange
{
    if ([markedText length] > 0)
    {
        if (window->ns.onTextInput)
            return NSMakeRange(0, [markedText length]);
        return NSMakeRange(0, [markedText length] - 1);
    }
    else
        return kEmptyRange;
}

- (NSRange)selectedRange
{
    if (window->ns.onTextInput)
        return markedSelection;
    return kEmptyRange;
}

// [Siv3D] The GUI-free API supplies a single insertion rectangle in client
// backing pixels. Convert at query time so moving to another screen is safe.
- (void)s3d_setTextInputRect:(NSRect)rect
{
    textInputRect = rect;
    invalidateTextInputRect(window);
}

- (void)s3d_discardMarkedText
{
    [[markedText mutableString] setString:@""];
    markedSelection = NSMakeRange(0, 0);
    if (window->ns.onTextInput)
        window->ns.onTextInput(window->ns.textInputReceiver, CFSTR(""), CFRangeMake(0, 0));
    const GLFWbool wasSuppressed = window->ns.suppressTextInput;
    window->ns.suppressTextInput = GLFW_TRUE;
    [[super inputContext] discardMarkedText];
    window->ns.suppressTextInput = wasSuppressed;
}

- (void)s3d_reportMarkedText
{
    window->ns.onTextInput(window->ns.textInputReceiver, (CFStringRef) [markedText string],
                           CFRangeMake(markedSelection.location, markedSelection.length));
}

- (void)setMarkedText:(id)string
        selectedRange:(NSRange)selectedRange
     replacementRange:(NSRange)replacementRange
{
    if (window->ns.suppressTextInput)
        return;

    if (window->ns.onTextInput)
    {
        // AppKit's replacement range is relative to the old marked string,
        // but its selection is relative to the newly inserted fragment.
        const NSUInteger length = [markedText length];
        if (replacementRange.location > length ||
            replacementRange.length > length - replacementRange.location)
        {
            replacementRange = NSMakeRange(0, length);
        }

        if ([string isKindOfClass:[NSAttributedString class]])
            [markedText replaceCharactersInRange:replacementRange withAttributedString:string];
        else
            [markedText replaceCharactersInRange:replacementRange withString:string];

        if (selectedRange.location == NSNotFound)
            markedSelection = NSMakeRange(0, 0);
        else
        {
            const NSUInteger start = MIN(selectedRange.location, [string length]);
            markedSelection = NSMakeRange(replacementRange.location + start,
                                          MIN(selectedRange.length, [string length] - start));
        }
        [self s3d_reportMarkedText];
        return;
    }

    [markedText release];
    if ([string isKindOfClass:[NSAttributedString class]])
        markedText = [[NSMutableAttributedString alloc] initWithAttributedString:string];
    else
        markedText = [[NSMutableAttributedString alloc] initWithString:string];
}

- (void)unmarkText
{
    // [Siv3D] AppKit accepts the existing marked string on unmark. Explicit
    // cancellation (including losing focus) uses s3d_discardMarkedText.
    if (window->ns.onTextInput && !window->ns.suppressTextInput && [self hasMarkedText])
    {
        window->ns.onTextInput(window->ns.textInputReceiver, (CFStringRef) [markedText string],
                               CFRangeMake(kCFNotFound, 0));
    }
    markedSelection = NSMakeRange(0, 0);
    [[markedText mutableString] setString:@""];
}

- (NSArray*)validAttributesForMarkedText
{
    return [NSArray array];
}

- (NSAttributedString*)attributedSubstringForProposedRange:(NSRange)range
                                               actualRange:(NSRangePointer)actualRange
{
    if (window->ns.onTextInput && range.location < [markedText length])
    {
        range.length = MIN(range.length, [markedText length] - range.location);
        if (actualRange)
            *actualRange = range;
        return [markedText attributedSubstringFromRange:range];
    }
    if (actualRange)
        *actualRange = kEmptyRange;
    return nil;
}

- (NSUInteger)characterIndexForPoint:(NSPoint)point
{
    if (window->ns.onTextInput)
        return NSNotFound; // No character hit boxes in the GUI-free client.
    return 0;
}

- (NSInteger)windowLevel
{
    return [[self window] level];
}

- (NSRect)firstRectForCharacterRange:(NSRange)range
                         actualRange:(NSRangePointer)actualRange
{
    if (window->ns.onTextInput)
    {
        // The app supplies one anchor for the entire preedit. Report the
        // covered range even when AppKit is looking up an individual clause.
        const NSUInteger length = [markedText length];
        if (range.location > length)
            range = NSMakeRange(markedSelection.location, 0);
        else
            range.length = MIN(range.length, length - range.location);

        if (actualRange)
            *actualRange = range;

        const NSRect bounds = [self convertRectToBacking:[self bounds]];
        const NSRect caret = NSMakeRect(NSMinX(bounds) + textInputRect.origin.x,
                                        NSMaxY(bounds) - NSMaxY(textInputRect),
                                        range.length ? textInputRect.size.width : 0,
                                        textInputRect.size.height);
        const NSRect local = [self convertRectFromBacking:caret];
        return [[self window] convertRectToScreen:[self convertRect:local toView:nil]];
    }
    const NSRect frame = [window->ns.view frame];
    return NSMakeRect(frame.origin.x, frame.origin.y, 0.0, 0.0);
}

- (void)insertText:(id)string replacementRange:(NSRange)replacementRange
{
    if (window->ns.suppressTextInput)
        return;

    NSString* characters;
    if ([string isKindOfClass:[NSAttributedString class]])
        characters = [string string];
    else
        characters = (NSString*) string;

    if (window->ns.onTextInput)
    {
        // Do not feed the same commit back through GLFW's scalar callback.
        if ([characters length] == 1)
        {
            const unichar ch = [characters characterAtIndex:0];
            if (ch >= 0xf700 && ch <= 0xf7ff)
                return;
        }

        window->ns.onTextInput(window->ns.textInputReceiver, (CFStringRef) characters,
                               CFRangeMake(kCFNotFound, 0));
        // [Siv3D] A partial commit can replace the leading clause while
        // the rest of the marked string stays under IME control.
        if (replacementRange.location == 0 && replacementRange.length < [markedText length])
        {
            const NSUInteger start = MAX(markedSelection.location, replacementRange.length);
            const NSUInteger end = MAX(NSMaxRange(markedSelection), replacementRange.length);
            [markedText deleteCharactersInRange:replacementRange];
            markedSelection = NSMakeRange(start - replacementRange.length, end - start);
            [self s3d_reportMarkedText];
            return;
        }
        [[markedText mutableString] setString:@""];
        markedSelection = NSMakeRange(0, 0);
        return;
    }

    NSEvent* event = [NSApp currentEvent];
    const int mods = translateFlags([event modifierFlags]);
    const int plain = !(mods & GLFW_MOD_SUPER);
    NSRange range = NSMakeRange(0, [characters length]);
    while (range.length)
    {
        uint32_t codepoint = 0;

        if ([characters getBytes:&codepoint
                       maxLength:sizeof(codepoint)
                      usedLength:NULL
                        encoding:NSUTF32StringEncoding
                         options:0
                           range:range
                  remainingRange:&range])
        {
            if (codepoint >= 0xf700 && codepoint <= 0xf7ff)
                continue;

            _glfwInputChar(window, codepoint, mods, plain);
        }
    }
}

- (void)doCommandBySelector:(SEL)selector
{
    // [Siv3D] Only commands forwarded by Cocoa reach the application.
    if (!window->ns.onTextInput || window->ns.suppressTextInput)
        return;
    if ([self hasMarkedText])
    {
        if (selector == @selector(cancelOperation:))
            [self s3d_discardMarkedText];
        return;
    }
    if (interpretingMarkedKey)
        return;

    CFStringRef command;
    if (selector == @selector(deleteBackward:))
        command = CFSTR("\b");
    else if (selector == @selector(deleteForward:))
        command = CFSTR("\x7f");
    else if (selector == @selector(insertNewline:) || selector == @selector(insertLineBreak:) ||
             selector == @selector(insertNewlineIgnoringFieldEditor:))
        command = CFSTR("\r");
    else if (selector == @selector(insertTab:) || selector == @selector(insertTabIgnoringFieldEditor:))
        command = CFSTR("\t");
    else if (selector == @selector(cancelOperation:))
        command = CFSTR("\x1b");
    else
        return;

    window->ns.onTextInput(window->ns.textInputReceiver, command, CFRangeMake(kCFNotFound, 0));
}

@end


//------------------------------------------------------------------------
// GLFW window class
//------------------------------------------------------------------------

@implementation GLFWWindow

- (void)setGlfwWindow:(_GLFWwindow*)glfwWindow
{
    window = glfwWindow;
}

// [Siv3D] Fullscreen actions only enqueue a request. The engine
// consumes it at its frame boundary, through the public API's transition path.
- (void)toggleFullScreen:(id)sender
{
    [self toggleFullscreen_Siv3D:sender];
}

- (void)toggleFullscreen_Siv3D:(id)sender
{
    if (!window || window->ns.fullscreenToggle == SIV3D_FULLSCREEN_NATIVE)
    {
        [super toggleFullScreen:sender];
        return;
    }

    NSEvent* event = [NSApp currentEvent];
    if ([event type] == NSEventTypeKeyDown && [event isARepeat])
        return;

    if (window->ns.fullscreenToggle == SIV3D_FULLSCREEN_ENABLED)
        window->ns.fullscreenToggle = SIV3D_FULLSCREEN_REQUESTED;
}

- (BOOL)validateMenuItem:(NSMenuItem*)item
{
    if (window && window->ns.fullscreenToggle != SIV3D_FULLSCREEN_NATIVE)
    {
        if ([item action] == @selector(toggleFullscreen_Siv3D:) ||
            [item action] == @selector(toggleFullScreen:))
        {
            [item setTitle:window->monitor ? @"Exit Full Screen" : @"Enter Full Screen"];
            return window->ns.fullscreenToggle != SIV3D_FULLSCREEN_DISABLED;
        }
    }
    return [super validateMenuItem:item];
}

- (BOOL)canBecomeKeyWindow
{
    // Required for NSWindowStyleMaskBorderless windows
    return YES;
}

- (BOOL)canBecomeMainWindow
{
    return YES;
}

@end


// Create the Cocoa window
//
static GLFWbool createNativeWindow(_GLFWwindow* window,
                                   const _GLFWwndconfig* wndconfig,
                                   const _GLFWfbconfig* fbconfig)
{
    window->ns.delegate = [[GLFWWindowDelegate alloc] initWithGlfwWindow:window];
    if (window->ns.delegate == nil)
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "Cocoa: Failed to create window delegate");
        return GLFW_FALSE;
    }

    NSRect contentRect;

    if (window->monitor)
    {
        GLFWvidmode mode;
        int xpos, ypos;

        _glfwGetVideoModeCocoa(window->monitor, &mode);
        _glfwGetMonitorPosCocoa(window->monitor, &xpos, &ypos);

        contentRect = NSMakeRect(xpos, ypos, mode.width, mode.height);
    }
    else
    {
        if (wndconfig->xpos == GLFW_ANY_POSITION ||
            wndconfig->ypos == GLFW_ANY_POSITION)
        {
            contentRect = NSMakeRect(0, 0, wndconfig->width, wndconfig->height);
        }
        else
        {
            const int xpos = wndconfig->xpos;
            const int ypos = _glfwTransformYCocoa(wndconfig->ypos + wndconfig->height - 1);
            contentRect = NSMakeRect(xpos, ypos, wndconfig->width, wndconfig->height);
        }
    }

    NSUInteger styleMask = NSWindowStyleMaskMiniaturizable;

    if (window->monitor || !window->decorated)
        styleMask |= NSWindowStyleMaskBorderless;
    else
    {
        styleMask |= (NSWindowStyleMaskTitled | NSWindowStyleMaskClosable);

        if (window->resizable)
            styleMask |= NSWindowStyleMaskResizable;
    }

    window->ns.object = [[GLFWWindow alloc]
        initWithContentRect:contentRect
                  styleMask:styleMask
                    backing:NSBackingStoreBuffered
                      defer:NO];

    if (window->ns.object == nil)
    {
        _glfwInputError(GLFW_PLATFORM_ERROR, "Cocoa: Failed to create window");
        return GLFW_FALSE;
    }

    [window->ns.object setGlfwWindow:window];

    if (window->monitor)
        [window->ns.object setLevel:NSMainMenuWindowLevel + 1];
    else
    {
        if (wndconfig->xpos == GLFW_ANY_POSITION ||
            wndconfig->ypos == GLFW_ANY_POSITION)
        {
            [(NSWindow*) window->ns.object center];
            _glfw.ns.cascadePoint =
                NSPointToCGPoint([window->ns.object cascadeTopLeftFromPoint:
                                NSPointFromCGPoint(_glfw.ns.cascadePoint)]);
        }

        if (wndconfig->resizable)
        {
            const NSWindowCollectionBehavior behavior =
                NSWindowCollectionBehaviorFullScreenPrimary |
                NSWindowCollectionBehaviorManaged;
            [window->ns.object setCollectionBehavior:behavior];
        }
        else
        {
            const NSWindowCollectionBehavior behavior =
                NSWindowCollectionBehaviorFullScreenNone;
            [window->ns.object setCollectionBehavior:behavior];
        }

        if (wndconfig->floating)
            [window->ns.object setLevel:NSFloatingWindowLevel];

        if (wndconfig->maximized)
            [window->ns.object zoom:nil];
    }

    if (strlen(wndconfig->ns.frameName))
        [window->ns.object setFrameAutosaveName:@(wndconfig->ns.frameName)];

    window->ns.view = [[GLFWContentView alloc] initWithGlfwWindow:window];
    window->ns.scaleFramebuffer = wndconfig->scaleFramebuffer;

    if (fbconfig->transparent)
    {
        [window->ns.object setOpaque:NO];
        [window->ns.object setHasShadow:NO];
        [window->ns.object setBackgroundColor:[NSColor clearColor]];
    }

    [window->ns.object setContentView:window->ns.view];
    [window->ns.object makeFirstResponder:window->ns.view];
    [window->ns.object setTitle:@(window->title)];
    [window->ns.object setDelegate:window->ns.delegate];
    [window->ns.object setAcceptsMouseMovedEvents:YES];
    [window->ns.object setRestorable:NO];

#if MAC_OS_X_VERSION_MAX_ALLOWED >= 101200
    if ([window->ns.object respondsToSelector:@selector(setTabbingMode:)])
        [window->ns.object setTabbingMode:NSWindowTabbingModeDisallowed];
#endif

    _glfwGetWindowSizeCocoa(window, &window->ns.width, &window->ns.height);
    _glfwGetFramebufferSizeCocoa(window, &window->ns.fbWidth, &window->ns.fbHeight);

    return GLFW_TRUE;
}


//////////////////////////////////////////////////////////////////////////
//////                       GLFW internal API                      //////
//////////////////////////////////////////////////////////////////////////

// Transforms a y-coordinate between the CG display and NS screen spaces
//
float _glfwTransformYCocoa(float y)
{
    return CGDisplayBounds(CGMainDisplayID()).size.height - y - 1;
}


//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

GLFWbool _glfwCreateWindowCocoa(_GLFWwindow* window,
                                const _GLFWwndconfig* wndconfig,
                                const _GLFWctxconfig* ctxconfig,
                                const _GLFWfbconfig* fbconfig)
{
    @autoreleasepool {

    if (!createNativeWindow(window, wndconfig, fbconfig))
        return GLFW_FALSE;

    if (ctxconfig->client != GLFW_NO_API)
    {
		//-----------------------------------------------
		//
		//	[Siv3D]
		//
		/*
        if (ctxconfig->source == GLFW_NATIVE_CONTEXT_API)
        {
            if (!_glfwInitNSGL())
                return GLFW_FALSE;
            if (!_glfwCreateContextNSGL(window, ctxconfig, fbconfig))
                return GLFW_FALSE;
        }
        else if (ctxconfig->source == GLFW_EGL_CONTEXT_API)
        {
            // EGL implementation on macOS use CALayer* EGLNativeWindowType so we
            // need to get the layer for EGL window surface creation.
            [window->ns.view setWantsLayer:YES];
            window->ns.layer = [window->ns.view layer];

            if (!_glfwInitEGL())
                return GLFW_FALSE;
            if (!_glfwCreateContextEGL(window, ctxconfig, fbconfig))
                return GLFW_FALSE;
        }
        else if (ctxconfig->source == GLFW_OSMESA_CONTEXT_API)
        {
            if (!_glfwInitOSMesa())
                return GLFW_FALSE;
            if (!_glfwCreateContextOSMesa(window, ctxconfig, fbconfig))
                return GLFW_FALSE;
        }

        if (!_glfwRefreshContextAttribs(window, ctxconfig))
            return GLFW_FALSE;
		 */
		//
		//-----------------------------------------------
    }

    if (wndconfig->mousePassthrough)
        _glfwSetWindowMousePassthroughCocoa(window, GLFW_TRUE);

    if (window->monitor)
    {
        _glfwShowWindowCocoa(window);
        _glfwFocusWindowCocoa(window);
        acquireMonitor(window);

        if (wndconfig->centerCursor)
            _glfwCenterCursorInContentArea(window);
    }
    else
    {
        if (wndconfig->visible)
        {
            _glfwShowWindowCocoa(window);
            if (wndconfig->focused)
                _glfwFocusWindowCocoa(window);
        }
    }

    return GLFW_TRUE;

    } // autoreleasepool
}

void _glfwDestroyWindowCocoa(_GLFWwindow* window)
{
    @autoreleasepool {

    // [Siv3D] Cocoa can deliver screen changes before GLFW unlinks this window.
    window->ns.onMonitorChange = NULL;
    window->ns.onTextInput = NULL;
    window->ns.textInputReceiver = NULL;

    if (_glfw.ns.disabledCursorWindow == window)
        _glfw.ns.disabledCursorWindow = NULL;

    [window->ns.object orderOut:nil];

    if (window->monitor)
    {
        releaseMonitor(window);
        _glfwInputWindowMonitor(window, NULL);
    }

    if (window->context.destroy)
        window->context.destroy(window);

    [window->ns.object setDelegate:nil];
    [window->ns.delegate release];
    window->ns.delegate = nil;

    [window->ns.view release];
    window->ns.view = nil;

    [window->ns.object close];
    window->ns.object = nil;

    // HACK: Allow Cocoa to catch up before returning
    _glfwPollEventsCocoa();

    } // autoreleasepool
}

void _glfwSetWindowTitleCocoa(_GLFWwindow* window, const char* title)
{
    @autoreleasepool {
    NSString* string = @(title);
    [window->ns.object setTitle:string];
    // HACK: Set the miniwindow title explicitly as setTitle: doesn't update it
    //       if the window lacks NSWindowStyleMaskTitled
    [window->ns.object setMiniwindowTitle:string];
    } // autoreleasepool
}

void _glfwSetWindowIconCocoa(_GLFWwindow* window,
                             int count, const GLFWimage* images)
{
    _glfwInputError(GLFW_FEATURE_UNAVAILABLE,
                    "Cocoa: Regular windows do not have icons on macOS");
}

//-----------------------------------------------
//
//	[Siv3D]
//
void _glfwGetWindowPosCocoa(_GLFWwindow* window, int* xpos, int* ypos)
{
    @autoreleasepool
	{
		const NSArray<NSScreen*>* screens = [NSScreen screens];
		
		if (screens.count < 1)
		{
			xpos = ypos = 0;
			return;
		}
		
		const float zeroScreenHeight = [screens[0] frame].size.height;
		const NSScreen* currentWindowScreen = [window->ns.object screen];
		
		const NSRect frameRect = [window->ns.object frame];
		const NSRect retinaFrameRect = [currentWindowScreen convertRectToBacking: frameRect];
		
		// ウィンドウの左上の座標（macOS 座標系）
		const float retinaFax = retinaFrameRect.origin.x;
		const float retinaFay = (retinaFrameRect.origin.y + retinaFrameRect.size.height);
				
		const NSRect screenRect = [currentWindowScreen frame];
		const NSRect retinaScreenRect = [currentWindowScreen convertRectToBacking: screenRect];
		const float scaleFactor = [currentWindowScreen backingScaleFactor];
		
		// スクリーンの左上の座標（macOS 座標系）
		const float retinaAx = retinaScreenRect.origin.x;
		const float retinaAy = (retinaScreenRect.origin.y + retinaScreenRect.size.height);
		
		// スクリーンの左上の座標（Siv3D 座標系）
		const float retinaSx = retinaAx;
		const float retinaSy = (zeroScreenHeight * scaleFactor - retinaAy);
		
		// スクリーン左上からのウィンドウ位置オフセット
		const float retinaOx = (retinaFax - retinaAx);
		const float retinaOy = (retinaScreenRect.size.height - (retinaFay - retinaScreenRect.origin.y));
		
		//const float scaleFactor = [currentWindowScreen backingScaleFactor];
		
		if (xpos)
			*xpos = (int)(roundf(retinaSx + retinaOx));
		
		if (ypos)
			*ypos = (int)(roundf(retinaSy + retinaOy));
				
    } // autoreleasepool
}

void _glfwSetWindowPosCocoa(_GLFWwindow* window, int retinaX, int retinaY)
{
    @autoreleasepool
	{
		const NSArray<NSScreen*>* screens = [NSScreen screens];
		
		if (screens.count < 1)
		{
			return;
		}
		
		const float zeroScreenHeight = [screens[0] frame].size.height;
	
		for (NSScreen* screen in screens)
		{
			const NSRect screenRect = [screen frame];
			const NSRect retinaScreenRect = [screen convertRectToBacking: screenRect];
			const float scaleFactor = [screen backingScaleFactor];

			// スクリーンの左上の座標（macOS 座標系）
			const float ax = screenRect.origin.x;
			const float ay = (screenRect.origin.y + screenRect.size.height);
			const float retinaAx = retinaScreenRect.origin.x;
			const float retinaAy = (retinaScreenRect.origin.y + retinaScreenRect.size.height);
			
			// スクリーンの左上の座標（Siv3D 座標系）
			const float retinaSx = retinaAx;
			const float retinaSy = (zeroScreenHeight * scaleFactor - retinaAy);
			
			//NSLog(@"retinaZeroScreenHeight %f retinaAy %f", retinaZeroScreenHeight, retinaAy);
			
			// スクリーンの幅と高さ
			const float retinaW = retinaScreenRect.size.width;
			const float retinaH = retinaScreenRect.size.height;
	
			//NSLog(@"check %f %f %f %f", retinaSx, retinaSy, (retinaSx + retinaW), (retinaSy + retinaH));
			
			if ((retinaSx <= retinaX) && (retinaX <= (retinaSx + retinaW))
				&& (retinaSy <= retinaY) && (retinaY <= (retinaSy + retinaH)))
			{
				// スクリーン左上からの位置オフセット
				const float retinaOx = (retinaX - retinaSx);
				const float retinaOy = (retinaY - retinaSy);
				
				//NSLog(@"retinaSy %f retinaAy %f", retinaSy, retinaAy);
				//NSLog(@"retinaOx %f retinaOy %f", retinaOx, retinaOy);
				
				const float awx = (ax + retinaOx / scaleFactor);
				const float awy = (ay - retinaOy / scaleFactor);
				
				const NSRect frameRect = [window->ns.object frame];
				const float awoy = (awy - frameRect.size.height);
				
				NSPoint pos;
				pos.x = awx;
				pos.y = awoy;
				
				//NSLog(@"pos.x %f pos.y %f", pos.x, pos.y);
				
				[window->ns.object setFrameOrigin:pos];
				return;
			}
		}
    } // autoreleasepool
}

void _glfwGetWindowSizeCocoa(_GLFWwindow* window, int* width, int* height)
{
    @autoreleasepool {

	const NSRect frameRect = [window->ns.object frame];
	const NSRect retinaFrameRect = [window->ns.object convertRectToBacking:frameRect];

    if (width)
        *width = retinaFrameRect.size.width;
    if (height)
        *height = retinaFrameRect.size.height;

    } // autoreleasepool
}
//
//-----------------------------------------------

void _glfwSetWindowSizeCocoa(_GLFWwindow* window, int width, int height)
{
    @autoreleasepool {

    if (window->monitor)
    {
        if (window->monitor->window == window)
            acquireMonitor(window);
    }
    else
    {
        NSRect contentRect =
            [window->ns.object contentRectForFrameRect:[window->ns.object frame]];
        contentRect.origin.y += contentRect.size.height - height;
        contentRect.size = NSMakeSize(width, height);
        [window->ns.object setFrame:[window->ns.object frameRectForContentRect:contentRect]
                            display:YES];
    }

    } // autoreleasepool
}

void _glfwSetWindowSizeLimitsCocoa(_GLFWwindow* window,
                                   int minwidth, int minheight,
                                   int maxwidth, int maxheight)
{
    @autoreleasepool {

    if (minwidth == GLFW_DONT_CARE || minheight == GLFW_DONT_CARE)
        [window->ns.object setContentMinSize:NSMakeSize(0, 0)];
    else
        [window->ns.object setContentMinSize:NSMakeSize(minwidth, minheight)];

    if (maxwidth == GLFW_DONT_CARE || maxheight == GLFW_DONT_CARE)
        [window->ns.object setContentMaxSize:NSMakeSize(DBL_MAX, DBL_MAX)];
    else
        [window->ns.object setContentMaxSize:NSMakeSize(maxwidth, maxheight)];

    } // autoreleasepool
}

void _glfwSetWindowAspectRatioCocoa(_GLFWwindow* window, int numer, int denom)
{
    @autoreleasepool {
    if (numer == GLFW_DONT_CARE || denom == GLFW_DONT_CARE)
        [window->ns.object setResizeIncrements:NSMakeSize(1.0, 1.0)];
    else
        [window->ns.object setContentAspectRatio:NSMakeSize(numer, denom)];
    } // autoreleasepool
}

void _glfwGetFramebufferSizeCocoa(_GLFWwindow* window, int* width, int* height)
{
    @autoreleasepool {

    const NSRect contentRect = [window->ns.view frame];
    const NSRect fbRect = [window->ns.view convertRectToBacking:contentRect];

    if (width)
        *width = (int) fbRect.size.width;
    if (height)
        *height = (int) fbRect.size.height;

    } // autoreleasepool
}

void _glfwGetWindowFrameSizeCocoa(_GLFWwindow* window,
                                  int* left, int* top,
                                  int* right, int* bottom)
{
    @autoreleasepool {

    const NSRect contentRect = [window->ns.view frame];
    const NSRect frameRect = [window->ns.object frameRectForContentRect:contentRect];

    if (left)
        *left = contentRect.origin.x - frameRect.origin.x;
    if (top)
        *top = frameRect.origin.y + frameRect.size.height -
               contentRect.origin.y - contentRect.size.height;
    if (right)
        *right = frameRect.origin.x + frameRect.size.width -
                 contentRect.origin.x - contentRect.size.width;
    if (bottom)
        *bottom = contentRect.origin.y - frameRect.origin.y;

    } // autoreleasepool
}

void _glfwGetWindowContentScaleCocoa(_GLFWwindow* window,
                                     float* xscale, float* yscale)
{
    @autoreleasepool {

    const NSRect points = [window->ns.view frame];
    const NSRect pixels = [window->ns.view convertRectToBacking:points];

    if (xscale)
        *xscale = (float) (pixels.size.width / points.size.width);
    if (yscale)
        *yscale = (float) (pixels.size.height / points.size.height);

    } // autoreleasepool
}

void _glfwIconifyWindowCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    [window->ns.object miniaturize:nil];
    } // autoreleasepool
}

void _glfwRestoreWindowCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    if ([window->ns.object isMiniaturized])
        [window->ns.object deminiaturize:nil];
    else if ([window->ns.object isZoomed])
        [window->ns.object zoom:nil];
    } // autoreleasepool
}

void _glfwMaximizeWindowCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    if (![window->ns.object isZoomed])
        [window->ns.object zoom:nil];
    } // autoreleasepool
}

void _glfwShowWindowCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    [window->ns.object orderFront:nil];
    } // autoreleasepool
}

void _glfwHideWindowCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    [window->ns.object orderOut:nil];
    } // autoreleasepool
}

void _glfwRequestWindowAttentionCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    [NSApp requestUserAttention:NSInformationalRequest];
    } // autoreleasepool
}

void _glfwFocusWindowCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    // Make us the active application
    // HACK: This is here to prevent applications using only hidden windows from
    //       being activated, but should probably not be done every time any
    //       window is shown
    [NSApp activateIgnoringOtherApps:YES];
    [window->ns.object makeKeyAndOrderFront:nil];
    } // autoreleasepool
}

void _glfwSetWindowMonitorCocoa(_GLFWwindow* window,
                                _GLFWmonitor* monitor,
                                int xpos, int ypos,
                                int width, int height,
                                int refreshRate)
{
    @autoreleasepool {

    if (window->monitor == monitor)
    {
        if (monitor)
        {
            if (monitor->window == window)
                acquireMonitor(window);
        }
        else
        {
            const NSRect contentRect =
                NSMakeRect(xpos, _glfwTransformYCocoa(ypos + height - 1), width, height);
            const NSUInteger styleMask = [window->ns.object styleMask];
            const NSRect frameRect =
                [window->ns.object frameRectForContentRect:contentRect
                                                 styleMask:styleMask];

            [window->ns.object setFrame:frameRect display:YES];
        }

        return;
    }

    if (window->monitor)
        releaseMonitor(window);

    _glfwInputWindowMonitor(window, monitor);

    // HACK: Allow the state cached in Cocoa to catch up to reality
    // TODO: Solve this in a less terrible way
    _glfwPollEventsCocoa();

    NSUInteger styleMask = [window->ns.object styleMask];

    if (window->monitor)
    {
        styleMask &= ~(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable);
        styleMask |= NSWindowStyleMaskBorderless;
    }
    else
    {
        if (window->decorated)
        {
            styleMask &= ~NSWindowStyleMaskBorderless;
            styleMask |= (NSWindowStyleMaskTitled | NSWindowStyleMaskClosable);
        }

        if (window->resizable)
            styleMask |= NSWindowStyleMaskResizable;
        else
            styleMask &= ~NSWindowStyleMaskResizable;
    }

    [window->ns.object setStyleMask:styleMask];
    // HACK: Changing the style mask can cause the first responder to be cleared
    [window->ns.object makeFirstResponder:window->ns.view];

    if (window->monitor)
    {
        [window->ns.object setLevel:NSMainMenuWindowLevel + 1];
        [window->ns.object setHasShadow:NO];

        acquireMonitor(window);
    }
    else
    {
        NSRect contentRect = NSMakeRect(xpos, _glfwTransformYCocoa(ypos + height - 1),
                                        width, height);
        NSRect frameRect = [window->ns.object frameRectForContentRect:contentRect
                                                            styleMask:styleMask];
        [window->ns.object setFrame:frameRect display:YES];

        if (window->numer != GLFW_DONT_CARE &&
            window->denom != GLFW_DONT_CARE)
        {
            [window->ns.object setContentAspectRatio:NSMakeSize(window->numer,
                                                                window->denom)];
        }

        if (window->minwidth != GLFW_DONT_CARE &&
            window->minheight != GLFW_DONT_CARE)
        {
            [window->ns.object setContentMinSize:NSMakeSize(window->minwidth,
                                                            window->minheight)];
        }

        if (window->maxwidth != GLFW_DONT_CARE &&
            window->maxheight != GLFW_DONT_CARE)
        {
            [window->ns.object setContentMaxSize:NSMakeSize(window->maxwidth,
                                                            window->maxheight)];
        }

        if (window->floating)
            [window->ns.object setLevel:NSFloatingWindowLevel];
        else
            [window->ns.object setLevel:NSNormalWindowLevel];

        if (window->resizable)
        {
            const NSWindowCollectionBehavior behavior =
                NSWindowCollectionBehaviorFullScreenPrimary |
                NSWindowCollectionBehaviorManaged;
            [window->ns.object setCollectionBehavior:behavior];
        }
        else
        {
            const NSWindowCollectionBehavior behavior =
                NSWindowCollectionBehaviorFullScreenNone;
            [window->ns.object setCollectionBehavior:behavior];
        }

        [window->ns.object setHasShadow:YES];
        // HACK: Clearing NSWindowStyleMaskTitled resets and disables the window
        //       title property but the miniwindow title property is unaffected
        [window->ns.object setTitle:[window->ns.object miniwindowTitle]];
    }

    applyEngineFullscreenPolicy(window);

    } // autoreleasepool
}

GLFWbool _glfwWindowFocusedCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    return [window->ns.object isKeyWindow];
    } // autoreleasepool
}

GLFWbool _glfwWindowIconifiedCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    return [window->ns.object isMiniaturized];
    } // autoreleasepool
}

GLFWbool _glfwWindowVisibleCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    return [window->ns.object isVisible];
    } // autoreleasepool
}

GLFWbool _glfwWindowMaximizedCocoa(_GLFWwindow* window)
{
    @autoreleasepool {

    if (window->resizable)
        return [window->ns.object isZoomed];
    else
        return GLFW_FALSE;

    } // autoreleasepool
}

GLFWbool _glfwWindowHoveredCocoa(_GLFWwindow* window)
{
    @autoreleasepool {

    const NSPoint point = [NSEvent mouseLocation];

    if ([NSWindow windowNumberAtPoint:point belowWindowWithWindowNumber:0] !=
        [window->ns.object windowNumber])
    {
        return GLFW_FALSE;
    }

    return NSMouseInRect(point,
        [window->ns.object convertRectToScreen:[window->ns.view frame]], NO);

    } // autoreleasepool
}

GLFWbool _glfwFramebufferTransparentCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    return ![window->ns.object isOpaque] && ![window->ns.view isOpaque];
    } // autoreleasepool
}

void _glfwSetWindowResizableCocoa(_GLFWwindow* window, GLFWbool enabled)
{
    @autoreleasepool {

    const NSUInteger styleMask = [window->ns.object styleMask];
    if (enabled)
    {
        [window->ns.object setStyleMask:(styleMask | NSWindowStyleMaskResizable)];
        const NSWindowCollectionBehavior behavior =
            NSWindowCollectionBehaviorFullScreenPrimary |
            NSWindowCollectionBehaviorManaged;
        [window->ns.object setCollectionBehavior:behavior];
    }
    else
    {
        [window->ns.object setStyleMask:(styleMask & ~NSWindowStyleMaskResizable)];
        const NSWindowCollectionBehavior behavior =
            NSWindowCollectionBehaviorFullScreenNone;
        [window->ns.object setCollectionBehavior:behavior];
    }

    applyEngineFullscreenPolicy(window);

    } // autoreleasepool
}

void _glfwSetWindowDecoratedCocoa(_GLFWwindow* window, GLFWbool enabled)
{
    @autoreleasepool {

    NSUInteger styleMask = [window->ns.object styleMask];
    if (enabled)
    {
        styleMask |= (NSWindowStyleMaskTitled | NSWindowStyleMaskClosable);
        styleMask &= ~NSWindowStyleMaskBorderless;
    }
    else
    {
        styleMask |= NSWindowStyleMaskBorderless;
        styleMask &= ~(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable);
    }

    [window->ns.object setStyleMask:styleMask];
    [window->ns.object makeFirstResponder:window->ns.view];

    applyEngineFullscreenPolicy(window);

    } // autoreleasepool
}

void _glfwSetWindowFloatingCocoa(_GLFWwindow* window, GLFWbool enabled)
{
    @autoreleasepool {
    if (enabled)
        [window->ns.object setLevel:NSFloatingWindowLevel];
    else
        [window->ns.object setLevel:NSNormalWindowLevel];
    } // autoreleasepool
}

void _glfwSetWindowMousePassthroughCocoa(_GLFWwindow* window, GLFWbool enabled)
{
    @autoreleasepool {
    [window->ns.object setIgnoresMouseEvents:enabled];
    }
}

float _glfwGetWindowOpacityCocoa(_GLFWwindow* window)
{
    @autoreleasepool {
    return (float) [window->ns.object alphaValue];
    } // autoreleasepool
}

void _glfwSetWindowOpacityCocoa(_GLFWwindow* window, float opacity)
{
    @autoreleasepool {
    [window->ns.object setAlphaValue:opacity];
    } // autoreleasepool
}

void _glfwSetRawMouseMotionCocoa(_GLFWwindow *window, GLFWbool enabled)
{
    _glfwInputError(GLFW_FEATURE_UNIMPLEMENTED,
                    "Cocoa: Raw mouse motion not yet implemented");
}

GLFWbool _glfwRawMouseMotionSupportedCocoa(void)
{
    return GLFW_FALSE;
}

void _glfwPollEventsCocoa(void)
{
    @autoreleasepool {

    for (;;)
    {
        NSEvent* event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                            untilDate:[NSDate distantPast]
                                               inMode:NSDefaultRunLoopMode
                                              dequeue:YES];
        if (event == nil)
            break;

        [NSApp sendEvent:event];
    }

    } // autoreleasepool
}

void _glfwWaitEventsCocoa(void)
{
    @autoreleasepool {

    // I wanted to pass NO to dequeue:, and rely on PollEvents to
    // dequeue and send.  For reasons not at all clear to me, passing
    // NO to dequeue: causes this method never to return.
    NSEvent *event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                        untilDate:[NSDate distantFuture]
                                           inMode:NSDefaultRunLoopMode
                                          dequeue:YES];
    [NSApp sendEvent:event];

    _glfwPollEventsCocoa();

    } // autoreleasepool
}

void _glfwWaitEventsTimeoutCocoa(double timeout)
{
    @autoreleasepool {

    NSDate* date = [NSDate dateWithTimeIntervalSinceNow:timeout];
    NSEvent* event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                        untilDate:date
                                           inMode:NSDefaultRunLoopMode
                                          dequeue:YES];
    if (event)
        [NSApp sendEvent:event];

    _glfwPollEventsCocoa();

    } // autoreleasepool
}

void _glfwPostEmptyEventCocoa(void)
{
    @autoreleasepool {

    NSEvent* event = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                        location:NSMakePoint(0, 0)
                                   modifierFlags:0
                                       timestamp:0
                                    windowNumber:0
                                         context:nil
                                         subtype:0
                                           data1:0
                                           data2:0];
    [NSApp postEvent:event atStart:YES];

    } // autoreleasepool
}

//-----------------------------------------------
//
//	[Siv3D]
//
/*
void _glfwGetCursorPosCocoa(_GLFWwindow* window, double* xpos, double* ypos)
{
    @autoreleasepool {

    const NSRect contentRect = [window->ns.view frame];
    // NOTE: The returned location uses base 0,1 not 0,0
    const NSPoint pos = [window->ns.object mouseLocationOutsideOfEventStream];

    if (xpos)
        *xpos = pos.x;
    if (ypos)
        *ypos = contentRect.size.height - pos.y;

    } // autoreleasepool
}
*/
void _glfwGetCursorPosCocoa(_GLFWwindow* window, double* xpos, double* ypos)
{
	@autoreleasepool {

	const NSRect contentRect = [window->ns.view frame];
	const NSRect retinaContentRect = [window->ns.view convertRectToBacking:contentRect];
		
	// NOTE: The returned location uses base 0,1 not 0,0
	const NSPoint pos = [window->ns.object mouseLocationOutsideOfEventStream];
	const NSPoint retinaPos = [window->ns.object convertPointToBacking:pos];

	if (xpos)
		*xpos = retinaPos.x;
	if (ypos)
		*ypos = (retinaContentRect.size.height - retinaPos.y);

	} // autoreleasepool
}

/*
void _glfwSetCursorPosCocoa(_GLFWwindow* window, double x, double y)
{
    @autoreleasepool {

    updateCursorImage(window);

    const NSRect contentRect = [window->ns.view frame];
    // NOTE: The returned location uses base 0,1 not 0,0
    const NSPoint pos = [window->ns.object mouseLocationOutsideOfEventStream];

    window->ns.cursorWarpDeltaX += x - pos.x;
    window->ns.cursorWarpDeltaY += y - contentRect.size.height + pos.y;

    if (window->monitor)
    {
        CGDisplayMoveCursorToPoint(window->monitor->ns.displayID,
                                   CGPointMake(x, y));
    }
    else
    {
        const NSRect localRect = NSMakeRect(x, contentRect.size.height - y - 1, 0, 0);
        const NSRect globalRect = [window->ns.object convertRectToScreen:localRect];
        const NSPoint globalPoint = globalRect.origin;

        CGWarpMouseCursorPosition(CGPointMake(globalPoint.x,
                                              _glfwTransformYCocoa(globalPoint.y)));
    }

    // HACK: Calling this right after setting the cursor position prevents macOS
    //       from freezing the cursor for a fraction of a second afterwards
    if (window->cursorMode != GLFW_CURSOR_DISABLED)
        CGAssociateMouseAndMouseCursorPosition(true);

    } // autoreleasepool
}
*/

void _glfwSetCursorPosCocoa(_GLFWwindow* window, double x, double y)
{
	@autoreleasepool
	{
		updateCursorImage(window);

		const NSArray<NSScreen*>* screens = [NSScreen screens];
		
		if (screens.count < 1)
		{
			return;
		}
		
		const float zeroScreenHeight = [screens[0] frame].size.height;
		const NSScreen* currentWindowScreen = [window->ns.object screen];
		
		const NSRect frameRect = [window->ns.object frame];
		const NSRect retinaFrameRect = [currentWindowScreen convertRectToBacking: frameRect];
		
		const NSRect contentRect = [window->ns.object contentRectForFrameRect: frameRect];
		const NSRect retinaContentRect = [window->ns.object convertRectToBacking: contentRect];
		const float titleBarHeight = (retinaFrameRect.size.height - retinaContentRect.size.height);
		
		// ウィンドウの左上の座標（macOS 座標系）
		const float retinaFax = retinaFrameRect.origin.x;
		const float retinaFay = (retinaFrameRect.origin.y + retinaFrameRect.size.height);
				
		const NSRect screenRect = [currentWindowScreen frame];
		const NSRect retinaScreenRect = [currentWindowScreen convertRectToBacking: screenRect];
		const float scaleFactor = [currentWindowScreen backingScaleFactor];
		
		// スクリーンの左上の座標（macOS 座標系）
		const float retinaAx = retinaScreenRect.origin.x;
		const float retinaAy = (retinaScreenRect.origin.y + retinaScreenRect.size.height);
		
		// スクリーンの左上の座標（Siv3D 座標系）
		const float retinaSx = retinaAx;
		const float retinaSy = (zeroScreenHeight * scaleFactor - retinaAy);

		// スクリーン左上からのウィンドウ位置オフセット
		const float retinaOx = (retinaFax - retinaAx);
		const float retinaOy = (retinaScreenRect.size.height - (retinaFay - retinaScreenRect.origin.y));

		// スクリーン左上からのシーン位置オフセット
		const float retinaCx = retinaOx;
		const float retinaCy = (retinaOy + titleBarHeight);

		// ターゲットのマウスカーソル座標（Siv3D 座標系）
		const float retinaCSX = (retinaSx + retinaCx + x);
		const float retinaCSY = (retinaSy + retinaCy + y);
		
		// ターゲットのマウスカーソル座標（global 座標系）
		const float CSX = retinaCSX / scaleFactor;
		const float CSY = retinaCSY / scaleFactor;

		// [Siv3D] Warp to the nearest desktop point. Break ties toward the
		// lower coordinate so the last Retina pixel stays inside the right/bottom edge.
		CGWarpMouseCursorPosition(CGPointMake(ceil(CSX - 0.5), ceil(CSY - 0.5)));

		// HACK: Calling this right after setting the cursor position prevents macOS
		//       from freezing the cursor for a fraction of a second afterwards
		if (window->cursorMode != GLFW_CURSOR_DISABLED)
			CGAssociateMouseAndMouseCursorPosition(true);
	} // autoreleasepool
}

//
//-----------------------------------------------
 
void _glfwSetCursorModeCocoa(_GLFWwindow* window, int mode)
{
    @autoreleasepool {

    if (mode == GLFW_CURSOR_CAPTURED)
    {
        _glfwInputError(GLFW_FEATURE_UNIMPLEMENTED,
                        "Cocoa: Captured cursor mode not yet implemented");
    }

    if (_glfwWindowFocusedCocoa(window))
        updateCursorMode(window);

    } // autoreleasepool
}

const char* _glfwGetScancodeNameCocoa(int scancode)
{
    @autoreleasepool {

    if (scancode < 0 || scancode > 0xff)
    {
        _glfwInputError(GLFW_INVALID_VALUE, "Invalid scancode %i", scancode);
        return NULL;
    }

    const int key = _glfw.ns.keycodes[scancode];
    if (key == GLFW_KEY_UNKNOWN)
        return NULL;

    UInt32 deadKeyState = 0;
    UniChar characters[4];
    UniCharCount characterCount = 0;

    if (UCKeyTranslate([(NSData*) _glfw.ns.unicodeData bytes],
                       scancode,
                       kUCKeyActionDisplay,
                       0,
                       LMGetKbdType(),
                       kUCKeyTranslateNoDeadKeysBit,
                       &deadKeyState,
                       sizeof(characters) / sizeof(characters[0]),
                       &characterCount,
                       characters) != noErr)
    {
        return NULL;
    }

    if (!characterCount)
        return NULL;

    CFStringRef string = CFStringCreateWithCharactersNoCopy(kCFAllocatorDefault,
                                                            characters,
                                                            characterCount,
                                                            kCFAllocatorNull);
    CFStringGetCString(string,
                       _glfw.ns.keynames[key],
                       sizeof(_glfw.ns.keynames[key]),
                       kCFStringEncodingUTF8);
    CFRelease(string);

    return _glfw.ns.keynames[key];

    } // autoreleasepool
}

int _glfwGetKeyScancodeCocoa(int key)
{
    return _glfw.ns.scancodes[key];
}

GLFWbool _glfwCreateCursorCocoa(_GLFWcursor* cursor,
                                const GLFWimage* image,
                                int xhot, int yhot)
{
    @autoreleasepool {

    NSImage* native;
    NSBitmapImageRep* rep;

    rep = [[NSBitmapImageRep alloc]
        initWithBitmapDataPlanes:NULL
                      pixelsWide:image->width
                      pixelsHigh:image->height
                   bitsPerSample:8
                 samplesPerPixel:4
                        hasAlpha:YES
                        isPlanar:NO
                  colorSpaceName:NSCalibratedRGBColorSpace
                    bitmapFormat:NSBitmapFormatAlphaNonpremultiplied
                     bytesPerRow:image->width * 4
                    bitsPerPixel:32];

    if (rep == nil)
        return GLFW_FALSE;

    memcpy([rep bitmapData], image->pixels, image->width * image->height * 4);

    native = [[NSImage alloc] initWithSize:NSMakeSize(image->width, image->height)];
    [native addRepresentation:rep];

    cursor->ns.object = [[NSCursor alloc] initWithImage:native
                                                hotSpot:NSMakePoint(xhot, yhot)];

    [native release];
    [rep release];

    if (cursor->ns.object == nil)
        return GLFW_FALSE;

    return GLFW_TRUE;

    } // autoreleasepool
}

GLFWbool _glfwCreateStandardCursorCocoa(_GLFWcursor* cursor, int shape)
{
    @autoreleasepool {

    SEL cursorSelector = NULL;

    // HACK: Try to use a private message
    switch (shape)
    {
        case GLFW_RESIZE_EW_CURSOR:
            cursorSelector = NSSelectorFromString(@"_windowResizeEastWestCursor");
            break;
        case GLFW_RESIZE_NS_CURSOR:
            cursorSelector = NSSelectorFromString(@"_windowResizeNorthSouthCursor");
            break;
        case GLFW_RESIZE_NWSE_CURSOR:
            cursorSelector = NSSelectorFromString(@"_windowResizeNorthWestSouthEastCursor");
            break;
        case GLFW_RESIZE_NESW_CURSOR:
            cursorSelector = NSSelectorFromString(@"_windowResizeNorthEastSouthWestCursor");
            break;
    }

    if (cursorSelector && [NSCursor respondsToSelector:cursorSelector])
    {
        id object = [NSCursor performSelector:cursorSelector];
        if ([object isKindOfClass:[NSCursor class]])
            cursor->ns.object = object;
    }

    if (!cursor->ns.object)
    {
        switch (shape)
        {
            case GLFW_ARROW_CURSOR:
                cursor->ns.object = [NSCursor arrowCursor];
                break;
            case GLFW_IBEAM_CURSOR:
                cursor->ns.object = [NSCursor IBeamCursor];
                break;
            case GLFW_CROSSHAIR_CURSOR:
                cursor->ns.object = [NSCursor crosshairCursor];
                break;
            case GLFW_POINTING_HAND_CURSOR:
                cursor->ns.object = [NSCursor pointingHandCursor];
                break;
            case GLFW_RESIZE_EW_CURSOR:
                cursor->ns.object = [NSCursor resizeLeftRightCursor];
                break;
            case GLFW_RESIZE_NS_CURSOR:
                cursor->ns.object = [NSCursor resizeUpDownCursor];
                break;
            case GLFW_RESIZE_ALL_CURSOR:
                cursor->ns.object = [NSCursor closedHandCursor];
                break;
            case GLFW_NOT_ALLOWED_CURSOR:
                cursor->ns.object = [NSCursor operationNotAllowedCursor];
                break;
        }
    }

    if (!cursor->ns.object)
    {
        _glfwInputError(GLFW_CURSOR_UNAVAILABLE,
                        "Cocoa: Standard cursor shape unavailable");
        return GLFW_FALSE;
    }

    [cursor->ns.object retain];
    return GLFW_TRUE;

    } // autoreleasepool
}

void _glfwDestroyCursorCocoa(_GLFWcursor* cursor)
{
    @autoreleasepool {
    if (cursor->ns.object)
        [(NSCursor*) cursor->ns.object release];
    } // autoreleasepool
}

void _glfwSetCursorCocoa(_GLFWwindow* window, _GLFWcursor* cursor)
{
    @autoreleasepool {
    if (cursorInContentArea(window))
        updateCursorImage(window);
    } // autoreleasepool
}

void _glfwSetClipboardStringCocoa(const char* string)
{
    @autoreleasepool {
    NSPasteboard* pasteboard = [NSPasteboard generalPasteboard];
    [pasteboard declareTypes:@[NSPasteboardTypeString] owner:nil];
    [pasteboard setString:@(string) forType:NSPasteboardTypeString];
    } // autoreleasepool
}

const char* _glfwGetClipboardStringCocoa(void)
{
    @autoreleasepool {

    NSPasteboard* pasteboard = [NSPasteboard generalPasteboard];

    if (![[pasteboard types] containsObject:NSPasteboardTypeString])
    {
        _glfwInputError(GLFW_FORMAT_UNAVAILABLE,
                        "Cocoa: Failed to retrieve string from pasteboard");
        return NULL;
    }

    NSString* object = [pasteboard stringForType:NSPasteboardTypeString];
    if (!object)
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "Cocoa: Failed to retrieve object from pasteboard");
        return NULL;
    }

    _glfw_free(_glfw.ns.clipboardString);
    _glfw.ns.clipboardString = _glfw_strdup([object UTF8String]);

    return _glfw.ns.clipboardString;

    } // autoreleasepool
}

EGLenum _glfwGetEGLPlatformCocoa(EGLint** attribs)
{
    if (_glfw.egl.ANGLE_platform_angle)
    {
        int type = 0;

        if (_glfw.egl.ANGLE_platform_angle_opengl)
        {
            if (_glfw.hints.init.angleType == GLFW_ANGLE_PLATFORM_TYPE_OPENGL)
                type = EGL_PLATFORM_ANGLE_TYPE_OPENGL_ANGLE;
        }

        if (_glfw.egl.ANGLE_platform_angle_metal)
        {
            if (_glfw.hints.init.angleType == GLFW_ANGLE_PLATFORM_TYPE_METAL)
                type = EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE;
        }

        if (type)
        {
            *attribs = _glfw_calloc(3, sizeof(EGLint));
            (*attribs)[0] = EGL_PLATFORM_ANGLE_TYPE_ANGLE;
            (*attribs)[1] = type;
            (*attribs)[2] = EGL_NONE;
            return EGL_PLATFORM_ANGLE_ANGLE;
        }
    }

    return 0;
}

EGLNativeDisplayType _glfwGetEGLNativeDisplayCocoa(void)
{
    return EGL_DEFAULT_DISPLAY;
}

EGLNativeWindowType _glfwGetEGLNativeWindowCocoa(_GLFWwindow* window)
{
    return window->ns.layer;
}

void _glfwGetRequiredInstanceExtensionsCocoa(char** extensions)
{
    if (_glfw.vk.KHR_surface && _glfw.vk.EXT_metal_surface)
    {
        extensions[0] = "VK_KHR_surface";
        extensions[1] = "VK_EXT_metal_surface";
    }
    else if (_glfw.vk.KHR_surface && _glfw.vk.MVK_macos_surface)
    {
        extensions[0] = "VK_KHR_surface";
        extensions[1] = "VK_MVK_macos_surface";
    }
}

GLFWbool _glfwGetPhysicalDevicePresentationSupportCocoa(VkInstance instance,
                                                        VkPhysicalDevice device,
                                                        uint32_t queuefamily)
{
    return GLFW_TRUE;
}

VkResult _glfwCreateWindowSurfaceCocoa(VkInstance instance,
                                       _GLFWwindow* window,
                                       const VkAllocationCallbacks* allocator,
                                       VkSurfaceKHR* surface)
{
    @autoreleasepool {

    // NOTE: Create the layer here as makeBackingLayer should not return nil
    window->ns.layer = [CAMetalLayer layer];
    if (!window->ns.layer)
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "Cocoa: Failed to create layer for view");
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }

    if (window->ns.scaleFramebuffer)
        [window->ns.layer setContentsScale:[window->ns.object backingScaleFactor]];

    [window->ns.view setLayer:window->ns.layer];
    [window->ns.view setWantsLayer:YES];

    VkResult err;

    if (_glfw.vk.EXT_metal_surface)
    {
        VkMetalSurfaceCreateInfoEXT sci;

        PFN_vkCreateMetalSurfaceEXT vkCreateMetalSurfaceEXT;
        vkCreateMetalSurfaceEXT = (PFN_vkCreateMetalSurfaceEXT)
            vkGetInstanceProcAddr(instance, "vkCreateMetalSurfaceEXT");
        if (!vkCreateMetalSurfaceEXT)
        {
            _glfwInputError(GLFW_API_UNAVAILABLE,
                            "Cocoa: Vulkan instance missing VK_EXT_metal_surface extension");
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }

        memset(&sci, 0, sizeof(sci));
        sci.sType = VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT;
        sci.pLayer = window->ns.layer;

        err = vkCreateMetalSurfaceEXT(instance, &sci, allocator, surface);
    }
    else
    {
        VkMacOSSurfaceCreateInfoMVK sci;

        PFN_vkCreateMacOSSurfaceMVK vkCreateMacOSSurfaceMVK;
        vkCreateMacOSSurfaceMVK = (PFN_vkCreateMacOSSurfaceMVK)
            vkGetInstanceProcAddr(instance, "vkCreateMacOSSurfaceMVK");
        if (!vkCreateMacOSSurfaceMVK)
        {
            _glfwInputError(GLFW_API_UNAVAILABLE,
                            "Cocoa: Vulkan instance missing VK_MVK_macos_surface extension");
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }

        memset(&sci, 0, sizeof(sci));
        sci.sType = VK_STRUCTURE_TYPE_MACOS_SURFACE_CREATE_INFO_MVK;
        sci.pView = window->ns.view;

        err = vkCreateMacOSSurfaceMVK(instance, &sci, allocator, surface);
    }

    if (err)
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "Cocoa: Failed to create Vulkan surface: %s",
                        _glfwGetVulkanResultString(err));
    }

    return err;

    } // autoreleasepool
}


//////////////////////////////////////////////////////////////////////////
//////                        GLFW native API                       //////
//////////////////////////////////////////////////////////////////////////

// [Siv3D] Enable once on a newly created, windowed engine window.
GLFWAPI void glfwPreserveVideoMode_Siv3D(GLFWwindow* handle, void (*onMonitorChange)(GLFWwindow*, int))
{
    _GLFW_REQUIRE_INIT();
    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);
    assert(window->monitor == NULL);
    window->ns.preserveVideoMode = GLFW_TRUE;
    window->ns.onMonitorChange = onMonitorChange;
}

// [Siv3D] These entry points, like Cocoa event delivery, run on the main thread.
GLFWAPI void glfwSetTextInputEnabled_Siv3D(GLFWwindow* handle, int enabled)
{
    @autoreleasepool {
    _GLFW_REQUIRE_INIT();
    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);
    window->ns.suppressTextInput = !enabled;

    GLFWContentView* view = window->ns.view;
    if (!enabled && [view hasMarkedText])
        [view s3d_discardMarkedText];
    if (enabled)
        invalidateTextInputRect(window);
    else if ([window->ns.object isKeyWindow])
    {
        // Resolve the change even if the next session starts in this frame.
        (void) [NSTextInputContext currentInputContext];
    }
    } // autoreleasepool
}

// [Siv3D] A null callback detaches the receiver before cancelling the
// composition. Cocoa can reenter the client from discardMarkedText.
GLFWAPI void glfwSetTextInputCallback_Siv3D(GLFWwindow* handle, void* receiver,
                                            void (*callback)(void*, CFStringRef, CFRange))
{
    _GLFW_REQUIRE_INIT();
    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);
    window->ns.textInputReceiver = receiver;
    window->ns.onTextInput = callback;
    // A session started in the background waits for windowDidBecomeKey:.
    glfwSetTextInputEnabled_Siv3D(handle, callback && [window->ns.object isKeyWindow]);
}

GLFWAPI void glfwSetTextInputRect_Siv3D(GLFWwindow* handle, int x, int y, int width, int height)
{
    @autoreleasepool {
    _GLFW_REQUIRE_INIT();
    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);
    [window->ns.view s3d_setTextInputRect:NSMakeRect(x, y, width, height)];
    } // autoreleasepool
}

GLFWAPI void glfwSetFullscreenToggleEnabled_Siv3D(GLFWwindow* handle, int enabled)
{
    @autoreleasepool {
    _GLFW_REQUIRE_INIT();
    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);
    if (window->ns.fullscreenToggle == SIV3D_FULLSCREEN_NATIVE)
        configureFullscreenMenu([NSApp mainMenu]);
    if (!enabled)
        window->ns.fullscreenToggle = SIV3D_FULLSCREEN_DISABLED;
    else if (window->ns.fullscreenToggle != SIV3D_FULLSCREEN_REQUESTED)
        window->ns.fullscreenToggle = SIV3D_FULLSCREEN_ENABLED;
    applyEngineFullscreenPolicy(window);
    } // autoreleasepool
}

GLFWAPI int glfwIsFullscreenToggleEnabled_Siv3D(GLFWwindow* handle)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(GLFW_FALSE);
    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);
    return window->ns.fullscreenToggle >= SIV3D_FULLSCREEN_ENABLED;
}

GLFWAPI int glfwTakeFullscreenToggleRequest_Siv3D(GLFWwindow* handle)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(GLFW_FALSE);
    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);
    if (window->ns.fullscreenToggle != SIV3D_FULLSCREEN_REQUESTED)
        return GLFW_FALSE;
    window->ns.fullscreenToggle = SIV3D_FULLSCREEN_ENABLED;
    return GLFW_TRUE;
}

GLFWAPI id glfwGetCocoaWindow(GLFWwindow* handle)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(nil);

    if (_glfw.platform.platformID != GLFW_PLATFORM_COCOA)
    {
        _glfwInputError(GLFW_PLATFORM_UNAVAILABLE,
                        "Cocoa: Platform not initialized");
        return nil;
    }

    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);

    return window->ns.object;
}

GLFWAPI id glfwGetCocoaView(GLFWwindow* handle)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(nil);

    if (_glfw.platform.platformID != GLFW_PLATFORM_COCOA)
    {
        _glfwInputError(GLFW_PLATFORM_UNAVAILABLE,
                        "Cocoa: Platform not initialized");
        return nil;
    }

    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);

    return window->ns.view;
}

#endif // _GLFW_COCOA

