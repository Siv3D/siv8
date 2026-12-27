# Trail and TrailMotion — Infinity Rally

Two stars share an arcade court. One traces a figure eight, the other
ricochets between the paddles. Draw a third trail with the mouse.

## Run

1. Use the complete program below as `Main.cpp` in a separate Siv3D application.
2. Watch a few laps. Follow a white arrow past the hexagons as the tail
   recedes, then watch the gold star turn at a paddle.
3. Hold **Space** to freeze both stars. Press **R** to recall the opening
   positions. While still holding **Space**, hold the right mouse button
   for a moment, release it, then press **R** again.
4. Left-drag a loop, reverse direction sharply and release. Quickly start a
   new stroke elsewhere. Try this with the stars frozen and again in motion.
5. Release **Space** and hold **S** for a few seconds. Watch the two ends
   of the gold trail between successive moves of the star.
6. Press **B** for a frozen culling example. Hold **Space** to compare
   the same points after rebuilding their bounds. Release it and hold
   **M** to tighten the width estimate. Press **B** to return.

## Expected results

- Both stars start with visible tails. The wide glow, colored ribbon and
  arrows follow the same path. The ribbon grades from pink to cyan along
  its length and fades across its width toward one edge.
- The arrows keep their spacing and stay over the same hexagons as old
  points expire. Holding the right button moves just the arrows, even on
  a frozen path. **R** restores their phase and the same two prefilled paths.
- The gold trail makes a tight turn without a long spike extending beyond
  the paddle. Self-crossings can be brighter than the surrounding ribbon.
- The green stroke has a round tip and follows the cursor independently of **Space**. Each
  stroke fades within half a second of release. There is no line connecting
  consecutive strokes.
- With **S** held, the gold star advances six times per second. The square
  front follows those steps while the round tail recedes continuously.
- In bounds mode the central shaded box is the culling rectangle.
  Circles mark retained segments and crosses mark excluded ones.
- The upper left triangle marks a segment whose solid frame still reaches
  the shaded area. Its smaller dashed frame does not. Holding **Space**
  replaces both frames with one around the smaller area, changes the
  triangle to a cross and skips the ribbon. The other segments stay put.
