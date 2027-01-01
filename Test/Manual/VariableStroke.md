# Variable-width strokes

Compare pressure samples, a taper along a polyline, two Bézier ribbons and a
bend shared by `LineString` and `Trail`. The animation repeats every four seconds.

## Run

1. Use the complete program below as `Main.cpp` with the standard engine assets.
2. Watch the two bends in the lower right. Hold **Shift** to slow the turn
   as it crosses 120 degrees in each direction.
3. Press **Space** to pause. Toggle **G** to hide and restore the guides,
   then press **Space** to resume.

## Expected results

- The upper left stroke swells around successive white dots. Both ends stay sharp.
- The coral stroke has a round start and a pointed tip. Its width at the large
  gold dot is half its starting width, even with several points near the start.
- The quadratic arch and cubic wave vary in width. Both shade from mint along
  the upper edge to violet along the lower edge. The dots follow equal steps in
  the curve parameter.
- The two bends match throughout the turn. Their outer corners open into bevels
  without a jump at 120 degrees. Hiding the guides leaves the strokes in place.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(1280, 720);
	const ColorF ink{ U"#10182C" }, grid{ U"#30405C" }, muted{ U"#A8BBDD" };
	const ColorF mint{ U"#50EACA" }, coral{ U"#FF806B" }, violet{ U"#9365FF" }, gold{ U"#FFDA71" };
	Scene::SetBackground(ink);
	const Font title{ FontMethod::MSDF, 36, Typeface::Oxanium_ExtraBold };
	const Font label{ 17, Typeface::Bold };

	LineString pen(41);
	Array<double> widths(pen.size());
	const LineString route{ { 735, 191 }, { 755, 191 }, { 783, 191 }, { 846, 191 },
		{ 1014, 282 }, { 1216, 163 } };
	const Vec2 halfway = route.computePointAtDistance(route.computeLength() / 2);
	LineString bend{ { 704, 485 }, { 874, 485 }, { 0, 0 } };
	const Vec2 shift{ 290, 0 };
	Trail trail;
	bool guides = true;

	const auto dot = [&](Vec2 p)
	{
		Circle{ p, 3 }.draw().drawFrame(1.5, ink);
	};

	while (System::Update())
	{
		if (KeySpace.down()) { Scene::SetPaused(not Scene::IsPaused()); }
		if (KeyG.down()) { guides = !guides; }
		Scene::SetTimeScale(KeyShift.pressed() ? 0.2 : 1.0);
		const double phase = Scene::Time() * Math::HalfPi;
		const double wave = Math::Sin(phase);
		const double turn = 120 - 12 * Math::Cos(phase);

		title(U"VARIABLE STROKES").drawBase(34, 48, 52);
		label(U"SPACE    Pause        SHIFT    Slow        G    Guides").drawBase(Arg::right = Vec2{ 1232, 49 }, muted);
		Line{ 48, 77, 1232, 77 }.draw(2, grid);
		Line{ 48, 367, 1232, 367 }.draw(1, grid);
		Line{ 640, 106, 640, 681 }.draw(1, grid);

		// Each input point keeps its own pressure sample.
		title(U"01    PEN PRESSURE").drawBase(22, 48, 124, mint);
		for (size_t i = 0; i < pen.size(); ++i)
		{
			const double u = i / 40.0;
			pen[i] = Vec2{ 60 + 520 * u, 240 - 54 * Math::Sin(8 * u + phase) };
			widths[i] = 4 * u * (1 - u) * (48 + 33 * Math::Cos(12 * u - phase));
		}
		pen.drawStroke(widths, mint);
		if (guides)
		{
			for (const Vec2 p : pen) { dot(p); }
		}

		// The cap extends beyond the measured length.
		title(U"02    DISTANCE TAPER").drawBase(22, 688, 124, coral);
		route.drawStroke(66 + 20 * wave, 0, coral, { .startCap = LineCap::Round });
		if (guides)
		{
			for (const Vec2 p : route) { dot(p); }
			Circle{ halfway, 7 }.draw(gold).drawFrame(2, ink);
		}

		// Evaluate both edge colors and the width at the same t.
		title(U"03    BEZIER RIBBONS").drawBase(22, 48, 414);
		const Bezier2 arch{ { 60, 526 }, { 225, 432 + 20 * wave }, { 580, 526 } };
		const Bezier3 curl{ { 60, 615 }, { 160, 493 }, { 450, 740 }, { 580, 615 } };
		const auto sample = [&](double t)
		{
			const double w = 4 * t * (1 - t) * (42 + 25 * Math::Cos(8 * t - phase));
			return StrokeSample{ w, mint, violet };
		};
		arch.drawStroke(32, sample);
		curl.drawStroke(48, sample);
		if (guides)
		{
			for (int32 i : step(9))
			{
				dot(arch.pointAt(i / 8.0));
				dot(curl.pointAt(i / 8.0));
			}
		}

		// Rebuild the same three-point path on both sides of the bevel threshold.
		title(U"04    CORNER JOIN").drawBase(22, 688, 414);
		title(U"{:.1f} DEG"_fmt(turn)).drawBase(22, Arg::right = Vec2{ 1232, 414 }, gold);
		bend[2] = bend[1] + Vec2{ 158, 0 }.rotated(Math::ToRadians(turn));
		bend.drawStroke(44, 44, mint);
		trail.clear();
		for (const Vec2 p : bend) { trail.add(p + shift); }
		trail.draw(44, coral, { .scale = nullptr, .alpha = nullptr });
		if (guides)
		{
			for (const Vec2 p : bend)
			{
				dot(p);
				dot(p + shift);
			}
		}
		label(U"LineString").drawBaseAt(805, 682, muted);
		label(U"Trail").drawBaseAt(1095, 682, muted);
	}
}
```
