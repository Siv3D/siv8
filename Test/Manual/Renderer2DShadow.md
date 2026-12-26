# Shape shadows and glows

Compare `drawShadow()` and `drawGlow()` on `Rect`, `RectF`, `Circle`, `RoundRect` and `Line` at a fixed
raster resolution. The top two rows show the shadow alone and under an
opaque shape with `fill = false`. The next two isolate the edge around
an opaque shape with no offset. The dark strip shows additive light.

## Steps

1. Run the program and inspect the first two rows at 4× MSAA.
2. Watch the animated shadow sweep from blur 0 to 4 and back. Press Space to pause
   or resume, especially near 1.5, 2 and 3. Compare against the fixed row.
3. Watch the light around the projectiles, button and crossing beams fade in
   and out. Compare the intersection with the rest of the beams.
4. On supported hardware, press 1, 2 or 4 to change the sample count.
   For repeatable captures at 4×, run
   `python3 app-dev/run.py Test/Manual/Renderer2DShadow.md --fixed-fps 60 --capture 0,90,120,180,240`
   from the repository root on macOS.

## Expected results

- The larger disks produce darker centers. The thin bar casts a broad,
  faint shadow. The rounded corners meet their straight edges smoothly.
- The second row has a blue shadow below the body. There should be no
  holes where the opaque body covers the middle of the shadow.
- The three lines have equal endpoint distances. Square extends beyond
  the endpoints, Flat stops at them and Round has semicircular ends.
  All three shadows shift straight down in the second row.
- At zero blur the white bodies in the animated row should hide the shadow.
  As blur increases, a thin blue edge should emerge without a sudden
  thick outline. Small coverage steps are easier to see at lower MSAA.
- On the dark strip, only the colored light fades. The white bodies stay
  sharp and the button keeps its dark center. The two beams on the right
  have no opaque body, so their light adds at the crossing.