- Holding **M** lowers `maxScale` from 2 to 1, the maximum of `EaseOutExpo`.
  The frames shrink, the lower left ribbon disappears and its circle changes
  to a cross. The ribbons that remain have the same thickness as before.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(1024, 600);
	Scene::Configure(SceneConfig::Fixed({ 1024, 600 }));
	Scene::SetBackground(ColorF{ U"#080C20" });
	const Font title{ 27, Typeface::Heavy }, hint{ 16, Typeface::Medium };
	const ColorF pink{ U"#FF439B" }, cyan{ U"#1BE9FF" }, gold{ U"#FFB835" };
	const auto star = Shape2D::NStar(4, 21, 5);

	Image tile{ 48, 24, Color{ 0, 0 } };
	LineString{ { 17, 4 }, { 27, 12 }, { 17, 20 } }.paint(tile, 5, Palette::White);
	tile.premultiplyAlpha();
	const Texture arrow{ tile };

	Trail brush{ 500ms };
	TrailMotion orbit{ 3.1, 120_Hz }, rally{ 0.55, 120_Hz };
	orbit.setCenter({ 512, 300 }).setPositionFunction([](double t)
	{
		return Vec2{ 412 * Math::Cos(2 * t), 170 * Math::Sin(4 * t) };
	});
	rally.setCenter({ 512, 300 }).setPositionFunction([](double t)
	{
		return Vec2{ 266 * Periodic::Triangle1_1(1.2, t), 76 * Periodic::Triangle1_1(2.4, t + 0.15) };
	});

	double phase = 0;
	const auto reset = [&]
	{
		orbit.restart().update(3.25);
		rally.setFrequency(120_Hz).restart().update(0.75);
		phase = 0;
	};
	reset();

	// One expired point still widens the oldest segment's stored bounds.
	Trail original{ 1s };
	original.add({ 393, 138 }).update(0.5).add({ 172, 156 }).update(0.9)
		.add({ 139, 206 }).add({ 86, 181 })
		.startNewSegment().add({ 418, 350 }).add({ 493, 268 }).add({ 550, 325 }).add({ 616, 290 })
		.startNewSegment().add({ 772, 206 }).add({ 853, 163 }).add({ 921, 216 })
		.startNewSegment().add({ 86, 400 }).add({ 157, 364 }).add({ 316, 405 });
	Trail rebuilt = original;
	rebuilt.rebuildBounds();
	bool showBounds = false;

	while (System::Update())
	{
		if (KeyB.down()) { showBounds = !showBounds; }
		if (showBounds)
		{
			const RectF view{ 336, 100, 352, 380 };
			TrailStyle style{ .scale = EaseOutExpo, .alpha = nullptr,
				.startCap = LineCap::Round, .endCap = LineCap::Round };
			if (KeyM.pressed()) { style.maxScale = 1.0; }
			const bool compare = KeySpace.pressed();
			title(U"TRAIL  BOUNDS").draw(52, 24);
			hint(compare ? U"Rebuilt bounds" : U"Stored bounds   /   Dashed preview").draw(Anchor::MiddleRight, 972, 44, gold);
			RoundRect{ 32, 78, 960, 424, 22 }.draw(ColorF{ U"#151E39" });
			RoundRect{ 720, 117, 240, 340, 14 }.draw(ColorF{ U"#D4DDEF" });
			view.draw(ColorF{ U"#153B53" }).drawFrame(2, ColorF{ U"#527F97" });
			hint(U"Culling rectangle").drawAt(512, 126, ColorF{ U"#A4DBE7" });
			hint(compare ? U"Excluded after rebuild" : U"Can exclude after rebuild").drawAt(168, 277);
			hint(U"Retained").drawAt(512, 419);
			hint(U"Excluded").drawAt(840, 277, ColorF{ U"#152039" });
			hint(U"maxScale = ", style.maxScale).drawAt(185, 462);
			hint(U"Hold Space   Rebuild bounds       Hold M   Tighten maxScale       B   Return to rally").drawAt(512, 551, cyan);

			const ScopedCullingRect2D scope{ view };
			(compare ? rebuilt : original).draw(13, pink, style).drawBounds(13, style);
			continue;
		}

		if (not KeySpace.pressed())
		{
			orbit.update();
			rally.setFrequency(KeyS.pressed() ? 6_Hz : 120_Hz).update();
		}
		if (MouseR.pressed()) { phase -= (1.5 * Scene::DeltaTime()); }
		if (KeyR.down()) { reset(); }
		if (MouseL.down()) { brush.startNewSegment(); }
		if (MouseL.pressed()) { brush.update(Cursor::PosF()); }
		else { brush.update(); }

		title(U"INFINITY  RALLY").drawAt(512, 33);
		hint(U"Left drag   Draw       Space   Freeze       RMB   Flow       S   6 Hz       R   Reset       B   Bounds").drawAt(512, 567, cyan);
		RoundRect{ 24, 66, 976, 468, 26 }
			.draw(Arg::top = ColorF{ U"#101B3D" }, Arg::bottom = ColorF{ U"#251443" })
			.draw(Pattern::HexGrid{ ColorF{ 0.5, 0.6, 1, 0.10 }, ColorF{ 0, 0 }, 32, 0.07 })
			.drawFrame(2, ColorF{ U"#394A84" });
		for (const double x : { 226.0, 798.0 })
		{
			const Vec2 p{ x, 300 };
			Circle{ p, 116 }.draw(Pattern::Ripple{ gold.withAlpha(0.16), ColorF{ 0, 0 }, 37, 1.5, p });
			Line{ x, 218, x, 382 }.draw(LineStyle::Round, 30, gold.withAlpha(0.20))
				.draw(LineStyle::Round, 14, gold).draw(LineStyle::Round, 4, Palette::White);
		}

		orbit.draw(58, ColorF{ 0.45, 0.35, 1, 0.23 }, { .scale = EaseOutExpo, .alpha = EaseOutCubic });
		orbit.draw(36, pink,
			{ .scale = EaseOutExpo, .alpha = EaseOutCubic, .endColor = cyan, .edgeAlpha = { 1, 0.04 } });
		orbit.draw(24, arrow, Palette::White,
			{ .scale = EaseOutExpo, .alpha = EaseOutCubic, .tileLength = 48, .uOffset = phase });
		if (KeyS.pressed())
		{
			rally.draw(21, gold, { .scale = nullptr, .alpha = nullptr, .startCap = LineCap::Round, .endCap = LineCap::Square });
		}
		else
		{
			rally.draw(42, gold.withAlpha(0.25)).draw(15, gold).draw(4);
		}
		for (const Vec2 p : { orbit.getTrail().back().pos, rally.getTrail().back().pos })
		{
			Circle{ p, 52 }.draw(ColorF{ 1, 0.75 }, ColorF{ 1, 0 });
			star.draw(p);
		}
		brush.draw(32, ColorF{ U"#7AFF8D" }, { .edgeAlpha = { 0, 1 }, .endCap = LineCap::Round }).draw(3);
	}
}
```
