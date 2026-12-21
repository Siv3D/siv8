# A letter from the moonlit gate

Select and copy part of a letter, resize its column and replay the message.
The preview uses the selected source text. The sample never reads the clipboard.

## Run

1. Run the complete program with the bundled fonts on macOS or Windows.
   For a screenshot of the initial selection, use
   `python3 app-dev/run.py Test/Manual/TextSelection.md --capture 0` from the
   repository root. Use `python` on Windows.
2. Drag the width slider below the letter. Click in the text to move the
   caret, then drag across lines in either direction. Try the voiced が
   after 「月の石」 and the letters in “Office”.
3. To write the selection to the system clipboard, press **Ctrl+C** or
   **Cmd+C**. Paste into a text editor to check the line breaks.
4. Press **Space** to replay the letter. Click ahead of the visible text, then
   click a letter that has appeared. Press **Space** twice to replay and skip.

## Expected results

- At launch, a blue selection crosses two lines and ends at a gold caret.
  Changing the width moves the highlight with the text and preserves the preview.
- The button copies as Aボタン. Explicit newlines survive copying. Automatic
  wraps add no newlines. An empty selection leaves the clipboard untouched.
- The kana and its combining mark select together. You can select a single
  letter of the ffi ligature. During playback the three letters appear together.
  The line breaks stay fixed and the selection returns when playback ends.
- Clicking unrevealed text does nothing. Clicking a visible letter during
  playback completes the message and starts a new selection there.

## Complete program

