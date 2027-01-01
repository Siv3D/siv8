# Native message boxes

Check modal dialogs before the first frame, inside a render pass, and over a
fullscreen window. Use a timeout so a hidden dialog cannot block the test
indefinitely. From the repository root in a VS x64 developer shell, run
`python app-dev/run.py Test/Manual/MessageBox.md --timeout 120`. On macOS use
`python3` outside the sandbox. Relaunch for additional passes.

## Steps and expected results

1. Dismiss the startup **Message**. The first result should be `Ok` and the
   frame difference zero. The long game window title must never appear in a
   dialog. Each message should preserve the line breaks and Japanese text.
2. Press **1**, **2**, and **3** in turn. Repeat with the styles below.
   Check the native icons where available. The OS may give several styles
   the same appearance.

   | Style key | 1 · OK | 2 · OK / Cancel | 3 · Yes / No |
   |---|---|---|---|
   | D · Default | Message | Confirmation | Confirmation |
   | I · Info | Information | Information | Information |
   | W · Warning | Warning | Warning | Warning |
   | E · Error | Error | Error | Error |

3. **T** cycles through automatic, `Editor`, and an explicitly empty title.
   Repeat all three commands with **D** and **W** in each mode. Explicit
   titles override the table, including the empty string.
4. Try each button, Esc, Return and the native close control. Check the
   reported result. Canceling **2** returns `Cancel`. Only a deliberate No
   should return `No`. A failed or interrupted dialog must never grant
   approval. Hold Return or Esc through dismissal. The following six frames
   should see no Enter, Esc or left-click input from the dialog. Keep hands
   off other controls during this interval.
5. **F** toggles fullscreen. Repeat on each monitor, including displays with
   different scales. **C** hides and confines the cursor. Open a dialog and
   check that the pointer is visible and free to reach its controls. Switch
   apps and back with Alt+Tab or Cmd+Tab. The other app must be accessible.
   On return the dialog must be in front of the game on the same display.
   Only a real app switch should raise the deactivation count. Dismiss the
   dialog and verify cursor restoration, then press **C** again.
6. After each command, check for three solid bars in order (blue submitted
   before the call, orange queued before it, green drawn after). The frame
   difference must remain zero. The pixel check should read `pixels=true`.
   The first resumed step must respect the
   displayed time limit. Leaving fullscreen should restore the original
   window bounds. If available, repeat with a display disconnected while a
   dialog is open. The dialog should remain visible and accept input on the
   remaining display. On macOS, check that the game automatically returns to
   its saved windowed size and position if they still fit. Repeat with the
   original window on the removed display. It should fit the remaining work
   area. Reconnect and check that the window keeps its size, including any
   resize made after disconnection. Enter and leave fullscreen again and
   compare with the window bounds immediately before that round trip.
7. **Q** quits. For a pending exit test, press **X** instead. The final
   notification must be dismissible and the app should then exit.

