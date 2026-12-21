# The moonlit gate

Compare two ways to wrap a three-line Japanese dialogue box. The upper box
uses strict Japanese line breaking. The lower box also prefers phrase breaks
from BudouX. Both layouts share the same rich text and button artwork.

## Run

1. Launch the complete program with the bundled fonts on macOS or Windows.
   To capture the wide, intermediate and narrow boxes, run
   `python3 app-dev/run.py Test/Manual/RichTextLayout.md --fixed-fps 60 --capture 0,120,240`
   from the repository root. Use `python` on Windows.
2. Watch the boxes narrow and widen. Press **Space** to pause or resume.
3. Drag the width slider or press **Left** or **Right** to stop the animation
   and adjust the width. Compare the two versions at the same width.
4. Press **C** to switch the body text between white and pink. Hold **F**
   to fade the dialogue to half opacity. Try both with the narrow boxes.

## Expected results

- At 690 px both boxes show the full message. At 370 px the third line ends
  with an ellipsis. Widening the boxes restores the hidden text.
- The three adjacent `noBreak` spans keep the A button, を and the bold
  gold 長押し together. At 370 px with the bundled model, the lower box
  shows 扉を開くには on the first line and the A button followed by
  を長押ししてください。 on the second. To compare, remove the three
  `noBreak` settings. The first line then ends just before 長押し.
- The cyan phrase keeps its colour across line breaks.
- The ellipsis follows the body colour. The gold and cyan words and the
  button keep their colours. Fading affects all of them. Neither operation
  moves the text or changes which characters fit.
- Neither box leaves 「 at the end of a line or starts one with 」, 、 or 。
  With the bundled model, the lower box sometimes wraps earlier to keep a
  phrase together. The two boxes can also choose the same breaks.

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

void DrawGate(const ColorF& light, const ColorF& gold)
{
	RectF{ 0, 0, 1200, 720 }.draw(Arg::top = ColorF{ U"#101631" }, Arg::bottom = ColorF{ U"#385881" });
	const Vec2 center{ 974, 282 };
	Circle{ center, 360 }.draw(light.withAlpha(0.23), light.withAlpha(0));
	for (int32 i = 0; i < 120; ++i)
	{
		const double a = (0.5 + 0.35 * Periodic::Sine1_1(4s, Scene::Time() + i * 0.31));
		Circle{ 331 + i * 193 % 865, 12 + i * i * 19 % 505, 0.75 + i % 3 * 0.38 }.draw(gold.withAlpha(a));
	}

	// Cover the lower curves of the arch with the stairway.
	const auto arch = [&](double r) { return RoundRect{ center.x - r, center.y - r, 2 * r, 250 + 2 * r, r }; };
	arch(158).draw(ColorF{ U"#17233F" }).drawFrame(2, gold);
	arch(148).drawFrame(1, gold.withAlpha(0.5));
	arch(125).draw(Arg::top = ColorF{ U"#193663" }, Arg::bottom = ColorF{ U"#0B182C" }).drawFrame(3, light);
	for (int32 i = -4; i <= 4; ++i)
	{
		const Vec2 ray = Vec2{ 0, -1 }.rotated(i * 20_deg);
		Line{ center + ray * 126, center + ray * 147 }.draw(1.5, gold);
	}
	Line{ 974, 157, 974, 532 }.draw(2, light);
	Circle{ center, 90 }.drawFrame(1, light.withAlpha(0.45));
	Circle{ center, 72 }.drawFrame(2, gold);
	Circle{ center, 63 }.draw(ColorF{ U"#182A4E" });
	Circle{ center, 120 }.draw(light.withAlpha(0.55), light.withAlpha(0));
	Quad{ 974, 234, 996, 282, 974, 330, 952, 282 }.drawFrame(2, gold);
	Quad{ 974, 248, 988, 282, 974, 316, 960, 282 }.draw(Palette::White, light, light, Palette::White);

	RectF{ 0, 532, 1200, 188 }.draw(Arg::top = ColorF{ U"#1B3050" }, Arg::bottom = ColorF{ U"#0B1226" });
	for (int32 i = 0; i < 8; ++i)
	{
		const int32 w = (162 + 16 * i);
		const int32 y = (532 + 16 * i + i * i);
		RectF{ 974 - w, y, 2 * w, 30 }.draw(ColorF{ U"#162641" });
		Line{ 974 - w, y, 974 + w, y }.draw(2, light.withAlpha(0.65 - i * 0.07));
	}
}