```cpp
# include <Siv3D.hpp>

TextIcon MakeButton()
{
	Image image{ 80, 80, Color{ 0, 0 } };
	Circle{ 40, 42, 37 }.paint(image, Color{ 48, 152, 140 });
	Circle{ 40, 37, 36 }.paint(image, Color{ 126, 244, 216 });
	const Color ink{ 11, 44, 64 };
	Line{ 24, 54, 40, 18 }.paint(image, LineCap::Round, 8, ink);
	Line{ 40, 18, 56, 54 }.paint(image, LineCap::Round, 8, ink);
	Line{ 30, 43, 50, 43 }.paint(image, 7, ink);
	return TextIcon{ image, U"Aボタン", { .height = 1.12, .advance = 1.4 } };
}

void DrawNight(const ColorF& cyan, const ColorF& gold)
{
	RectF{ 0, 0, 1240, 720 }.draw(Arg::top = ColorF{ U"#101631" }, Arg::bottom = ColorF{ U"#233E62" });
	const Vec2 moon{ 1010, 150 };
	Circle{ moon, 310 }.draw(cyan.withAlpha(0.23), cyan.withAlpha(0));
	for (int32 i = 0; i < 95; ++i)
	{
		const double a = (0.5 + 0.35 * Periodic::Sine1_1(4s, Scene::Time() + i * 0.31));
		Circle{ 340 + i * 193 % 880, 12 + i * i * 19 % 558, 0.7 + i % 3 * 0.4 }.draw(gold.withAlpha(a));
	}
	Circle{ moon, 98 }.drawFrame(1, gold.withAlpha(0.45));
	Circle{ moon, 78 }.draw(ColorF{ U"#13223F" }).drawFrame(2, gold);
	for (int32 i = 0; i < 12; ++i)
	{
		const Vec2 ray = Vec2{ 0, -1 }.rotated(i * 30_deg);
		Line{ moon + ray * 88, moon + ray * 96 }.draw(2, gold);
	}
	Circle{ moon, 99 }.draw(cyan.withAlpha(0.55), cyan.withAlpha(0));
	Quad{ 1010, 94, 1036, 150, 1010, 206, 984, 150 }.drawFrame(2, gold);
	Quad{ 1010, 108, 1028, 150, 1010, 192, 992, 150 }.draw(Palette::White, cyan, cyan, Palette::White);
}

void Main()
{
	Window::Resize(1240, 720);
	Scene::Configure(SceneConfig::Fixed({ 1240, 720 }));
	const ColorF gold{ U"#FFD588" }, cyan{ U"#80E7FF" }, muted{ U"#B6C9DE" };
	const ColorF panel{ U"#0C162B" }, selection{ U"#215783" };
	const Font body{ 28 }, bold{ 28, Typeface::Heavy }, signature{ 26, Typeface::CJK_Regular_JP };
	const Font title{ 36, Typeface::Bold }, label{ 19, Typeface::Bold }, hint{ 17 };
	const Font number{ 22, Typeface::Oxanium_ExtraBold };

	RichText letter;
	letter.append(U"扉を開くには");
	TextPosition anchor{ letter.text().size() };
	letter.append(MakeButton(), { .noBreak = true })
		.append(U"を", { .noBreak = true })
		.append(U"長押し", { .font = bold, .color = gold, .noBreak = true })
		.append(U"してください。\n「月の石」か\u3099光ったら、");
	TextPosition focus{ letter.text().size(), TextAffinity::Upstream };
	letter.append(U"青い灯りをたどって", { .color = cyan })
		.append(U"ください。\n森の奥にある泉で待っています。\n\n")
		.append(U"Moonlit Post Office", { .font = signature, .color = gold, .language = U"en" });

	const Vec2 origin{ 76, 182 };
	constexpr int32 narrow = 456, wide = 716;
	int32 width = 632;
	TextLayout layout{ body, letter, { .width = width, .wrap = TextWrap::PhraseStrict, .lineGap = 6, .language = U"ja" } };
	if (not layout) { return; }
	const auto placed = layout(origin);
	const double length = static_cast<double>(layout.graphemes().size());

	const auto heading = title(U"月明かりの扉"), sender = label(U"森の番人からの手紙");
	const auto dragHint = hint(U"ドラッグで選択"), previewTitle = label(U"コピーする内容");
	const auto empty = hint(U"手紙の文字を選択してください"), copied = label(U"コピーしました");
	const auto replay = label(U"Space    文字送り"), skip = label(U"Space    最後まで表示");
	const auto caption = label(U"行幅"), playing = label(U"文字送り中");
# if SIV3D_PLATFORM(MACOS)
	const auto copy = label(U"Cmd + C    コピー");
# else
	const auto copy = label(U"Ctrl + C    コピー");
# endif

	const Rect slider{ 110, 624, wide - narrow + 36, 48 };
	auto readout = number(width, U" px");
	bool resizing = false, selecting = false, revealing = false;
	double progress = 0, copiedUntil = 0;
	TextRange previous;
	Array<RectF> highlights;
	String selected;
	TextLayout preview;

	while (System::Update())
	{
		if (KeySpace.down())
		{
			revealing = not revealing;
			progress = 0;
		}
		if (revealing)
		{
			progress += 13 * Scene::DeltaTime();
			revealing = (progress < length);
		}

		const RectF textArea{ origin, width, layout.height() };
		if (MouseL.down())
		{
			resizing = slider.mouseOver();
			selecting = textArea.mouseOver();
		}
		if (not MouseL.pressed()) { resizing = selecting = false; }
		if (resizing || (not selecting && slider.mouseOver())) { Cursor::RequestStyle(CursorStyle::ResizeLeftRight); }
		else if (selecting || textArea.mouseOver()) { Cursor::RequestStyle(CursorStyle::IBeam); }

		const int32 next = resizing ? Clamp(Cursor::Pos().x - 128 + narrow, narrow, wide) : width;
		const bool resized = (next != width);
		if (resized)
		{
			if (not layout.setWidthLimit(next)) { return; }
			width = next;
			readout = number(width, U" px");
		}
		const auto until = layout.positionAfterGraphemes(static_cast<size_t>(progress));
		if (selecting)
		{
			const Vec2 point = Cursor::PosF();
			const auto hit = revealing ? placed.hitTest(point, until) : placed.hitTest(point);
			if (revealing && (not hit || not hit->inside))
			{
				selecting = false;
			}
			else if (hit)
			{
				revealing = false;
				focus = hit->position;
				if (MouseL.down()) { anchor = focus; }
			}
		}

		// Keep the source positions when the column changes. Only the rectangles move.
		const TextRange range{ .begin = anchor.index, .end = focus.index };
		if (resized || range != previous) { placed.selectionRects(range, highlights); }
		if (range != previous)
		{
			previous = range;
			selected = layout.selectedText(range);
			preview = TextLayout{ hint, selected, { .width = 310, .lineGap = 2 } };
			copiedUntil = 0;
		}
		if (not revealing && selected && KeyC.down() && (KeyControl.pressed() || KeyCommand.pressed()))
		{
			Clipboard::SetText(selected);
			copiedUntil = (Scene::Time() + 1.5);
		}

		DrawNight(cyan, gold);
		heading.drawBase(Vec2{ 48, 75 }, gold);
		RoundRect{ 48, 108, width + 56, 478, 18 }.draw(panel).drawFrame(1.5, cyan.withAlpha(0.35));
		sender.drawBase(Vec2{ 76, 146 }, cyan);
		dragHint.draw(Anchor::MiddleRight, 76 + width, 139, muted);
		Line{ 76, 162, 76 + width, 162 }.draw(1, cyan.withAlpha(0.24));
		RoundRect{ 828, 274, 364, 312, 18 }.draw(panel).drawFrame(1.5, gold.withAlpha(0.45));
		Line{ 855, 328, 1165, 328 }.draw(1, gold.withAlpha(0.24));
		if (revealing)
		{
			placed.drawUntil(until);
			playing.drawBase(Vec2{ 855, 312 }, gold);
			Line{ 855, 447, 1165, 447 }.drawRounded(5, muted.withAlpha(0.25));
			Line{ 855, 447, 855 + 310 * progress / length, 447 }.drawRounded(5, cyan);
		}
		else
		{
			for (const auto& rect : highlights) { rect.draw(selection); }
			placed.draw();
			if (const auto caret = placed.caretRect(focus, 2.5)) { caret->draw(gold); }
			previewTitle.drawBase(Vec2{ 855, 312 }, gold);
			if (selected)
			{
				preview.draw(Vec2{ 855, 348 });
				(Scene::Time() < copiedUntil ? copied : copy).drawBase(Vec2{ 855, 562 }, cyan);
			}
			else { empty.drawBase(Vec2{ 855, 376 }, muted); }
		}

		caption.draw(Anchor::MiddleLeft, 52, 648, muted);
		const double thumb = (128 + width - narrow);
		Line{ 128, 648, 128 + wide - narrow, 648 }.drawRounded(5, muted.withAlpha(0.3));
		Line{ 128, 648, thumb, 648 }.drawRounded(5, cyan);
		Circle{ thumb, 648, 9 }.draw(cyan);
		readout.draw(Anchor::MiddleLeft, 418, 648);
		(revealing ? skip : replay).draw(Anchor::MiddleLeft, 855, 648, gold);
	}
}
```
