# Game controls and Japanese chat

Switch a game window between movement and a one-line chat. The sample draws
the text and caret itself. Messages stay in the window.

## Run

1. Run `python app-dev/run.py Test/Manual/TextInput.md` in a Windows x64
   developer shell or use `python3` on macOS. Select a Japanese input source.
2. Press WASD, then Enter. In Japanese mode type きょうはいいてんき,
   press Space to choose a conversion and press Enter. Press Enter again.
3. Reopen chat, enter some text, start another conversion, then use Esc to
   dismiss candidates and cancel composition. Press Esc again once editing
   is idle. Try holding Enter, Backspace and an emoji with a skin tone.
4. Repeat after clicking the fullscreen button. Move the window to another
   display if available. Switch applications while composing, then return.
   Close with the window close button while editing.
5. On macOS with an input source that supports dead keys, try Option+E
   followed by E. Repeat with a focus change between the two keystrokes.

## Expected results

- WASD moves the dot in game mode without starting conversion. Enter opens
  chat with an empty line. Typing in chat leaves the dot in place.
- An underline marks the composition. A highlight shows the IME target when
  available. Native candidates remain visible near the caret in both modes,
  subject to IME placement. Check for a second floating composition window.
- The first Enter commits the conversion once. Only the next Enter increments
  the local message count and returns to the game. Holding Enter never repeats
  the action. Backspace removes a complete grapheme.
- Esc used by the IME leaves chat open. An unconsumed Esc cancels chat.
  Switching away clears the marked text and preserves the committed draft.
  Returning to game mode stops text input. The close button still works.
- With an acute-accent dead key, E produces é in the same session. After
  switching away and back it produces e without the pending accent.

Record the OS, IME and version, display scale, fullscreen state and exact
keystrokes for any difference, including a missing or obscured candidate list.

## Complete program

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(880, 560);
	Scene::Configure(SceneConfig::Fixed({ 880, 560 }));
	Scene::SetBackground(ColorF{ U"#101B2B" });
	const ColorF mint{ U"#64EAC6" }, gold{ U"#FFD17B" }, muted{ U"#9FB5CB" };
	const ColorF panel{ U"#192A40" }, ink{ U"#EDF5FF" };
	const Font title{ 28, Typeface::Bold }, body{ 26 }, label{ 17 }, small{ 15 };
	const RoundRect toggle{ 684, 30, 154, 40, 10 };
	Vec2 dot{ 440, 166 };
	String draft, sent, display;
	TextLayout layout;
	Array<RectF> spans;
	int32 count = 0;
	bool waitForRelease = false;

	while (System::Update())
	{
		if (toggle.leftClicked()) { Window::SetFullscreen(not Window::GetState().fullscreen); }
		if (TextInput::IsActive())
		{
			TextInput::UpdateText(draft, TextInputMode::SingleLine);
			const String& raw = TextInput::GetRawInput();
			const bool cancel = raw.contains(U'\x1B');
			if (cancel || raw.contains(U'\r'))
			{
				if (not TextInput::Stop()) { return; }
				if (not cancel && not draft.isEmpty())
				{
					sent = draft;
					++count;
				}
				draft.clear();
				waitForRelease = true;
			}
		}
		else if (KeyEnter.down() && not KeyAlt.pressed())
		{
			if (not TextInput::Start()) { return; }
		}
		else if (waitForRelease)
		{
			waitForRelease = (KeyW.pressed() || KeyA.pressed() || KeyS.pressed() || KeyD.pressed());
		}
		else
		{
			const double step = (180 * Scene::DeltaTime());
			dot.x = Clamp(dot.x + (KeyD.pressed() - KeyA.pressed()) * step, 64.0, 816.0);
			dot.y = Clamp(dot.y + (KeyS.pressed() - KeyW.pressed()) * step, 112.0, 222.0);
		}

		const bool chat = TextInput::IsActive();
		title(U"ゲームと文字入力").draw(42, 28, ink);
		toggle.draw(toggle.mouseOver() ? ColorF{ U"#34506A" } : panel);
		label(Window::GetState().fullscreen ? U"ウィンドウ" : U"全画面").draw(Anchor::Center, toggle.center(), ink);

		RoundRect{ 42, 90, 796, 154, 14 }.draw(panel);
		for (int32 y = 111; y < 244; y += 28)
		{
			for (int32 x = 62; x < 830; x += 28) { Circle{ x, y, 1.3 }.draw(muted.withAlpha(0.35)); }
		}
		Circle{ dot, 19 }.draw(mint.withAlpha(0.16));
		Circle{ dot, 9 }.draw(mint);
		label(U"GAME    /    WASD で移動").draw(42, 256, chat ? muted : mint);
		label(chat ? U"CHAT    /    入力中" : U"CHAT    /    Enter で開始").draw(42, 306, chat ? gold : muted);
		const RoundRect field{ 42, 342, 796, 66, 10 };
		field.draw(panel).drawFrame(1.5, chat ? gold : muted.withAlpha(0.3));

		if (chat)
		{
			const String& editing = TextInput::GetEditingText();
			display = draft;
			display.append(editing);
			if (not layout || layout.text() != display) { layout = TextLayout{ body, display }; }
			const TextRange target = TextInput::GetEditingSelection();
			// An IME selection can start inside a grapheme.
			const size_t before = layout.graphemeCountBefore({ draft.size() + target.begin });
			const TextPosition cursor = layout.positionAfterGraphemes(before);
			const RectF localCaret = layout.caretRect(cursor, 2).value_or(RectF{ 0, 0, 2, 36 });
			const Vec2 origin{ 62 - Max(0.0, localCaret.x - 750), 354 };
			const auto placed = layout(origin);
			const ScopedScissorRect2D clip{ 56, 346, 768, 58 };
			placed.selectionRects({ draft.size() + target.begin, draft.size() + target.end }, spans);
			for (const RectF& r : spans) { r.draw(gold.withAlpha(0.26)); }
			placed.draw(ink);
			placed.selectionRects({ draft.size(), display.size() }, spans);
			for (const RectF& r : spans) { Line{ r.bl(), r.br() }.draw(2, gold); }
			const RectF caret = localCaret.movedBy(origin);
			TextInput::SetCaretRect(caret);
			caret.draw(gold);
		}
		else { label(U"日本語入力を試すには Enter を押してください").draw(62, 362, muted); }

		small(U"Enter  変換確定 → もう一度で送信     /     Esc  取り消し").draw(42, 420, muted);
		Line{ 42, 462, 838, 462 }.draw(1, muted.withAlpha(0.3));
		label(U"送信済み  ", count).draw(42, 492, mint);
		const ScopedScissorRect2D clip{ 186, 478, 652, 62 };
		body(sent).draw(186, 483, ink);
	}
}
```
