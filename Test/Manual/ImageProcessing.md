# CPU sprite materials

Check independent writes to a single sprite sheet, transparent edges, color
ramps and animation on contrasting backgrounds. The program builds all
materials once, without reading any files.

## Run

Run this program and watch the last column for several loops. For a fixed
comparison use `python3 app-dev/run.py Test/Manual/ImageProcessing.md --fixed-fps 60 --capture 0,30,60`
on Apple Silicon, or use `python` in a VS x64 developer shell on Windows.

## Expected results

The upper and lower rows show identical textures on cream and navy.
Each large sprite has a reduced, rotating copy beneath it. From left to right:

1. The irregular rounded star has a white rim, a soft shadow and a highlight.
2. Violet smoke and the adjacent luminous cloud share the same density field.
3. A turquoise shock wave breaks into uneven arcs with a transparent center.
4. The flame bends from side to side. Its first and last positions join smoothly.
   The large flame repeats after one second. The small copies keep turning.

Look for dark fringes around white edges, unrelated colors leaking from
adjacent cells, or rectangular cutoffs around the soft materials.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

namespace IP = ImageProcessing;

constexpr SpriteSheetLayout Sheet{ { 160, 160 }, 4, 4, 4 };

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

Texture MakeSheet()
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
	return Texture{ atlas, IP::GenerateMipmaps(atlas, Sheet) };
}

void Main()
{
	Window::Resize(1000, 520);
	const Texture sheet = MakeSheet();
	while (System::Update())
	{
		const double t = Scene::Time();
		for (int row = 0; row < 2; ++row)
		{
			const int top = row * 260;
			Rect{ 0, top, 1000, 260 }.draw(row ? Color{ 22, 25, 49 } : Color{ 255, 245, 228 });
			for (int i = 0; i < 5; ++i)
			{
				const int index = (i == 4 ? 4 + (static_cast<int>(t * 12) % 12) : i);
				const auto sprite = sheet(Sheet.region(index));
				sprite.drawAt(100 + i * 200, top + 104);
				sprite.scaled(0.31).rotated(t * 1.4).drawAt(100 + i * 200, top + 213);
			}
		}
	}
}
```
