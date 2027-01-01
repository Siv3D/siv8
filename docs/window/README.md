# Window and desktop coordinates

`Window::CenterToScreen(index)` and `Window::SetPos(pos)` operate in desktop
coordinates (origin at the primary monitor's top-left, `+X` right, `+Y` down;
monitors above/left have negative coordinates). On macOS, desktop coordinates
form one continuous **OS-point** space across mixed-DPI displays (legacy
persisted positions multiplied by monitor backing scale must be versioned or
reset rather than divided by `2`). On Windows, desktop **pixels** are used.

| Values | macOS units | Windows units |
| --- | --- | --- |
| `Window::SetPos()` / `GetPos()`, `WindowState::bounds` | Desktop points (outer frame) | Desktop pixels |
| `MonitorInfo::displayRect` / `workArea` | Desktop points | Desktop pixels |
| `WindowState::frameThickness` / `titleBarHeight` | Points | Pixels |
| `Cursor::ScreenPos()` / `ScreenPreviousPos()` / `ScreenDelta()` | Desktop points | Desktop pixels |
| `Window::Resize()`, `Window::ResizeToFit()`, `WindowState::virtualSize` | Client points | Client size before desktop scaling |
| `Window::ResizePixels()`, `WindowState::frameBufferSize`, `Cursor::PosRaw()` | Client backing pixels | Client pixels |
| `Window::SetMinimumFrameBufferSize()`, `WindowState::minFrameBufferSize` | Client backing pixels (rounded up to whole points per display scale) | Client pixels |
| `Scene::Size()`, `Cursor::PosF()`, shape hit testing | Scene/user coordinates | Scene/user coordinates |
| `Scene::RenderResolution()`, `ScreenCapture` dimensions | Render-target pixels | Render-target pixels |

