# Timing gallery

One three-second playhead drives four independent drawings. The left panels
share one progress value per object across several drawing properties. The
right panels plot each fade over the entire three seconds.

## Run

1. Use the complete program below as `Main.cpp` in a separate Siv3D application
   with the standard engine assets.
2. Press **Space** to pause or resume. Drag across the window to pause and
   seek. **Left** and **Right** step by one frame at 60 fps.
3. Press **C** to inspect frame 90, step in both directions, then return to
   frame 90. Press **R** to inspect the initial frame.

## Expected results

- Each bar starts nine frames after its neighbor. The total follows the growing
  bars. The first bar finishes at frame 57 and the last at frame 129.
- The save notification appears at frame 18 with zero opacity, reaches full
  opacity at frame 36, starts fading out at 144 and disappears at 162.
- Three ripples start 24 frames apart. Each ring expands with easing while
  its stroke thins and fades linearly. Seeking back removes later rings.
- The subtitle spans 48 frames with two 36-frame fades. It peaks at 67%
  (rounded) at frame 90, below the dashed 100% guide. The notification above
  is fully visible then. Returning to a frame reproduces the same picture.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>
# include <cmath>

void Main()
{
	Window::Resize(1080, 680);
	Scene::Configure(SceneConfig::Fixed({ 1080, 680 }));
	Scene::SetBackground(ColorF{ U"#0B1121" });
	const Font text{ 24, Typeface::Medium }, bold{ 34, Typeface::Bold };
	const Font visits{ 26, Typeface::Oxanium_ExtraBold };
	const ColorF mint{ U"#65E7C5" }, blue{ U"#75BFFF" }, gold{ U"#FFD086" }, muted{ U"#A6B5CF" };

	const auto notice = [](int32 frame)
	{
		const double sec = (frame - 18) / 60.0;
		return Timing::FadeInOut(sec, 2400ms, 300ms, 300ms);
	};
	const auto subtitle = [](int32 frame) { return Timing::FadeInOut(frame - 66, 48, 36, 36); };

	// Sample both curves once. Frame 0 is at the left end of each plot.
	LineString upper, lower;
	for (int32 i : step(181))
	{
		upper << Vec2{ 584 + 2.4 * i, 294 - 50 * notice(i) };
		lower << Vec2{ 584 + 2.4 * i, 540 - 50 * subtitle(i) };
	}

	bool playing = true;
	double playhead = 0;
	while (System::Update())
	{
		if (KeySpace.down()) { playing = !playing; }
		if (MouseL.pressed() || KeyLeft.down() || KeyRight.down() || KeyC.down() || KeyR.down())
		{
			playing = false;
			if (MouseL.pressed()) { playhead = Math::Round(180 * Math::Saturate((Cursor::PosF().x - 36) / 1008)); }
			else if (KeyR.down()) { playhead = 0; }
			else if (KeyC.down()) { playhead = 90; }
			else { playhead = Clamp(int32(playhead) + KeyRight.down() - KeyLeft.down(), 0, 180); }
		}
		if (playing) { playhead = std::fmod(playhead + 60 * Scene::DeltaTime(), 180.0); }
		const int32 frame = int32(playhead);
		const Duration t{ frame / 60.0 };

		bold(U"Timing").draw(32, 28, 16);
		text(playing ? U"PLAYING    " : U"PAUSED    ", frame, U" / 180").draw(18, Anchor::MiddleRight, 1052, 40, mint);
		for (int32 i : step(4))
		{
			RoundRect{ 28 + 520 * (i % 2), 88 + 246 * (i / 2), 504, 230, 18 }
				.draw(Arg::top = ColorF{ U"#1E2B46" }, Arg::bottom = ColorF{ U"#131F36" });
		}

		// Staggered chart
		text(U"01    Visits").draw(18, 52, 104, mint);
		constexpr int32 values[]{ 68, 42, 85, 100, 71, 57, 89, 74, 93 };
		double total = 0;
		for (int32 i : step(9))
		{
			const double u = Timing::Progress(t - i * 150ms, 950ms);
			const double value = values[i] * EaseOutCubic(u);
			total += value;
			const double x = 56 + 51 * i, h = 1.3 * value;
			RoundRect{ x, 286 - 1.3 * values[i], 38, 1.3 * values[i], 5 }.draw(mint.withAlpha(0.1));
			RoundRect{ x, 286 - h, 38, h, 5 }.draw(Arg::top = mint, Arg::bottom = blue);
		}
		visits(int32(total + 0.5)).draw(Anchor::MiddleRight, 506, 118);

		// Staggered ripples
		text(U"03    Echo").draw(18, 52, 350, blue);
		for (int32 i : step(3))
		{
			const double u = Timing::Progress(t - i * 400ms, 2s);
			if (0 < u && u < 1)
			{
				Circle{ 280, 459, 9 + 82 * EaseOutQuad(u) }.drawFrame(6 - 5 * u, blue.withAlpha(1 - u));
			}
		}
		Circle{ 280, 459, 48 }.draw(blue.withAlpha(0.35), blue.withAlpha(0));
		Circle{ 280, 459, 6 }.draw(mint);

		// Notification and short subtitle
		const auto plot = [&](int32 y, StringView title, const LineString& curve, double a, ColorF color)
		{
			text(title).draw(18, 572, y - 190, color);
			text(int32(100 * a + 0.5), U"%").draw(18, Anchor::MiddleRight, 1028, y - 176, muted);
			for (int32 i : step(36)) { Rect{ 584 + 12 * i, y - 50, 6, 1 }.draw(muted.withAlpha(0.5)); }
			curve.draw(2, color.withAlpha(0.6));
			Circle{ 584 + 2.4 * frame, y - 50 * a, 5 }.draw(color);
		};
		const double a = notice(frame), b = subtitle(frame);
		plot(294, U"02    Notification", upper, a, mint);
		plot(540, U"04    Short subtitle", lower, b, gold);
		RoundRect{ 680, 162, 240, 56, 28 }.draw(mint.withAlpha(a));
		bold(U"Changes saved").drawAt(22, 800, 190, ColorF{ 0.09, a });
		bold(U"Listen to the waves.").drawAt(28, 800, 436, gold.withAlpha(b));

		Line{ 36, 602, 1044, 602 }.draw(4, muted.withAlpha(0.25));
		Circle{ 36 + 5.6 * frame, 602, 9 }.draw(mint);
		text(U"Drag to seek      Space   Play / Pause      Left / Right   Step      C   Center      R   Reset")
			.drawAt(17, 540, 640, muted);
	}
}
```