## Complete code

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(1280, 744);
	Scene::Configure(SceneConfig::Fixed({ 1280, 744 }, SceneResolutionMode::SceneSize));
	Scene::SetMSAASampleCount(MSAASampleCount::X4MSAA);
	Scene::SetBackground(Palette::White);
	const Font title{ FontMethod::Bitmap, 23, Typeface::Bold };
	const Font label{ FontMethod::Bitmap, 17, Typeface::Bold };
	const Font note{ FontMethod::Bitmap, 15 };
	const ColorF ink{ 0.10, 0.14, 0.25 };
	const ColorF muted{ 0.32, 0.39, 0.52 };
	const ColorF blue{ 0.15, 0.27, 0.82 };
	const ColorF paper{ 0.94, 0.96, 0.99 };
	const auto drawLines = [](int32 y, Vec2 offset, double blur, ColorF tint, bool fill, Optional<ColorF> body)
	{
		constexpr LineCap caps[]{ LineCap::Square, LineCap::Flat, LineCap::Round };
		const Line lines[]{
			{ 1078, y + 16, 1102, y - 16 },
			{ 1140, y - 16, 1164, y + 16 },
			{ 1202, y + 16, 1226, y - 16 },
		};
		for (int32 i = 0; i < 3; ++i) { lines[i].drawShadow(caps[i], 16, offset, blur, 0, tint, fill); }
		if (body)
		{
			for (int32 i = 0; i < 3; ++i) { lines[i].draw(caps[i], caps[i], 16, *body); }
		}
	};
	double time = 0;
	bool paused = false;

	while (System::Update())
	{
		if (Key1.down()) { Scene::SetMSAASampleCount(MSAASampleCount::NoMSAA); }
		if (Key2.down()) { Scene::SetMSAASampleCount(MSAASampleCount::X2MSAA); }
		if (Key4.down()) { Scene::SetMSAASampleCount(MSAASampleCount::X4MSAA); }
		if (KeySpace.down()) { paused = !paused; }
		if (!paused) { time += Scene::DeltaTime(); }

		Rect{ 0, 0, 1280, 62 }.draw(paper);
		title(U"Shape shadows and glows").draw(Anchor::MiddleLeft, 28, 31, ink);
		note(U"1 / 2 / 4    Samples        Space    Pause or resume").drawAt(772, 31, muted);
		label(static_cast<int32>(Scene::GetMSAASampleCount()), U"x MSAA").drawAt(1196, 31, blue);

		const auto column = [&](int32 x, StringView name, StringView settings)
		{
			label(name).drawAt(x, 92, ink);
			note(settings).drawAt(x, 115, muted);
		};
		column(300, U"Rect", U"128 x 48    /    blur 24");
		column(514, U"RectF", U"144 x 4    /    blur 40");
		column(728, U"Circle", U"r 4, 8, 12    /    blur 32");
		column(942, U"RoundRect", U"r 24    /    blur 48");
		column(1152, U"Line    /    blur 16", U"Square / Flat / Round");

		for (const bool body : { false, true })
		{
			const int32 y = body ? 282 : 180;
			const Vec2 offset{ 0, body ? 6 : 0 };
			const ColorF tint = body ? blue.withAlpha(0.55) : ink;
			label(body ? U"With body" : U"Shadow only").draw(Anchor::MiddleLeft, 28, y - 11, ink);
			note(U"Offset (0, ", offset.y, U")").draw(Anchor::MiddleLeft, 28, y + 13, muted);
			const auto draw = [&](const auto& shape, double blur)
			{
				shape.drawShadow(offset, blur, 0, tint, !body);
				if (body) { shape.draw(blue); }
			};
			draw(Rect{ 236, y - 24, 128, 48 }, 24);
			draw(RectF{ 442.25, y - 2.25, 144, 4 }, 40);
			for (int32 i = -1; i <= 1; ++i) { draw(Circle{ 728 + 56 * i, y, 8 + 4 * i }, 32); }
			draw(RoundRect{ 870, y - 26, 144, 52, 24 }, 48);
			drawLines(y, offset, 16, tint, !body, body ? Optional<ColorF>{ blue } : none);
		}

		Rect{ 0, 352, 1280, 256 }.draw(paper);
		label(U"Edge at zero offset").draw(28, 367, ink);
		const double sweep = (4.0 * Periodic::Triangle0_1(8s, time));
		for (const bool animated : { false, true })
		{
			const double blur = animated ? sweep : 2.0;
			const int32 y = animated ? 542 : 448;
			label(U"Blur {:.2f}"_fmt(blur)).draw(Anchor::MiddleLeft, 28, y - 11, ink);
			note(animated ? (paused ? U"Paused" : U"Sweep") : U"Reference").draw(Anchor::MiddleLeft, 28, y + 13, muted);
			const auto edge = [&](const auto& shape)
			{
				shape.drawShadow({}, blur, 0, blue).draw(Palette::White);
			};
			edge(Rect{ 236, y - 24, 128, 48 });
			edge(RectF{ 442.25, y - 2.25, 144, 4 });
			edge(Circle{ 728, y, 26 });
			edge(RoundRect{ 870, y - 26, 144, 52, 24 });
			drawLines(y, {}, blur, blue, true, Palette::White);
		}

		Rect{ 0, 608, 1280, 136 }.draw(ColorF{ 0.04, 0.07, 0.14 });
		const double pulse = (2.0 * Periodic::Triangle0_1(4s, time));
		label(U"Glow {:.2f}"_fmt(pulse)).draw(Anchor::MiddleLeft, 28, 664);
		note(U"Additive").draw(Anchor::MiddleLeft, 28, 689);
		Rect{ 236, 660, 128, 32 }.drawGlow(36, Palette::Magenta, pulse).draw(Palette::White);
		RectF{ 442.25, 674, 144, 4 }.drawGlow(32, Palette::Cyan, pulse, 1).draw(Palette::White);
		for (int32 i = -1; i <= 1; ++i)
		{
			Circle{ 728 + 56 * i, 676, 8 + 4 * i }.drawGlow(40, Palette::Orange, pulse).draw(Palette::White);
		}
		RoundRect{ 870, 650, 144, 52, 24 }.drawGlow(36, Palette::Cyan, pulse).draw(ink);
		label(U"PLAY").drawAt(942, 676);
		Line{ 1080, 656, 1224, 696 }.drawGlow(LineCap::Round, 5, 18, Palette::Cyan, pulse);
		Line{ 1080, 696, 1224, 656 }.drawGlow(LineCap::Round, 5, 18, Palette::Magenta, pulse);
	}
}
```