Never compute client pixels via `Cursor::ScreenPos() - Window::GetPos()`; use
`Cursor::PosRaw()` (framebuffer pixels) or `Cursor::PosF()` (scene coordinates).
See [scene configuration](../renderer2d/scene-high-resolution.md#six-common-uses)
for `SceneSizeMode` behavior across displays.

To keep a change of coordinate system from looking like pointer movement,
[cursor state](../../Siv3D/src/Siv3D/Cursor/CursorState.hpp) projects both raw
samples through the same current inverse. Keep sampling even at zero scale.
Once the transform is invertible, this gives the latest frame's motion without
accumulating movement over the collapsed frames. See the
[cursor transform tests](../../Test/Test_CursorTransform.cpp).

## Applying window changes to Scene

The shared [SivWindow.cpp](../../Siv3D/src/Siv3D/Window/SivWindow.cpp) facade
applies `Scene` once at the end of each public geometry operation from the final
observed `WindowState` (native backends publish `WindowState` without touching
`Scene` so intermediate states remain available for restored-monitor DPI
conversion and cross-DPI centering):

- Native window changes and `Scene` resource updates are **not** a rollback
  transaction: for example, Windows may restore a fullscreen/maximized window
  before rejecting a below-minimum resize (`false` return still syncs `Scene` to
  that restored state), and `Scene` allocation exceptions do not undo completed
  OS window transitions.
- Windows error-dialog cleanup invokes native window operations directly so
  error reporting never retries `Scene` GPU allocations. See
  [Scene resource updates](../renderer2d/scene-high-resolution.md#rendering-design)
  for buffer reuse and pending/executed draws.

## Fitting a window to the work area

`Window::ResizeToFit()` checks the final placement as well as the client size.
Keep the calculation in the current monitor's desktop units. Subtract the
visible frame from the work area before converting the available space to
virtual units. On Windows, use the same pixel rounding as a native resize.
On macOS, the work area and client size are both in points. Only the
framebuffer minimum needs the backing scale.

Apply position and size together on both platforms. Growing a window at its
old position near a screen edge can switch monitors and change the DPI even
when the final placement is correct. On macOS, passing a null monitor to
`glfwSetWindowMonitor` for a windowed window applies the client rectangle in
one AppKit frame change. Add the title-bar height to the outer top coordinate.

## Fullscreen

- **Desktop-preserving borderless fullscreen**: `Window::SetFullscreen()` covers
  the full display rectangle (including menu bar / Dock) without changing OS
  display mode/refresh rate or entering a macOS native fullscreen Space (on
  macOS, fullscreen windows minimize on focus loss; the green title-bar button
  and Window > Zoom remain maximization controls).
- **Monitor transfer & resize exit**: Calling `SetFullscreen(true, monitorIndex)`
  while already fullscreen moves directly to that display (without passing
  through windowed mode) while preserving the original windowed restore
  rectangle. Calling `Resize()` or `ResizePixels()` with a
  changed size exits fullscreen and sizes the restored window using its target
  monitor's scale. `ResizeToFit()` leaves fullscreen intact.
- **macOS display removal**: Restore the saved client size and position in
  points before [GLFW removes the monitor](../development/glfw.md#behavioral-invariants).
  Use AppKit's live screens since the GLFW list still includes the disconnected
  display. Keep a reachable window in place. If its original display is gone,
  center it on the primary display and fit the outer frame, including the title
  bar, to the work area. This also applies when the original display disappears
  while the game remains fullscreen elsewhere. The next `System::Update()`
  synchronizes Scene and backing resolution, including after a modal dialog.
  Keep active fullscreen windows aligned with their attached display. On
  reconnection AppKit can put the old fullscreen frame back on a windowed
  game. If that frame covers the returning screen's work area, restore the
  last synchronized windowed bounds, including changes since disconnection.
  If the dialog is still running and there has been no update, use the
  original saved placement.
- **Shortcuts**: Windows `Alt+Enter` and macOS `Control+Command+F` / fullscreen
  menu item queue a toggle for the next `System::Update()` (works on fixed and
  frameless styles too; both platforms suppress key repeats and coalesce multiple
  pre-frame requests). `Window::SetToggleFullscreenEnabled(false)` disables
  shortcuts/menu and cancels any pending toggle while leaving explicit
  `SetFullscreen()` active.

## Windows native placement and thread ownership

- **DWM visible bounds vs. Win32 rect**: Public outer bounds match DWM's visible
  frame, whereas `GetWindowRect` / `SetWindowPos` include the invisible resize
  border. Explicit placement converts via live native-minus-DWM deltas (never
  summed system metrics), applying a final destination-DPI offset move if a move
  crosses DPIs. `Resize` with `CenterWindow::No` passes `SWP_NOMOVE` to avoid
  position round-trips, and `WM_DPICHANGED` uses the OS-supplied native origin.
- **Snapshot monitor resolution**:
  [WindowsMonitor.hpp](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/MonitorInfo/WindowsMonitor.hpp)
  matches the HWND's native display-device name against a single captured
  monitor snapshot (avoiding stale indices across a second enumeration);
  unresolved fullscreen targets leave fullscreen state unchanged.
- **`CWindow` (HWND thread) vs. `WindowStateSync` (engine thread)**:
  [CWindow.hpp](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Window/CWindow.hpp)
  owns Win32 state on the HWND thread (`WM_NCCREATE`..`WM_NCDESTROY`, kept alive
  until HWND shutdown acknowledgment).
  [WindowStateSync.hpp](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Window/WindowStateSync.hpp)
  publishes completed OS states through a mutex slot into a fixed engine-thread
  `WindowState` (one short lock per frame before backbuffer/`Scene`/cursor prep;
  `Window::GetState()` references stay valid and getters are lock-free).
- **Nested notification scopes & `SendMessage` reentrancy**: Nested Win32
  notifications (`WM_WINDOWPOSCHANGED` enclosing `WM_MOVE`/`WM_SIZE`, and
  `WM_DPICHANGED` enclosing resize, with the modal drag loop outside scopes)
  publish once at outermost scope exit. If an explicit engine command reenters
  via `SendMessage` inside an active notification scope, it queues using
  sender-stack storage and executes after scope commit—the HWND thread never
  waits on the engine thread, and neither mutex spans Win32, `Scene`, or GPU
  calls.
- **Window thread lifetime**: [WinMain](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Siv3DMain.cpp)
  waits for queue input and an engine lifecycle event. Keep the pump running
  throughout DXGI startup and teardown. Only the outer loop acknowledges
  shutdown, after any nested callbacks return. The engine waits for that
  acknowledgment before releasing input components and keeps the HWND alive
  until the renderer is gone.
- **OLE and cursor handles**: Register and revoke the drop target on the
  OLE-initialized HWND thread. A posted drag request carries no data pointers.
  Start the modal drag from the outer pump so it cannot hold a geometry
  update open. Switch away from an active custom cursor on the HWND thread
  before releasing its handle. Changing a cursor must not publish new window
  geometry midway through an engine frame.

## Text input

See [Text input and IME placement](text-input.md) for ownership of the
keyboard, window-thread constraints, composition lifetime and how scene
coordinates reach native candidate lists.
The [text editing proposal](proposals/text-editing.md) compares GUI-free
editing with a single-line SimpleGUI field and defines their responsibilities.

## Native message boxes

[Dialog functions](../../Siv3D/include/Siv3D/MessageBox.hpp) block the caller
on the thread running `Main()`. Use the [shared title and response rules](../../Siv3D/src/Siv3D/MessageBox/MessageBoxDetail.hpp).
An omitted title is independent of the changing game caption. Explicit empty
titles stay empty. Validate the native response against the requested buttons
before treating it as a user decision. Keep initialization and fatal-error
reporting usable without a renderer or a live owner.

On Windows the [task dialog](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/MessageBox/SivMessageBox_Windows.cpp)
runs from the outer HWND pump. A geometry command would hold a state update
open for the entire modal loop. Keep the visible game HWND as owner so the
dialog cannot fall behind it. Before the first frame the hidden HWND stays
hidden. Reject a minimized owner to avoid covering an unowned dialog on
restore. Common Controls v6 is selected by the application manifest.

- Drop only the fullscreen owner's topmost flag during the call so other
  applications can come forward. Restore it on return or focus regain while
  still fullscreen. Do not leave fullscreen, apply Scene changes or advance
  an engine frame.
- The modal focus transfer produces `WM_KILLFOCUS` even if the application
  stays active. While the owned dialog is open, use `WM_ACTIVATEAPP` to report
  actual deactivation. Keep pending termination and fullscreen requests intact.
- Release cursor confinement for the dialog. When it closes, suppress held
  virtual keys (including mouse buttons) until release so dismissing with Esc
  cannot terminate the game. Reapply confinement only to the foreground game.

On macOS the [AppKit implementation](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/MessageBox/SivMessageBox_macOS.mm)
uses `NSAlert.runModal` on the main thread. A GLFW window already exists
before the first frame. During startup failure, however, the engine can be
published before it owns a window. In that case request activation from the
modal loop so the very first alert can receive input without GLFW or Metal.

- A fullscreen GLFW window normally minimizes when it resigns key status
  and sits above a modal panel. Temporarily disable auto-iconification and
  lower the game to the normal window level. Restore the level only when
  the game is key and still attached to a monitor. AppKit can change screens
  during the wait, so use the owner's current screen in points and let GLFW
  handle monitor detachment.
- The alert takes key status even while the app remains active. Observe
  application deactivation during the call. Cmd+Q can bypass the disabled
  Quit menu item in the modal loop. Interrupt the dialog and leave the close
  request for the normal frame pump alongside any pending fullscreen toggle.
- Hidden cursors use a transparent GLFW cursor. Show the arrow temporarily
  without consuming the next requested style. GLFW releases keys on focus
  loss, but Cocoa can deliver repeats after dismissal. Preserve the
  [Cocoa input rules](../development/glfw.md#local-siv3d-patches-to-preserve)
  when updating GLFW.

Exercise the [manual program](../../Test/Manual/MessageBox.md) on mixed-DPI
displays. Verify the dialog and another application's window can each receive
input when active. Check the returned result, first resumed frame, rendered
pixels and window placement after leaving fullscreen.

## Validation

- [DragDrop](../../Test/Test_DragDrop_Windows.cpp) and
  [touch](../../Test/Test_MouseTouch_Windows.cpp) use injected OLE calls and
  synthetic contacts. For native checks, drag text and files in both directions
  with another application, cancel with Escape, and exit during a drag.
  On a touchscreen, release the first finger while the second is still moving.
  The mouse button should release with the first finger.
- Native fullscreen, maximize/minimize, cross-monitor, and cursor-warp suites
  carry `[.window-ui]` (see [window-ui-tests](../development/README.md#window-ui-tests)
  and [validation evidence](../development/README.md#validation-evidence)); run
  `ScreenCoordinates.Windows.initial_placement` alone in a fresh process to test
  pre-first-frame hidden-HWND placement.
- Run [`WindowSceneSync.resize_to_fit`](../../Test/Test_WindowSceneSync.cpp)
  alone to exercise startup before the first frame. Include
  `WindowSceneSync.resize_to_fit_from_screen_edge` in mixed-DPI UI runs.
  On macOS also run [`WindowMacOS.resize_to_fit_keeps_screen`](../../Test/Test_WindowMacOS.cpp)
  to catch transient screen changes during the call.
- In [WindowSceneTestHelper.hpp](../../Test/WindowSceneTestHelper.hpp), preserve
  the distinction between `PauseForWindowTransition()` (`500` ms sleep without
  frame advance) and `UpdateWithPause()` (one asserted `System::Update()` plus
  `500` ms wait), and compare macOS display modes + monitor origins rather than
  `workArea` (the Dock can shift). Interactive OS DPI and hotplug checks live in
  [SceneHighResolution.md](../../Test/Manual/SceneHighResolution.md) and
  [Scene validation](../renderer2d/scene-high-resolution.md#validation).