```cpp
# include <Siv3D.hpp>

MessageBoxResult OpenDialog(int32 command, int32 titleMode, MessageBoxStyle style)
{
	const StringView title = (titleMode == 1) ? U"Editor" : U"";
	const bool automatic = (titleMode == 0);
	const bool plain = (style == MessageBoxStyle::Default);

	if (command == 1)
	{
		const StringView text = U"保存しました。\nYour changes are ready.\n"
			U"This is a longer line to check wrapping and scaling on displays with different pixel densities.";
		if (automatic) { return plain ? Dialog::ShowMessage(text) : Dialog::ShowMessage(text, style); }
		return plain ? Dialog::ShowMessage(title, text) : Dialog::ShowMessage(title, text, style);
	}
	if (command == 2)
	{
		const StringView text = U"設定を初期値に戻しますか？\nReset preferences?";
		if (automatic) { return plain ? Dialog::AskOkCancel(text) : Dialog::AskOkCancel(text, style); }
		return plain ? Dialog::AskOkCancel(title, text) : Dialog::AskOkCancel(title, text, style);
	}
	const StringView text = U"変更を保存しますか？\nSave changes?";
	if (automatic) { return plain ? Dialog::AskYesNo(text) : Dialog::AskYesNo(text, style); }
	return plain ? Dialog::AskYesNo(title, text) : Dialog::AskYesNo(title, text, style);
}

void Main()
{
	System::SetTerminationTriggers(UserAction::CloseButtonClicked);
	constexpr StringView controls = U"1 OK   2 OK/Cancel   3 Yes/No   F fullscreen   C cursor   T title   Q quit";
	Window::SetTitle(controls);
	auto result = Dialog::ShowMessage(U"起動中です。\nBefore the first frame");
	int32 frames = Scene::FrameCount();
	Scene::Configure(SceneConfig::Fixed({ 800, 600 }));
	const RenderTexture bars{ Size{ 300, 48 } };
	bars.clear(Palette::Black);
	Image pixels;
	bool pixelsOK = false;
	constexpr StringView titles[]{ U"Automatic", U"Editor", U"Empty" };
	constexpr StringView styles[]{ U"Default", U"Info", U"Warning", U"Error" };
	int32 titleMode = 0;
	auto style = MessageBoxStyle::Default;
	int32 remaining = 6, inputFrames = 0, deactivations = 0;
	double resumedStep = 0;

	while (System::Update())
	{
		if (KeyQ.down()) { break; }
		if (KeyX.down())
		{
			System::Exit();
			Dialog::ShowMessage(U"終了します。\nExit requested");
			continue;
		}
		if (remaining > 0)
		{
			if (remaining == 6) { resumedStep = Scene::AppDeltaTime(); }
			inputFrames += (KeyEscape.pressed() || KeyEnter.pressed() || MouseL.pressed());
			--remaining;
		}
		deactivations += ((System::GetUserActions() & UserAction::WindowDeactivated) != 0);

		if (KeyF.down()) { Window::SetFullscreen(not Window::GetState().fullscreen); }
		if (KeyC.down())
		{
			const bool hide = not Cursor::IsClippedToWindow();
			Cursor::ClipToWindow(hide);
			Cursor::SetDefaultStyle(hide ? CursorStyle::Hidden : CursorStyle::Arrow);
		}
		if (KeyD.down()) { style = MessageBoxStyle::Default; }
		if (KeyI.down()) { style = MessageBoxStyle::Info; }
		if (KeyW.down()) { style = MessageBoxStyle::Warning; }
		if (KeyE.down()) { style = MessageBoxStyle::Error; }
		if (KeyT.down()) { titleMode = ((titleMode + 1) % 3); }

		const int32 command = Key1.down() ? 1 : Key2.down() ? 2 : Key3.down() ? 3 : 0;
		if (command)
		{
			{
				const ScopedRenderTarget2D target{ bars };
				bars.clear(Palette::Black);
				Rect{ 0, 0, 100, 48 }.draw(Palette::Dodgerblue);
				Graphics2D::Flush();
				Rect{ 100, 0, 100, 48 }.draw(Palette::Orange);
				const int32 before = Scene::FrameCount();
				result = OpenDialog(command, titleMode, style);
				frames = (Scene::FrameCount() - before);
				Rect{ 200, 0, 100, 48 }.draw(Palette::Limegreen);
			}
			pixelsOK = bars.readAsImage(pixels)
				&& (pixels[24][50] == Palette::Dodgerblue)
				&& (pixels[24][150] == Palette::Orange)
				&& (pixels[24][250] == Palette::Limegreen);
			inputFrames = 0;
			remaining = 6;
		}

		const auto& window = Window::GetState();
		const String status = Format(result, U"   frames=", frames, U"   input=", inputFrames,
			U"   deactivations=", deactivations, U"   fullscreen=", window.fullscreen, U"   pixels=", pixelsOK);
		Window::SetTitle(status, U"   |   ", controls);
		ClearPrint();
		Print << controls;
		Print << U"D Default   I Info   W Warning   E Error   X pending exit";
		Print << U"Style " << styles[FromEnum(style)] << U"   Title " << titles[titleMode];
		Print << status;
		Print << U"Resumed step " << resumedStep << U" s   Limit " << Scene::GetMaxDeltaTime() << U" s";
		Print << U"Bounds " << window.bounds << U"   Clipped " << Cursor::IsClippedToWindow();
		bars.draw(16, 300);
	}
	Cursor::ClipToWindow(false);
	Cursor::SetDefaultStyle(CursorStyle::Arrow);
}
```
