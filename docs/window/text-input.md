# Text input and IME placement

A window has one [TextInput](../../Siv3D/include/Siv3D/TextInput.hpp)
session. A chat box drawn by a game can own it for exactly the time it
accepts text. The application owns the committed string, insertion point,
rendering and game shortcuts. Starting a session preserves the user's input
source. Stopping it cancels composition. Losing focus suspends native input
and drops the composition while keeping the session open.

## Frame boundary

Keep the character stream separate from physical key state. During editing,
an IME can handle Enter, Esc, Backspace and Delete without producing an
application command. Use the commands in `GetRawInput()` for chat actions.
The physical keys still update, so games should gate movement and shortcuts
themselves. The engine defers termination polling until the following update.
It must remember who owned the keys in the frame that produced them, even
when a command stopped the session in that frame. Close requests and explicit
exit still work. Physical user actions stay available for inspection.

Native callbacks can span multiple frames or deliver several edits before one
update. A commit removes the previous preedit. A following partial composition
must survive alongside that commit. The frame snapshot separates the ordered
committed stream from the latest preedit and its selection. Keep UTF-16
offsets local to the native integrations. Only UTF-32 indices cross into
[shared editing](../../Siv3D/src/Siv3D/TextInput/SivTextInput.cpp).
An edit can join the graphemes on either side of the cursor. Move to the
end of the joined grapheme before the next command, even within one frame.
Native selection offsets can also fall inside a grapheme. Snap the display
position to a boundary before asking `TextLayout` for a caret rectangle.

## Window and candidate ownership

- **Windows.** The [IMM integration](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/TextInput/CTextInput.cpp)
  must associate the original input context on the HWND owner thread.
  Sharing key state with `AttachThreadInput` does not transfer that ownership.
  A null previous context is normal when reattaching. Verify the resulting
  association. IMM calls can synchronously reenter the window procedure, so
  never hold the shared edit queue lock while invoking them. Consume a result
  string exactly once. Default processing of that same result may generate
  character messages. Leave the candidate UI enabled when suppressing the
  composition window.
- **macOS.** The [GLFW view](../development/glfw.md) supplies a small
  `NSTextInputClient` whose document is the current marked text. A normal
  unmark accepts it. Explicit cancellation discards it in both the view and
  the input context. Keep the selection relative to the remaining marked
  string after a leading clause is committed.
- **Placement.** The game draws the caret and supplies its rectangle in
  scene coordinates. The renderer's letterbox scale and offset map it to
  client framebuffer pixels. Windows uses client pixels for candidate
  exclusion and screen pixels for character queries. Convert backing pixels
  to Cocoa points, flip the vertical origin and convert through the view
  and window at query time on macOS. A display change can invalidate screen
  coordinates even when the scene rectangle has stayed still.

This interface offers one anchor for the composition. Native IMEs control
candidate contents, visibility and final placement. It supplies no surrounding
document for reconversion or arbitrary replacements of committed text.

## Validation

Use the [shared tests](../../Test/Test_TextInput.cpp),
[Windows message tests](../../Test/Test_TextInput_Windows.cpp) and
[Cocoa client tests](../../Test/Test_GLFW.cpp) for deterministic checks.
The [interactive program](../../Test/Manual/TextInput.md) exercises actual
IME behavior and candidate visibility in windowed and borderless fullscreen
modes. Native candidate windows can be absent from a framebuffer capture.
Inspect the desktop during conversion.
