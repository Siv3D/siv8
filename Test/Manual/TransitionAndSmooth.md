# Transition and Smooth gallery

Four interactive examples share one time step. The top row reverses the same
curve. The bottom row compares keeping and clearing velocity on a target change.

## Run

1. Use the complete program below as `Main.cpp` in a separate Siv3D application
   with the standard engine assets. Watch the automatic sequence first.
2. Press **A** for manual control. Hold the left mouse button over the doors
   and release it halfway. Sweep across the three icons, then move inside the
   grid and change direction sharply. Click at different positions on the HP bars.
3. Press **Space** to pause and resume. Press **A** to return to automatic control.

## Expected results

- The doors reverse without jumping. Closing from halfway takes half the full
  closing time. The opening and closing speeds differ.
- Each icon lifts and settles independently. Re-entering during a descent
  reverses it from its current position.
- The small ring is the target. The bright dot curves as it follows the ring.
  A pause freezes the trail as well as the dot.
- The white marks show the new HP. On a quick recovery the first gauge may
  continue to fall briefly. The second starts towards the new target immediately.
  Both settle at the same value when the target stops changing.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>
# include <cmath>

void Main()
{
	Window::Resize(1120, 736);
	Scene::Configure(SceneConfig::Fixed({ 1120, 736 }));
	const ColorF ink{ U"#0A1020" }, panel{ U"#151E34" }, muted{ U"#A6B6D2" };
	const ColorF mint{ U"#50E2CD" }, gold{ U"#FFC567" }, rose{ U"#FF7694" }, blue{ U"#7EACFF" };
	Scene::SetBackground(ink);
	const Font label{ 24, Typeface::Medium }, title{ 36, Typeface::Bold };
	const Font hpFont{ 21, Typeface::Oxanium_ExtraBold };
	const Texture icons[] = { Texture{ Shape2D::Star(46), 100 }, Texture{ Shape2D::Heart(42), 100 },
		Texture{ Shape2D::Hexagon(42), 100, Arg::thickness = 10.0 } };
	const ColorF colors[] = { gold, rose, mint };
	Transition door{ 800ms, 400ms }, hover[3];
	SmoothVec2 follower{ 290, 526 };
	Trail trail{ 240ms };
	SmoothDouble coast{ 100.0 }, brake{ 100.0 };
	bool automatic = true, paused = false;
	double time = 0.0, hp = 100.0;

	while (System::Update())
	{
		if (KeySpace.down()) { paused = !paused; }
		if (KeyA.down() && !paused) { automatic = !automatic; }
		const Duration dt{ paused ? 0.0 : Scene::DeltaTime() };
		time += dt.count();
		const double t = std::fmod(time, 3.0);
		const Vec2 mouse = Cursor::PosF();
		const auto card = [&](int32 x, int32 y, StringView name, StringView kind, ColorF color)
		{
			RoundRect{ x, y, 518, 272, 22 }.draw(panel);
			title(name).draw(23, Anchor::MiddleLeft, x + 28, y + 34);
			label(kind).draw(16, Anchor::MiddleRight, x + 490, y + 34, color);
		};
		title(U"Motion lab").draw(34, Anchor::MiddleLeft, 36, 46);
		const ColorF status = paused ? gold : mint;
		Circle{ 945, 46, 5 }.draw(status);
		label(paused ? U"Paused" : (automatic ? U"Auto demo" : U"Manual")).draw(19, Anchor::MiddleLeft, 962, 46, status);

		// The same easing curve runs in both directions.
		card(32, 92, U"Hangar doors", U"Transition", mint);
		const RectF gate{ 64, 158, 454, 144 };
		const bool open = automatic ? ((t < 0.4) || (0.54 <= t && t < 2.1)) : (gate.mouseOver() && MouseL.pressed());
		door.update(open, dt);
		gate.draw(Arg::top = ColorF{ U"#392764" }, Arg::bottom = rose);
		for (int32 i : step(65)) { Circle{ 70 + i * 107 % 440, 162 + i * i * 13 % 95, 1 }.draw(); }
		Circle{ 291, 231, 51 }.draw(Arg::top = ColorF{ U"#FFF0AB" }, Arg::bottom = gold);
		for (int32 i : step(8))
		{
			const int32 x = 96 + i * 56;
			Triangle{ Max(64, x - 78), 302, x, 238 + i * 17 % 38, Min(518, x + 78), 302 }.draw(ink);
		}
		const double w = 18 + 209 * (1 - door.easeInOut(Easing::Quad));
		for (bool left : { true, false })
		{
			const double x = left ? 64 : 518 - w;
			RectF{ x, 158, w, 144 }.draw(Pattern::Stripe{ ColorF{ U"#263755" }, ColorF{ U"#22304C" }, 16, 0.5, 45_deg });
			RoundRect{ left ? x + w - 12 : x + 6, 166, 6, 128, 3 }.draw(mint);
		}
		label(U"Hold to open").draw(17, Anchor::MiddleLeft, 64, 332, muted);
		label(U"800 ms in   /   400 ms out").draw(17, Anchor::MiddleRight, 518, 332, muted);

		// Keep the hit areas fixed as each tile rises.
		card(570, 92, U"Hover tiles", U"Transition", gold);
		for (int32 i : step(3))
		{
			const int32 x = 679 + 150 * i;
			const bool hot = automatic ? (i == int32(t * 2) % 3) : Rect{ x - 68, 156, 136, 150 }.mouseOver();
			hover[i].update(hot, dt);
			const double a = hover[i].easeOut(Easing::Cubic);
			const double y = 238 - 16 * a;
			RoundRect{ x - 65, y - 59, 130, 118, 18 }.draw(ink.lerp(colors[i], 0.19 * a))
				.drawFrame(2, colors[i].withAlpha(0.15 + 0.85 * a));
			icons[i].scaled(0.62 + 0.2 * a).rotated(12_deg * a).drawAt(x, y, colors[i]);
		}
		label(U"Move across the tiles").drawAt(17, 829, 332, muted);

		// A moving target keeps the velocity of the previous step.
		card(32, 384, U"Cursor follow", U"SmoothVec2", blue);
		const RectF field{ 64, 450, 454, 144 };
		field.draw(Pattern::Grid{ ColorF{ U"#1E2B45" }, ink, 24, 0.045 });
		if (!paused)
		{
			if (automatic) { follower.setTarget({ 291 + 184 * Math::Sin(3.1 * time), 522 + 50 * Math::Sin(6.2 * time) }); }
			else if (field.contains(mouse)) { follower.setTarget(mouse); }
			trail.update(follower.update(160ms, 1200.0, dt), dt);
		}
		trail.draw(14, blue.withAlpha(0.6)).draw(4, mint);
		Circle{ follower.target(), 11 }.drawFrame(2, blue);
		Circle{ *follower, 10 }.draw(mint);
		Circle{ *follower, 5 }.draw();
		label(U"Move inside the grid").drawAt(17, 291, 624, muted);

		// Reset the lower gauge's velocity only when the target changes.
		card(570, 384, U"Health", U"SmoothDouble", rose);
		if (!paused)
		{
			if (automatic) { hp = t < 0.6 ? 100 : t < 0.8 ? 12 : t < 1.7 ? 82 : 32; }
			else if (MouseL.down() && Rect{ 596, 442, 466, 158 }.mouseOver())
			{
				hp = Clamp((mouse.x - 602) / 4.54, 0.0, 100.0);
			}
			if (hp != coast.target())
			{
				coast.setTarget(hp);
				brake.clearTarget().setTarget(hp);
			}
			coast.update(400ms, dt);
			brake.update(400ms, dt);
		}
		const auto gauge = [&](int32 y, StringView name, double value, ColorF color)
		{
			label(name).draw(17, Anchor::MiddleLeft, 602, y - 30, muted);
			hpFont(int32(Math::Round(value))).draw(Anchor::MiddleRight, 1056, y - 30, color);
			RoundRect{ 602, y - 9, 454, 18, 9 }.draw(ink);
			RoundRect{ 602, y - 9, 4.54 * value, 18, 9 }.draw(color);
			const double x = 602 + 4.54 * hp;
			Line{ x, y - 13, x, y + 13 }.draw(3);
		};
		gauge(486, U"Keep velocity", *coast, rose);
		gauge(564, U"Reset velocity", *brake, mint);
		label(U"Click to set HP").drawAt(17, 829, 624, muted);
		label(U"A    Auto / Manual          Space    Pause / Resume").drawAt(18, 560, 696, muted);
	}
}
```
