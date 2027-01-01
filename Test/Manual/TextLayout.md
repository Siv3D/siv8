# Text layout comparison

Compare placement, wrapping and glyph positions with the same M+ Regular
face at size 40. The two columns use Bitmap and MSDF rendering. The box
examples compare ordinary paragraph measurement with a custom drawing effect.

## Execution

1. Run the complete program as a standalone application on macOS or Windows.
   For a reproducible frame, use
   `python3 app-dev/run.py Test/Manual/TextLayout.md --capture 0`
   from the repository root (use `python` on Windows).
2. Compare the white lettering with the gray glyph texture rectangles, the
   cyan layout returned by drawing, and the orange anchor or input area.
   Texture rectangles include any padding. They can extend outside the layout.
3. Compare the readouts with [the investigation notes](../../docs/renderer2d/text-layout.md).
   Pink numbers flag a discrepancy in the reported layout or tab position.
4. In the bottom row, compare the same vertical text at a top-right anchor
   and inside a rectangle. Read the wrapped example from right to left.

## Expected results

- The orange points stay at the centers of the horizontal and vertical
  layouts. The second Japanese column sits to the left of the first.
- The trailing newline leaves a blank line. Both renderers report the same
  height for the unconstrained text, `fits(area)` and `draw(area, trace)`.
- At 125 px the last visible character is an ellipsis (U+2026). At 22 px
  neither the first letter nor the ellipsis fits. Both boxes report truncation.
- The 1 px high box reports truncation and a layout height of zero. No glyph
  textures appear in that row.
- The two tab rows compare the sum of advances before B (orange line)
  with its observed start, including Bitmap pixel rounding. Increasing
  MSDF padding must leave B at the same tab stop.
- The first two vertical samples in each group agree in size and glyph
  placement, including the long vowel marks and combined dakuten. The
  rectangle leaves unused space on its left. The final sample wraps before
  雨 so that 、 stays with it. The second column ends with a vertical ellipsis.

## Complete code

