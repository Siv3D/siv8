# Trail effect gallery

Four animated effects share one glow pass. Flame and Lightning use explicit
points in a `Trail`. Magic Circle and Loading each rotate a single
`TrailMotion` path into several copies. For interactive strokes, texture
alignment and low sampling rates, use [Infinity Rally](Trail.md).

## Run

1. Use the complete program below as `Main.cpp` in a separate Siv3D application.
   The standard engine assets are sufficient.
2. Watch one five-second loading cycle. Hold **Shift** for one-fifth speed
   and follow a lightning fork from its origin to its tip.
3. Press **Space** to pause. Toggle **G** twice to compare the same frame
   with and without bloom. Press **Space** again to resume.

## Expected results

- Flame has a bright base and thin, curling red tips. One edge of each ribbon
  fades across its width.
- A new bolt connects the two electrodes nine times per second. Six forks
  start along it and taper independently. Older flashes fade in place.
  No line joins the end of one fork to the start of the next.
- Six white stars trace identical petals around the central star. Each
  petal has a tail from the first frame.
- Two rounded tips stay opposite each other as the loading ring changes
  speed, color and thickness. The outer arc reaches a full circle before
  the percentage resets.
- Pausing freezes all four panels, including the fading bolts and progress
  counter. Toggling bloom changes the halo while the paths stay in place.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(1280, 720);
	Scene::Configure(SceneConfig::Fixed({ 1600, 900 }));
	Scene::SetBackground(ColorF{ U"#06091A" });
	Window::SetTitle(U"Siv3D  /  Trail      Space   Pause      Shift   Slow motion      G   Glow");
	const Font label{ 23, Typeface::Heavy }, number{ 18, Typeface::Medium }, percent{ 45, Typeface::Bold };
	const ColorF orange{ U"#FF7544" }, blue{ U"#328CFF" }, violet{ U"#BF64FF" }, mint{ U"#38FFCB" };
	const ColorF colors[]{ orange, blue, violet, mint };
	const MSRenderTexture light{ Scene::Size() };
	const RenderTexture glow{ Scene::Size() };
	RenderTextureOps::Workspace work;

	Trail flame;
	Trail bolt{ 240ms };
	int flash = -1;

	const auto star = Shape2D::NStar(4, 13, 4);
	const auto seal = Shape2D::NStar(6, 133, 76), core = Shape2D::NStar(8, 29, 8);
	TrailMotion petal{ 580ms, 240_Hz };
	petal.setPositionFunction([](double s)
	{
		return Vec2{ 0, -87 }.rotated(2 * s) + Vec2{ 0, -46 }.rotated(-10 * s);
	}).update(1s);

	TrailMotion spin{ 760ms, 180_Hz };
	spin.setSampleFunction([](double s)
	{
		const double a = Math::TwoPi * 0.6 * s;
		const Vec2 pos = Vec2{ 0, -117 }.rotated(a + 0.44 * Math::Sin(a));
		return Trail::Point{ pos, HSV{ 174 + 30 * Math::Sin(0.4 * Math::TwoPi * s), 0.9, 1 }, 22 + 6 * Math::Cos(a) };
	}).update(800ms);

	const auto drawTicks = [](double radius, double angle, const ColorF& color)
	{
		for (int j : step(60))
		{
			Circle{ 0, 0, radius }.drawArc(j * 6_deg + angle, 0.8_deg, j % 5 ? 5 : 11, 0, color);
		}
	};

	double t = 0;
	bool paused = false, bloom = true;
	while (System::Update())
	{
		if (KeySpace.down()) { paused = !paused; }
		if (KeyG.down()) { bloom = !bloom; }
		const double dt = paused ? 0.0 : Scene::DeltaTime() * (KeyShift.pressed() ? 0.2 : 1.0);
		t += dt;
		const double progress = Min(Periodic::Sawtooth0_1(5, t) / 0.94, 1.0);

		Scene::Rect().draw(Pattern::PolkaDot{ ColorF{ 0.5, 0.67, 1, 0.15 }, ColorF{ 0, 0 }, 32, 0.045 });

		{
			const ScopedRenderTarget2D target{ light };
			const ScopedRenderStates2D add{ BlendState::Additive };
			light.clear(ColorF{ 0, 0 });

			// 01  Flame
			Ellipse{ 400, 362, 200, 26 }.draw(orange, ColorF{ 0, 0 });
			Ellipse{ 400, 356, 121, 19 }.draw(ColorF{ 1, 0.81, 0.16 }, ColorF{ 0, 0 });
			for (int i = -8; i <= 8; ++i)
			{
				const double height = 300 - 22 * Abs(i) + 34 * Math::Sin(6 * t + 3.7 * i);
				flame.clear();
				for (int j : step(41))
				{
					const double u = j / 40.0, v = 1 - u;
					const double wave = 22 * Math::Sin(9 * u - 7 * t + i) + 10 * Math::Cos(16 * u - 11 * t + i * 3);
					const double x = 14 * i * (0.75 + 0.43 * Math::Sin(4 * u)) + wave * (0.3 + u);
					const double width = 66 * v * (0.8 + 0.2 * Math::Sin(j * 0.4 + i + t * 5));
					const ColorF color{ 1, v * v * 0.49, 0.045, Min(0.66, 5 * u) };
					flame.add({ 400 + x, 373 - 0.35 * i * i - u * height }, color, width);
				}
				flame.draw(1, Palette::White, { .edgeAlpha = { 0.0, 1.0 } }).draw(0.12, orange.withAlpha(0.5));
			}
			for (int i : step(72))
			{
				const double u = Periodic::Sawtooth0_1(1.2 + i * 0.02, t + i * 0.73);
				Circle{ 400 + 164 * Math::Sin(i * 7.7) + 21 * Math::Cos(i + u * 6), 366 - 318 * u, (1 - u) * 2.8 }.draw(orange);
			}

			// 02  Lightning
			bolt.update(dt);
			if (const int tick = static_cast<int>(t * 9); flash != tick)
			{
				flash = tick;
				DefaultRNG rng{ static_cast<uint64>(tick) };
				const size_t base = bolt.size();
				for (int k : step(7))
				{
					bolt.startNewSegment();
					// The first segment joins the electrodes. Each fork starts on that segment.
					const Vec2 start = k ? bolt[base + k * 6].pos : Vec2{ 910, 230 };
					const Vec2 span = k ? Vec2{ Random(-105, 105, rng), k % 2 ? 114 : -114 } : Vec2{ 580, 0 };
					const int n = k ? 12 : 42;
					for (int i : step(n + 1))
					{
						const double u = static_cast<double>(i) / n;
						const double jitter = Random(-22.0, 22.0, rng);
						const Vec2 offset = k ? Vec2{ jitter, 0 } : Vec2{ 0, 54 * Math::Sin(9 * u + tick) + 1.5 * jitter };
						bolt.add(start + span * u + offset * Math::Sin(u * Math::Pi), Palette::White, k ? 0.63 * (1 - u) : 1);
					}
				}
			}
			bolt.draw(24, blue.withAlpha(0.22)).draw(8, blue).draw(3.4);
			for (int x : { 910, 1490 })
			{
				Circle{ x, 230, 115 }.draw(blue.withAlpha(0.48), ColorF{ 0, 0 });
				Circle{ x, 230, 37 }.drawFrame(2, blue).drawArc(t * 5, 115_deg, 3, 2);
				Circle{ x, 230, 22 }.draw(Palette::White, blue).drawFrame(2);
			}

			// 03  Magic circle
			{
				const Transformer2D center{ Mat3x2::Translate(400, 675) };
				petal.update(dt);
				Circle{ 0, 0, 169 }.draw(violet.withAlpha(0.22), violet.withAlpha(0.06)).drawFrame(2, violet);
				drawTicks(165, -0.48 * t, violet);
				Circle{ 0, 0, 138 }.drawFrame(1.5, violet);
				for (int i : step(6))
				{
					const Transformer2D turn{ Mat3x2::Rotate(i * 60_deg - 0.48 * t) };
					petal.draw(21, violet.withAlpha(0.55), { .edgeAlpha = { 1, 0 } })
						.draw(5, violet, { .scale = EaseOutCubic, .alpha = EaseOutQuad, .endColor = Palette::White });
					star.draw(petal.getTrail().back().pos);
					star.draw({ 0, -153 }, ColorF{ 1, 0.85, 0.4 });
					Circle{ 0, 0, 149 }.drawArc(6_deg, 48_deg, 1, 0, violet);
				}
				const Transformer2D rotate{ Mat3x2::Rotate(t * 0.24) };
				seal.drawFrame(1.5, ColorF{ 1, 0.54, 0.32 });
				core.draw();
			}

			// 04  Loading
			{
				const Transformer2D center{ Mat3x2::Translate(1200, 675) };
				spin.update(dt);
				Circle{ 0, 0, 93 }.draw(mint.withAlpha(0.02), mint.withAlpha(0.1)).drawFrame(1, mint.withAlpha(0.38));
				drawTicks(159, 0, mint.withAlpha(0.53));
				Circle{ 0, 0, 117 }.drawFrame(3, mint.withAlpha(0.22));
				for (int i : step(2))
				{
					const Transformer2D turn{ Mat3x2::Rotate(i * 180_deg) };
					spin.draw(1, Palette::White, { .scale = EaseOutCubic, .endCap = LineCap::Round })
						.draw(0.26, Palette::White, { .endCap = LineCap::Round });
					Circle{ spin.getTrail().back().pos, 7 }.draw();
				}
				Circle{ 0, 0, 142 }.drawFrame(2, mint.withAlpha(0.12)).drawArc(0, progress * Math::TwoPi, 2, 1, mint);
			}
		}

		// Resolve once and share the blur across all four panels.
		Graphics2D::Flush();
		light.resolve();
		{
			const ScopedRenderStates2D add{ BlendState::Additive };
			for (int i : step(4))
			{
				Ellipse{ 400 + (i % 2) * 800, 225 + (i / 2) * 450, 395, 225 }
					.draw(colors[i].withAlpha(0.16), ColorF{ 0, 0 });
			}
			light.draw();
			if (bloom)
			{
				RenderTextureOps::DualKawaseBlur(light, glow, 11, work);
				glow.draw(ColorF{ 1, 0.87 });
			}
		}

		const ColorF grid{ U"#25314A" };
		Line{ 800, 26, 800, 874 }.draw(1, grid);
		Line{ 32, 450, 1568, 450 }.draw(1, grid);
		const StringView names[]{ U"FLAME", U"LIGHTNING", U"MAGIC CIRCLE", U"LOADING" };
		for (int i : step(4))
		{
			const Vec2 p{ 40 + (i % 2) * 800, 28 + (i / 2) * 450 };
			number(U"0", i + 1).draw(p + Vec2{ 0, 4 }, colors[i]);
			label(names[i]).draw(p + Vec2{ 42, 0 }, ColorF{ U"#E1EAFB" });
		}
		percent(static_cast<int>(progress * 100), U"%").drawAt(1200, 675);
	}
}
```
