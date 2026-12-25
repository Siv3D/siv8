# ParticleSystem2D

## Particle studies

Each study is a self-contained struct that draws over the caller's scene.
The gallery supplies the background gradient and the playback controls.
The separate [Twin Pulsars](#twin-pulsars) program below isolates layer
visibility, restyling and replay at an exact tick. [Particle flow fields](#particle-flow-fields)
compares four ways of changing a particle's velocity during its lifetime.

### Run

1. Copy the first complete program into a Siv3D application's `Main.cpp`.
   Watch a full tour at 1280 × 720. The study changes every six seconds.
2. Select a study with **1** through **8**, **P**, **I**, **S** or **D**. **Tab** toggles
   the tour. The window title shows the active study and playback mode.
3. Press **Space** to pause, **R** to restart the current study and
   **Right** to advance one tick (1/120 s) while paused.
4. In Petals, change the rotation range from `{ 0, 360_deg }` to
   `{ 90_deg, 450_deg }`. Replay at the same tick and compare the sway.
5. In Sigil, watch the eight bursts just after a restart. Compare the
   random arm assigned by `setEmitter()` with the fixed source number
   assigned to every spark in one `emit()` call.
6. Try Pixel Burst with a light bottom color such as `U"#FFEAC6"` in its
   preview gradient. Check the smoke after the flash fades.

### Expected results

| Group | Key | Study | What to look for |
| --- | --- | --- | --- |
| Flash | 1 | Hanabi | Each spark sheds a fine trail. The flash and the trail fade at different rates. |
| Flash | 2 | Prism | A turning crystal splits a beam into a spectrum. Sparks trail off as the smaller crystals spin and shrink. |
| Atmosphere | 3 | Ember | Burning fuel feeds a single flame between the logs. The two smoke loops start at different phases. Sparks drift away. |
| Atmosphere | 4 | Petals | Petals sway and turn edge-on at different times. Changing the rotation range above turns the petals without moving their centers. |
| Arcana | 5 | Sigil | Dots spiral inward along eight arms. A highlight travels clockwise through the outward bursts, one source every 100 ms. |
| Arcana | 6 | Current | Rows of dots form a continuous undulating sheet with glints that travel with the dots. |
| Fantasy | 7 | Sweet Comet | Stars, hearts and bubbles drift across the rainbow. Each keeps its own artwork. The glints rotate and shrink once over their individual lifetimes. |
| Atmosphere | 8 | Moon Jellies | Filaments ripple down from each bell. The drifting dust moves in little groups. Out-of-focus lights have soft, bright rims. |
| Arcade | P | Pixel Burst | The blast, smoke and sparks share a crisp pixel grid. The smoke keeps its dark outline over light backgrounds. |
| Action | I | Ink Slash | Ink scatters from the advancing tip of each brush stroke. The dry streaks remain as the spray falls. |
| Water | S | Splash | Water jets break into drops. The larger drops kick up foam and rings when they land. |
| UI | D | Combat Text | Outlined numbers pop up over each hit and keep their value as they shrink and fade. The green plus sign stays legible beside the healing amount. |

While paused the entire image stays still, including the flame and glow.
Restarting recreates the opening composition without particles from the
previous study.

### Reuse one effect

Copy the named struct after `# include <Siv3D.hpp>` and construct it once.
The [integration guide](../../app-dev/guides/particle-image.md#作例をゲームに組み込む) shows the two calling patterns.
All use a 1280 × 720 scene and a fixed 120 Hz update.

- For **P** (`PixelBurst`), **I** (`InkSlash`), **S** (`Splash`) and **D** (`CombatText`),
  call `update()` per tick and `draw()` per frame.
  Call `burst(pos)`, `slash(pos, angle, color)` or `show(pos, amount, heal)`
  on game events. Leave the gallery's `Trigger` functions and `Repeating` wrapper out.
- For **1** through **8**, call `update(++tick)` starting with `int tick = 0`,
  then `draw(tick / 120.0)` once per frame. Use `SweetComet` and `MoonJellies`
  as the struct names for the two multi-word titles.

### Complete Main.cpp

```cpp
# include <Siv3D.hpp>
# include <variant>

struct Hanabi
{
	ParticleSystem2D stars, dust{ 8192 }, blooms;
	GlowLayer2D light{ { 1280, 720 } };
	const Texture dot{ ParticleImage::SoftDot(96) };
	const ColorF gold{ U"#FFAE44" }, coral{ U"#FF365D" }, blue{ U"#3CC6FF" };
	const Vec2 centers[5]{ { 630, 287 }, { 290, 354 }, { 956, 302 }, { 480, 346 }, { 825, 260 } };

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
		light.render([&]
		{
			const ScopedRenderStates2D add{ BlendState::Additive };
			for (const auto& b : blooms.particles())
			{
				const double u = b.progress();
				Circle{ b.pos, 280 }.draw(b.color.withAlpha(0.32 * (1 - u)), ColorF{ 0, 0 });
				Circle{ b.pos, 84 }.draw(ColorF{ 1, Math::Saturate(1 - 3 * u) }, ColorF{ 0, 0 });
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
	const Vec2 c{ 578, 360 };
	const ColorF hues[4]{ ColorF{ U"#39F2FF" }, ColorF{ U"#FF178D" }, ColorF{ U"#904CFF" }, ColorF{ U"#FFB65C" } };
	const Texture streak{ ParticleImage::Streak(96, { .width = 0.85, .taper = 0.6, .falloff = 0.85 }) };
	const Texture halo{ ParticleImage::SoftDot(128) }, glint{ ParticleImage::Sparkle(64, { .color = Palette::White, .width = 2.4 }) };
	const Texture wave{ ParticleImage::SoftRing(384, { .thickness = 0.022, .softness = 1 }) };
	const Texture dust{ ParticleImage::Dust(256, { .grainSize = 0.012 }) };
	static constexpr SpriteSheetLayout cut{ { 64, 96 }, 8, 8, 8 };
	const SpriteSheet crystals{ ParticleImage::GenerateSheet(cut, [this](MutableImageView cell, const ParticleImage::SheetFrame& f)
	{
		ParticleImage::Shard(cell, { .color = hues[f.variant], .width = 0.63 + 0.32 * Math::Sin(f.phase * 360_deg),
			.seed = uint64(f.variant) });
	}, { .variants = 4 }), cut };
	uint32 cycle = 0;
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
		cycle = tick / 228;
		phase = (tick % 228) / 228.0;
		shards.update(1.0 / 120);
		rays.update(1.0 / 120);
		flecks.update(1.0 / 120);
		if (tick % 228) { return; }
		for (uint32 i = 0; i < 61; ++i)
		{
			const Vec2 v = Vec2{ 0, 260 + (i * 173 % 560) }.rotated(i * 2.39996 + cycle);
			shards.add({ .pos = c + v.normalized() * 65, .velocity = v, .acceleration = -v * 0.56, .lifeTime = 1750ms,
				.size = 9.0 + (i * 31 % 40), .rotation = i * 2.4, .angularVelocity = i % 2 ? 4.1 : -5.3,
				.tag = (i + cycle) % 4 + 4 * ((i * 7 + i / 4) % 16) });
		}
		for (const auto& hue : hues)
		{
			rays.emit(24, c, { .speed = { 500, 2200 }, .lifeTime = { 320ms, 880ms }, .size = { 1, 3 }, .color = hue });
			flecks.emit(65, c, { .speed = { 95, 960 }, .lifeTime = { 950ms, 1760ms }, .size = { 1, 6 },
				.color = hue, .rotation = 45_deg, .angularVelocity = 3 });
		}
	}

	void drawBurst()
	{
		light.render([&]
		{
			{
				const ScopedRenderStates2D add{ BlendState::Additive };
				rays.draw(streak, { .scaleX = 2.5, .scaleY = { 72, 2 }, .alpha = { 0.89, 0 }, .alignToVelocity = true });
				flecks.draw(glint, { .scale = { 4.6, 0.3 }, .alpha = { 1, 0, EaseInQuad } });
			}
			shards.draw(crystals, ParticleFrame2D::Loop(24_Hz, { .variants = 4, .phaseByTag = true }),
				{ .scale = { 1, 0, EaseInQuart }, .alpha = { 1, 0, EaseInQuad } });
		}).draw(12, 0.25);
	}

	void gem(double t, double flash)
	{
		const Transformer2D lean{ Mat3x2::Scale(1 + 0.09 * flash).rotated(0.19 + 0.12 * Math::Sin(t)).translated(c) };
		const Vec2 tip{ 0, -166 }, foot{ 0, 166 };
		const ColorF ice{ U"#BCFCFF" }, blue{ U"#277CFF" }, ink{ U"#261057" }, pink{ U"#F683EB" };
		for (int i : step(6))
		{
			const double a = i * 60_deg + 0.72 * t;
			const auto at = [&](double angle, double y)
			{
				return Vec2{ 78 * Math::Sin(angle), y + 22 * Math::Cos(angle) };
			};
			const Vec2 l = at(a, -54), r = at(a + 60_deg, -54);
			const Vec2 b = l.movedBy(0, 106), d = r.movedBy(0, 106);
			const double shine = Math::Pow(Max(0.0, Math::Cos(a + 68_deg)), 14.0);
			const auto edge = ice.withAlpha(0.52);
			const auto tint = blue.lerp(ice, shine);
			if ((l - tip).cross(r - tip) < 0)
			{
				Triangle{ tip, r, l }.draw(ice, ink, tint).drawFrame(1.2, edge);
			}
			if (l.x < r.x)
			{
				Triangle{ l, r, b }.draw(tint, ink, pink.lerp(ice, shine));
				Triangle{ b, r, d }.draw(ink, tint, ice.lerp(blue, shine));
				Quad{ l, r, d, b }.drawFrame(1.3, edge);
			}
			if ((b - foot).cross(d - foot) > 0)
			{
				Triangle{ b, d, foot }.draw(tint, ink, pink).drawFrame(1.2, edge);
			}
		}
		const ScopedRenderStates2D add{ BlendState::Additive };
		dust.resized(136, 244).drawAt(0, 0, ice.withAlpha(0.82));
		halo.resized(176, 92).drawAt(25, -6, pink.withAlpha(0.26));
		glint.resized(98 + 45 * flash).rotated(-0.29).drawAt(tip, ice);
		glint.resized(88).drawAt(foot, pink);
	}

	void draw(double t)
	{
		const double flash = Math::Pow(1 - phase, 5.0);
		const ColorF frost{ U"#73D9FF" };
		{
			const ScopedRenderStates2D add{ BlendState::Additive };
			halo.resized(1152, 860).drawAt(c, frost.withAlpha(0.15 + 0.24 * flash));
			const Vec2 a = c + Vec2{ -960, 254 };
			halo.resized(1780, 47).rotated(-0.259).drawAt(a.lerp(c, 0.5), frost.withAlpha(0.55));
			Line{ a, c }.draw(3, frost, Palette::White);
			constexpr Color spectrum[]{ Color{ 255, 27, 75 }, Color{ 255, 147, 30 }, Color{ 254, 251, 104 },
				Color{ 38, 249, 173 }, Color{ 35, 180, 255 }, Color{ 98, 48, 255 }, Color{ 230, 52, 255 } };
			for (int i : step(7))
			{
				const double angle = -0.46 + 0.13 * Math::Sin(t) + i * 0.091;
				const auto color = ColorF{ spectrum[i] };
				const auto end = c + Vec2{ 980, 0 }.rotated(angle);
				halo.resized(1820, 103).rotated(angle).drawAt(c.lerp(end, 0.49), color.withAlpha(0.22 + 0.24 * flash));
				Line{ c, end }.draw(2, color, color.withAlpha(0.06));
			}
			const double diameter = 328 + 1260 * EaseOutQuad(phase);
			wave.resized(diameter).drawAt(c, hues[cycle % 4].withAlpha(0.33 * (1 - phase)));
		}

		drawBurst();
		gem(t, flash);
		const ScopedRenderStates2D add{ BlendState::Additive };
		halo.resized(280 + 420 * flash, 19 + 26 * flash).rotated(-0.19).drawAt(c, frost.withAlpha(0.60 + flash));
		glint.resized(91 + 80 * flash).rotated(0.27).drawAt(c + Vec2{ -62, 16 }, frost);
		glint.resized(133 + 72 * flash).rotated(-0.19).drawAt(c + Vec2{ 66, -11 }, ColorF{ 1.0, 0.67, 0.87 });
	}
};

struct Ember
{
	// Transport a single heat field upwards from the fuel bed. The flow tile
	// moves more slowly than the hot gas so the flame folds as it rises.
	struct FlameField
	{
		static constexpr int W = 224, H = 288;
		ParticleSystem2D fuel{ 48 };
		Grid<float> heat{ Size{ W, H }, 0.0f };
		Grid<Float2> flow{ Size{ W, 512 } };
		Image image{ W, H, Color{ 0, 0 } };
		DynamicTexture texture{ image.size() };
		std::array<Color, 256> palette;
		bool dirty = true;

		FlameField()
		{
			fuel.restart(82).setEmitter(56_Hz, { .speed = 0, .direction = 0, .lifeTime = { 0.14, 0.52 },
				.size = { 9, 26 }, .source = Line{ 42, 0, W - 42, 0 } });
			const PerlinNoiseF noise{ 483 };
			for (int y : step(512))
			{
				const float a = (y * Math::TwoPiF / 512);
				const float u = 2.4f * std::cos(a), v = 2.4f * std::sin(a);
				for (int x : step(W))
				{
					flow[y][x] = { noise.octaveSum(x * 0.033f, u, v, { 4 }),
						noise.octaveSum(9 + x * 0.028f, u, v, { 3 }) };
				}
			}
			const ColorGradient colors{ { 0, Color{ 0, 0 } }, { 0.11, Color{ 217, 57, 10, 18 } },
				{ 0.27, Color{ 255, 99, 14, 76 } }, { 0.48, Color{ 255, 137, 32, 163 } },
				{ 0.72, Color{ 255, 188, 81, 227 } }, { 1, Color{ 255, 253, 218 } } };
			for (int i : step(256)) { palette[i] = colors(i / 255.0).premultiplied().toColor(); }
		}

		void advance(int frame)
		{
			// Short-lived patches of burning fuel overlap before any color is applied.
			fuel.update(1.0 / 60);
			std::array<float, W> source{};
			for (const auto& p : fuel.particles())
			{
				const float k = 0.44f * std::sin(float(p.progress()) * Math::PiF);
				const int first = Max(0, int(p.pos.x - p.size / 2));
				const int last = Min(W - 1, int(p.pos.x + p.size / 2));
				for (int x = first; x <= last; ++x)
				{
					const float u = float((x - p.pos.x) * 2 / p.size);
					source[x] += k * Max(0.0f, 1 - u * u);
				}
			}

			const float wind = 1.54f + 2.47f * std::sin(frame * 0.073f);
			// Every sample comes from a lower row, so the grid can be updated in place.
			for (int y : step(H))
			{
				const Float2* air = flow[(y + 3 * frame) & 511];
				const float h = (H - y) / float(H);
				for (int x : step(W))
				{
					const float dx = x - W * 0.5f;
					const float tx = x + dx * 0.015f - wind * h - air[x].x * (2.1f + 2.95f * h);
					const float ty = y + Clamp(4.65f + 4.95f * air[x].y - 0.021f * Abs(dx), 1.0f, 7.6f);
					float value = 0;
					if (ty >= H - 1)
					{
						const float bed = Math::Saturate((77 - Abs(dx)) * 0.055f);
						value = bed * (0.51f - Abs(dx) * 0.005f + 0.64f * air[x].x + source[x]);
					}
					else if (0 <= tx && tx < W - 1)
					{
						const int i = static_cast<int>(tx), j = static_cast<int>(ty);
						const auto sample = [&](int row) { return Math::Lerp(heat[row][i], heat[row][i + 1], tx - i); };
						value = Math::Lerp(sample(j), sample(j + 1), ty - j) - (0.0085f + 0.016f * h + air[x].y * 0.010f);
					}
					heat[y][x] = Math::Saturate(value);
				}
			}
			dirty = true;
		}

		void draw(Vec2 base)
		{
			if (dirty)
			{
				for (int y : step(H))
				{
					for (int x = 1; x < W - 1; ++x)
					{
						const float t = heat[y][x];
						const float fold = Abs(heat[y][x + 1] - heat[y][x - 1]);
						const float light = (0.75f * t + Min(t * 1.65f, fold * 1.94f)) * Math::Saturate(y * 0.019f)
							* Math::Saturate(Min(x, W - 1 - x) * 0.06f);
						image[y][x] = palette[static_cast<int>(255 * Math::Saturate(light))];
					}
				}
				if (!texture.fill(image)) { return; }
				dirty = false;
			}
			texture.scaled(1.25).drawAt(base.movedBy(0, -H * 0.625));
		}
	};

	FlameField fire;
	const Texture soft{ ParticleImage::SoftDot(96) };
	static constexpr SpriteSheetLayout smokeLayout{ { 96, 96 }, 6, 4, 8 };
	const SpriteSheet wisps{ ParticleImage::GenerateSheet(smokeLayout, [](MutableImageView cell, const ParticleImage::SheetFrame& f)
	{
		if (f.variant == 0) { ParticleImage::Smoke(cell, { .phase = f.phase, .roughness = 0.36 }); }
		else { ParticleImage::Smoke(cell, { .seed = 17, .phase = f.phase, .softness = 0.74 }); }
	}, { .variants = 2 }), smokeLayout };
	ParticleSystem2D smoke, coals;

	const Texture wood[2]{ MakeLog(91), MakeLog(112) };
	const Texture cinder{ ParticleImage::Blob(32, { .irregularity = 0.96 }) };

	static Texture MakeLog(uint64 seed)
	{
		const PerlinNoise bark{ seed };
		return Texture{ Image{ 252, 58, Arg::generator0_1 = [&](Vec2 uv)
		{
			const double x = uv.x, y = uv.y + 0.025 * bark.noise(uv * 11);
			const double grain = bark.octaveSum(x * 5, y * 24, { 4 });
			const double edge = Abs(2 * y - 1) - grain * 0.105;
			if (edge > 0.82 || x < 0.06 * edge + 0.03 * grain || x > 0.97 - 0.05 * edge) { return Color{ 0, 0 }; }
			const double cut = Abs(bark.noise(x * 17, y * 3 + grain * 0.44));
			const double split = (cut < 0.048 || grain > 0.46) ? 1 : 0;
			const double heat = (1 - y) * (1.1 - x) * (0.54 + grain + split + 0.67 * (y < 0.18));
			return ColorF{ 0.085, 0.045, 0.087 }.lerp(ColorF{ 1, 0.42, 0.06 }, Math::Saturate(heat)).toColor();
		} } };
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
		smoke.update({ breeze, -166 }, 1.0 / 120);
		coals.update({ 0, -24 }, 1.0 / 120);
		// Smoke needs its full lifetime of history. Heat crosses the grid much sooner.
		if (tick >= -200 && tick % 2 == 0) { fire.advance(tick / 2); }
	}

	void draw(double t, Vec2 base = { 640, 552 })
	{
		const Transformer2D place{ Mat3x2::Translate(base) };
		smoke.draw(wisps, ParticleFrame2D::Loop(6_Hz, { .variants = 2, .phaseByTag = true }),
			{ .scale = { 0.6, 2.6 }, .scaleY = 1.42, .alpha = { { 0, 0 }, { 0.2, 0.059 }, { 0.7, 0.031 }, { 1, 0 } },
			.tint = { ColorF{ U"#CE7958" }, ColorF{ U"#8F92AA" } } });
		const ColorF hot{ U"#FF651D" };
		double flicker = 0.6;
		for (int y = 120; y < FlameField::H; y += 8)
		{
			for (int x = 0; x < FlameField::W; x += 8) { flicker += fire.heat[y][x] * 0.003; }
		}
		Ellipse{ 0, 16, 480, 105 }.draw(hot.withAlpha(0.35 * flicker), ColorF{ 0, 0 });
		Circle{ 0, -57, 300 * flicker }.draw(hot.withAlpha(0.29 * flicker), ColorF{ 0, 0 });
		Ellipse{ 0, -19, 169, 82 }.draw(ColorF{ 1.0, 0.37, 0.08, 0.77 * flicker }, ColorF{ 0, 0 });
		fire.draw({ 0, 0 });
		Ellipse{ 0, 6, 175, 50 }.draw(ColorF{ 1, 0.67, 0.15 }, ColorF{ 1, 0.21, 0.02, 0 });
		for (int i : step(170))
		{
			const double x = (i * 173) % 294 - 147;
			const double y = 22 + (26 - 0.001 * x * x) * Math::Cos(i * 291);
			const double heat = (0.64 + 0.36 * Math::Sin(i * 3.9 + t * 4)) * (1 - Abs(x) / 200);
			const auto lump = cinder.resized(12 + i % 19).rotated(i * 0.84);
			lump.drawAt(x, y, ColorF{ U"#241322" }.lerp(hot, heat * heat));
		}
		for (int side : { 1, -1 })
		{
			const double angle = (side > 0) ? 15_deg : -20_deg;
			const Vec2 center{ side * 26, -5 + 7 * side };
			const auto log = wood[side > 0].mirrored(side < 0);
			log.rotated(angle).drawAt(center, ColorF{ 0.56 + 0.56 * flicker });
			const Vec2 end = center + Vec2{ side * 111, 0 }.rotated(angle);
			Ellipse{ end, 14, 22 }.draw(Arg::top = ColorF{ U"#804027" }, Arg::bottom = ColorF{ U"#231320" })
				.drawFrame(3, ColorF{ U"#24131B" });
			for (int j : step(3))
			{
				Ellipse{ end, 3 + 3 * j, 5 + 4 * j }.drawArc(85_deg * j, 269_deg, 1, 0, ColorF{ U"#361521" });
			}
			Ellipse{ end, 15, 23 }.drawArc(-90_deg, 128_deg, 1.4, 0, hot.withAlpha(0.86 * flicker));
		}
		const ScopedRenderStates2D add{ BlendState::Additive };
		coals.draw(soft, { .scale = 6, .alpha = { 0.65, 0 }, .tint = hot });
		coals.draw({ .scaleY = { 3, 1 }, .tint = { ColorF{ U"#FFE782" }, hot }, .alignToVelocity = true });
	}
};

struct Petals
{
	ParticleSystem2D breeze;
	const Texture petal{ ParticleImage::Petal(64, { .width = 0.92, .bend = 0.26, .notch = 0.72 }) };
	const ColorF rose{ U"#F45289" }, blush{ U"#FFE6EB" };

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
		for (const auto& p : breeze.particles())
		{
			const double a = p.rotation, s = p.size;
			const double phase = 3 * t + p.age.count() * 1.7 + p.tag * 1_deg;
			const Vec2 c = p.pos + Vec2{ 54 * Math::Sin(phase), 38 * Math::Cos(phase * 0.72) };
			const double w = s * (0.12 + 0.44 * Abs(Math::Sin(phase)));
			const ColorF tint = rose.lerp(blush, 0.4 + 0.36 * Math::Cos(phase)).withAlpha(Min(1.0, (1 - p.progress()) * 5));
			petal.resized(3.2 * w, 2.5 * s).rotated(a).drawAt(c, Arg::top = tint, Arg::bottom = rose.withAlpha(tint.a));
		}
	}
};

struct Sigil
{
	ParticleSystem2D sparks, veil;
	GlowLayer2D glow{ { 1280, 720 }, GlowQuality::High };
	const Texture soft{ ParticleImage::SoftDot(96) };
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
	const Texture soft{ ParticleImage::SoftDot(96) };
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

	const SpriteSheet charms = MakeCharms();
	static constexpr SpriteSheetLayout flashes{ { 64, 64 }, 8, 2, 8 };
	const SpriteSheet glints{ ParticleImage::GenerateSheet(flashes, [](MutableImageView cell, const ParticleImage::SheetFrame& f)
	{
		ParticleImage::Sparkle(cell, { .color = ColorF{ 1, 0.94, 0.82 }, .rayPairs = 2 + f.variant,
			.width = 2.4 - 1.5 * f.progress, .angle = f.progress * 40_deg });
	}, { .variants = 2 }), flashes };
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

struct MoonJellies
{
	const Texture halo{ ParticleImage::SoftDot(128) }, bokeh{ ParticleImage::SoftRing(96, ParticleImage::SoftRingOptions::Bokeh()) };
	static constexpr SpriteSheetLayout clouds{ { 160, 160 }, 4, 1, 16 };
	const SpriteSheet dust{ ParticleImage::GenerateSheet(clouds, [](MutableImageView cell, const ParticleImage::SheetFrame& f)
	{
		ParticleImage::Dust(cell, { .count = 45, .grainSize = 0.024, .seed = uint64(f.index) });
	}), clouds };
	static constexpr SpriteSheetLayout layout{ { 112, 192 }, 8, 6, 8 };
	const SpriteSheet silk{ ParticleImage::WispSheet(layout, { .width = 0.77, .curl = 0.47 }), layout };
	ParticleSystem2D snow, lights;

	MoonJellies()
	{
		snow.restart(41).setEmitter(7_Hz, { .speed = { 24, 57 }, .direction = { -12_deg, 36_deg },
			.lifeTime = { 5, 12 }, .size = { 100, 256 }, .rotation = { 0, 360_deg }, .angularVelocity = { -0.35, 0.35 },
			.source = RectF{ -180, 100, 1580, 900 }, .tag = { 0, 3 } }).update(12s);
		lights.restart(52).setEmitter(12_Hz, { .speed = { 12, 60 }, .direction = { -24_deg, 18_deg },
			.lifeTime = { 3, 7 }, .size = { 6, 72 }, .source = RectF{ -30, 40, 1390, 980 } }).update(7s);
	}

	void update(int)
	{
		snow.update(1.0 / 120);
		lights.update(1.0 / 120);
	}

	void jelly(Vec2 pos, double size, double angle, ColorF hue, double t)
	{
		const double pulse = Math::Sin(t * 2.7);
		pos += Vec2{ 32 * Math::Sin(t), 13 * pulse + 43 * Math::Cos(0.44 * t) - 32 };
		const Transformer2D drift{ Mat3x2::Scale(size).rotated(angle + 0.1 * Math::Sin(t)).translated(pos) };
		const double w = 109 + 10 * pulse, h = 89 - 8 * pulse;
		const auto pearl = hue.lerp(ColorF{ 1 }, 0.55);
		halo.resized(555).drawAt(0, 0, hue.withAlpha(0.35));
		for (int i = -3; i <= 3; ++i)
		{
			const auto veil = silk.loopedAt(t + (i + 4) * 0.31, 30_Hz).flipped().mirrored(i > 0);
			const double length = 490 - 82 * Abs(i) + 24 * Math::Sin(t + i);
			veil.resized(108, length).drawAt(w * i * 0.21, 0.36 * length, (i % 2 ? hue : pearl).withAlpha(0.62));
		}

		const Ellipse bell{ 0, 0, w, h };
		bell.drawPie(-90_deg, 180_deg, hue.withAlpha(0.09), hue.withAlpha(0.48));
		bell.drawArc(-90_deg, 180_deg, 9, 1, hue.withAlpha(0), pearl.withAlpha(0.9));
		for (int i : step(3))
		{
			Ellipse{ 0, 0, w * (0.24 + 0.29 * i), h }.drawArc(-90_deg, 180_deg, 7, 0, hue.withAlpha(0), pearl.withAlpha(0.19));
		}
		Ellipse{ 0, 0, w, 19 }.draw(hue.withAlpha(0.1), hue.withAlpha(0.54)).drawFrame(1.5, pearl);
		for (int i : step(27))
		{
			const double a = i * 360_deg / 27;
			const Vec2 p{ w * Math::Cos(a), 19 * Math::Sin(a) };
			halo.resized(18).drawAt(p, pearl.withAlpha(0.66));
			const double edge = Abs(Math::Sin(a));
			if (edge > 0.1)
			{
				Ellipse{ p, 0.116 * w * edge, 5 + 2 * Math::Sin(11 * i + t) }.drawArc(90_deg, 180_deg, 2, 0, hue.withAlpha(0.32));
			}
		}
		dust[1].resized(220, 106).drawAt(0, -40, pearl);
	}

	void draw(double t)
	{
		const ColorF aqua{ U"#27F5E7" }, rose{ U"#FF5297" }, iris{ U"#855AFF" };
		const ScopedRenderStates2D add{ BlendState::Additive };
		halo.resized(1660, 1160).drawAt(936, -158, aqua.withAlpha(0.42));
		for (int i : step(12))
		{
			halo.resized(56 + i * 13, 1600).rotated(0.33 + i * 0.013).drawAt(306 + 81 * i, 0,
				aqua.withAlpha(0.05 + 0.04 * Math::Sin(t + i)));
		}
		lights.draw(bokeh, { .alpha = { { 0, 0 }, { 0.4, 0.19 }, { 1, 0 } }, .tint = { iris, aqua } });
		jelly({ 445, 569 }, 0.38, -0.28, iris, t + 3);
		jelly({ 1060, 228 }, 0.58, 0.31, aqua, t + 1.4);
		jelly({ 183, 315 }, 0.82, 0.22, iris, t + 2.8);
		jelly({ 960, 504 }, 0.74, -0.45, rose, t + 0.6);
		jelly({ 614, 280 }, 1.42, -0.22, ColorF{ U"#46ACFF" }, t);
		snow.draw(dust, { .alpha = { { 0, 0 }, { 0.3, 0.55 }, { 1, 0 } }, .tint = { aqua, ColorF{ 1 } } });
	}
};

struct PixelBurst
{
	// Work in logical pixels. A single nearest-neighbor pass enlarges the composite.
	static constexpr int Scale = 5;
	const RenderTexture pixels{ Size{ 1280 / Scale, 720 / Scale } };
	ParticleSystem2D clouds, sparks, shocks;
	const ColorF cream{ U"#FFF8BB" }, gold{ U"#FFCE39" }, orange{ U"#FF631A" }, red{ U"#DD2843" };
	const ColorF ash{ U"#784463" }, smoke{ U"#403359" }, ink{ U"#170F2E" };

	PixelBurst()
	{
		clouds.restart(51);
		sparks.restart(67);
	}

	void burst(Vec2 scenePos)
	{
		const Vec2 pos = scenePos / Scale;
		shocks.add({ .pos = pos, .lifeTime = 420ms });
		clouds.emit(34, pos, { .speed = { 17, 85 }, .lifeTime = { 0.64, 1.12 },
			.acceleration = { 0, -92 }, .size = { 7, 17 }, .rotation = { 0, 360_deg } });
		sparks.emit(124, pos, { .speed = { 60, 310 }, .lifeTime = { 0.32, 1.15 },
			.acceleration = { 0, 189 }, .size = { 0.7, 2.85 }, .tag = { 0, 4 } });
	}

	void update()
	{
		clouds.update(1.0 / 120);
		sparks.update(1.0 / 120);
		shocks.update(1.0 / 120);
	}

	void draw()
	{
		if (clouds.isEmpty() && sparks.isEmpty() && shocks.isEmpty()) { return; }
		{
			const ScopedRenderTarget2D target{ pixels.clear(ColorF{ 0, 0 }) };
			// Default2D preserves target alpha. Record coverage too so the smoke hides the background.
			const ScopedRenderStates2D blend{ BlendState::Default2D
				.sourceAlpha(BlendFactor::One).destinationAlpha(BlendFactor::OneMinusSourceAlpha) };
			for (const auto& p : shocks.particles())
			{
				const double u = p.progress(), expansion = EaseOutQuad(u);
				const Vec2 c = p.pos;
				Ellipse{ c, 106 * expansion, 18 * expansion }.drawFrame(2.5 * (1 - u), gold);
				for (int i : step(15))
				{
					const Vec2 v = Vec2{ 0, -1 }.rotated(2.4 * i + c.x);
					const Vec2 w = v.rotated90() * (11 * (1 - u));
					const Vec2 end = c + v * (expansion * (42 + i * 37 % 49));
					Triangle{ c - w, c + w, end }.draw(i % 2 ? orange : gold);
				}
			}
			// Merge the silhouettes before painting the illuminated curls.
			for (int pass : step(3))
			{
				for (const auto& p : clouds.particles())
				{
					const double u = p.progress();
					const double r = p.size * Min(1.0, 0.33 + 5 * u) * (1 - u * u);
					const Vec2 d = Vec2{ 0, r }.rotated(p.rotation + 6 * u);
					const Vec2 c = p.pos + 0.46 * d;
					if (pass == 0) { Circle{ c, r + 1 }.draw(ink); continue; }
					if (pass == 1) { Circle{ c, r }.draw(u < 0.46 ? red : smoke); continue; }
					Circle{ c.movedBy(0, -0.10 * r), r * 0.83 }.draw(u < 0.39 ? orange : ash);
					Circle{ c.movedBy(0, r * 0.16), r * 0.70 }.draw(u < 0.37 ? gold : u < 0.49 ? red : smoke);
					Circle{ c + 0.50 * d, 0.38 * r }.draw(u < 0.29 ? cream : u < 0.51 ? orange : ink);
					Circle{ c - 0.50 * d, 0.46 * r }.draw(u < 0.24 ? cream : u < 0.44 ? gold : smoke);
				}
			}
			for (const auto& p : sparks.particles())
			{
				const double s = p.size * (1 - p.progress());
				const Vec2 a = p.pos - p.velocity * (s * 0.017);
				Line{ a, p.pos }.draw(s, p.tag ? orange : ash);
				Circle{ p.pos, s * 0.71 }.draw(p.tag ? cream : ink);
			}
		}
		const ScopedRenderStates2D nearest{ SamplerState::ClampNearest };
		pixels.scaled(Scale).draw();
	}
};

struct InkSlash
{
	ParticleSystem2D cuts, stains, spray;
	const ColorF ink{ U"#161526" }, seal{ U"#E83A23" }, gold{ U"#E69E28" };
	const Texture drop{ ParticleImage::Blob(48, { .irregularity = 0.45 }) };
	static constexpr SpriteSheetLayout splats{ { 160, 160 }, 4, 2, 16 };
	const SpriteSheet marks{ ParticleImage::GenerateSheet(splats, [](MutableImageView cell, const ParticleImage::SheetFrame& f)
	{
		if (f.index == 0) { ParticleImage::Ink(cell, { .spikes = 17, .spread = 0.57 }); }
		else { ParticleImage::Dust(cell, { .count = 92, .grainSize = 0.010 * f.index, .seed = uint64(f.index) }); }
	}), splats };
	const Texture brush{ MakeBrush() };

	static Image MakeBrush()
	{
		Image image{ 1200, 320 };
		ParticleImage::Brush(image, { .width = 0.96, .bend = 0.75, .taper = 1, .dryness = 0.74 });
		return image;
	}

	InkSlash()
	{
		stains.restart(12);
		spray.restart(55);
	}

	// One parameter drives both the visible stroke and the point emitting droplets.
	static double sweep(const Particle2D& cut)
	{
		return 2 * EaseOutQuad(Min(1.0, cut.age.count() / 0.18)) - 1;
	}

	void slash(Vec2 pos, double angle, ColorF color)
	{
		cuts.add({ .pos = pos, .lifeTime = 1300ms, .color = color, .rotation = angle });
	}

	void update()
	{
		cuts.update(1.0 / 120);
		stains.update(1.0 / 120);
		spray.update(1.0 / 120);
		for (const auto& p : cuts.particles())
		{
			if (p.age >= 180ms) { continue; }
			// Follow the curved brush from left to right.
			const double x = sweep(p);
			const Vec2 tip = p.pos + Vec2{ 540 * x, 48 * (2 * x * x - 1) }.rotated(p.rotation);
			stains.emit(4, tip, { .speed = { 15, 168 }, .lifeTime = { 0.8, 1.5 }, .size = { 43, 168 },
				.color = p.color, .rotation = { 0, 360_deg }, .source = Circle{ 77 }, .tag = { 0, 7 } });
			spray.emit(19, tip, { .speed = { 130, 975 }, .direction = { p.rotation + 5_deg, p.rotation + 175_deg },
				.lifeTime = { 0.34, 1.12 }, .acceleration = { 0, 514 }, .size = { 0.7, 10.5 },
				.color = (int(p.age.count() * 120 + 0.5) % 4 == 0 ? gold : p.color), .source = Circle{ 37 } });
		}
	}

	void draw()
	{
		stains.draw(marks, { .scale = { 0.49, 1, EaseOutQuart }, .scaleY = 0.6, .alpha = { 1, 0, EaseInQuart } });
		for (const auto& p : cuts.particles())
		{
			const double width = 600 + 540 * sweep(p);
			const double alpha = 1 - EaseInQuart(p.progress());
			const Transformer2D pose{ Mat3x2::Rotate(p.rotation).translated(p.pos) };
			const auto part = brush(0, 0, width, 320);
			part.draw(-600, -160, p.color.withAlpha(alpha));
			part.resized(width, 47).draw(-605, -71, gold.withAlpha(alpha));
			part.resized(width, 16).draw(-591, -47, ColorF{ 1, alpha });
		}
		spray.draw(drop, { .scale = { 1, 0, EaseInQuad }, .scaleY = { 8, 1, EaseOutQuart },
			.alpha = { 1, 0, EaseInQuad }, .alignToVelocity = true });
	}
};

struct Splash
{
	ParticleSystem2D drops, foam, ripples;
	DefaultRNG rng{ 59 };
	const Texture wave{ ParticleImage::Shockwave(512, { .roughness = 0.43, .spray = 0.6 }) };
	const Texture spray{ ParticleImage::Blob(32, { .irregularity = 0.37 }) };
	const ColorF sea{ U"#008CE7" }, aqua{ U"#40F8FF" }, ice{ U"#DAFFFF" };
	static constexpr double dt = 1.0 / 120, gravity = 1640;

	Splash()
	{
		foam.restart(37);
	}

	void burst(Vec2 center)
	{
		ripples.add({ .pos = center, .lifeTime = 1s, .size = 1160, .color = aqua, .tag = 1 });
		foam.emit(68, center, { .speed = { 42, 410 }, .direction = { -80_deg, 80_deg },
			.lifeTime = { 0.18, 0.54 }, .acceleration = { 0, 680 }, .size = { 6, 28 }, .source = Line{ -75, 0, 75, 0 } });
		for (uint32 i = 0; i < 304; ++i)
		{
			// Pick a flight time in whole steps. Return to the same height on the last one.
			const double speed = (i < 22 ? i * 39.0 - 410 : Random(-505.0, 505.0, rng));
			const int ticks = Random(83, 176, rng) - int(Abs(speed) / 12);
			const double life = ticks * dt;
			const Vec2 v{ speed, -gravity * life * 0.5 };
			drops.add({ .pos = center + RandomVec2(RectF{ -52, -21, 104, 42 }, rng), .velocity = v,
				.acceleration = { 0, gravity }, .lifeTime = Duration{ life },
				.size = (i < 22 ? Random(11.0, 18.0, rng) : Random(1.0, 5.5, rng)), .tag = (i < 22 ? 1u : 0u) });
		}
	}

	void update()
	{
		ripples.update(dt);
		foam.update(dt);
		// Read the last live step before update() removes each returning drop.
		for (const auto& p : drops.particles())
		{
			if (p.size < 5.25 || (p.lifeTime - p.age).count() > 1.5 * dt) { continue; }
			const Vec2 hit = p.pos + p.velocity * dt + p.acceleration * (0.5 * dt * dt);
			ripples.add({ .pos = hit, .lifeTime = 620ms, .size = 80 + 8 * p.size, .color = ice });
			foam.emit(13, hit, { .speed = { 155, 432 }, .direction = { -65_deg, 65_deg },
				.lifeTime = { 0.17, 0.29 }, .acceleration = { 0, gravity }, .size = { 3, 15 } });
		}
		drops.update(dt);
	}

	void draw()
	{
		for (const auto& p : ripples.particles())
		{
			const double u = p.progress(), w = 8 + p.size * EaseOutQuad(u);
			if (p.tag) { wave.resized(w, w * 0.24).drawAt(p.pos, ColorF{ 1, 1 - u }); }
			Ellipse{ p.pos, w * 0.45, w * 0.073 }.drawFrame((1 - u) * 4, p.color.withAlpha(0.68 * (1 - u)));
		}
		for (const auto& p : drops.particles())
		{
			// Trace each thick jet backwards along its actual ballistic path.
			const double r = p.size * (1 - 0.55 * p.progress());
			if (p.tag && p.progress() < 0.72 && p.age.count() > 0)
			{
				const double strength = 1 - p.progress() / 0.72, span = Min(p.age.count(), strength * 0.99);
				Vec2 a = p.pos, b = p.pos;
				ColorF tint = ice;
				for (int j = 0; j <= 16; ++j)
				{
					const double u = j / 16.0, back = span * u;
					const Vec2 pos = p.pos - p.velocity * back + p.acceleration * (0.5 * back * back);
					const double width = r * (0.82 * (1 - u) + (4 * u * u - 0.38 * Math::Sin(7 * u)) * strength);
					const Vec2 d = (p.velocity - p.acceleration * back).normalized().rotated90() * width;
					const ColorF blue = aqua.lerp(sea, u).withAlpha(1 - u * u);
					if (j) { Quad{ a, b, pos - d, pos + d }.draw(tint, ice.withAlpha(0.48 * tint.a), ice.withAlpha(0.48 * blue.a), blue); }
					a = pos + d; b = pos - d; tint = blue;
				}
			}
			Circle{ p.pos, r }.draw(Arg::top = ColorF{ 1 }, Arg::bottom = aqua);
			if (r > 9) { Circle{ p.pos.movedBy(-0.32 * r, -0.24 * r), r * 0.48 }.draw(); }
		}
		foam.draw(spray, { .scale = { 1, 0.2 }, .scaleY = { 2, 1 }, .tint = { ice, aqua }, .alignToVelocity = true });
	}
};

struct CombatText
{
	const Font font{ FontMethod::MSDF, 64, 12, Typeface::ChangaOne_Italic };
	const Texture impact{ ParticleImage::Star(512, { .points = 13, .innerRadius = 0.57,
		.bulge = 0.12, .tipRoundness = 0, .valleyRoundness = 0, .roughness = 0.58 }) };
	const Texture glint{ ParticleImage::Star(48, { .points = 4, .bulge = -0.83, .tipRoundness = 0 }) };
	const ColorF gold{ U"#FFBF24" }, red{ U"#F52E3E" }, mint{ U"#31F9A7" }, ink{ U"#201132" };
	ParticleSystem2D damage, recovery, sparks;

	CombatText() { sparks.restart(35); }

	void show(Vec2 pos, uint32 amount, bool heal = false)
	{
		// Keep the actual number in the particle, independent of its storage index.
		auto& numbers = heal ? recovery : damage;
		numbers.add({ .pos = pos, .velocity = { 0, -365 }, .acceleration = { 0, 306 },
			.lifeTime = 1200ms, .size = heal ? 68.0 : 88.0, .rotation = heal ? 0 : -9_deg, .tag = amount });
		sparks.emit(32, pos, { .speed = { 90, 405 }, .lifeTime = { 0.36, 0.91 }, .acceleration = { 0, -170 },
			.size = { 8, 38 }, .color = heal ? mint : gold, .angularVelocity = { -5, 5 } });
	}

	void update()
	{
		damage.update(1.0 / 120);
		recovery.update(1.0 / 120);
		sparks.update(1.0 / 120);
	}

	void draw()
	{
		sparks.draw(glint, { .scale = { 1, 0, EaseInQuad }, .tint = { Palette::White, ColorF{ 1, 0.6 } } });
		for (bool heal : { false, true })
		{
			for (const auto& p : (heal ? recovery : damage).particles())
			{
				const double t = p.progress();
				const double pop = 1 - Math::Saturate(t * 4);
				const double size = p.size * (1 + 0.51 * pop * pop);
				const Transformer2D pose{ Mat3x2::Rotate(p.rotation).translated(p.pos) };
				const ScopedColorMul2D fade{ ColorF{ 1, 1 - EaseInQuart(t) } };
				if (!heal && t < 0.64)
				{
					const double w = 4.3 * size * (1 - EaseInQuart(t / 0.64));
					impact.resized(w, 0.65 * w).drawAt(0, 5, red);
					impact.resized(w * 0.88, 0.56 * w).drawAt(0, 0, gold);
				}
				const auto style = TextStyle::RoundOutlineShadow(0, size * 0.065, ink, { 0, size * 0.085 }, ink);
				const TextEffect::VerticalGradient fill{ Palette::White, heal ? mint : gold, 0.45, 0.67 };
				font(heal ? U"+" : U"", p.tag).drawAt(style, size, Vec2{ 0, 0 }, fill);
			}
		}
	}
};

// Gallery only. Replace these automatic triggers with game events.
void Trigger(PixelBurst& fx, int tick)
{
	constexpr Vec2 centers[]{ { 640, 395 }, { 365, 430 }, { 900, 320 }, { 600, 345 } };
	tick += 22;
	if (tick >= 0 && tick % 60 == 0) { fx.burst(centers[(tick / 60) % 4]); }
}

void Trigger(InkSlash& fx, int tick)
{
	tick += 216;
	if (tick % 90) { return; }
	const bool red = (tick % 180 != 0);
	const double angle = (red ? 201_deg : -26_deg) + 0.095 * Math::Sin(tick);
	fx.slash({ 640, 377 }, angle, red ? fx.seal : fx.ink);
}

void Trigger(Splash& fx, int tick)
{
	if ((tick + 35) % 106 == 0)
	{
		fx.burst({ 640 + 165 * Math::Sin(tick * 0.021), 515 + 9 * Math::Cos(tick * 0.024) });
	}
}

void Trigger(CombatText& fx, int tick)
{
	tick += 276;
	if (tick % 46) { return; }
	const int i = (tick / 46) % 3;
	fx.show({ 310 + 330 * i, 490 - 90 * (i == 1) }, 128 + uint32(tick * 53 % 840), i == 1);
}

template <class Effect>
struct Repeating
{
	Effect effect;

	Repeating()
	{
		for (int i = -180; i <= 0; ++i) { update(i); }
	}

	void update(int tick)
	{
		effect.update();
		Trigger(effect, tick);
	}

	void draw(double) { effect.draw(); }
};

void Main()
{
	Window::Resize(1280, 720);
	Scene::Configure(SceneConfig::Fixed({ 1280, 720 }));

	// Only the preview owns a background. Each study draws over the caller's scene.
	struct Preview { Input key; StringView name; ColorF top, bottom; };
	const Preview previews[]{
		{ Key1, U"Hanabi", ColorF{ U"#02051A" }, ColorF{ U"#26356A" } },
		{ Key2, U"Prism", ColorF{ U"#050A29" }, ColorF{ U"#210D41" } },
		{ Key3, U"Ember", ColorF{ U"#263557" }, ColorF{ U"#070918" } },
		{ Key4, U"Petals", ColorF{ U"#76C9E5" }, ColorF{ U"#FFF0D8" } },
		{ Key5, U"Sigil", ColorF{ U"#040219" }, ColorF{ U"#071536" } },
		{ Key6, U"Current", ColorF{ U"#03051A" }, ColorF{ U"#09142B" } },
		{ Key7, U"Sweet Comet", ColorF{ U"#433489" }, ColorF{ U"#FA9DC7" } },
		{ Key8, U"Moon Jellies", ColorF{ U"#083461" }, ColorF{ U"#07082A" } },
		{ KeyP, U"Pixel Burst", ColorF{ U"#15122E" }, ColorF{ U"#352046" } },
		{ KeyI, U"Ink Slash", ColorF{ U"#FFFAE9" }, ColorF{ U"#EDD8AD" } },
		{ KeyS, U"Splash", ColorF{ U"#081342" }, ColorF{ U"#245CAB" } },
		{ KeyD, U"Combat Text", ColorF{ U"#241535" }, ColorF{ U"#643562" } },
	};
	constexpr int count = static_cast<int>(std::size(previews));
	std::variant<Hanabi, Prism, Ember, Petals, Sigil, Current, SweetComet, MoonJellies,
		Repeating<PixelBurst>, Repeating<InkSlash>, Repeating<Splash>, Repeating<CombatText>> scene;
	FixedStepClock clock{ 120_Hz };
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
			if (previews[i].key.down()) { next = i; tour = false; }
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
			case 7: scene.emplace<MoonJellies>(); break;
			case 8: scene.emplace<Repeating<PixelBurst>>(); break;
			case 9: scene.emplace<Repeating<InkSlash>>(); break;
			case 10: scene.emplace<Repeating<Splash>>(); break;
			case 11: scene.emplace<Repeating<CombatText>>(); break;
			}
		}
		Window::SetTitle(U"ParticleSystem2D  /  ", previews[index].name, tour ? U"   ·   Tour" : U"", paused ? U"   ·   Paused" : U"");
		const int steps = paused ? int(KeyRight.down()) : clock.advance().count;
		Scene::Rect().draw(Arg::top = previews[index].top, Arg::bottom = previews[index].bottom);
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

	FixedStepClock clock{ 120_Hz };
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

## Particle flow fields

Compare four motion rules at the same fixed time step. Each callback in
`Fields::step()` receives the particle before it moves and the time `h` it
will actually travel. Here `time` is the end of the tick, so `time - h`
also gives the correct start time for a particle born partway through it.

### Run

1. Run this third program on its own. The four panels start after six seconds
   of simulated motion. Watch the source of the sparks move back and forth.
2. Press **Space** to pause. Tap **Right** to advance by 1/120 s per press.
   Press **Space** again to resume.
3. To compare wind with constant acceleration, replace the entire
   `sparks.updateWithVelocity(...)` call with `sparks.update(sparkSource(), Dt);`
   and run again. Keep the emitter, seed and drawing settings unchanged.

### Expected results

- **Water** follows the background contours. The midpoint sample helps the
  dots turn through tight bends. The short lines show their current velocity.
- **Luminous mist** rises through changing eddies. Nearby particles share the
  same wind even when they were born at different times.
- **Embers** keep some of their launch speed as they bend toward the wind.
  The strokes follow their direction of travel. With ordinary `update()`
  the sparks fan out on ballistic paths.
- **Attraction** curves a gold stream around the moving ring using a damped
  spring. It uses no noise.
- Pausing freezes the emitters, the moving ring and the particles together.

### Complete Main.cpp

```cpp
# include <Siv3D.hpp>

constexpr Size Panel{ 298, 440 };
constexpr double Dt = (1.0 / 120);

Texture MakeContours(const PerlinNoise& noise)
{
	Image image{ Panel };
	noise.batchOctaveMean(image.begin(), Panel, 0, 0, 1.0 / 110, 1.0 / 110, { 3, 0.35 }, [](double n)
	{
		const double line = Math::Saturate(1 - 16 * std::abs(std::remainder(12 * n, 1.0)));
		return ColorF{ 0.018, 0.10 + 0.085 * line + 0.05 * n, 0.16 + 0.08 * line + 0.1 * n }.toColor();
	});
	return Texture{ image };
}

struct Fields
{
	const PerlinNoise current{ 42 }, plume{ 19 }, wind{ 54 };
	ParticleSystem2D water, mist, sparks, orbit;
	double time = 0;

	Fields()
	{
		water.restart(11).setEmitter(360_Hz, { .speed = 0, .lifeTime = { 2.0, 3.6 }, .size = { 0.8, 1.6 },
			.source = RectF{ -30, -30, Panel.x + 60, Panel.y + 60 } });
		mist.restart(12).setEmitter(440_Hz, { .speed = 0, .lifeTime = { 4.0, 5.8 }, .size = { 0.6, 1.6 },
			.source = RectF{ 0, 0, 86, 46 } }).setEmitterPos({ 106, 430 });
		sparks.restart(13).setEmitter(230_Hz, { .speed = { 290, 820 }, .direction = { -20_deg, 20_deg },
			.lifeTime = { 1.6, 4.6 }, .acceleration = { 0, 148 }, .size = { 0.8, 2.6 }, .source = Circle{ 14 } });
		orbit.restart(14).setEmitter(360_Hz, { .speed = { 190, 255 }, .direction = { 75_deg, 105_deg },
			.lifeTime = { 2.4, 3.3 }, .size = { 0.7, 1.8 }, .source = Circle{ 9 } }).setEmitterPos({ 94, 42 });
		for (int i = 0; i < 720; ++i) { step(); }
	}

	Vec2 sparkSource() const { return { 86 + 46 * std::sin(1.6 * time), 399 }; }
	Vec2 center() const { return { 149 + 52 * std::sin(time * 1.6), 224 + 57 * std::cos(time * 1.1) }; }

	void step()
	{
		time += Dt;

		// Sample halfway along the predicted step to follow tight bends.
		const auto flow = [&](Vec2 pos)
		{
			return current.octaveMeanWithGradient(pos / 110, { 3, 0.35 }).curl2D() * 108;
		};
		water.updateWithVelocity([&](const Particle2D& p, double h)
		{
			return flow(p.pos + flow(p.pos) * (h * 0.5));
		}, Dt);

		// A particle born during this tick starts at time - h.
		mist.updateWithVelocity([&](const Particle2D& p, double h)
		{
			const Vec2 q = p.pos / 128;
			const auto s = plume.octaveMeanWithGradient(q.x, q.y, (time - h) * 0.28, { 3, 0.34 });
			return Vec2{ 0, -106 } + s.curl2D() * 104;
		}, Dt);

		// Preserve some incoming velocity. The emitter's gravity acts after this.
		sparks.updateWithVelocity(sparkSource(), [&](const Particle2D& p, double h)
		{
			const Vec2 q = p.pos / 128;
			const auto s = wind.octaveMeanWithGradient(q.x, q.y, (time - h) * 0.28, { 3, 0.34 });
			const Vec2 target = Vec2{ 83, -86 } + s.curl2D() * 104;
			return p.velocity.lerp(target, 1 - std::exp(-2.1 * h));
		}, Dt);

		// A moving spring with damping needs no noise.
		const Vec2 attractor = center();
		orbit.updateWithVelocity([&](const Particle2D& p, double h)
		{
			return (p.velocity + (attractor - p.pos) * (12 * h)) * std::exp(-1.3 * h);
		}, Dt);
	}
};

void Main()
{
	Window::Resize(1280, 610);
	Scene::Configure(SceneConfig::Fixed({ 1280, 610 }));
	Scene::SetBackground(Color{ 13, 22, 34 });
	const Font title{ 29, Typeface::Heavy }, label{ 20, Typeface::Bold }, note{ 16, Typeface::Medium };
	Fields f;
	const Texture contours = MakeContours(f.current), dot{ ParticleImage::SoftDot(64) };
	const ParticleCurve<ColorF> mistTint{ { 0, ColorF{ 0.12, 0.74, 1 } }, { 0.57, ColorF{ 0.95, 0.24, 0.94 } } };
	FixedStepClock clock{ 120_Hz };
	bool paused = false;

	while (System::Update())
	{
		if (KeySpace.down()) { paused = !paused; }
		const int steps = paused ? int(KeyRight.down()) : clock.advance().count;
		for (int i = 0; i < steps; ++i) { f.step(); }

		title(U"Particle flow fields").draw(20, 13);
		note(U"120 Hz     /     Space   ", paused ? U"Resume     /     Right   Step" : U"Pause")
			.draw(Anchor::TopRight, 1260, 25, ColorF{ 0.71, 0.78, 0.86 });
		const auto caption = [&](int x, StringView name, StringView rule, ColorF color)
		{
			label(name).draw(x, 66);
			Circle{ x + 6, 576, 4 }.draw(color);
			note(rule).draw(x + 20, 564, color);
		};
		caption(20, U"Water", U"Steady flow along contours", ColorF{ U"#76E7DA" });
		caption(334, U"Luminous mist", U"Rising through moving eddies", ColorF{ U"#DDB1FB" });
		caption(648, U"Embers", U"Wind, drag and gravity", ColorF{ U"#FFB16B" });
		caption(962, U"Attraction", U"Moving center and damping", ColorF{ U"#FFE992" });
		{
			const ScopedViewport2D view{ 20, 106, Panel };
			contours.draw();
			for (const auto& p : f.water.particles())
			{
				const double a = Math::Saturate(7 * Min(p.progress(), 1 - p.progress()));
				Line{ p.pos - p.velocity * 0.12, p.pos }.draw(p.size, ColorF{ 0.1, 0.7, 1, 0 }, ColorF{ 0.32, 1, 0.86, a });
				Circle{ p.pos, p.size }.draw(ColorF{ 0.8, 1, 1, a });
			}
		}
		{
			const ScopedViewport2D view{ 334, 106, Panel };
			Rect{ Panel }.draw(Arg::top = ColorF{ U"#12102B" }, Arg::bottom = ColorF{ U"#081B38" });
			const ScopedRenderStates2D blend{ BlendState::Additive };
			f.mist.draw(dot, { .scale = 28, .alpha = { 0.088, 0 }, .tint = mistTint });
			f.mist.draw(dot, { .scale = 4.8, .alpha = { 0.81, 0, EaseInQuad }, .tint = mistTint });
		}
		{
			const ScopedViewport2D view{ 648, 106, Panel };
			Rect{ Panel }.draw(Arg::top = ColorF{ U"#100E20" }, Arg::bottom = ColorF{ U"#390F1A" });
			const ScopedRenderStates2D blend{ BlendState::Additive };
			dot.resized(440, 270).drawAt(f.sparkSource(), ColorF{ 1, 0.29, 0.04, 0.47 });
			dot.resized(150, 21).drawAt(f.sparkSource(), ColorF{ 1, 0.76, 0.23 });
			f.sparks.draw(dot, { .scale = 12, .alpha = { 0.35, 0 }, .tint = ColorF{ 1, 0.22, 0.02 } });
			f.sparks.draw({ .scaleY = { 7, 1 }, .tint = { ColorF{ 1, 0.82, 0.32 }, ColorF{ 1, 0.12, 0.02 } },
				.alignToVelocity = true });
		}
		{
			const ScopedViewport2D view{ 962, 106, Panel };
			Rect{ Panel }.draw(Arg::top = ColorF{ U"#0E1626" }, Arg::bottom = ColorF{ U"#1E1927" });
			const ScopedRenderStates2D blend{ BlendState::Additive };
			const ColorF gold{ 1, 0.74, 0.17 };
			f.orbit.draw(dot, { .scale = 14, .alpha = { 0.1, 0 }, .tint = gold });
			f.orbit.draw({ .scaleY = { 9, 1 }, .tint = { gold, ColorF{ 1, 0.32, 0.1 } }, .alignToVelocity = true });
			dot.resized(95).drawAt(f.center(), gold);
			Circle{ f.center(), 6 }.draw();
			Circle{ f.center(), 15 }.drawFrame(1.5, gold);
		}
	}
}
```