void Main()
{
	Window::Resize(1200, 720);
	Scene::Configure(SceneConfig::Fixed({ 1200, 720 }));
	const ColorF gold{ U"#FFD588" }, cyan{ U"#80E7FF" }, muted{ U"#B6C9DE" };
	const Font body{ 28 }, bold{ 28, Typeface::Heavy };
	const TextSpanStyle action{ .font = bold, .color = gold, .noBreak = true };
	const RichText message = RichText{}.append(U"扉を開くには")
		.append(MakeButton(), { .noBreak = true })
		.append(U"を", { .noBreak = true })
		.append(U"長押し", action)
		.append(U"してください。「月の石」が光ったら、")
		.append(U"青い灯りをたどって", { .color = cyan })
		.append(U"ください。森の奥にある泉で待っています。");

	constexpr int32 narrow = 370, wide = 690;
	TextLayoutOptions options{ .width = wide, .wrap = TextWrap::JapaneseStrict, .maxLines = 3,
		.overflow = TextOverflow::Ellipsis, .lineGap = 4, .language = U"ja" };
	TextLayout strict{ body, message, options };
	options.wrap = TextWrap::PhraseStrict;
	TextLayout phrases{ body, message, options };
	if (not strict || not phrases) { return; }

	const Font title{ 36, Typeface::Bold }, label{ 19, Typeface::Bold }, hint{ 17 };
	const Font number{ 22, Typeface::Oxanium_ExtraBold };
	const auto heading = title(U"月明かりの扉");
	const auto upper = label(U"禁則処理"), lower = label(U"禁則処理 ＋ 文節優先");
	const auto full = hint(U"全文表示"), cut = hint(U"省略あり");
	const auto help = hint(U"Space   再生・停止　　←  →   幅を調整　　C   本文色　　F   半透明");
	const auto caption = label(U"行幅"), moving = hint(U"自動"), paused = hint(U"停止中");

	bool playing = true;
	bool pink = false;
	int32 width = wide;
	double value = wide, speed = -80;
	auto readout = number(width, U" px");
	while (System::Update())
	{
		if (KeySpace.down()) { playing = not playing; }
		if (KeyC.down()) { pink = not pink; }
		if (MouseL.pressed() && Rect{ 108, 596, 360, 48 }.mouseOver())
		{
			playing = false;
			value = Clamp(Cursor::Pos().x - 128 + narrow, narrow, wide);
		}
		if (KeyLeft.down() || KeyRight.down())
		{
			playing = false;
			value = Clamp(width + KeyRight.down() - KeyLeft.down(), narrow, wide);
		}
		if (playing)
		{
			value += speed * Scene::DeltaTime();
			if (value <= narrow) { speed = 80; }
			if (wide <= value) { speed = -80; }
			value = Clamp(value, double(narrow), double(wide));
		}
		const int32 next = static_cast<int32>(Math::Round(value));
		if (width != next)
		{
			if (not strict.setWidthLimit(next) || not phrases.setWidthLimit(next)) { return; }
			width = next;
			readout = number(width, U" px");
		}

		DrawGate(cyan, gold);
		heading.drawBase(Vec2{ 48, 75 }, gold);
		const ColorF bodyColor = (pink ? ColorF{ U"#FFAACA" } : ColorF{ 1.0 });
		const ColorF ink = bodyColor.withAlpha(KeyF.pressed() ? 0.5 : 1.0);
		const auto drawBox = [&](double y, const DrawableText& name, const TextLayout& layout)
		{
			const RoundRect box{ 48, y, width + 52, 216, 18 };
			box.draw(ColorF{ 0.046, 0.083, 0.16, 0.94 }).drawFrame(1.5, cyan.withAlpha(0.32));
			name.drawBase(Vec2{ 74, y + 36 }, cyan);
			(layout.isTruncated() ? cut : full).draw(Anchor::MiddleRight, 74 + width, y + 29, muted);
			Line{ 74, y + 52, 74 + width, y + 52 }.draw(1, cyan.withAlpha(0.24));
			layout.draw(Vec2{ 74, y + 65 }, ink);
		};
		drawBox(108, upper, strict);
		drawBox(350, lower, phrases);

		caption.draw(Anchor::MiddleLeft, 52, 620, muted);
		const double thumb = (128 + width - narrow);
		Line{ 128, 620, 448, 620 }.drawRounded(5, muted.withAlpha(0.3));
		Line{ 128, 620, thumb, 620 }.drawRounded(5, cyan);
		Circle{ thumb, 620, 9 }.draw(cyan);
		readout.draw(Anchor::MiddleLeft, 480, 620);
		(playing ? moving : paused).draw(Anchor::MiddleLeft, 594, 620, gold);
		help.drawBase(Vec2{ 52, 679 }, muted);
	}
}
```
