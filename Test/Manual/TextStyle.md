# TextStyle gallery

Compare sharp and round outlines, hard and soft shadows, and two ways to light
the same lettering. Both MSDF fonts have 12 texels of padding per side.

## Execution

1. Paste the complete program into a separate Siv3D application and run it on
   macOS (Metal) or Windows (D3D11).
2. Compare the columns at draw size 96. Watch the tips of the K and the corners
   of the T. Hold **B** to switch the base size from 48 to 60.
3. Hold **Space** to halve the draw size. Try both base sizes again.
4. Hold **Z** to set the outline widths, blur radius and glow parameters to
   zero while keeping the shadow offset.

## Expected results

- The first row spends half of its 4% outline inside the letters. The second
  keeps the full white fill and puts all 4% outside. Only the right column
  rounds the outside corners.
- The pink shadow has a soft edge on the right in row three. In row four the
  shadow follows the outlined shape and the white-to-gold fill stays sharp.
- Glow lights the entire word. OuterGlow preserves the white fill and adds a
  cyan halo. Neither effect leaves a visible rectangle around a glyph.
- Changing the base size preserves the apparent widths and offsets, allowing
  for small differences in glyph shape and placement. Halving the draw size
  halves the outer width in row two (3.84 to 1.92 drawing units) and the
  vertical shadow offset (4.8 to 2.4).
- With **Z** held, the columns match in each row. The first two rows and the
  last show plain white letters. Both shadow rows retain a hard shadow.

## Complete code

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(1200, 840);
	Scene::Configure(SceneConfig::Fixed({ 1200, 840 }));
	Scene::SetBackground(ColorF{ U"#101128" });

	const Font a{ FontMethod::MSDF, 48, 12, Typeface::ChangaOne_Italic };
	const Font b{ FontMethod::MSDF, 60, 12, Typeface::ChangaOne_Italic };
	const Font label{ 19, Typeface::Bold };
	const ColorF violet{ U"#8463FF" }, pink{ U"#FF367B" }, cyan{ U"#28E5F5" };
	const TextEffect::BasicTextEffect white{ Palette::White };
	const TextEffect::VerticalGradient gold{ Palette::White, ColorF{ U"#FFB52D" }, 0.42, 0.72 };

	while (System::Update())
	{
		const Font& font = (KeyB.pressed() ? b : a);
		const int32 size = (KeySpace.pressed() ? 48 : 96);
		const double t = (KeyZ.pressed() ? 0.0 : 1.0);
		const auto text = font(U"JACKPOT");
		label(U"MSDF     /     Base ", font.baseSize(), U"     /     Draw ", size).draw(34, 17, cyan);
		label(U"B   Base size        SPACE   Half size        Z   Zero width").draw(665, 17);
		Line{ 34, 60, 1166, 60 }.draw(ColorF{ 1.0, 0.2 });

		const auto row = [&](int32 y, StringView left, StringView right,
			const TextStyle& sharp, const TextStyle& alt, const ITextEffect& fill)
		{
			label(left).drawAt(300, y - 63, ColorF{ U"#99DAD5" });
			label(right).drawAt(900, y - 63, ColorF{ U"#FFB785" });
			text.drawAt(sharp, size, 300, y, fill);
			text.drawAt(alt, size, 900, y, fill);
		};

		row(160, U"Outline  /  centered", U"RoundOutline  /  centered",
			TextStyle::Outline(4 * t, violet), TextStyle::RoundOutline(4 * t, violet), white);
		row(312, U"Outline  /  outside", U"RoundOutline  /  outside",
			TextStyle::Outline(0, 4 * t, violet), TextStyle::RoundOutline(0, 4 * t, violet), white);
		row(464, U"Shadow", U"SoftShadow",
			TextStyle::Shadow({ 0, 5 }, pink), TextStyle::SoftShadow({ 0, 5 }, 5 * t, pink), white);
		row(616, U"OutlineShadow", U"RoundOutlineShadow",
			TextStyle::OutlineShadow(0, 6 * t, violet, { 0, 5 }, pink),
			TextStyle::RoundOutlineShadow(0, 6 * t, violet, { 0, 5 }, pink), gold);
		row(768, U"Glow", U"OuterGlow",
			TextStyle::Glow(0.8 * t), TextStyle::OuterGlow(10 * t, cyan), white);
	}
}
```
