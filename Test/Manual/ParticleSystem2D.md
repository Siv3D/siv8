# ParticleSystem2D

## Particle studies

Compare timed bursts, continuous emission and hand-placed particles. Each
study uses its own particle systems. The background, shapes and textures
are generated in code. The separate [Twin Pulsars](#twin-pulsars) program
below isolates layer visibility, restyling and replay at an exact tick.

### Run

1. Copy the first complete program into a Siv3D application's `Main.cpp`.
   Watch a full tour at 1280 × 720. The study changes every six seconds.
2. Select a study with **1** through **7** to stay on it. **Tab** toggles
   the tour. The window title shows the active study and playback mode.
3. Press **Space** to pause, **R** to restart the current study and
   **Right** to advance one tick (1/120 s) while paused.
4. In Petals, change the rotation range from `{ 0, 360_deg }` to
   `{ 90_deg, 450_deg }`. Replay at the same tick and compare the sway.
5. In Sigil, watch the eight bursts just after a restart. Compare the
   random arm assigned by `setEmitter()` with the fixed source number
   assigned to every spark in one `emit()` call.

### Expected results

| Group | Key | Study | What to look for |
| --- | --- | --- | --- |
| Flash | 1 | Hanabi | Sparks leave fine trails. Ripples catch the color of each burst below the skyline. |
| Flash | 2 | Prism | Rays shrink and fade while triangular shards tumble through expanding rings. |
| Atmosphere | 3 | Ember | One bright flame stays rooted between the logs. Two smoke loops begin at different phases. Only sparks and smoke drift away. |
| Atmosphere | 4 | Petals | Petals drift and turn at different rates. Changing the rotation range above turns the petals without moving their centers. |
| Arcana | 5 | Sigil | Dots spiral inward along eight arms. A highlight travels clockwise through the outward bursts, one source every 100 ms. |
| Arcana | 6 | Current | Rows of dots form a continuous undulating sheet with glints that travel with the dots. |
| Fantasy | 7 | Sweet Comet | Stars, hearts and bubbles drift across the rainbow. Each keeps its own artwork. The glints rotate and shrink once over their individual lifetimes. |

While paused the entire image stays still, including the backdrop and glow.
Restarting recreates the opening composition without particles from the
previous study.

### Complete Main.cpp

```cpp
# include <Siv3D.hpp>
# include <variant>

void Sky(ColorF top, ColorF bottom)
{
	Scene::Rect().draw(Arg::top = top, Arg::bottom = bottom);
}

Texture MakeSoftDot()
{
	Image image{ 96, Arg::generator0_1 = [](Vec2 uv)
	{
		const double v = Max(0.0, 1 - (uv * 2 - Vec2{ 1, 1 }).lengthSq());
		return ColorF{ 1.0, v * v * v }.toColor();
	} };
	image.premultiplyAlpha();
	return Texture{ image };
}

struct Hanabi
{
	ParticleSystem2D stars, dust{ 8192 }, blooms;
	GlowLayer2D light{ { 1280, 720 } };
	Texture dot = MakeSoftDot();
	const ColorF gold{ U"#FFAE44" }, coral{ U"#FF365D" }, blue{ U"#3CC6FF" };
	const Vec2 centers[5]{ { 630, 210 }, { 290, 262 }, { 956, 220 }, { 480, 252 }, { 825, 192 } };

	Hanabi()
	{
		for (int i = 0; i <= 50; ++i) { update(i - 50); }
	}

	void update(int tick)
	{
		stars.update(1.0 / 120);
		dust.update(1.0 / 120);
		blooms.update(1.0 / 120);
		tick += 50;
		if (tick % 71 == 0)
		{
			const int n = tick / 71;
			const Vec2 c = centers[n % 5];
			const ColorF hue = (n % 3 == 0) ? gold : (n % 3 == 1) ? coral : blue;
			blooms.add({ .pos = c, .lifeTime = 1600ms, .color = hue });
			for (uint32 j = 0; j < 218; ++j)
			{
				const double z = j / 218.0;
				const Vec2 v = Vec2{ 0, -390 }.rotated(2.39996 * j + n) * Math::Sqrt(1 - z * z);
				const ColorF color = (j % 5 == 0) ? ColorF{ 1, 0.9, 0.68 } : (j > 197 ? gold : hue);
				stars.add({ .pos = c, .velocity = v, .acceleration = Vec2{ 0, 73 } - v * 0.77,
					.lifeTime = Duration{ 1.23 + 0.043 * (j % 11) }, .size = 3.0, .color = color, .tag = j });
			}
		}
		for (const auto& p : stars.particles())
		{
			if ((tick + p.tag) % 4 == 0)
			{
				dust.add({ .pos = p.pos, .velocity = p.velocity * 0.12, .acceleration = { 0, 98 },
					.lifeTime = 460ms, .size = 4.5, .color = p.color.withAlpha(1 - p.progress() * p.progress()) });
			}
		}
	}

	void draw(double t)
	{
		Sky(ColorF{ U"#02051A" }, ColorF{ U"#26356A" });
		for (int i : step(160))
		{
			Circle{ (i * 919) % 1280, (i * 719) % 520, 0.9 }.draw(ColorF{ 1, 0.36 + 0.28 * Math::Sin(t + i) });
		}
		for (int i : step(13))
		{
			Triangle{ i * 130 - 300, 574, i * 130, 485 + (i * 33 % 70), i * 130 + 300, 574 }.draw(ColorF{ U"#0C1332" });
		}
		for (int i : step(90))
		{
			const int x = (i * 467) % 1280, h = 4 + (i * i * 7 % 31);
			Rect{ x, 574 - h, 18, h }.draw(ColorF{ U"#070B22" });
			for (int j = 5; j < h; j += 5) { Rect{ x + (j * i % 13), 574 - j, 3, 2 }.draw(gold.withAlpha(0.65)); }
		}
		Rect{ 0, 574, 1280, 146 }.draw(Arg::top = ColorF{ U"#171D47" }, Arg::bottom = ColorF{ U"#04071D" });
		light.render([&]
		{
			const ScopedRenderStates2D add{ BlendState::Additive };
			for (int i : step(175))
			{
				Circle{ (i * 467) % 1280, 572 - (i * 23 % 9), 0.65 + (i % 5) * 0.2 }.draw((i % 3 ? gold : blue).withAlpha(0.65));
			}
			for (const auto& b : blooms.particles())
			{
				const double u = b.progress();
				Circle{ b.pos, 280 }.draw(b.color.withAlpha(0.32 * (1 - u)), ColorF{ 0, 0 });
				Circle{ b.pos, 84 }.draw(ColorF{ 1, Math::Saturate(1 - 3 * u) }, ColorF{ 0, 0 });
				for (int k : step(220))
				{
					const double y = (k * 53 % 148);
					const double x = b.pos.x + (45 + y) * Math::Sin(37 * k + t * 2) * Math::Sin(k * 2.7);
					Ellipse{ x, 578 + y, 3 + (k % 16), 0.8 }.draw(b.color.withAlpha(0.65 * (1 - u) * (1 - y / 175)));
				}
			}
			dust.draw(dot, { .scale = { 1.44, 0.35 }, .scaleY = { 2.15, 1 }, .alpha = { 0.73, 0 }, .alignToVelocity = true });
			stars.draw(dot, { .scale = { 4.1, 1.8 }, .alpha = { 1, 0, EaseInQuad } });
			for (const auto& p : stars.particles())
			{
				const double a = (1 - p.progress()) * (0.74 + 0.26 * Math::Sin(p.tag + t * 24));
				const Vec2 d = p.velocity * 0.029;
				Line{ p.pos - d, p.pos }.draw(1.6, p.color.withAlpha(0), ColorF{ 1, a });
				if (p.tag % 9 == 0) { Ellipse{ p.pos, 10 * a, 0.9 }.draw(ColorF{ 1, a }); }
			}
		}).draw(9, 0.96);
	}
};

struct Prism
{
	ParticleSystem2D shards, rays, flecks;
	GlowLayer2D light{ { 1280, 720 }, GlowQuality::High };
	Vec2 c{ 640, 360 };
	const ColorF hues[4]{ ColorF{ U"#39F2FF" }, ColorF{ U"#FF178D" }, ColorF{ U"#904CFF" }, ColorF{ U"#FFB65C" } };
	int cycle = 0;
	double phase = 0;

	Prism()
	{
		flecks.restart(171);
		rays.restart(33);
		for (int i = -20; i <= 0; ++i) { update(i); }
	}

	void update(int tick)
	{
		tick += 20;
		cycle = tick / 156;
		phase = (tick % 156) / 156.0;
		shards.update(1.0 / 120);
		rays.update(1.0 / 120);
		flecks.update(1.0 / 120);
		if (tick % 156) { return; }
		c = { 640 + 175 * Math::Sin(cycle * 2.4), 360 + 75 * Math::Sin(cycle * 4.3) };
		for (uint32 i = 0; i < 96; ++i)
		{
			const Vec2 v = Vec2{ 0, 380 + (i * 173 % 710) }.rotated(i * 2.39996 + cycle);
			shards.add({ .pos = c, .velocity = v, .acceleration = -v * 0.87, .lifeTime = 1220ms,
				.size = 10.0 + (i * 31 % 54), .color = hues[(i * 13 + cycle) % 4],
				.rotation = i * 2.4, .angularVelocity = i % 2 ? 4.1 : -5.3, .tag = i });
		}
		for (const auto& hue : hues)
		{
			rays.emit(37, c, { .speed = { 500, 2200 }, .lifeTime = { 320ms, 880ms }, .size = { 1, 3 }, .color = hue });
			flecks.emit(100, c, { .speed = { 95, 960 }, .lifeTime = { 650ms, 1260ms }, .size = { 1, 6 },
				.color = hue, .rotation = 45_deg, .angularVelocity = 3 });
		}
	}

	void draw(double t)
	{
		const double a = 1 - phase;
		const ColorF hue = hues[cycle % 4];
		Sky(ColorF{ U"#1A0937" }, ColorF{ U"#070827" });
		Scene::Rect().draw(Pattern::Burst{ .primary = hue.withAlpha(0.075 * a), .rayCount = 46,
			.rayRatio = 0.42, .center = c, .angle = t * 0.17 });
		light.render([&]
		{
			{
				const ScopedRenderStates2D add{ BlendState::Additive };
				Circle{ c, 410 }.draw(hue.withAlpha(0.36 * a), ColorF{ 0, 0 });
				for (int i : step(3))
				{
					const double u = Math::Saturate(phase * 1.82 - i * 0.117);
					if (u > 0 && u < 1) { Circle{ c, 60 + 535 * EaseOutQuad(u) }.drawFrame(9 - 8 * u, hues[(cycle + i) % 4].withAlpha(1 - u)); }
				}
				rays.draw({ .scaleY = { 72, 1 }, .alpha = { 1, 0, EaseOutQuad }, .alignToVelocity = true });
				flecks.draw({ .scale = { 1.25, 0.1 }, .alpha = { 1, 0, EaseInQuad } });
			}
			for (const auto& p : shards.particles())
			{
				const double u = p.progress(), k = 1 - u * u;
				const Vec2 v = Vec2{ 0, -p.size * k }.rotated(p.rotation);
				const Vec2 w = v.rotated90() * (0.34 + 0.22 * Math::Sin(p.tag + t * 7));
				const Vec2 tip = p.pos + v, foot = p.pos - v * 0.47;
				const ColorF edge = p.color.withAlpha(k), white{ 1, k };
				Triangle{ tip, foot + w, foot }.draw(white, edge, edge * 0.32);
				Triangle{ tip, foot, foot - w }.draw(edge, white, edge * 0.18);
			}
			const double r = 44 + 70 * (1 - a * a) + 30 * a * a * a;
			for (int i : step(3))
			{
				Triangle{ c, r * (1.45 + i * 0.22), t * (i == 1 ? -1.7 : 1.4) + i * 1.06 }.drawFrame(2.8, hues[(cycle + i) % 4]);
			}
			Triangle{ c, r, t * 2.1 }.draw(Palette::White, hue, hues[(cycle + 1) % 4]).drawFrame(2.5);
			Ellipse{ c, 460 * a * a, 11 * a }.draw(ColorF{ 1, a * a }, ColorF{ 0, 0 });
		}).draw(11, 0.76);
	}
};

struct Ember
{
	const Texture soft = MakeSoftDot();
	static constexpr SpriteSheetLayout strip{ { 160, 208 }, 6, 5 };
	const SpriteSheet fire{ ParticleImage::FlameSheet(strip, {
		.seed = 57, .width = 0.84, .bend = 0.12, .turbulence = 0.69,
		.gradient = ColorGradient{ { 0, Color{ 238, 37, 38, 0 } }, { 0.05, Color{ 255, 73, 20 } },
			{ 0.22, Color{ 255, 110, 16 } }, { 0.24, Color{ 255, 155, 19 } },
			{ 0.47, Color{ 255, 187, 28 } }, { 0.50, Color{ 255, 225, 67 } },
			{ 0.78, Color{ 255, 235, 97 } }, { 0.81, Color{ 255, 252, 198 } } }
	}), strip };
	const SpriteSheet wisps = MakeSmoke();
	ParticleSystem2D smoke, coals;

	static SpriteSheet MakeSmoke()
	{
		constexpr SpriteSheetLayout layout{ { 96, 96 }, 6, 4, 8 };
		Image atlas{ layout.size(), Color{ 0, 0 } };
		for (int i : step(12))
		{
			const double phase = i / 12.0;
			ParticleImage::Smoke(atlas(layout.region(i)), { .phase = phase, .roughness = 0.36 });
			ParticleImage::Smoke(atlas(layout.region(12 + i)), { .seed = 17, .phase = phase, .softness = 0.74 });
		}
		return { atlas, layout };
	}

	Ember()
	{
		smoke.restart(81).setEmitter(15_Hz, { .speed = { 95, 145 }, .direction = { -9_deg, 12_deg },
			.lifeTime = { 2.5, 4.2 }, .acceleration = { 32, -7 }, .size = { 88, 148 },
			.angularVelocity = { -1.6, 1.6 }, .source = Circle{ 35 }, .tag = { 0, 23 } });
		coals.restart(83).setEmitter(18_Hz, { .speed = { 120, 316 }, .direction = { -20_deg, 32_deg },
			.lifeTime = { 0.65, 2.1 }, .acceleration = { 43, 42 }, .size = { 0.85, 2.1 },
			.source = Line{ -85, 0, 85, 0 } });
		for (int i = -504; i <= 0; ++i) { update(i); }
	}

	void update(int tick)
	{
		const double t = tick / 120.0;
		const double breeze = 17 * Math::Sin(6 * t) + 12 * Math::Cos(12 * t);
		smoke.update({ 640 + breeze, 386 }, 1.0 / 120);
		coals.update({ 640, 528 }, 1.0 / 120);
	}

	void draw(double t)
	{
		Sky(ColorF{ U"#080E20" }, ColorF{ U"#364F76" });
		for (int i : step(130))
		{
			Circle{ (i * 139) % 1280, (i * 271) % 380, 0.6 + (i % 3) * 0.4 }.draw(ColorF{ 1, 0.54 + 0.28 * Math::Sin(i + t) });
		}
		Circle{ 338, 156, 160 }.draw(ColorF{ 0.72, 0.84, 1, 0.4 }, ColorF{ 0, 0 });
		Circle{ 338, 156, 42 }.draw(ColorF{ U"#FFEBD0" });
		for (int layer : step(3))
		{
			const ColorF ink = ColorF{ U"#192642" }.lerp(ColorF{ U"#090C1A" }, layer * 0.5);
			for (int i : step(36))
			{
				const double x = 38 * i + 11 * Math::Sin(i * 11 + layer);
				const double h = (0.45 + 0.55 * Abs(x - 640) / 640) * (400 - layer * 68 + 110 * Math::Sin(i * 41 + layer));
				for (int j : step(4))
				{
					const double w = h * (0.071 + j * 0.036);
					const double y = 578 - h * (1 - 0.21 * j);
					Triangle{ x, y, x + w, y + h * 0.39, x - w, y + h * 0.39 }.draw(ink);
				}
			}
		}
		RectF{ 0, 560, 1280, 160 }.draw(ColorF{ U"#090C1A" });
		smoke.draw(wisps, ParticleFrame2D::Loop(6_Hz, { .variants = 2, .phaseByTag = true }),
			{ .scale = { 0.6, 2.6 }, .scaleY = 1.42, .alpha = { { 0, 0 }, { 0.2, 0.059 }, { 0.7, 0.031 }, { 1, 0 } },
			.tint = { ColorF{ U"#CE7958" }, ColorF{ U"#8F92AA" } } });
		const ColorF hot{ U"#FF5517" };
		const double flicker = 0.86 + 0.07 * Math::Sin(16 * t) + 0.06 * Math::Sin(25 * t);
		Ellipse{ 640, 568, 480, 105 }.draw(hot.withAlpha(0.39 * flicker), ColorF{ 0, 0 });
		Circle{ 640, 495, 345 * flicker }.draw(hot.withAlpha(0.43), ColorF{ 0, 0 });

		// One shared core. Hide the rounded base behind the logs as the height changes.
		const double height = 398 + 23 * Math::Sin(t * 9) + 17 * Math::Sin(t * 15);
		fire.loopedAt(t, 30_Hz).resized(276, height)
			.drawAtClipped(640, 547 - height * 0.24, Rect{ 0, 0, 1280, 547 });
		Ellipse{ 640, 534, 137, 63 }.draw(ColorF{ 1, 0.76, 0.19, 0.78 }, ColorF{ 1, 0.26, 0, 0 });
		for (int i : step(42))
		{
			const Vec2 p{ 539 + (i * 37) % 202, 575 + 10 * Math::Cos(i * 5) };
			Circle{ p, 3 + i % 7 }.draw(hot.lerp(ColorF{ U"#481524" }, 0.54 + 0.4 * Math::Sin(i + t * 5)));
		}
		for (int side : { -1, 1 })
		{
			const Vec2 end{ 640 + side * 104, 572 };
			const Vec2 start{ 640 - side * 97, 536 };
			Line{ start, end }.draw(LineCap::Round, LineCap::Round, 38, ColorF{ U"#391722" });
			Line{ start.movedBy(0, -13), end.movedBy(0, -13) }.draw(5, ColorF{ U"#9C4224" });
			Line{ start.movedBy(0, -16), end.movedBy(0, -16) }.draw(3, ColorF{ U"#FFAD43" }, hot.withAlpha(0.2));
			Circle{ end, 19 }.draw(ColorF{ U"#A13B24" }).drawFrame(3, ColorF{ U"#4C1F22" });
			Circle{ end, 9 }.drawFrame(2, hot.withAlpha(0.65));
		}
		const ScopedRenderStates2D add{ BlendState::Additive };
		coals.draw(soft, { .scale = 6, .alpha = { 0.65, 0 }, .tint = hot });
		coals.draw({ .scaleY = { 3, 1 }, .tint = { ColorF{ U"#FFE782" }, hot }, .alignToVelocity = true });
	}
};

struct Petals
{
	ParticleSystem2D breeze;
	const ColorF rose{ U"#F55A91" }, blush{ U"#FFDDE5" };

	Petals()
	{
		breeze.restart(17).setEmitter(94_Hz, { .speed = { 135, 265 }, .direction = { 107_deg, 145_deg },
			.lifeTime = { 4.0, 8.0 }, .acceleration = { 12, 9 }, .size = { 3, 15 },
			.rotation = { 0, 360_deg }, .angularVelocity = { -4.0, 4.0 },
			.source = Line{ -840, 0, 1260, 0 }, .tag = { 0, 359 } });
		breeze.update({ 0, -40 }, 8s);
	}

	void update(int)
	{
		breeze.update({ 0, -40 }, 1.0 / 120);
	}

	void draw(double t)
	{
		Sky(ColorF{ U"#83D2EC" }, ColorF{ U"#FFF2D9" });
		const ColorF sun{ U"#FF957D" }, mist{ U"#FFEBD8" }, mountain{ U"#6F8BBC" }, lake{ U"#379AB2" };
		Circle{ 988, 213, 174 }.draw(mist, ColorF{ 0, 0 });
		Circle{ 988, 213, 70 }.draw(sun);
		for (int i : step(12))
		{
			Ellipse{ (i * 347) % 1340 + 16 * Math::Sin(t * 0.25 + i), 140 + (i * 83) % 245, 65 + i * 12, 7 }.draw(mist.withAlpha(0.67));
		}
		Quad{ 693, 219, 764, 219, 1210, 475, 221, 475 }.draw(mountain, mountain, blush, blush);
		Quad{ 693, 219, 764, 219, 869, 280, 582, 280 }.draw(mist);
		for (int i : step(13))
		{
			const double x = 583 + 22 * i;
			Triangle{ x, 279, x + 22, 279, x + 11 + (i - 6) * 6, 302 + 34 * Math::Cos(i * 17) }.draw(mist);
		}
		for (int i : step(22))
		{
			Ellipse{ 64 * i, 477, 154, 42 + Abs(i - 11) * 6 + 17 * Math::Sin(i * 13) }.draw(ColorF{ U"#628BA2" });
		}
		RectF{ 0, 462, 1280, 258 }.draw(Arg::top = mist, Arg::bottom = lake);
		for (int i : step(145))
		{
			const double y = (i * 47) % 254;
			const double x = (i * 331) % 1280 + 13 * Math::Sin(t * 1.7 + i);
			Line{ x, 466 + y, x + 22 + (i % 59), 466 + y }.draw(2, ColorF{ 1, 0.45 });
			if (i % 4 == 0) { Ellipse{ 988 + y * 0.36 * Math::Sin(i * 4 + t), 471 + y, 43, 2 }.draw(mist); }
		}
		const ColorF bark{ U"#562F55" };
		Line{ -12, 330, 263, 102 }.draw(51, bark);
		Line{ 242, 112, 565, 50 }.draw(24, bark);
		for (int i : step(90))
		{
			const double x = (i * 187) % 699;
			const Vec2 c{ x, (i * 37) % 204 - 0.26 * x + 17 };
			const ColorF pink = rose.lerp(blush, 0.21 + (i % 11) * 0.075);
			Circle{ c, 38 + i % 20 }.draw(pink);
			for (int j : step(5))
			{
				const double a = j * 72_deg + i;
				Ellipse{ c + Vec2{ 0, 36 }.rotated(a), 13, 20 }.drawRotated(a, blush);
			}
		}
		for (const auto& p : breeze.particles())
		{
			const double a = p.rotation, s = p.size;
			const double phase = 3 * t + p.age.count() * 1.7 + p.tag * 1_deg;
			const Vec2 c = p.pos + Vec2{ 54 * Math::Sin(phase), 38 * Math::Cos(phase * 0.72) };
			const double w = s * (0.12 + 0.44 * Abs(Math::Sin(phase)));
			const ColorF tint = rose.lerp(blush, 0.4 + 0.36 * Math::Cos(phase)).withAlpha(Min(1.0, (1 - p.progress()) * 5));
			Ellipse{ c, w, s }.drawRotated(a, Arg::top = tint, Arg::bottom = rose.withAlpha(tint.a));
			Ellipse{ c + Vec2{ w * 0.4, 0 }.rotated(a), w * 0.6, s * 0.94 }.drawRotated(a - 0.22, tint);
		}
	}
};

struct Sigil
{
	ParticleSystem2D sparks, veil;
	GlowLayer2D glow{ { 1280, 720 }, GlowQuality::High };
	const Texture soft = MakeSoftDot();
	const Vec2 center{ 640, 360 };
	const ColorF gold{ U"#FFBA50" }, mint{ U"#34FFE4" }, blue{ U"#388BFF" };

	Sigil()
	{
		veil.restart(15).setEmitter(710_Hz, { .speed = 0, .lifeTime = { 1.6, 3.2 },
			.size = { 0.65, 2.35 }, .rotation = { 0, 360_deg }, .source = Circle{ 9 }, .tag = { 0, 7 } });
		veil.update(3.2);
		sparks.restart(25);
		for (int i = -192; i <= 0; ++i) { update(i); }
	}

	void update(int tick)
	{
		veil.update(1.0 / 120);
		sparks.update(1.0 / 120);
		if (tick % 192 == 0)
		{
			for (uint32 i = 0; i < 8; ++i)
			{
				const double a = i * 45_deg + tick / 120.0 * 0.37;
				sparks.emit(34, center + Vec2{ 0, -194 }.rotated(a),
					{ .speed = { 65, 360 }, .direction = { a - 18_deg, a + 18_deg },
					  .lifeTime = { 0.5, 1.5 }, .size = { 0.7, 2.3 }, .tag = i });
			}
		}
	}

	void draw(double t)
	{
		const double u = std::fmod(t, 1.6) / 1.6, a = t * 0.37;
		Sky(ColorF{ U"#040219" }, ColorF{ U"#071536" });
		Circle{ center, 515 }.draw(ColorF{ U"#003E58" }, ColorF{ 0, 0 });
		Circle{ center, 210 }.draw(ColorF{ U"#060426" }, ColorF{ U"#101345" });
		glow.render([&]
		{
			const ScopedRenderStates2D add{ BlendState::Additive };
			for (const auto& p : veil.particles())
			{
				const double life = p.progress(), k = Math::Sin(life * Math::Pi);
				const double r = 73 + 670 * (1 - life) * (1 - life);
				const double angle = (p.size > 1.55) ? (p.tag * 45_deg - a + life * 1.58) : (p.rotation - t * 0.23);
				const Vec2 pos = center + p.pos + Vec2{ 0, -r }.rotated(angle);
				Circle{ pos, p.size * k }.draw((p.size > 1.8 ? gold : mint).withAlpha(k));
			}
			for (int ring : step(3))
			{
				const double r = 100 + ring * 81;
				Circle{ center, r }.drawFrame(1.6, mint).drawFrame(7, Pattern::Burst{
					.primary = gold, .rayCount = 128, .rayRatio = 0.18, .center = center, .angle = a * (ring - 1) });
				Circle{ center, r + 14 }.drawFrame(1, gold);
			}
			for (int i : step(8))
			{
				const double b = a + i * 45_deg;
				const auto at = [&](double r, double d = 0) { return center + Vec2{ 0, -r }.rotated(b + d); };
				Line{ at(194), at(194, 135_deg) }.draw(1.3, mint);
				Quad{ at(257), at(222, 15_deg), at(194), at(222, -15_deg) }.drawFrame(1.3, gold);
				Circle{ at(226), 12 }.drawFrame(1.4, mint);
				Circle{ at(226), 5 }.draw(gold);
				Circle{ center, 302 }.drawArc(b - 13_deg, 26_deg, 1, 2, gold);
				Triangle{ at(322), at(295, 2_deg), at(295, -2_deg) }.draw(gold);
				Circle{ center, 160 }.drawArc(i * 45_deg - t, 34_deg, 3, 0, blue);
				Circle{ center, 126 }.drawArc(i * 45_deg - t, 30_deg, 1, 0, gold);
			}
			sparks.draw({ .scaleY = { 14, 1 }, .alpha = { 1, 0, EaseOutQuad }, .tint = { gold, mint }, .alignToVelocity = true });
			for (const auto& p : sparks.particles())
			{
				// Light up the eight bursts in order, 100 ms apart.
				const double flash = 1 - Abs(10 * p.age.count() - p.tag - 0.5);
				if (flash <= 0) { continue; }
				soft.resized(32).drawAt(p.pos, (p.tag % 2 ? gold : mint).withAlpha(flash * (1 - p.progress())));
			}
			Circle{ center, 63 + 455 * EaseOutQuad(u) }.drawFrame(5 - 4 * u, mint.withAlpha((1 - u) * (1 - u)));
			const double pulse = 1 + 0.8 * (1 - u) * (1 - u);
			soft.resized(184 * pulse).drawAt(center, blue);
			soft.resized(1030 * pulse, 8).drawAt(center, mint * 0.7);
			soft.resized(22, 470 * pulse).drawAt(center, gold);
			Circle{ center, 28 * pulse }.draw(ColorF{ 2 }, mint);
		}).draw(12, 1.24);
	}
};

struct Current
{
	ParticleSystem2D sheet{ 18000 }, plankton;
	GlowLayer2D glow{ { 1280, 720 }, GlowQuality::High };
	const Texture soft = MakeSoftDot();
	const ColorF sea{ U"#02E9F0" }, violet{ U"#7860FF" }, coral{ U"#FF6387" };

	Current()
	{
		plankton.restart(9).setEmitter(200_Hz, { .speed = { 32, 96 }, .direction = { 20_deg, 62_deg },
			.lifeTime = { 2.0, 5.0 }, .size = { 2, 14 }, .source = RectF{ -250, 50, 1550, 940 } }).update(5s);
		sheet.reserve(18000);
		for (int i = -359; i <= 0; ++i) { column(i, -i / 120.0); }
	}

	void column(int tick, double age)
	{
		for (int j : step(48))
		{
			const double z = j / 47.0;
			const ColorF ink = z < 0.5 ? sea.lerp(violet, z * 2) : violet.lerp(coral, 2 * z - 1);
			const bool spark = ((j * 71 + tick * 23) % 239 == 0);
			sheet.add({ .pos = { 484 * age - 86, z }, .velocity = { 484, 0 }, .lifeTime = 3s,
				.size = (j % 8 == 0 ? 2.2 : 1.25), .color = ink, .tag = spark ? 1u : 0u, .age = Duration{ age } });
		}
	}

	void update(int tick)
	{
		plankton.update(1.0 / 120);
		sheet.update(1.0 / 120);
		column(tick, 0);
	}

	void draw(double t)
	{
		Sky(ColorF{ U"#03051A" }, ColorF{ U"#09142B" });
		Circle{ 150, 520, 655 }.draw(sea.withAlpha(0.15), ColorF{ 0, 0 });
		Circle{ 1100, 165, 608 }.draw(coral.withAlpha(0.15), ColorF{ 0, 0 });
		glow.render([&]
		{
			const ScopedRenderStates2D add{ BlendState::Additive };
			plankton.draw(soft, { .alpha = { { 0, 0 }, { 0.4, 0.38 }, { 1, 0 } }, .tint = { sea, coral } });
			for (const auto& p : sheet.particles())
			{
				const double x = p.pos.x, z = p.pos.y, k = x * 0.004 - t * 0.9;
				const double y = 355 + 134 * Math::Sin(k + 3.8 * z) + 54 * Math::Sin(2.7 * k - 4 * z + t)
					+ 255 * (z - 0.5) * Math::Cos(1.7 * k + 2 * z + t * 1.25);
				const Vec2 pos{ x + 55 * Math::Cos(k - 5 * z), y };
				const double pulse = 0.5 + 0.5 * Math::Cos(9 * z + k * 3 - t * 4);
				const double r = p.size * (0.42 + 0.76 * pulse);
				const ColorF tint = p.color * (0.42 + 0.88 * pulse);
				Circle{ pos, r }.draw(tint);
				if (p.tag)
				{
					soft.resized(18 + 39 * pulse).drawAt(pos, tint);
					soft.resized(5 * r, 42 * r).drawAt(pos, tint);
					soft.resized(32 * r, 4 * r).drawAt(pos, ColorF{ 1, pulse });
				}
			}
		}).draw(11, 1.1);
	}
};

struct SweetComet
{
	static SpriteSheet MakeCharms()
	{
		constexpr SpriteSheetLayout layout{ { 96, 96 }, 4, 1, 8 };
		Image atlas{ layout.size(), Color{ 0, 0 } };
		const auto cell = [&](int i) { return atlas(layout.region(i)); };
		auto jelly = ParticleImage::PaintOptions::Sticker();
		ParticleImage::Star(cell(0), { .bulge = 0.75, .tipRoundness = 0.56 });
		ParticleImage::Paint(cell(0), jelly);
		ImageProcessing::ShapeMask(Shape2D::Heart(33), cell(1));
		jelly.gradient = { { 0.14, Color{ 255, 176, 220 } }, { 0.8, Color{ 234, 31, 96 } } };
		ParticleImage::Paint(cell(1), jelly);
		ParticleImage::Star(cell(2), { .points = 4, .bulge = -0.35 });
		jelly.gradient = { { 0.25, Color{ 144, 255, 247 } }, { 0.85, Color{ 63, 86, 240 } } };
		ParticleImage::Paint(cell(2), jelly);
		ParticleImage::Bubble(cell(3));
		return { atlas, layout };
	}

	static SpriteSheet MakeGlints()
	{
		constexpr SpriteSheetLayout layout{ { 64, 64 }, 8, 2, 8 };
		Image atlas{ layout.size(), Color{ 0, 0 } };
		for (int i : step(16))
		{
			const double u = (i % 8) / 7.0;
			ParticleImage::Sparkle(atlas(layout.region(i)), { .color = ColorF{ 1, 0.94, 0.82 },
				.rayPairs = (i < 8 ? 2 : 3), .width = 2.4 - 1.5 * u, .angle = u * 40_deg });
		}
		return { atlas, layout };
	}

	const SpriteSheet charms = MakeCharms(), glints = MakeGlints();
	const Texture star{ ParticleImage::Painted(ParticleImage::Star(320, { .innerRadius = 0.54,
		.bulge = 0.74, .tipRoundness = 0.55 }), ParticleImage::PaintOptions::Sticker()) };
	ParticleSystem2D sweets, glitter;
	LineString arc;

	static Vec2 head(double t)
	{
		return { 947 + 72 * Math::Sin(t * 1.4), 317 + 112 * Math::Cos(t * 2.6) };
	}

	SweetComet()
	{
		sweets.restart(19).setEmitter(23_Hz, { .speed = { 335, 466 }, .direction = { -113_deg, -66_deg },
			.lifeTime = { 1.85, 2.9 }, .acceleration = { 0, 44 }, .size = { 46, 124 },
			.rotation = { -0.65, 0.65 }, .angularVelocity = { -2.4, 2.4 }, .tag = { 0, 3 } });
		glitter.restart(57).setEmitter(86_Hz, { .speed = { 340, 510 }, .direction = { -118_deg, -60_deg },
			.lifeTime = { 0.6, 1.9 }, .size = { 32, 98 }, .source = Circle{ 104 }, .tag = { 0, 1 } });
		arc.reserve(101);
		for (int tick = -350; tick <= 0; ++tick) { update(tick); }
	}

	void update(int tick)
	{
		const Vec2 pos = head(tick / 120.0);
		sweets.update(pos, 1.0 / 120);
		glitter.update(pos, 1.0 / 120);
	}

	void draw(double t)
	{
		Sky(ColorF{ U"#433489" }, ColorF{ U"#FA9DC7" });
		for (int i : step(126))
		{
			const double glow = 0.5 + 0.4 * Math::Sin(i + t * 3);
			Circle{ (i * 131) % 1280, (i * 379) % 660, 0.8 + i % 3 }.draw(ColorF{ 1, glow });
		}
		for (int layer : step(3))
		{
			const ColorF cloud = ColorF{ U"#EBADDE" }.lerp(ColorF{ U"#FFF4EB" }, layer * 0.5);
			for (int i : step(19))
			{
				const double x = i * 88 - std::fmod(t * (30 + 15 * layer), 1672.0);
				const double y = 678 + layer * 48 + 48 * Math::Sin(i * 1.6 + layer);
				Circle{ (x < -150 ? x + 1672 : x), y, 105 + 25 * Math::Sin(i * 5) }.draw(cloud);
			}
		}
		constexpr Color bands[]{ Color{ 255, 79, 145 }, Color{ 255, 173, 91 }, Color{ 255, 237, 139 },
			Color{ 77, 240, 221 }, Color{ 135, 161, 255 } };
		for (int i : step(5))
		{
			arc.clear();
			for (int k : step(101))
			{
				arc << head(t - k * 0.025).movedBy(-k * 10.5, (i - 2) * 26.0);
			}
			arc.draw(28, ColorF{ bands[i], 0.98 }, ColorF{ bands[i], 0.04 });
		}
		sweets.draw(charms, { .scale = { 1, 0.44 }, .alpha = { 1, 0, EaseInQuart } });
		glitter.draw(glints, ParticleFrame2D::OverLife(2), { .scale = { 1, 0.16 }, .alpha = { 1, 0, EaseInQuad } });
		const Transformer2D tilt{ Mat3x2::Rotate(0.17 * Math::Sin(t * 2.6)).translated(head(t)) };
		star.drawAt(0, 0);
		const ColorF ink{ U"#562858" };
		for (int side : { -1, 1 })
		{
			Ellipse{ side * 43, 22, 14, 7 }.draw(ColorF{ 1, 0.31, 0.5, 0.68 });
			const double blink = Math::Saturate(26 * (1 + Math::Cos(t * 2.8)));
			Ellipse{ side * 28, 2, 6.5, 1.5 + 10 * blink }.draw(ink);
			Circle{ side * 28 - 1, -2, 2.7 * blink }.draw();
		}
		Circle{ 0, 13, 9 }.drawArc(108_deg, 144_deg, 2, 2, ink);
	}
};

void Main()
{
	Window::Resize(1280, 720);
	Scene::Configure(SceneConfig::Fixed({ 1280, 720 }));

	constexpr StringView names[]{ U"Hanabi", U"Prism", U"Ember", U"Petals", U"Sigil", U"Current", U"Sweet Comet" };
	constexpr Input keys[]{ Key1, Key2, Key3, Key4, Key5, Key6, Key7 };
	constexpr int count = static_cast<int>(std::size(names));
	std::variant<Hanabi, Prism, Ember, Petals, Sigil, Current, SweetComet> scene;
	P2StepClock clock{ 120_Hz };
	int index = 0, tick = 0;
	bool paused = false, tour = true;

	while (System::Update())
	{
		if (KeySpace.down()) { paused = !paused; }
		if (KeyTab.down()) { tour = !tour; }
		int next = index;
		if (tour && !paused && tick >= 720) { next = (index + 1) % count; }
		for (int i = 0; i < count; ++i)
		{
			if (keys[i].down()) { next = i; tour = false; }
		}
		if (next != index || KeyR.down())
		{
			index = next;
			tick = 0;
			clock.reset();
			switch (index)
			{
			case 0: scene.emplace<Hanabi>(); break;
			case 1: scene.emplace<Prism>(); break;
			case 2: scene.emplace<Ember>(); break;
			case 3: scene.emplace<Petals>(); break;
			case 4: scene.emplace<Sigil>(); break;
			case 5: scene.emplace<Current>(); break;
			case 6: scene.emplace<SweetComet>(); break;
			}
		}
		Window::SetTitle(U"ParticleSystem2D  /  ", names[index], tour ? U"   ·   Tour" : U"", paused ? U"   ·   Paused" : U"");
		const int steps = paused ? int(KeyRight.down()) : clock.advance().count;
		std::visit([&](auto& effect)
		{
			for (int i = 0; i < steps; ++i) { effect.update(++tick); }
			effect.draw(tick / 120.0);
		}, scene);
	}
}
```

## Twin Pulsars

One ball shuttles between two bumpers. Each impact combines a burst of sparks
with two rings of hand-placed stars. A continuous emitter scatters little
diamonds along the ball's path. The three layers share a single glow pass.

### Run

1. Use the complete program below as `Main.cpp` in a separate Siv3D application.
   The program builds a diamond texture and one sheet with outlined and solid stars at startup.
2. Watch both impacts. Press **Space** to pause, then **R** to replay from
   the left bumper. Tap **Right** to advance one tick at a time.
3. At tick 12, hold **Shift** to stretch the sparks. Turn off the glow (**G**),
   sparks (**1**) and wake (**3**). Step to tick 36 and toggle the stars (**2**)
   to inspect the two star shapes. Turn all layers and glow back on.
4. Repeat **R** and advance to the same tick. Then try **N** for a new seed.
   Press **Space** to resume.

### Expected results

- At tick 0 the counters show 96 sparks, 16 stars and an empty wake. Each
  tick adds four diamonds until old ones start expiring. The wake follows
  both arcs, leaving older diamonds behind when the ball reverses direction.
- Sparks turn from white to amber or pink, shorten and fall. **Shift** changes
  their length while preserving width and placement.
- Solid amber or pink stars alternate with cyan outlines on longer spokes.
  The centers of the outlines stay transparent. The two sets of stars spin
  in opposite directions and slow their outward motion as they spread.
- Glow and layer switches work while paused. Hidden particles keep aging
  when running. All counters track live particles regardless of visibility.
- Replaying with the same seed reproduces the same layout at the same tick.
  A new seed changes the sparks and wake while preserving the star pattern.

### Complete Main.cpp

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(1280, 720);
	Scene::Configure(SceneConfig::Fixed({ 1280, 720 }));
	Scene::SetBackground(ColorF{ U"#080A20" });
	const Font title{ 25, Typeface::Heavy }, label{ 17, Typeface::Medium };
	const ColorF amber{ U"#FF9E32" }, pink{ U"#FF3985" }, ice{ U"#41E6FF" }, violet{ U"#9161FF" };
	const ColorF lamps[]{ amber, pink };
	GlowLayer2D glow{ Scene::Size(), GlowQuality::High };

	const Texture diamond{ Shape2D::Rhombus(22, 38), Size{ 24, 40 } };
	constexpr SpriteSheetLayout layout{ { 64, 64 }, 2, 1, 8 };
	Image atlas{ layout.size(), Color{ 0, 0 } };
	ImageProcessing::ShapeMask(Shape2D::NStar(4, 27, 9), atlas(layout.region(0)), { .thickness = 4.5 });
	ParticleImage::Star(atlas(layout.region(1)), { .bulge = 0.62 });
	const SpriteSheet starSheet{ atlas, layout };
	ParticleSystem2D sparks{ 96 }, stars{ 16 }, wake{ 384 };
	wake.setEmitter(480_Hz, { .speed = { 15, 90 }, .lifeTime = 730ms, .size = { 3, 9 },
		.rotation = { 0_deg, 180_deg }, .angularVelocity = { -6, 6 }, .source = Circle{ 7 } });

	const auto ball = [](int tick)
	{
		const double t = (tick % 240) / 120.0;
		return Vec2{ 936 - 592 * Abs(1 - t), 360 - 155 * Math::Sin(Math::Pi * t) };
	};

	P2StepClock clock{ 120_Hz };
	uint64 seed = 7;
	int tick = -1;
	const auto impact = [&]
	{
		const Vec2 pos = ball(tick);
		sparks.restart(seed + tick / 120).emit(96, pos, {
			.speed = { 250, 850 }, .lifeTime = { 320ms, 620ms }, .acceleration = { 0, 360 }, .size = { 2, 5 } });
		stars.clear();
		for (uint32 j = 0; j < 16; ++j)
		{
			const uint32 ring = j % 2;
			const Vec2 v = Vec2{ 0, ring ? -380 : -520 }.rotated(j * 22.5_deg);
			stars.add({ .pos = pos, .velocity = v, .acceleration = -v / 0.9, .lifeTime = 900ms,
				.size = ring ? 27.0 : 36.0, .color = ring ? lamps[(tick / 120) % 2] : ice,
				.angularVelocity = ring ? 5.0 : -5.0, .tag = ring });
		}
	};
	bool paused = false, halo = true, burst = true, spokes = true, tail = true;
	while (System::Update())
	{
		if (KeySpace.down()) { paused = !paused; }
		if (KeyG.down()) { halo = !halo; }
		if (Key1.down()) { burst = !burst; }
		if (Key2.down()) { spokes = !spokes; }
		if (Key3.down()) { tail = !tail; }
		if (tick < 0 || KeyR.down() || KeyN.down())
		{
			if (KeyN.down()) { ++seed; }
			clock.reset();
			tick = 0;
			wake.restart(seed).setEmitterPos(ball(0));
			impact();
		}
		else
		{
			const int steps = paused ? int(KeyRight.down()) : clock.advance().count;
			for (int i = 0; i < steps; ++i)
			{
				++tick;
				const Duration dt = (120_Hz).period();
				sparks.update(dt);
				stars.update(dt);
				wake.update(ball(tick), dt);
				if (tick % 120 == 0) { impact(); }
			}
		}

		const int side = (tick / 120) % 2;
		const ColorF light = lamps[side];
		const double pulse = EaseOutQuad((tick % 120) / 120.0);
		Scene::Rect().draw(Pattern::PolkaDot{ ColorF{ 0.5, 0.67, 1, 0.16 }, ColorF{ 0, 0 }, 28, 0.065 });
		for (int t : step(120))
		{
			Circle{ ball(t * 2), 1.5 }.draw(ice.withAlpha(0.23));
		}
		glow.render([&]
		{
			const ScopedRenderStates2D add{ BlendState::Additive };
			for (int i : step(2))
			{
				const Vec2 c{ 272 + i * 736, 360 };
				Circle{ c, 204 }.draw(lamps[i].withAlpha(0.18), ColorF{ 0, 0 });
				Circle{ c, 83 }.drawFrame(12, Pattern::Burst{ .primary = lamps[i].withAlpha(0.4),
					.rayCount = 48, .rayRatio = 0.16, .center = c, .angle = -tick * 0.5_deg });
				Circle{ c, 56 }.drawFrame(4, lamps[i]).drawFrame(1);
				for (int j : step(12))
				{
					Circle{ c, 44 }.drawArc(j * 30_deg + tick * 1.5_deg, 18_deg, 5, 0, lamps[i]);
				}
				if (i == side) { Circle{ c, 56 + 136 * pulse }.drawFrame(3, light.withAlpha(1 - pulse)); }
			}
			if (tail)
			{
				wake.draw(diamond, { .scale = { 1, 0.35 }, .tint = { { 0, Palette::White }, { 0.2, ice }, { 1, violet } } });
			}
			if (burst)
			{
				sparks.draw({ .scaleY = { KeyShift.pressed() ? 15.0 : 7.0, 1 }, .alpha = { 1, 0, EaseOutQuad },
					.tint = { { 0, Palette::White }, { 0.35, light * 1.8 }, { 1, light } }, .alignToVelocity = true });
			}
			if (spokes)
			{
				stars.draw(starSheet, { .scale = { 1, 0 } });
			}
			Circle{ ball(tick), 16 }.draw(Palette::White, ice).drawFrame(2);
		}).draw(15, halo ? 1.15 : 0.0);

		title(U"TWIN PULSARS").draw(32, 23);
		label(paused ? U"PAUSED" : U"120 Hz", U"     TICK  ", tick, U"     SEED  ", seed).draw(Anchor::TopRight, 1248, 28, ice);
		label(U"Space   Pause      Right   Step      R   Replay      N   New seed      Shift   Stretch      G   Glow").drawAt(640, 620);
		label(U"1     SPARKS     ", sparks.size(), U" / ", sparks.maxParticles()).drawAt(240, 672, light.withAlpha(burst ? 1 : 0.35));
		label(U"2     STARS     ", stars.size(), U" / ", stars.maxParticles()).drawAt(640, 672, ice.withAlpha(spokes ? 1 : 0.35));
		label(U"3     WAKE     ", wake.size(), U" / ", wake.maxParticles()).drawAt(1040, 672, violet.withAlpha(tail ? 1 : 0.35));
	}
}
```
