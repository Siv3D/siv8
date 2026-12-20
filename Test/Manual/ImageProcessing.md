# Sprite materials and animation

Compare the same generated sprites on contrasting backgrounds, then inspect
moving edges at small sizes. No external artwork is needed.

## Run

Run the program for several seconds. For a fixed comparison use
`python3 app-dev/run.py Test/Manual/ImageProcessing.md --fixed-fps 60 --capture 0,30,60,120`
on Apple Silicon, or use `python` in a VS x64 developer shell on Windows.
View the captures at 100% so each image pixel occupies one display pixel.

## Expected results

- The two large rows share the same five sprites. Check the white rim and
  highlight of the rounded star, matching detail in the smoke and embers,
  the broken ring and the flame. The flame loops once per second, without
  jumping as its twelve frames cross three rows.
- Each group below shows widths of 8, 12, 16, 24, 32 and 64 pixels. The
  sprites move and rotate together. The background switches every two
  seconds. Compare the bright points on the rim and ring while they move.
  The 160 / 4 row runs out of independent mips at 40 pixels. Look for
  steadier edges with 160 / 16 and 64 / 8, especially at the smallest sizes.
  The nearest row intentionally shows harder steps.
- The last strip mixes static images and flames from a single sheet.
  Some flames loop at 12 Hz, others play once over their individual lifetimes.
  Check the overlapping translucent edges for dark fringes and unrelated colors.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

namespace IP = ImageProcessing;

constexpr SpriteSheetLayout Sheet{ { 160, 160 }, 4, 4, 16 };

void MakeStar(MutableImageView dst)
{
	LineString knots;
	const auto corner = [](int k) { return Vec2{ 0, (k % 2 ? -33.0 : -62.0) }.rotated(k * 36_deg); };
	for (int i = 0; i < 10; ++i)
	{
		const Vec2 a = corner(i), b = corner(i + 1);
		const Vec2 edge = b - a;
		knots << a << (a.lerp(b, 0.5) + Vec2{ edge.y, -edge.x }.setLength(5));
	}
	const auto smooth = Spline2D::FromCatmullRom(knots, CloseRing::Yes).toLineStringAdaptive(0.2);
	const auto outline = Geometry2D::JitterClosed(smooth, { .seed = 42, .roughness = 0.45, .segmentLength = 4 });
	const Image mask = IP::ShapeMask(outline, dst.size());
	Image rim = IP::DilateAlpha(mask, 4);
	Image shadow = IP::Tint(rim, Color{ 93, 37, 94, 120 });
	IP::GaussianBlur(shadow, shadow, 8);
	dst.fill(Color{ 0, 0 });
	IP::SourceOver(shadow, dst, { 0, 5 });
	IP::SourceOver(rim, dst);

	const ColorGradient candy{
		{ 0.12, Color{ 255, 240, 142 } }, { 0.56, Color{ 255, 140, 93 } }, { 0.85, Color{ 235, 67, 122 } }
	};
	Image body{ dst.size(), Arg::generator0_1 = [&](Vec2 uv)
	{
		const Vec2 d = (uv - Vec2{ 0.466, 0.277 }).rotated(-0.36) * Vec2{ 38, 17 };
		const double spot = (uv - Vec2{ 0.424, 0.36 }).length();
		const double glint = Clamp(Max(1.1 - d.length(), (0.018 - spot) * 42) * 5, 0.0, 1.0);
		return candy(uv.y).lerp(ColorF{ 1 }, glint).toColor();
	} };
	IP::MultiplyAlpha(body, body, mask);
	IP::SourceOver(body, dst);
}

