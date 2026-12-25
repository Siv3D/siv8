# Vendored GLFW

[GLFW sources](../../Siv3D/src/ThirdParty/GLFW) are based on the official
[3.5.1 release](https://github.com/glfw/glfw/releases/tag/3.5.1) (zlib/libpng
license; 3.5.1 matches 3.5 after upstream retracted an invalid 3.5.0 tag).
Upstream `src/` files and the two public headers live together without build
scripts, examples, or generated Wayland protocol files. Currently built on macOS
(Cocoa); Windows uses Siv3D's native Win32 backend.

## Local `[Siv3D]` patches to preserve

| File | Integration behavior |
| --- | --- |
| `glfw3.h`, `cocoa_init.m` | JIS yen and underscore key tokens `200`/`201` map to macOS scancodes `0x5D`/`0x5E`. |
| `input.c` | `glfwGetKeysSiv3D` exposes the internal key-state buffer polled by `CKeyboard`. |
| `cocoa_platform.h`, `cocoa_window.m` | The Siv3D text input callback, enable switch and caret rectangle are per window. Siv3D disables interpretation at startup. Unconfigured GLFW windows retain normal text input. |
| `cocoa_window.m` | In Siv3D windows, ignore key repeats without a matching press before updating key state or interpreting text. Otherwise a key held through a [native dialog](../window/README.md#native-message-boxes) can start an action or edit the draft when focus returns. |
| `cocoa_init.m` | Secure restorable-state support; context-backend termination calls disabled for Metal-only integration. |
| `cocoa_monitor.m` | Siv3D monitor rectangle, display ID, unit number, work area, and current-monitor queries. |
| `cocoa_window.m` | Position/size getters use outer-frame backing pixels; size callbacks use client points; cursor positions use client backing pixels. Move callbacks send `(1, 0)` at move start and `(0, 0)` at completion for `CWindow::OnMove`. |
| `cocoa_platform.h`, `cocoa_window.m` | Per-window `preserveVideoMode` (`glfwPreserveVideoMode_Siv3D`) bypasses video-mode selection/restoration while keeping fullscreen placement and monitor ownership. |
| `cocoa_monitor.m` | Before generic monitor removal, detach engine windows through their registered [windowed placement](../window/README.md#fullscreen) callback. Match the window's monitor even if minimization released monitor ownership. Refresh fullscreen frames on surviving displays. Match a returning display by unit number to correct a replayed fullscreen frame once. |
| `cocoa_platform.h`, `cocoa_window.m` | Engine windows redirect `Control+Command+F` and fullscreen menu actions into a per-window toggle request consumed by `CWindow::update()`; native fullscreen Spaces are disabled. |

## Behavioral invariants

- **Coordinates & restore**: `glfwSetWindowMonitor` keeps screen-point content
  origin/size when restoring; `CWindow` saves point-based outer position plus
  title-bar offset without monitor scaling. Never use the customized GLFW size
  getter as virtual client size (`WindowMisc` queries the native content view).
  The generic GLFW disconnect path mixes these units. Do not let it resize
  the engine window even temporarily, including while a modal panel is open.
  [Test_GLFW.cpp](../../Test/Test_GLFW.cpp) tests GLFW's customized coordinate
  contract separately from public `Window` tests.
- **Cursor warps**: Keep fractional coordinates through the client-to-desktop
  conversion. Pick the nearest desktop point at the final warp, breaking ties
  toward the lower coordinate to keep the last Retina pixel inside the client.
- **Desktop-mode preservation**: Passing the current mode to standard GLFW
  fullscreen selection is insufficient because macOS can omit active scaled
  Retina modes from the enumerated mode list; `preserveVideoMode` must bypass
  mode selection entirely.
- **Cocoa fullscreen UI**: Accessed on the main thread. Disabling clears pending
  requests; re-enabling preserves them. Shortcut key repeats (including
  `NSApplication::currentEvent` menu key-equivalents) are suppressed. Replace
  the native fullscreen menu item with an engine action (AppKit otherwise
  rewrites its key equivalent) and reapply collection behavior after style or
  monitor changes to keep fullscreen Spaces disabled. Title-bar/Zoom controls
  and unconfigured GLFW windows keep native behavior.
- **Input during shutdown**: Mouse and Pentablet are released before Window.
  GLFW clears callbacks one window at a time. Closing another window can pump
  Cocoa events for the still-open engine window. Detach the engine's mouse
  callbacks while its window is valid. Tablet events bypass GLFW's callback
  table, so check engine availability at the two pen entry points. This relies
  on synchronous main-thread dispatch. A worker thread would need separate
  lifetime synchronization.
- **Keyboard integration**
  ([CKeyboard.cpp](../../Siv3D/src/Siv3D-Platform/macOS_Linux/Siv3D/Keyboard/CKeyboard.cpp)):
  Backslash and JIS yen share Siv3D input code `0xDC` (states combined once per
  frame; duplicate table codes rejected at compile time). Cocoa maps physical
  `F13` to `GLFW_KEY_PRINT_SCREEN` and keypad `Clear` to `GLFW_KEY_NUM_LOCK`;
  Siv3D exposes both aliases (`F13`/`PrintScreen`, `Clear`/`NumLock`). `Eisu`
  and `Kana` are intentionally excluded because scancode mappings alone did not
  deliver pressed states on physical hardware. Key-name initialization skips
  unmapped entries (avoiding key `0`) and uses the scancode form of
  `glfwGetKeyName` for custom JIS underscore `201`. Remaining layout work lives
  in [TODO.md](../../TODO.md).
- **Text input** can start IME composition in `interpretKeyEvents:` even when no
  GLFW character callback is installed. Keep physical keys active and leave
  the user's input source alone. A [text input session](../window/text-input.md)
  can belong to a game without a GUI. Keep its marked text, selection and
  client rectangle on the view. A session started while the window is in the
  background must wait for key-window status before accepting input.
  Dead keys can be pending without marked text. Let AppKit see a nil input
  context between sessions, even if the game restarts input in the same
  frame. Detach the receiver before discarding marked text on shutdown
  because AppKit can call the client again during cleanup.

## Updating and validation

1. Diff the vendor tree against the previous upstream tag and port all `[Siv3D]`
   blocks onto the new release, updating common and platform sources together.
   Reconcile added/renamed/removed files across project files (in 3.5.1,
   `cocoa_time.c/.h` -> `macos_time.c/.h` and `xkb_unicode.h` was removed;
   `QuartzCore` is linked by the macOS app).
2. Run `./macOS/validate-projects.sh`,
   `./macOS/run-tests.sh '--test-case=GLFW.*,Keyboard.*,TextInput.*'`,
   `./macOS/run-tests.sh --test-verbose '--test-case=Shutdown.glfw_pen_events_during_window_close'`,
   and the full `./macOS/run-tests.sh` outside the sandbox, plus
   [GLFWCompatibility.md](../../Test/Manual/GLFWCompatibility.md) for physical
   JIS keyboard, mixed-DPI, drag, and tablet checks. The window closes after
   Catch reports its results. Check for `GLFW pen callbacks returned` in the
   shutdown log and a zero process exit code.
3. Verify `ThirdParty.md`, `LicenseList.hpp`, LF line endings, `git diff --check`,
   and `python3 tools/check_docs.py`.

For an IME integration check, first verify that the same key produces marked
text with interpretation enabled. An `NSEvent` built from explicit characters
can deliver ASCII directly even with Japanese selected. Use a physical key or
wrap a `CGEventCreateKeyboardEvent` event with `eventWithCGEvent:` and post it
to the test application's own event queue.
