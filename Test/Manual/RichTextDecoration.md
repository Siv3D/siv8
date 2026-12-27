# Seaside stationery

Check span backgrounds, underlines and strikethroughs on a shop flyer.
The offer uses a retained label, the description reveals a paragraph and the
tear-off slip shows the same decorations in vertical text.

## Run

1. Run the complete program with the bundled fonts. For the full flyer and
   two stages of the reveal, run
   `python3 app-dev/run.py Test/Manual/RichTextDecoration.md --fixed-fps 60 --capture 0,90,180`
   from the repository root. Use `python` on Windows.
2. Press **Space** to replay or finish the reveal. Press **W** during the
   reveal to switch between wide and narrow paragraphs.
3. Hold **F** to fade the decorated text. Check the edges of the highlights
   at both widths and at both opacities.

## Expected results

- The old price has a red strike. The new price and its smaller unit share
  a single translucent yellow background and a level teal underline.
  Look for a clean join between the two sizes with no gap or dark seam.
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
- Holding **F** fades the text, its lines and its highlights together.
  The surrounding paper and the shop name stay the same.

## Complete program

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(1080, 680);
	Scene::Configure(SceneConfig::Fixed({ 1080, 680 }));
	const ColorF sea{ U"#103E46" }, paper{ U"#FFFCF2" }, ink{ U"#15374B" };
	const Color teal{ U"#00766D" }, red{ U"#D34335" };
	const Color yellow{ 255, 196, 35, 116 }, blue{ 81, 192, 219, 78 };
	Scene::SetBackground(sea);

	const Font body{ FontMethod::MSDF, 28 };
	const Font bold{ FontMethod::MSDF, 42, Typeface::Bold };
	const Font small{ 19, Typeface::Bold };
	const auto shop = small(U"潮風文具店");
	const auto title = bold(U"海辺のレターセット");
	const auto stamp = small(U"延長");
	const auto keys = small(U"Space   文字送り・全文表示　　 W   行幅の切り替え　　 F   半透明");

	RichText offer;
	offer.append(U"1,200 円", { .strikethrough = red })
		.append(U"　→　")
		.append(U"800", { .font = bold, .size = 44, .color = teal, .underline = true, .backgroundColor = yellow })
		.append(U" 円", { .color = teal, .underline = true, .backgroundColor = yellow })
		.append(U"  （税込）", { .size = 19 });
	const auto price = body(offer);

	RichText message;
	message.append(U"波の音が聞こえる町の")
		.append(U"白い灯台", { .font = bold, .size = 34, .color = teal, .underline = true, .backgroundColor = blue })
		.append(U"と波打ち際を歩く小鳥たち", { .underline = true, .backgroundColor = blue })
		.append(U"を描きました。\n便箋十枚と封筒五枚のセットです。");
	constexpr int32 wide = 624, narrow = 248;
	TextLayout description{ body, message, { .width = wide, .maxLines = 3, .lineGap = 9 } };

	RichText dates;
	dates.append(U"受付は")
		.append(U"六月末", { .underline = true, .strikethrough = red, .backgroundColor = yellow })
		.append(U"まで\n")
		.append(U"七月末", { .color = teal, .underline = true, .backgroundColor = blue })
		.append(U"まで延長");
	const TextLayout slip{ body, dates, { .size = 32, .lineGap = 18, .direction = ReadingDirection::TopToBottom } };
	if (not description || not slip) { return; }

	const double length = static_cast<double>(description.graphemes().size());
	double visible = -8; // Show the finished flyer briefly before the first replay.
	bool compact = false;
	while (System::Update())
	{
		if (KeyW.down())
		{
			compact = not compact;
			if (not description.setWidthLimit(compact ? narrow : wide)) { return; }
		}
		if (KeySpace.down())
		{
			visible = ((0 <= visible) && (visible < length)) ? length : 0;
		}
		const size_t count = static_cast<size_t>((visible < 0) ? length : visible);
		visible = Min(length, visible + Scene::DeltaTime() * 16);
		const ColorF colour = ink.withAlpha(KeyF.pressed() ? 0.5 : 1.0);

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
		price.drawBase(Vec2{ 104, 287 }, colour);
		description.drawGraphemes(count, Vec2{ 104, 346 }, colour);

		slip.draw(Vec2{ 907 - slip.width() / 2, 110 }, colour);
		Circle{ 907, 483, 38 }.drawFrame(2, red);
		Circle{ 907, 483, 33 }.drawFrame(1, red);
		stamp.drawAt(907, 483, red);
		keys.drawAt(540, 628, paper);
	}
}
```
