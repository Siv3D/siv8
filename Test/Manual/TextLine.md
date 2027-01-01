# A single line of rich text

Inspect a retained line of dialogue with a changing button and compare the
source ranges of two versions of the same word.

## Execution

1. Run the sample on macOS or Windows with the bundled fonts.
2. Watch the button for at least three seconds. Compare the letters and
   combining marks with the baseline.
3. Count the bars under each version of “office”. Each bar covers the advance
   of one glyph. Its label shows the corresponding half-open UTF-32 range.

## Expected results

- The astronaut appears in colour. A and V have different colours and stay
  close together. The small acute sits above the t. The Japanese が has a
  voiced mark. The orange phrase is larger and bold.
- The button switches between a triangle and a cross every two seconds.
  The surrounding text stays in place.
- The left sample has four glyphs. Its white ffi spans [1, 4). The right
  sample has six glyphs. Its second f and the i are mint.

```cpp
# include <Siv3D.hpp>

Texture MakeButtons()
{
	Image image{ 144, 72, Color{ 0, 0 } };
	const Color ink{ 13, 27, 47 };
	Circle{ 36, 36, 33 }.paint(image, Color{ 97, 229, 191 });
	Triangle{ 36, 15, 57, 51, 15, 51 }.paint(image, ink);
	Circle{ 108, 36, 33 }.paint(image, Color{ 139, 181, 255 });
	Line{ 95, 23, 121, 49 }.paint(image, 8, ink);
	Line{ 121, 23, 95, 49 }.paint(image, 8, ink);
	return Texture{ image };
}

void Main()
{
	Window::Resize(1040, 560);
	Scene::Configure(SceneConfig::Fixed({ 1040, 560 }));
	Scene::SetBackground(ColorF{ U"#101928" });
	const ColorF mint{ U"#61e5bf" }, gold{ U"#ffbc70" }, muted{ U"#a1b4cd" };
	const ColorF panel{ U"#1b2b42" }, rule{ U"#405571" };
	const Font latin{ 36, Typeface::ChangaOne_Italic };
	const Font marks{ 36, Typeface::Oxanium_ExtraBold };
	const Font body{ FontMethod::MSDF, 40, Typeface::Regular };
	const Font bold{ FontMethod::MSDF, 40, Typeface::Bold };
	const Font emoji{ 36, Typeface::ColorEmoji };
	latin.addFallback(body);
	latin.addFallback(emoji);

	const Texture sheet = MakeButtons();
	TextIcon button{ sheet(0, 0, 72, 72), U"決定", { .height = 1.2 } };
	const TextSpanStyle action{ .font = bold, .size = 1.25_em, .color = gold };
	const RichText message = RichText{}.append(U"👩‍🚀  A").append(U"V", { .color = mint })
		.append(U"-t\u0301", { .font = marks })
		.append(U"  から通信か\u3099届いた。")
		.append(button).append(U" を ")
		.append(U"長押し", action)
		.append(U" して応答");
	const TextLine dialogue{ latin, message, { .language = U"ja" } };

	const Font wordFont{ 84, Typeface::CJK_Regular_JP };
	const RichText word = RichText{}.append(U"of").append(U"fice", { .color = mint });
	const TextLine words[] = {
		TextLine{ wordFont, word, { .language = U"en" } },
		TextLine{ wordFont, word, { .ligatures = EnableLigatures::No, .language = U"en" } }
	};
	const Font title{ 28, Typeface::Oxanium_ExtraBold };
	const Font label{ 17, Typeface::Oxanium_ExtraBold };
	const Font number{ 13, Typeface::Regular };
	const auto heading = title(U"ORBITAL  /  COMMS");
	const auto channel = label(U"CHANNEL  07");
	const auto caption = label(U"INCOMING TRANSMISSION");
	const auto samples = label(U"GLYPH ADVANCES   /   SOURCE RANGES");
	const auto on = label(U"LIGATURES   ON");
	const auto off = label(U"LIGATURES   OFF");

	int32 active = 0;
	while (System::Update())
	{
		const int32 next = (static_cast<int32>(Scene::Time() / 2) % 2);
		if (next != active)
		{
			button.replace(sheet((next * 72), 0, 72, 72));
			active = next;
		}

		heading.drawBase(Vec2{ 42, 55 });
		Circle{ 870, 48, 5 }.draw(mint);
		channel.drawBase(Vec2{ 886, 54 }, mint);
		RoundRect{ 40, 84, 960, 144, 18 }.draw(panel);
		caption.drawBase(Vec2{ 66, 123 }, muted);
		const Vec2 base{ 66, 188 };
		Line{ base, base.movedBy(dialogue.width(), 0) }.draw(1, rule);
		dialogue.drawBase(base);

		samples.drawBase(Vec2{ 42, 277 }, muted);
		for (int32 i = 0; i < 2; ++i)
		{
			const double x = (40 + 490 * i);
			const auto& line = words[i];
			RoundRect{ x, 300, 470, 220, 18 }.draw(panel);
			(i ? off : on).drawBase(Vec2{ x + 26, 338 }, (i ? gold : mint));
			const Vec2 origin{ x + (470 - line.width()) / 2, 438 };
			line.drawBase(origin);
			for (const auto& glyph : line.glyphs())
			{
				const double left = (origin.x + glyph.pen.x);
				const double width = glyph.advance.x;
				RectF{ left + 1, 457, width - 2, 3 }.draw((i ? gold : mint));
				number(glyph.source.begin, U"–", glyph.source.end).drawAt(Vec2{ left + width / 2, 483 }, muted);
			}
		}
	}
}
```
