# Seaside stationery

Check how a span's outline and shadow carry through to its underline and
strikethrough on a shop flyer.
The offer uses a retained label, the description reveals a paragraph and the
tear-off slip shows the same decorations in vertical text.

## Run

1. Run the complete program with the bundled fonts. For the full flyer and
   two stages of the reveal, run
   `python3 app-dev/run.py Test/Manual/RichTextDecoration.md --fixed-fps 60 --capture 0,90,180`
   from the repository root. Use `python` on Windows.
2. Press **P** to switch the span styles off and on. The flyer starts
   with a gold outline and the span styles enabled. Press **S** to cycle
   the whole-text style. Watch the underline at the join between 800
   and 円 as the letters and lines change together.
3. Press **Space** to replay or finish the reveal. Press **W** during the
   reveal to switch between wide and narrow paragraphs. Try **P** as
   the highlighted phrase crosses a line break.
4. With span styles off, press **S** until the footer shows 太い内縁
   (thick inner outline). Inspect the two red strikes. Press **S** once
   for 白い縁取りと影 (white outline and hard shadow), then once more
   for 標準 (plain text).
5. Hold **F** to fade the decorated text. Check the edges of the highlights
   at both widths and at both opacities.

## Expected results

- The old price has a red strike. The new price and its smaller unit share
  a single translucent yellow background and a level teal underline.
  Check the yellow background for a gap or dark seam between the two sizes.
- The blue highlight behind 白い灯台 and the words that follow wraps with
  the text. It fills the height of each line and leaves the extra line gap
  clear. Each underline follows its text colour.
- The description keeps its line breaks as the text appears. No line or
  background runs ahead of the visible characters. The narrow paragraph
  ends inside the highlighted phrase. Both the underline and the highlight
  stop before the ellipsis.
- Read the slip from right to left. The old date has a red strike through
  the centre and an underline on the right. The new date has a teal
  underline on the right. Both highlights fill the column width.
- With span styles off, the whole-text style applies to letters, underlines
  and strikes throughout the price, description and vertical slip. The
  shop name, title and stamp stay plain.
- With span styles on, 800 and 七月末 keep their white outline and teal
  shadow, including on their underlines. The smaller 円 and its underline
  follow **S**. The bold 白い灯台 and its underline stay plain. The soft
  blue shadow on と波打ち際を歩く小鳥たち and its underline continues on
  the next line. At the wide setting the whole-text style resumes at を描きました。
- With the thick inner outline, the red centres of the strikes across
  1,200 円 and 六月末 remain visible over the letters. The white outline
  and hard shadow preset casts a distinct shadow down and right on both
  horizontal and vertical lines. The outlines and shadows of the lines sit
  behind the letters, above the highlights. The line fills stay in front.
- Switching styles preserves the reveal position, text colours and line
  breaks. The rectangular highlights never pick up an outline or shadow.
- Holding **F** fades the text, its lines and its highlights together.
  The surrounding paper and the shop name stay the same.

## Complete program

