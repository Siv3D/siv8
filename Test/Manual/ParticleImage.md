# Particle materials

A sheet of 24 procedural designs, including six loops. The second view draws
one simulation six times to isolate the effect of changing the artwork.

## Run

Build the program below. The view changes every four seconds. Use **1** for
the sheet, **2** for motion, **3** for small sizes, **0** to resume the tour,
**B** to switch the background, **Space** to
pause, and **Right** for a single step while paused. For a fixed comparison,
run `python3 app-dev/run.py Test/Manual/ParticleImage.md --fixed-fps 60 --capture 0,55,60,300,510,660`
on Apple Silicon, or use `python` in a VS x64 developer shell on Windows.

## Expected results

- Compare the first three stars. Follow the curvature of the sides and tips
  through the white border and the reflections. The heart uses an independent
  shape mask with the same finish. Grain stays attached to the painted shapes.
- The brush has broken strands along the sweep. Look for the cuts in the feather,
  colored facets inside the crystals and the background through the soap film.
- The bottom row moves through twelve frames per loop. The two flames share an
  outline. Watch the transition from the last frame to the first. The turbulent
  ring changes while its center stays fixed. The bolt keeps both endpoints.
- In motion, the same particles appear at the same relative positions across
  the six panels. Pause and switch backgrounds to check the translucent edges.
- The small view shows a 64 px cell and rotating copies at 8, 16, 24 and
  32 px. Check the white rim, narrow strokes and foam at each size. In the
  tour, the backgrounds swap halfway through this view.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

namespace PI = ParticleImage;
namespace IP = ImageProcessing;

constexpr SpriteSheetLayout Layout{ { 160, 160 }, 6, 15, 16 };
constexpr int Frames = 12;

