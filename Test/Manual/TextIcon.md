# Inline icons and font weights

Use a shared button image inside a single line of dialogue, compare two ways to
make Japanese text bold, and select Japanese fallback fonts for Latin text.

## Execution

1. Run this program with the bundled fonts on macOS or Windows.
2. Watch the key for at least three seconds. Compare the two coloured arrows
   with the crystal, then compare the three weight samples.
3. Check the missing image label and the two mixed-script samples at the bottom.

## Expected results

- The key alternates between E and X every two seconds. The text to its right
  stays in place. The key keeps its own colour beside the gold bold phrase.
- The crystal survives destruction of the source image. The second crystal is
  half as opaque. The arrows point away from each other and take the text tint.
  The missing name is reported once and a text label appears in its place.
- The middle Japanese sample uses a dedicated bold face. The right sample
  thickens the regular face. In the last row the Latin glyphs stay the same
  while the Japanese glyphs change weight.

```cpp
# include <Siv3D.hpp>

Texture MakeButtons()
{
	Image image{ 240, 64, Color{ 0, 0 } };
	const Color ink{ 22, 38, 54 };
	RoundRect{ 4, 5, 72, 58, 11 }.paint(image, Color{ 101, 168, 157 });
	RoundRect{ 4, 1, 72, 54, 11 }.paint(image, Color{ 138, 246, 211 });
	Rect{ 27, 11, 8, 34 }.paint(image, ink);
	for (const int32 y : { 11, 24, 38 })
	{
		Rect{ 31, y, 22, 7 }.paint(image, ink);
	}

	Circle{ 120, 32, 31 }.paint(image, Color{ 131, 177, 255 });
	Line{ 108, 20, 132, 44 }.paint(image, 9, ink);
	Line{ 132, 20, 108, 44 }.paint(image, 9, ink);
	Rect{ 171, 27, 40, 10 }.paint(image, Palette::White);
	Triangle{ 203, 10, 229, 32, 203, 54 }.paint(image, Palette::White);
	return Texture{ image };
}

TextIcon MakeCrystal()
{
	Image sheet{ 120, 72, Color{ 0, 0 } };
	const Vec2 top{ 60, 5 }, left{ 35, 32 }, right{ 85, 32 }, bottom{ 60, 67 }, middle{ 60, 28 };
	Triangle{ top, middle, left }.paint(sheet, Color{ 195, 255, 254 });
	Triangle{ top, right, middle }.paint(sheet, Color{ 84, 244, 237 });
	Triangle{ left, middle, bottom }.paint(sheet, Color{ 46, 201, 213 });
	Triangle{ middle, right, bottom }.paint(sheet, Color{ 48, 124, 219 });
	return TextIcon{ sheet(28, 4, 64, 64), U"水晶" };
}

void Main()
{
	Window::Resize(1024, 600);
	Scene::Configure(SceneConfig::Fixed({ 1024, 600 }));
	Scene::SetBackground(ColorF{ U"#101c2b" });
	const ColorF mint{ U"#8af6d3" }, gold{ U"#ffcc6b" }, muted{ U"#9eafc4" };
	const Font body{ 36 }, bold{ 36, Typeface::Bold };
	const Font synthetic{ 36, Typeface::Regular, FontOptions{ .bold = true } };
	const Font label{ 19, Typeface::Bold }, heading{ 22, Typeface::Oxanium_ExtraBold };
	const Font latin{ 32, Typeface::Oxanium_ExtraBold }, strongLatin{ 32, Typeface::Oxanium_ExtraBold };
	latin.addFallback(body);
	strongLatin.addFallback(bold);

	const Texture buttons = MakeButtons();
	const TextureRegion keys[]{ buttons(0, 0, 80, 64), buttons(80, 0, 80, 64) };
	HashMap<String, TextIcon> icons;
	icons.try_emplace(U"open", keys[0], U"決定キー", TextIconOptions{ .height = 1.15, .advance = 1.8 });
	icons.emplace(U"gem", MakeCrystal());
	const TextIcon key = icons.at(U"open");
	const TextIcon gem = icons.at(U"gem");
	const auto arrow = buttons(160, 0, 80, 64);
	const TextIcon left{ arrow.mirrored(), U"左", { .tint = true } };
	const TextIcon right{ arrow, U"右", { .tint = true } };
	const auto findIcon = [&](StringView name) -> TextIcon
	{
		if (const auto it = icons.find(name); it != icons.end() && it->second)
		{
			return it->second;
		}
		Logger << U"Missing icon: " << name;
		return {};
	};
	const TextIcon map = findIcon(U"map");

	const auto before = body(U"扉を開くには"), particle = body(U"を");
	const auto action = bold(U"長押し"), after = body(U"してください。");
	const double keyX = (76 + before.getXAdvances().sum());
	const double particleX = (keyX + key.advance(36));
	const double actionX = (particleX + particle.getXAdvances().sum());
	const double afterX = (actionX + action.getXAdvances().sum());
	const auto normalText = body(U"水晶の鍵"), boldText = bold(U"水晶の鍵"), thickText = synthetic(U"水晶の鍵");
	const auto hp = latin(U"HP +50  回復"), strongHP = strongLatin(U"HP +50  回復");
	const auto title = heading(U"FIELD GUIDE   /   03"), stage = label(U"遺跡の扉");
	const auto item = label(gem.altText()), directions = label(U"方向キー"), missing = label(U"[map]  地図");
	const auto regularLabel = label(U"通常"), boldLabel = label(U"太字用の書体"), syntheticLabel = label(U"合成太字");
	const auto fallbackLabel = label(U"日本語の代替書体");

	int32 active = 0;
	while (System::Update())
	{
		const int32 next = (static_cast<int32>(Scene::Time() / 2) % 2);
		if (next != active)
		{
			icons.at(U"open").replace(keys[next]);
			active = next;
		}

		title.drawBase(52, 56, mint);
		stage.drawBase(886, 56, muted);
		RoundRect{ 50, 83, 924, 112, 18 }.draw(ColorF{ U"#21364b" });
		before.drawBase(76, 151);
		key.drawBase(36, { keyX, 151 }, gold);
		particle.drawBase(particleX, 151);
		action.drawBase(actionX, 151, gold);
		after.drawBase(afterX, 151);

		gem.drawBase(38, { 72, 272 });
		gem.drawBase(38, { 118, 272 }, ColorF{ 1.0, 0.5 });
		item.drawBase(171, 268);
		left.drawBase(36, { 377, 272 }, mint);
		right.drawBase(36, { 437, 272 }, gold);
		directions.drawBase(497, 268);
		if (map)
		{
			map.drawBase(36, { 732, 272 });
		}
		else
		{
			missing.drawBase(732, 268, muted);
		}

		Rect{ 52, 314, 920, 1 }.draw(ColorF{ 1.0, 0.16 });
		regularLabel.drawBase(76, 367, muted);
		boldLabel.drawBase(389, 367, muted);
		syntheticLabel.drawBase(702, 367, muted);
		normalText.drawBase(76, 423);
		boldText.drawBase(389, 423);
		thickText.drawBase(702, 423);
		Rect{ 52, 459, 920, 1 }.draw(ColorF{ 1.0, 0.16 });
		fallbackLabel.drawBase(76, 533, mint);
		hp.drawBase(389, 537);
		strongHP.drawBase(702, 537);
	}
}
```