```cpp
# include <Siv3D.hpp>
# include <array>

void Main()
{
	Window::Resize(1080, 680);
	Scene::Configure(SceneConfig::Fixed({ 1080, 680 }));
	const ColorF sea{ U"#103E46" }, paper{ U"#FFFCF2" }, ink{ U"#15374B" };
	const Color teal{ U"#00766D" }, red{ U"#D34335" };
	const Color yellow{ 255, 196, 35, 116 }, blue{ 81, 192, 219, 78 };
	Scene::SetBackground(sea);

	// Leave room in the glyph atlas for the offset and the blur.
	const Font body{ FontMethod::MSDF, 28, 7 };
	const Font bold{ FontMethod::MSDF, 42, 7, Typeface::Bold };
	const Font small{ 19, Typeface::Bold };
	const auto shop = small(U"潮風文具店");
	const auto title = bold(U"海辺のレターセット");
	const auto stamp = small(U"延長");
	const auto keys = small(U"Space   文字送り　　 W   行幅　　 F   半透明　　 S   全体　　 P   区間");
	const auto spansOn = small(U"区間 ON"), spansOff = small(U"区間 OFF");

	struct Preset
	{
		TextStyle style;
		DrawableText caption;
	};
	const ColorF gold{ U"#F9BE56" };
	const auto soft = TextStyle::SoftShadow({ 4, 7 }, 5, ink.withAlpha(0.55));
	const auto raised = TextStyle::RoundOutlineShadow(0, 4, Palette::White, { 4, 7 }, sea.withAlpha(0.55));
	const std::array presets{
		Preset{ TextStyle::Default(), small(U"標準") },
		Preset{ TextStyle::Outline(0, 3.5, gold), small(U"輪郭") },
		Preset{ soft, small(U"柔らかい影") },
		Preset{ raised, small(U"丸い輪郭と影") },
		Preset{ TextStyle::Outline(4, 2, ink), small(U"太い内縁") },
		Preset{ TextStyle::OutlineShadow(0, 3, Palette::White, { 9, 10 }, sea.withAlpha(0.5)), small(U"白い縁取りと影") },
	};
	size_t mode = 1;
	bool spanStyles = true;

	struct Flyer
	{
		DrawableRichText price;
		TextLayout description;
		TextLayout slip;
	};
	constexpr int32 wide = 624, narrow = 248;
	const auto makeFlyer = [&](bool overrides)
	{
		// An empty option inherits the style passed to draw(). Default clears it.
		Optional<TextStyle> accent, shadow, plain;
		if (overrides)
		{
			accent = raised;
			shadow = soft;
			plain = TextStyle::Default();
		}

		RichText offer;
		offer.append(U"1,200 円", { .strikethrough = red })
			.append(U"　→　")
			.append(U"800", { .font = bold, .size = 44, .color = teal,
				.underline = true, .backgroundColor = yellow, .textStyle = accent })
			.append(U" 円", { .color = teal, .underline = true, .backgroundColor = yellow })
			.append(U"  （税込）", { .size = 19 });

		RichText message;
		message.append(U"波の音が聞こえる町の")
			.append(U"白い灯台", { .font = bold, .size = 34, .color = teal,
				.underline = true, .backgroundColor = blue, .textStyle = plain })
			.append(U"と波打ち際を歩く小鳥たち", { .underline = true, .backgroundColor = blue, .textStyle = shadow })
			.append(U"を描きました。\n便箋十枚と封筒五枚のセットです。");

		RichText dates;
		dates.append(U"受付は")
			.append(U"六月末", { .underline = true, .strikethrough = red, .backgroundColor = yellow })
			.append(U"まで\n")
			.append(U"七月末", { .color = teal, .underline = true, .backgroundColor = blue, .textStyle = accent })
			.append(U"まで延長");

		return Flyer{
			body(offer),
			TextLayout{ body, message, { .width = wide, .maxLines = 3, .lineGap = 9 } },
			TextLayout{ body, dates, { .size = 32, .lineGap = 18, .direction = ReadingDirection::TopToBottom } },
		};
	};
	auto global = makeFlyer(false);
	auto local = makeFlyer(true);
	if (not global.description || not global.slip || not local.description || not local.slip) { return; }

	const double length = static_cast<double>(global.description.graphemes().size());
	double visible = -8; // Show the finished flyer briefly before the first replay.
	bool compact = false;
	while (System::Update())
	{
		if (KeyS.down()) { mode = (mode + 1) % presets.size(); }
		if (KeyP.down()) { spanStyles = not spanStyles; }
		const auto& [style, caption] = presets[mode];
		const auto& [price, description, slip] = (spanStyles ? local : global);
		if (KeyW.down())
		{
			compact = not compact;
			const int32 width = (compact ? narrow : wide);
			if (not global.description.setWidthLimit(width) || not local.description.setWidthLimit(width)) { return; }
		}
		if (KeySpace.down())
		{
			visible = ((0 <= visible) && (visible < length)) ? length : 0;
		}
		const size_t count = static_cast<size_t>((visible < 0) ? length : visible);
		visible = Min(length, visible + Scene::DeltaTime() * 16);

		// Postcard and perforated slip.
		Rect{ 54, 48, 972, 532 }.draw(paper);
		Rect{ 788, 48, 238, 532 }.draw(ColorF{ U"#E5F2EA" });
		for (int32 y = 72; y < 552; y += 16)
		{
			Line{ 788, y, 788, y + 8 }.draw(2, sea.withAlpha(0.32));
		}
		Circle{ 788, 48, 16 }.draw(sea);
		Circle{ 788, 580, 16 }.draw(sea);

		// The shop mark shows the sun above the horizon.
		Circle{ 123, 100, 12 }.draw(red);
		Rect{ 106, 102, 34, 12 }.draw(paper);
		Line{ 104, 103, 142, 103 }.drawRounded(3, teal);
		Line{ 111, 110, 135, 110 }.drawRounded(3, teal);
		shop.draw(Anchor::MiddleLeft, 155, 101, teal);
		Line{ 104, 138, 730, 138 }.draw(2, sea.withAlpha(0.18));
		title.drawBase(104, 208, ink);
		{
			const ScopedColorMul2D fade{ 1.0, (KeyF.pressed() ? 0.5 : 1.0) };
			price.drawBase(style, Vec2{ 104, 287 }, ink);
			description.drawGraphemes(style, count, Vec2{ 104, 346 }, ink);
			slip.draw(style, Vec2{ 907 - slip.width() / 2, 110 }, ink);
		}
		Circle{ 907, 483, 38 }.drawFrame(2, red);
		Circle{ 907, 483, 33 }.drawFrame(1, red);
		stamp.drawAt(907, 483, red);
		keys.draw(Anchor::MiddleLeft, 54, 628, paper);
		caption.draw(Anchor::MiddleRight, 880, 628, gold);
		(spanStyles ? spansOn : spansOff).draw(Anchor::MiddleRight, 1026, 628, paper);
	}
}
```
