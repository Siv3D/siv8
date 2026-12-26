# Animated band splits

Compare the same two sections with three triangulations. The upper row shows
the UV mapping and the lower row shows how often translucent ink covers each
pixel. The moving corner passes through the fixed diagonal twice per cycle.

## Run

Run with the [app runner](../../app-dev/README.md#単独作例をビルドして実行).
Hold Tab to inspect the triangle edges. For a six-second loop use
`--fixed-fps 60 --record 360f --capture 0,90,91,180,270`.

## Expected

- Fixed keeps the gold stripe in place but draws beyond the outline when
  the corner moves inward. The overlapping area in the lower row darkens.
- Adaptive follows the outline. The stripe jumps when the diagonal changes.
- WeightedFan follows the outline and the stripe moves continuously, though
  the checks stretch. With Tab held, the center moves onto the valid diagonal
  as the band becomes concave.

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(1440, 720);
	Scene::SetBackground(ColorF{ U"#102A3D" });
	const Font title{ FontMethod::MSDF, 42, Typeface::Oxanium_ExtraBold };
	const ColorF sea{ U"#009D94" }, ink{ U"#12344B" };
	const ColorF paper{ U"#F1F8F7" }, gold{ U"#FFD35A" };

	Image image{ 256, 256 };
	for (int32 y = 0; y < 256; ++y)
	{
		for (int32 x = 0; x < 256; ++x)
		{
			const bool dark = (((x / 32 + y / 32) % 2) == 0);
			image[y][x] = ((116 <= x && x < 140) ? gold : (dark ? ink : sea)).toColor();
		}
	}
	const Texture texture{ image };
	const BandSplit splits[] = { BandSplit::Fixed, BandSplit::Adaptive, BandSplit::WeightedFan };
	const StringView labels[] = { U"Fixed", U"Adaptive", U"WeightedFan" };
	Mesh2D bands[3];

	while (System::Update())
	{
		const double height = (83 + 60 * std::cos(Scene::Time() * Math::TwoPi / 6));
		const std::array<Line, 2> sections{ Line{ 0, 0, 320, 0 }, Line{ 210, height, 420, 166 } };
		title(U"BAND  /  UV + ALPHA").drawBase(32, Vec2{ 24, 52 }, paper);
		title(U"TAB   /   TRIANGLES").drawBase(20, Vec2{ 1170, 50 }, gold);

		for (int32 i = 0; i < 3; ++i)
		{
			const double x = (30 + i * 480);
			RoundRect{ x - 16, 82, 452, 610, 16 }.draw(paper);
			title(labels[i]).drawBase(30, Vec2{ x, 137 }, ink);
			Line{ x, 409, x + 420, 409 }.draw(1, ColorF{ ink, 0.2 });

			Mesh2D& band = bands[i];
			const Vec2 top{ x, 186 }, bottom{ x, 463 };
			band.setBand(sections, { .split = splits[i] }).draw(top, texture);
			band.setColor(ColorF{ sea, 0.5 }).draw(bottom);

			const auto point = [&](size_t j) { return bottom + Vec2{ band.vertices[j].pos }; };
			for (const auto& section : sections)
			{
				Line{ bottom + section.start, bottom + section.end }.draw(2, ink);
			}
			Line{ point(0), point(2) }.draw(2, ink);
			Line{ point(1), point(3) }.draw(2, ink);
			if (KeyTab.pressed())
			{
				for (const auto [a, b, c] : band.indices)
				{
					Triangle{ point(a), point(b), point(c) }.drawFrame(1.5, ink);
				}
				if (splits[i] == BandSplit::WeightedFan)
				{
					Circle{ point(4), 6 }.draw(gold).drawFrame(2, 0, ink);
				}
			}
		}
	}
}
```