Image MakeSheet()
{
	Image atlas{ Sheet.size(), Color{ 0, 0 } };
	const auto cell = [&](int i) { return atlas(Sheet.region(i)); };
	MakeStar(cell(0));

	const PerlinNoise noise{ 851 };
	const ColorGradient smoke{
		{ 0, ColorF{ 0.36, 0.26, 0.52, 0 } }, { 0.4, ColorF{ 0.42, 0.32, 0.64, 0.68 } },
		{ 0.8, ColorF{ 0.84, 0.77, 0.98, 0.94 } }, { 1, ColorF{ 1 } }
	};
	const ColorGradient ember{
		{ 0, ColorF{ 0.9, 0.1, 0.1, 0 } }, { 0.26, ColorF{ 0.98, 0.12, 0.04, 0.65 } },
		{ 0.53, ColorF{ 1, 0.49, 0.04 } }, { 0.76, ColorF{ 1, 0.89, 0.24 } }, { 1, ColorF{ 1, 1, 0.88 } }
	};
	Grid<float> density{ Sheet.cellSize };
	IP::Generate0_1(density, [&](Vec2 uv)
	{
		const Vec2 p = uv * 2 - Vec2{ 1, 1 };
		const Vec2 q = p * 2.1;
		const Vec2 bend{ noise.noise(q), noise.noise(q + Vec2{ 3, 8 }) };
		const double n = noise.octaveNoiseNormalized(q + bend * 0.75, { 5 });
		return (0.88 - p.length() + n * 1.24) * Clamp((0.98 - p.length()) * 5, 0.0, 1.0);
	});
	IP::Colorize(density, cell(1), smoke);
	IP::Colorize(density, cell(2), ember);

	IP::Generate0_1(cell(3), [&](Vec2 uv)
	{
		const Vec2 p = uv * 2 - Vec2{ 1, 1 };
		const double n = noise.octaveNoiseNormalized(p * 4.0, { 3 });
		const double r = p.length() + n * 0.13;
		const double edge = Abs(r - 0.70);
		const double a = Clamp((0.045 + n * 0.33 - edge) * 40, 0.0, 1.0);
		const double core = Clamp(1 - edge * 14, 0.0, 1.0);
		const double spray = Clamp((0.028 - Abs(r - 0.83) - n * 0.16) * 29, 0.0, 0.8);
		return ColorF{ core * 0.7, 0.68 + core * 0.32, 0.91, Max(a, spray) }.premultiplied().toColor();
	});

	IP::BlurWorkspace work;
	for (int i = 0; i < 12; ++i)
	{
		const double angle = (i * 30_deg);
		// A circular offset makes the noise continuous across the loop seam.
		const Vec2 offset = Vec2{ 0.52, 0 }.rotated(angle);
		IP::Generate0_1(density, [&](Vec2 uv)
		{
			const Vec2 p = uv * 2 - Vec2{ 1, 1 };
			const double h = (0.84 - p.y) / 1.74;
			const double wave = Math::Sin(angle - 7 * h) * h * 0.28;
			const double n = noise.octaveNoiseNormalized(p * Vec2{ 3.8, 1.6 } + offset, { 4 });
			const double x = (p.x - wave + n * 0.35);
			const double base = (1 - Vec2{ x * 2.0, (p.y - 0.36) * 2.1 }.length());
			const double tip = (1.04 - h - Abs(x) * 1.85 + n * 0.56);
			const double taper = Clamp((h - x * x * 0.85) * 10, 0.0, 1.0);
			return Max(base * 1.3, tip * taper) * Clamp((1 - h) * 7, 0.0, 1.0);
		});
		const auto frame = cell(4 + i);
		IP::Colorize(density, frame, ember);
		IP::GaussianBlur(frame, frame, 2, ImageBorder::Transparent, IsAlphaPremultiplied::Yes, &work);
	}
	return atlas;
}

void DrawParticles(const ParticleSystem2D& particles, const SpriteSheet& sheet, const SpriteSheet& flame)
{
	auto sprite = sheet[0];
	const double ratio = sprite.size.y / sprite.size.x;
	for (const auto& p : particles.particles())
	{
		const double life = p.progress();
		if (p.tag < 4)
		{
			sprite.uvRect = sheet.uvRect(p.tag);
		}
		else
		{
			const int frame = (p.tag == 4) ? flame.loopedIndexAt(p.age, 12_Hz) : flame.indexAtProgress(life);
			sprite.uvRect = flame.uvRect(frame);
		}
		sprite.size = Float2{ p.size, p.size * ratio };
		sprite.drawAt(p.pos, ColorF{ 1.0, Math::Sin(life * 180_deg) });
	}
}