Image MakeMaterials()
{
	Image atlas{ Layout.size(), Color{ 0, 0 } };
	const auto cell = [&](int i) { return atlas(Layout.region(i)); };
	const auto sticker = PI::PaintOptions::Sticker();
	const auto gold = PI::PaintOptions::Gold();

	PI::Star(cell(0), { .bulge = 0, .tipRoundness = 0, .valleyRoundness = 0 });
	IP::Tint(cell(0), cell(0), Color{ 255, 180, 44 });
	PI::Star(cell(1), { .bulge = 0.65, .tipRoundness = 0.48 });
	PI::Paint(cell(1), sticker);
	PI::Star(cell(2), { .innerRadius = 0.42, .bulge = 0.22, .tipRoundness = 0.12 });
	PI::Paint(cell(2), gold);
	PI::Star(cell(3), { .points = 4, .innerRadius = 0.4, .bulge = -0.95, .tipRoundness = 0 });
	PI::Paint(cell(3), { .gradient = { { 0, Color{ 0, 212, 217 } }, { 1, Color{ 21, 43, 159 } } }, .gloss = 1 });
	PI::Star(cell(4), { .points = 9, .innerRadius = 0.69, .roughness = 0.94, .seed = 72 });
	PI::Paint(cell(4), { .gradient = { { 0, Color{ 248, 49, 77 } } }, .grain = 0.59 });
	IP::ShapeMask(Shape2D::Heart(57), cell(5));
	auto berry = sticker;
	berry.gradient = { { 0.1, Color{ 255, 161, 208 } }, { 0.85, Color{ 196, 9, 71 } } };
	PI::Paint(cell(5), berry);

	PI::Petal(cell(6), { .bend = 0.4, .notch = 0.72 });
	PI::Paint(cell(6), { .gradient = { { 0, Color{ 255, 229, 244 } }, { 1, Color{ 233, 63, 125 } } },
		.gloss = 0.4, .grain = 0.18, .outline = 0.009, .outlineColor = ColorF{ 0.84, 0.38, 0.51 } });
	PI::Leaf(cell(7), { .width = 0.65, .bend = 0.6, .roughness = 0.35 });
	PI::Paint(cell(7), { .gradient = { { 0, Color{ 210, 228, 53 } }, { 0.50, Color{ 51, 175, 93 } },
		{ 0.51, Color{ 16, 132, 71 } }, { 1, Color{ 7, 59, 71 } } }, .angle = 72_deg, .grain = 0.28 });
	PI::Feather(cell(8), { .width = 0.52, .splits = 13 });
	PI::Paint(cell(8), { .gradient = { { 0.12, Color{ 255, 155, 42 } }, { 0.44, Color{ 238, 65, 73 } },
		{ 0.45, Color{ 71, 53, 131 } }, { 0.78, Color{ 16, 44, 89 } } }, .grain = 0.22 });
	PI::Ink(cell(9), { .spikes = 14, .seed = 38 });
	PI::Paint(cell(9), { .gradient = { { 0, Color{ 99, 90, 212 } }, { 1, Color{ 40, 14, 90 } } }, .gloss = 0.78 });
	PI::Brush(cell(10), { .bend = 0.76, .dryness = 0.74 });
	IP::Tint(cell(10), cell(10), Color{ 18, 41, 64 });
	PI::Brush(cell(11), { .width = 0.89, .bend = -0.62, .taper = 0.90, .dryness = 0.76, .seed = 11 });
	PI::Paint(cell(11), { .gradient = { { 0.16, Color{ 239, 62, 62 } }, { 0.54, Color{ 255, 119, 22 } },
		{ 0.89, Color{ 254, 201, 43 } } }, .angle = -108_deg, .grain = 0.26 });

	PI::Sparkle(cell(12));
	PI::Sparkle(cell(13), { .color = ColorF{ 0.4, 0.6, 1 }, .rayPairs = 4, .width = 1.75, .angle = 18_deg });
	PI::Bubble(cell(14));
	PI::Bubble(cell(15), { .color = ColorF{ 0.99, 0.37, 0.48 }, .iridescence = 0.18, .angle = 85_deg });
	PI::Shard(cell(16));
	PI::Shard(cell(17), { .color = ColorF{ 1, 0.32, 0.66 }, .width = 0.80, .seed = 81 });

	PI::SmokeOptions cloud{ .roughness = 0.1, .softness = 0.05 };
	PI::SmokeOptions nebula{ .density = 1, .roughness = 0.89, .softness = 0.86,
		.gradient = ColorGradient{ { 0, Color{ 68, 3, 136 } }, { 0.52, Color{ 216, 74, 248 } }, { 1, Color{ 234, 213, 255 } } } };
	PI::FlameOptions blue{ .gradient = ColorGradient{ { 0, Color{ 37, 18, 195 } },
		{ 0.46, Color{ 6, 210, 232 } }, { 1, Color{ 225, 255, 246 } } } };
	for (int i : step(Frames))
	{
		const double phase = (i / double(Frames));
		cloud.phase = nebula.phase = blue.phase = phase;
		const auto frame = [&](int group) { return cell(18 + group * Frames + i); };
		PI::Smoke(frame(0), cloud);
		PI::Smoke(frame(1), nebula);
		PI::Flame(frame(2), { .phase = phase });
		PI::Flame(frame(3), blue);
		PI::Shockwave(frame(4), { .phase = phase });
		PI::Lightning(frame(5), { .phase = phase });
	}
	return atlas;
}