```cpp
# include <Siv3D.hpp>

struct GlyphTrace final : ITextEffect
{
	mutable Array<RectF> quads;

	void draw(const TextureRegion& texture, const GlyphContext& context) const override
	{
		quads << texture.draw(context.pos);
	}

	void show(const RectF& layout) const
	{
		for (const auto& quad : quads)
		{
			quad.drawFrame(1, ColorF{ 1.0, 0.30 });
		}
		layout.drawFrame(1.5, ColorF{ U"#54DED7" });
	}
};

void Main()
{
	Window::Resize(1320, 1080);
	Scene::Configure(SceneConfig::Fixed({ 1320, 1080 }));
	Scene::SetBackground(ColorF{ U"#111C29" });

	const Font bitmap{ FontMethod::Bitmap, 40 };
	const Font msdf{ FontMethod::MSDF, 40 };
	const Font padded{ FontMethod::MSDF, 40, 12 };
	const Font title{ 26, Typeface::Bold }, label{ 18, Typeface::Bold }, note{ 16 };
	const ColorF cyan{ U"#54DED7" }, orange{ U"#FFC36C" }, pink{ U"#FF8AAD" };
	const ColorF muted{ U"#A8BED3" }, divider{ U"#314557" };
	bitmap.setTabSize(5);
	msdf.setTabSize(5);
	padded.setTabSize(5);

	while (System::Update())
	{
		title(U"Text layout").draw(32, 16);
		label(U"M+ Regular   /   40 px").draw(270, 23, muted);
		label(U"Anchor or area").draw(680, 23, orange);
		label(U"Layout").draw(860, 23, cyan);
		label(U"Glyph texture").draw(960, 23, muted);
		label(U"Difference").draw(1140, 23, pink);
		RectF{ 0, 72, 1320, 48 }.draw(ColorF{ U"#1B3043" });
		label(U"Input").draw(32, 83, muted);
		for (const int32 y : { 240, 385, 475, 565, 655, 745, 835 })
		{
			Line{ 32, y, 1288, y }.draw(1, divider);
		}

		const auto row = [&](int32 y, StringView name, StringView input)
		{
			label(name).draw(32, y - 26);
			note(input).draw(32, y + 3, muted);
		};
		row(180, U"Center anchor", U"Horizontal / vertical");
		row(312, U"Trailing newline", U"Ag\\n");
		row(430, U"Ellipsis", U"Too long to fit");
		row(520, U"Narrower than …", U"Too long to fit");
		row(610, U"One pixel high", U"Ag");
		row(700, U"Five-space tab", U"AV\\tB");
		row(790, U"Extra MSDF padding", U"AV\\tB");

		row(958, U"Vertical text", U"Top right  /  two columns");
		note(U"Height  4 characters").draw(32, 990, muted);

		const auto column = [&](int32 x, const Font& font, const Font& alternate)
		{
			label(font.method()).draw(x, 83, cyan);
			note(U"Box measurements     fits()  /  draw()").draw(x + 196, 85, muted);
			const auto centered = [&](const DrawableText& text, Vec2 point)
			{
				GlyphTrace trace;
				trace.show(text.draw(Anchor::Center, point, trace));
				Circle{ point, 4 }.draw(orange);
			};
			centered(font(U"Ag"), Vec2{ x + 64, 180 });
			centered(font(ReadingDirection::TopToBottom, U"文字\n列"), Vec2{ x + 290, 180 });

			const auto box = [&](StringView input, const RectF& area, bool height)
			{
				const auto text = font(input);
				const auto measured = text.fits(area);
				area.drawFrame(0, 2, orange);
				GlyphTrace trace;
				const auto drawn = text.draw(area, trace);
				trace.show(drawn.region);

				const double a = (height ? measured.region.h : measured.region.w);
				const double b = (height ? drawn.region.h : drawn.region.w);
				const double y = area.y + (Max(area.h, font.height()) / 2);
				const bool differs = ((not drawn.succeeded()) || (measured.fits != drawn.fits())
					|| (measured.region != drawn.region) || (area.w < drawn.region.w) || (area.h < drawn.region.h)
					|| ((input == U"Ag\n") && (b != text.region().h)));
				note(U"Box  ", area.w, U" x ", area.h, U"     truncated = ", drawn.isTruncated()).draw(x + 196, y - 29, muted);
				label((height ? U"Height" : U"Width"), U"   ", ToFixed(a, 3), U"  /  ", ToFixed(b, 3))
					.draw(x + 196, y + 1, differs ? pink : cyan);
				if (input == U"Ag\n")
				{
					note(U"Unconstrained height  ", text.region().h).draw(x + 196, y + 34, muted);
				}
			};
			box(U"Ag\n", RectF{ x, 252, 160, 120 }, true);
			box(U"Too long to fit", RectF{ x, 400, 125, 60 }, false);
			box(U"Too long to fit", RectF{ x, 490, 22, 60 }, false);
			box(U"Ag", RectF{ x, 582, 160, 1 }, true);

			const auto tab = [&](int32 y, const Font& face)
			{
				const auto text = face(U"AV\tB");
				const auto advances = text.getXAdvances();
				GlyphTrace trace;
				trace.show(text.draw(x, y - 28, trace));
				if ((advances.size() != 4) || trace.quads.isEmpty())
				{
					return;
				}
				const double expected = (advances[0] + advances[1] + advances[2]);
				const double observed = (trace.quads.back().x - x - face.getGlyph(U'B').getOffset().x);
				Line{ x + expected, y - 32, x + expected, y + 32 }.draw(1.5, orange);
				note(U"Padding  ", face.getBufferThickness(), U"     Advances  /  Drawn").draw(x + 196, y - 29, muted);
				label(U"B start   ", ToFixed(expected, 2), U"  /  ", ToFixed(observed, 2))
					.draw(x + 196, y + 1, (Abs(observed - expected) > 0.5) ? pink : cyan);
			};
			tab(700, font);
			tab(790, alternate);

			constexpr auto vertical = ReadingDirection::TopToBottom;
			const auto fixed = font(vertical, U"コーヒー\nか\u3099、月。");
			const auto paragraph = font(vertical, U"今日は雨、明日は晴れ。");
			const RectF bounds{ x, 894, 140, 160 };
			note(U"Anchor").draw(x, 852, muted);
			GlyphTrace direct;
			const auto reference = fixed.draw(Anchor::TopRight, bounds.tr(), direct);
			direct.show(reference);
			Circle{ bounds.tr(), 4 }.draw(orange);
			const auto verticalBox = [&](const DrawableText& text, int32 offset, bool wrap)
			{
				const RectF area = bounds.movedBy(offset, 0);
				const TextDrawOptions options{ .wrap = TextWrap::JapaneseStrict, .maxLines = 2 };
				const auto measured = text.fits(area, options);
				area.drawFrame(0, 2, orange);
				GlyphTrace trace;
				const auto drawn = text.draw(area, options, trace);
				trace.show(drawn.region);
				const bool match = (drawn.succeeded() && (measured.region == drawn.region)
					&& (measured.fits == drawn.fits()) && (drawn.isTruncated() == wrap)
					&& (wrap || (drawn.region == reference.movedBy(offset, 0))));
				note(wrap ? U"Wrap + ellipsis" : U"Explicit break").draw(area.x, 852, match ? cyan : pink);
			};
			verticalBox(fixed, 166, false);
			verticalBox(paragraph, 332, true);
		};

		column(270, bitmap, bitmap);
		column(794, msdf, padded);
	}
}
```