void Main()
{
	Window::Resize(1280, 820);
	Scene::Configure(SceneConfig::Fixed({ 1280, 820 }));
	const Font label{ 16, Typeface::Medium }, title{ 21, Typeface::Heavy };
	const Color navy{ 22, 25, 49 }, cream{ 255, 245, 228 }, accent{ 131, 224, 230 };
	constexpr SpriteSheetLayout Narrow{ { 160, 160 }, 4, 4, 4 };
	constexpr SpriteSheetLayout Small{ { 64, 64 }, 4, 4, 8 };
	const Image atlas = MakeSheet();
	const SpriteSheet sheet{ atlas, Sheet };
	const SpriteSheet narrow{ IP::ResizeSpriteSheet(atlas, Sheet, Narrow), Narrow };
	const SpriteSheet small{ IP::ResizeSpriteSheet(atlas, Sheet, Small), Small };
	const auto flame = sheet.clip(4, 12);
	const auto smallFlame = small.clip(4, 12);
	const SpriteSheet rows[]{ narrow, sheet, small, narrow };
	const SpriteSheet loops[]{ narrow.clip(4, 12), flame, smallFlame, narrow.clip(4, 12) };
	constexpr StringView methods[]{ U"160 / 4", U"160 / 16", U"64 / 8", U"160 / 4" };
	constexpr StringView names[]{ U"Star", U"Smoke", U"Embers", U"Shock wave", U"Flame" };
	constexpr int widths[]{ 8, 12, 16, 24, 32, 64 };
	constexpr int offsets[]{ -95, -71, -45, -15, 21, 75 };

	ParticleSystem2D particles{ 128 };
	particles.restart(42).setEmitter(32_Hz, { .speed = 16, .direction = 0, .lifeTime = { 1.4, 2.6 },
		.size = { 32, 64 }, .source = Line{ 206, 793, 1244, 793 }, .tag = { 0, 5 } }).update(3s);

	while (System::Update())
	{
		const double t = Scene::Time();
		Scene::Rect().draw(navy);
		Rect{ 0, 202, 1280, 160 }.draw(cream);
		title(U"Sprite sheet").draw(24, 12, accent);
		label(U"160 px").draw(24, 112, cream);
		label(U"160 px").draw(24, 272, navy);
		const auto fire = flame.loopedAt(t, 12_Hz);
		for (int i : step(5))
		{
			const int x = 290 + 218 * i;
			label(names[i]).drawAt(x, 26, cream);
			const auto sprite = (i == 4) ? fire : sheet[i];
			sprite.drawAt(x, 122);
			sprite.drawAt(x, 282);
		}

		const bool light = (static_cast<int>(t / 2) % 2 != 0);
		const Color ink = light ? navy : cream;
		Rect{ 0, 362, 1280, 354 }.draw(light ? cream : navy);
		label(U"Cell / padding").draw(24, 376, ink);
		for (int i : step(5))
		{
			for (int k : step(6))
			{
				label(widths[k]).drawAt(290 + 218 * i + offsets[k], 386, ink);
			}
		}
		for (int row : step(4))
		{
			const int y = 445 + row * 76;
			label(methods[row]).draw(24, y - 10, ink);
			label(row == 3 ? U"Nearest" : U"Linear").draw(109, y - 10, ink);
			const ScopedRenderStates2D sampler{ row == 3 ? SamplerState::ClampNearest : SamplerState::ClampLinear };
			for (int i : step(5))
			{
				const auto sprite = (i == 4) ? loops[row].loopedAt(t, 12_Hz) : rows[row][i];
				for (int k : step(6))
				{
					const int x = 290 + 218 * i + offsets[k];
					sprite.resized(widths[k]).rotated(0.55 * t).drawAt(x + 3.5 * Math::Sin(1.5 * t), y + 0.375);
				}
			}
		}
		Rect{ 0, 716, 1280, 104 }.draw(Color{ 12, 15, 35 });
		title(U"Particles").draw(24, 742, accent);
		label(U"64 / 8    Linear").draw(24, 774, cream);
		particles.update();
		DrawParticles(particles, small, smallFlame);
	}
}
```