void Main()
{
	Window::Resize(1200, 840);
	Window::SetTitle(U"ParticleImage    1   Sheet     2   Motion     3   Small     0   Tour     B   Background     Space   Pause     Right   Step");
	Scene::Configure(SceneConfig::Fixed({ 1200, 840 }));
	const Font label{ 16, Typeface::Medium };
	const Color dusk{ 23, 24, 54 }, paper{ 255, 246, 230 };
	constexpr SpriteSheetLayout smallLayout{ { 64, 64 }, Layout.columns, Layout.rows, 8 };
	Image atlas = MakeMaterials();
	const SpriteSheet sheet{ atlas, Layout };
	const SpriteSheet small{ IP::ResizeSpriteSheet(atlas, Layout, smallLayout), smallLayout };
	atlas.release();
	Array<SpriteSheet> loops;
	for (int i : step(6)) { loops << sheet.clip(18 + i * Frames, Frames); }
	constexpr StringView names[]{
		U"Straight", U"Sticker", U"Gold leaf", U"Four points", U"Crayon", U"Heart mask",
		U"Petal", U"Leaf", U"Feather", U"Ink", U"Dry brush", U"Vermilion",
		U"Sparkle", U"Diffraction", U"Soap film", U"Rose glass", U"Ice", U"Tourmaline",
		U"Cloud", U"Nebula", U"Flame", U"Cold flame", U"Shockwave", U"Lightning"
	};

	ParticleSystem2D particles{ 96 };
	particles.restart(17).setEmitter(18_Hz, { .speed = { 52, 86 }, .lifeTime = { 1.2, 1.72 },
		.size = { 24, 76 }, .rotation = { -0.8, 0.8 }, .angularVelocity = { -1.5, 1.5 }, .tag = { 0, 2 } }).update(2s);
	constexpr StringView groups[]{ U"Candy", U"Garden", U"Print", U"Prism", U"Fire", U"Afterglow" };
	constexpr int picks[][3]{ { 1, 5, 2 }, { 6, 7, 8 }, { 9, 10, 4 }, { 16, 17, 13 }, { 20, 12, 20 }, { 19, 14, 21 } };
	bool paused = false, invert = false;
	double t = 0;
	int page = 0;
	while (System::Update())
	{
		if (Key0.down()) { page = 0; }
		if (Key1.down()) { page = 1; }
		if (Key2.down()) { page = 2; }
		if (Key3.down()) { page = 3; }
		if (KeyB.down()) { invert = !invert; }
		if (KeySpace.down()) { paused = !paused; }
		const double dt = paused ? (KeyRight.down() ? 1.0 / 60 : 0) : Scene::DeltaTime();
		t += dt;
		particles.update(dt);
		const int view = page ? page : (1 + static_cast<int>(t / 4) % 3);
		const bool reverse = (invert != (page == 0 && static_cast<int>(t / 2) % 6 == 5));
		const Color top = reverse ? dusk : paper, bottom = reverse ? paper : dusk;
		Rect{ 0, 0, 1200, 420 }.draw(top);
		Rect{ 0, 420, 1200, 420 }.draw(bottom);
		if (view != 2)
		{
			for (int i : step(24))
			{
				const int x = 100 + i % 6 * 200, y = 91 + i / 6 * 210;
				const int frame = (i < 18) ? i : (18 + (i - 18) * Frames + loops[i - 18].loopedIndexAt(t, 12_Hz));
				if (view == 1)
				{
					sheet[frame].drawAt(x, y);
				}
				else
				{
					const auto sprite = small[frame];
					sprite.drawAt(x, y - 30);
					for (int k : step(4))
					{
						sprite.resized(8 + k * 8).rotated(t * 0.5).drawAt(x - 60 + k * 40, y + 42);
					}
				}
				label(names[i]).drawAt(x, y + 92, (i < 12) ? bottom : top);
			}
		}
		else
		{
			const ParticleStyle2D fade{ .alpha = { 0, 1, [](double u) { return Math::Sin(u * 180_deg); } } };
			for (int i : step(6))
			{
				const Vec2 center{ 200 + i % 3 * 400, 188 + i / 3 * 420 };
				const Transformer2D move{ Mat3x2::Translate(center) };
				particles.draw(sheet, [&](const Particle2D& p)
				{
					const int id = picks[i][p.tag];
					if (id < 18) { return id; }
					const int group = id - 18;
					return 18 + group * Frames + loops[group].loopedIndexAt(p.age, 12_Hz);
				}, fade);
				label(groups[i]).drawAt(0, 189, (i < 3) ? bottom : top);
			}
		}
	}
}
```
