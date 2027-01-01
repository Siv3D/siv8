# Fading and deforming a group of drawings

Compare a fade on each drawing with a fade on a finished image. The two
columns share the same artwork and animation. The right column reuses a
static badge and records the moving octopus once per frame for both rows.
Switch to the flags to compare a layer drawn directly with the same image
on a waving mesh. Both flags use a single recording.

## Steps

1. Run the program at its initial 50% opacity. Look at the lens where the
   two circles overlap, then at the eyes and arms on each background.
2. Press 1, 2 or 3 for 0%, 50% or 100%. Hold Space to sweep through a fade.
3. Press C to tint, magnify and clip the upper row. Check the lower row
   while the octopus moves. Press C again to restore the view.
4. Press F for the flags. At 100%, hold R to flatten the right flag, then
   release it and watch the lettering and stripes. Try 50% and a fade.
   Press F again to return to the octopus.

For repeatable captures, save the following as `input.json` and run
`python app-dev/run.py Test/Manual/Layer2D.md --fixed-fps 60 --input input.json --capture 0,30,60,90,120,150,180,210`
from the repository root. Use `python3` on macOS.

```json
[
  { "frame": 60, "keys": ["1"] },
  { "frame": 90, "keys": ["3"] },
  { "frame": 120, "keys": ["2", "C"] },
  { "frame": 150, "keys": ["F", "3", "R"] },
  { "frame": 151, "keys": [] },
  { "frame": 210, "keys": ["2"] }
]
```

## Expected results

- At 50%, the overlap on the left reaches 75% opacity. On the right the
  two circles form a single flat color at 50%. The arms stay hidden where
  the head covers them, and the letters stay clear against the faded badge. Its
  translucent rim and the bubbles should have clean edges on both backgrounds.
- At 0%, only the backgrounds and interface remain. At 100%, the two
  columns should look alike. Moving arms leave no trails.
- With C enabled, the upper row turns cooler, grows by 10% and ends at a
  straight cut through the badge and arms. The lower row shows the same
  pose in full, at its original size and color.
- With R held, both flags should match, including the two eyelets and
  the transparent notch. In motion the eyelets stay on the ties. The
  lettering and stripes bend with the fabric. Fading keeps the edges clean.

## Complete code

