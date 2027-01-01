# KeyframeTrack daylight study

Four tracks animate a single landscape. Each dot on the timeline comes from
`keys()`. Moving the playhead samples all four tracks at the same time.

## Run

1. Use the program below as `Main.cpp` in a separate Siv3D application with
   the standard engine assets.
2. Press **Space** to pause or resume. Drag along any timeline row to pause
   and seek. Use **Left** or **Right** to step one frame at 60 fps.
3. Step across frames 30 and 150 in both directions. Revisit frame 90 after
   seeking to the end.

## Expected results

- The stars disappear exactly at frame 30 and reappear at frame 150.
- The sun stops at the center from frames 60 through 120. Its radius briefly
  overshoots the frame 90 value as it grows, then settles and shrinks. It
  keeps the same small radius before the first and after the last radius key.
- The sky changes continuously from violet through blue to dusk. Revisiting
  any frame reproduces the same landscape, including the reflections.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>
# include <cmath>

void Main()
{
	Window::Resize(960, 640);
	Scene::Configure(SceneConfig::Fixed({ 960, 640 }));
	Scene::SetBackground(ColorF{ U"#10172B" });
	const Font label{ 24, Typeface::Medium };
	const ColorF gold{ U"#FFD38C" }, blue{ U"#8FC8FF" }, mint{ U"#7AE6CF" }, lilac{ U"#D5ADFF" };

	const KeyframeTrack<Vec2> sun{
		{ 0s, { 112, 266 } },
		{ 1s, { 480, 144 }, EaseInOutCubic },
		{ 2s, { 480, 144 } },
		{ 3s, { 848, 266 }, EaseInOutCubic },
	};
	const KeyframeTrack<double> radius{
		{ 1s, 42 }, { 1500ms, 72, EaseOutBack }, { 2s, 42, EaseInOutSine },
	};
	const KeyframeTrack<ColorF> sky{
		{ 0s, ColorF{ U"#241B57" } },
		{ 1500ms, ColorF{ U"#228DCB" }, EaseInOutSine },
		{ 3s, ColorF{ U"#421952" }, EaseInOutSine },
	};
	const KeyframeTrack<double> stars{
		{ 0s, 1 }, { 500ms, 0, Easing::Zero }, { 2500ms, 1, Easing::Zero },
	};

	bool playing = true;
	double playhead = 0;
	while (System::Update())
	{
		if (KeySpace.down()) { playing = !playing; }
		if (MouseL.pressed() || KeyLeft.down() || KeyRight.down())
		{
			playing = false;
			if (MouseL.pressed()) { playhead = Math::Round(Clamp((Cursor::PosF().x - 176) / 4, 0.0, 180.0)); }
			else { playhead = Clamp(int32(playhead) + KeyRight.down() - KeyLeft.down(), 0, 180); }
		}
		if (playing) { playhead = std::fmod(playhead + 60 * Scene::DeltaTime(), 180.0); }
		const int32 frame = int32(playhead);
		const Duration t{ frame / 60.0 };
		const Vec2 p = sun(t);
		const double r = radius(t);
		const ColorF tint = sky(t);

		Rect{ 0, 0, 960, 308 }.draw(Arg::top = tint, Arg::bottom = ColorF{ U"#FFAC86" });
		if (stars(t) > 0)
		{
			for (int32 i : step(80))
			{
				Circle{ 6 + (i * 367) % 948, 8 + (i * i * 17) % 163, 0.8 + (i % 4) * 0.4 }.draw();
			}
		}
		Circle{ p, Min(3 * r, 372 - p.y) }.draw(gold.withAlpha(0.7), gold.withAlpha(0));
		Circle{ p, r }.draw(Arg::top = ColorF{ 1, 1, 0.9 }, Arg::bottom = gold);
		for (int32 i : step(9))
		{
			const int32 x = i * 120;
			Triangle{ x - 210, 308, x, 218 + i * 43 % 68, x + 180, 308 }.draw(tint * 0.65);
		}
		for (int32 i : step(7))
		{
			const int32 x = i * 160 + 40;
			Triangle{ x - 205, 308, x, 264 + i * 17 % 36, x + 145, 308 }.draw(tint * 0.35);
		}
		Rect{ 0, 308, 960, 64 }.draw(Arg::top = tint, Arg::bottom = ColorF{ U"#10172B" });
		for (int32 i : step(8))
		{
			const double x = p.x + 8 * Math::Sin(i * 5.0), y = 312 + i * 7;
			const double w = r * (1 - i * 0.12);
			Line{ x - w, y, x + w, y }.draw(3, gold.withAlpha(0.8 - i * 0.1));
		}

		label(U"Daylight").draw(24, Anchor::MiddleLeft, 40, 400);
		label(playing ? U"Playing     " : U"Paused     ", frame, U" / 180").draw(18, Anchor::MiddleRight, 904, 400, mint);
		const auto lane = [&](int32 y, StringView name, const auto& track, ColorF color)
		{
			label(name).draw(18, Anchor::MiddleLeft, 40, y, color);
			Line{ 176, y, 896, y }.draw(3, color.withAlpha(0.3));
			for (const auto& key : track.keys())
			{
				Circle{ 176 + 240 * key.time.count(), y, 6 }.draw(color);
			}
		};
		lane(448, U"Sun path", sun, gold);
		lane(484, U"Radius", radius, mint);
		lane(520, U"Sky", sky, blue);
		lane(556, U"Stars", stars, lilac);
		const int32 x = 176 + 4 * frame;
		Line{ x, 432, x, 572 }.draw(2);
		label(U"Drag to seek       Space   Play / Pause       Left / Right   Step").drawAt(17, 480, 604, blue);
	}
}
```