```cpp
# include <Siv3D.hpp>

namespace
{
	void PaintFlag(const Font& logo, const Font& hint)
	{
		// Leave two transparent pixels around the cloth for linear filtering.
		Polygon cloth{ { Vec2{ 2, 2 }, Vec2{ 510, 2 }, Vec2{ 414, 132 }, Vec2{ 510, 262 }, Vec2{ 2, 262 } } };
		const Circle holes[]{ { 16, 22, 6 }, { 16, 242, 6 } };
		for (const auto& hole : holes)
		{
			if (not cloth.addHole(hole)) { throw Error{ U"Cannot cut the eyelet" }; }
		}
		const ColorF cream{ U"#FFF4D8" }, sun{ U"#FFD26A" };
		const GradientRamp sunset{
			{ 0.0, ColorF{ U"#FF9555" } }, { 0.45, ColorF{ U"#F44A54" } }, { 1.0, ColorF{ U"#A21959" } }
		};
		cloth.draw(sunset.linear({ 30, 25 }, { 475, 221 }));
		cloth.draw(Pattern::Stripe{ cream.withAlpha(0.09), ColorF{ 0, 0 }, 38, 1, 26_deg });
		Rect{ 31, 2, 4, 260 }.draw(cream);
		Line{ 43, 2, 43, 262 }.draw(LineStyle::Dashed, 1.5, cream);
		for (const auto& hole : holes) { Circle{ hole.center, 8 }.drawFrame(2.5, sun); }

		hint(U"MARINA     /     03").draw(247, 35, cream);
		logo(U"Tide").draw(63, 243, 54, cream);
		logo(U"Club").draw(63, 243, 114, cream);
		Line{ 247, 199, 386, 199 }.draw(1.5, cream);
		hint(U"SAILING TEAM").draw(247, 210, cream);

		Circle{ 144, 132, 80 }.drawFrame(1.5, cream);
		Circle{ 144, 132, 74 }.draw(ColorF{ U"#10243B" });
		Circle{ 144, 108, 31 }.draw(sun);
		for (const double y : { 136.0, 151.0, 166.0 })
		{
			for (int32 i = 0; i < 4; ++i)
			{
				const double x = 92 + 26 * i;
				const double h = (i % 2 ? 9 : -9);
				Bezier2{ { x, y }, { x + 13, y + h }, { x + 26, y } }.draw(LineCap::Round, 5, cream);
			}
		}
	}

	void WaveFlag(Mesh2D& mesh, Size size, double time, bool flat)
	{
		// Recover each rest position from its UV. Keep the first 48 pixels fixed.
		for (auto& vertex : mesh.vertices)
		{
			const Vec2 rest = Vec2{ vertex.tex } * SizeF{ size };
			const double u = Max(0.0, (rest.x - 48) / (size.x - 48));
			const double phase = 10.5 * u - 4.3 * time + 1.5 * (vertex.tex.y - 0.5);
			const Vec2 offset{ 12 * std::cos(phase) - 18, 42 * std::sin(phase) };
			vertex.pos = rest + offset * (flat ? 0.0 : u);
		}
	}
}

void Main()
{
	Window::Resize(1120, 668);
	Scene::Configure(SceneConfig::Fixed({ 1120, 668 }));
	Scene::SetMSAASampleCount(MSAASampleCount::X4MSAA);
	const ColorF ink{ U"#171837" }, coral{ U"#FF624E" }, mint{ U"#56E4CC" };
	Scene::SetBackground(ink);
	const Font label{ 22, Typeface::Bold }, hint{ 16, Typeface::Medium };
	const Font logo{ FontMethod::MSDF, 44, Typeface::ChangaOne_Italic };

	// Each drawing uses local coordinates in a 280 x 276 tile.
	const auto paintBadge = [&]
	{
		Circle{ 108, 102, 59 }.draw(coral);
		Circle{ 172, 102, 59 }.draw(coral);
		RoundRect{ 52, 176, 176, 58, 29 }.draw(ink).drawFrame(0, 6, mint.withAlpha(0.55));
		logo(U"INKY!").drawBaseAt(140, 205 + logo.capHeight(44) / 2, mint);
	};

	Layer2D badge{ Size{ 280, 276 } }, octopus{ Size{ 280, 276 } };
	badge.render(paintBadge);
	Layer2D flag{ Size{ 512, 264 } };
	flag.render([&] { PaintFlag(logo, hint); });
	const Texture fabric = flag.getTexture();
	auto mesh = Mesh2D::Grid(flag.size(), Size{ 64, 10 });
	bool showFlags = false;
	double opacity = 0.5;
	bool effects = false;

	while (System::Update())
	{
		if (Key1.down()) { opacity = 0.0; }
		if (Key2.down()) { opacity = 0.5; }
		if (Key3.down()) { opacity = 1.0; }
		if (KeySpace.pressed()) { opacity = Periodic::Triangle0_1(4s); }
		if (KeyF.down()) { showFlags = !showFlags; }
		label(U"{:.0f}%"_fmt(100 * opacity)).drawAt(560, 32, mint);

		if (showFlags)
		{
			label(U"Layer2D     /     original").drawAt(280, 32);
			label(U"Mesh2D     /     wind").drawAt(840, 32);
			hint(U"1   0%       2   50%       3   100%            Hold Space   Fade            Hold R   Flatten            F   Octopus").drawAt(560, 642);
			Rect{ 0, 64, 1120, 552 }.draw(Arg::top = ColorF{ U"#123451" }, Arg::bottom = ColorF{ U"#409EAE" });
			for (const double x : { 24.0, 584.0 })
			{
				Line{ x, 158, x, 616 }.draw(5, ColorF{ U"#A6CBD4" });
				Circle{ x, 158, 8 }.draw(ColorF{ U"#FFD26A" });
				for (const double y : { 230.0, 450.0 }) { Line{ x, y, x + 28, y }.draw(3); }
			}

			WaveFlag(mesh, flag.size(), Scene::Time(), KeyR.pressed());
			const ScopedColorMul2D fade{ 1.0, opacity };
			flag.draw(Vec2{ 36, 208 });
			mesh.draw({ 596, 208 }, fabric);
			continue;
		}

		if (KeyC.down()) { effects = !effects; }
		const double wave = Periodic::Sine1_1(2s);
		const auto paintOctopus = [&]
		{
			const double y = 116 + 7 * wave;
			for (const int32 side : { -1, 1 })
			{
				Line{ 140, y + 44, 140 + side * 105, y + 41 + side * 29 * wave }.drawRounded(30, coral);
				for (int32 i = 0; i < 3; ++i)
				{
					const double dx = side * (18 + 36 * i);
					Line{ 140 + dx * 0.5, y + 41, 140 + dx, y + 107 - 6 * i + side * 7 * wave }.drawRounded(32, coral);
				}
			}
			Circle{ 140, y, 79 }.draw(coral);
			for (const int32 side : { -1, 1 })
			{
				const double x = 140 + 27 * side;
				Circle{ x, y, 30 }.draw();
				Circle{ x + 8 * wave, y, 16 }.draw(ink);
				Circle{ x + 8 * wave - 5, y - 6, 5 }.draw();
				Ellipse{ 140 + 50 * side, y + 28, 11, 6 }.draw(ColorF{ U"#FC3367" });
			}
			Circle{ 140, y + 32, 13 }.drawArc(LineCap::Round, 110_deg, 140_deg, 3, 2, ink);
			Circle{ 238, 61 - 10 * wave, 14 }.drawFrame(4, mint.withAlpha(0.7));
			Circle{ 211, 34 - 6 * wave, 6 }.drawFrame(3, mint.withAlpha(0.5));
		};

		Rect{ 0, 64, 1120, 276 }.draw(ColorF{ U"#343865" });
		Rect{ 0, 340, 1120, 276 }.draw(ColorF{ U"#FFF1D9" });
		for (const int32 top : { 64, 340 })
		{
			const bool filtered = (effects && top == 64);
			const Mat3x2 pose = Mat3x2::Scale(filtered ? 1.1 : 1.0, { 280, 138 });
			const int32 height = filtered ? 210 : 276;
			const ColorF diffuse = filtered ? ColorF{ 0.58, 0.88, 1.0, opacity } : ColorF{ 1.0, opacity };
			const ScopedColorAdd2D blue{ 0, 0, filtered ? 0.18 : 0.0 };
			{
				const ScopedScissorRect2D clip{ 0, top, 560, height };
				const Transformer2D left{ pose.translated(0, top) };
				const ScopedColorMul2D tint{ diffuse };
				paintBadge();
				const Transformer2D move{ Mat3x2::Translate(280, 0) };
				paintOctopus();
			}

			const ScopedScissorRect2D clip{ 560, top, 560, height };
			const Transformer2D right{ pose.translated(560, top) };
			// Record under the upper row's scopes. Only draw() should see them.
			if (top == 64) { octopus.render(paintOctopus); }
			badge.draw(diffuse);
			octopus.draw({ 280, 0 }, diffuse);
		}

		Rect{ 559, 64, 2, 552 }.draw(ink);
		label(U"Per shape     /     ScopedColorMul2D").drawAt(280, 32);
		label(U"Whole image     /     Layer2D").drawAt(840, 32);
		hint(U"1   0%       2   50%       3   100%            Hold Space   Fade            C   Tint, zoom and clip the top row            F   Flags").drawAt(560, 642);
	}
}
```
