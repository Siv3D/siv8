# Perlin gradients

Use a height and its gradient together to shade terrain, follow contours
with `curl2D()`, and light a changing slice of 3D noise. For live advection
through a moving field, see [Particle flow fields](ParticleSystem2D.md#particle-flow-fields).
The [PerlinNoise API](../../Siv3D/include/Siv3D/PerlinNoise.hpp)
returns derivatives in noise coordinates. Multiply each component by that
axis's sampling step to get the change per pixel, or by its speed for the
change per second.

## Run

Watch the top row switch between relief and normal maps every two seconds.
Press **N** to switch manually, **A** to resume automatic switching and
**Space** to pause or resume the scene.

For a repeatable comparison, run the following from the repository root on
Apple Silicon. On Windows use `python` in a VS x64 developer shell. Leave the
controls untouched and open the three PNGs in the output's `siv8-capture/`.

```sh
python3 app-dev/run.py Test/Manual/PerlinNoise.md --fixed-fps 60 --capture 0,60,150
```

## Expected results

- Frames 0 and 60 show the same hills lit from the upper left. The six-octave
  view adds finer ridges in the same landscape. In frame 150, the normal maps
  show these slopes in red and green. Flat regions are blue-violet. Image
  coordinates run right and down, with positive Z toward the viewer.
- The bottom left streaks follow winding paths, fading before they restart.
  The water on the right changes continuously. Highlights move across the
  ripples even when the terrain above is still.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

constexpr Size PanelSize{ 560, 256 };

struct Terrain
{
	Texture relief;
	Texture normals;
};

Terrain MakeTerrain(const PerlinNoiseF& noise, int32 octaves)
{
	constexpr float step = (1.0f / 112);
	constexpr float heightScale = 280.0f; // Pixels per unit of height
	const Float3 light = Float3{ -0.6f, -0.7f, 0.6f }.normalized();
	const ColorGradient land{
		{ 0.30, Color{ 16, 54, 73 } }, { 0.43, Color{ 40, 126, 130 } },
		{ 0.49, Color{ 148, 178, 132 } }, { 0.53, Color{ 241, 205, 142 } },
		{ 0.60, Color{ 212, 116, 79 } }, { 0.69, Color{ 255, 238, 210 } }
	};
	Image relief{ PanelSize }, normals{ PanelSize };
	auto dst = normals.begin();
	noise.batchOctaveMean0_1WithGradient(relief.begin(), PanelSize,
		0.73f, 1.11f, step, step, { octaves }, [&](const auto& s)
	{
		const Float2 slope = s.gradient * (step * heightScale);
		const Float3 n = Float3{ -slope.x, -slope.y, 1.0f }.normalized();
		*dst++ = ColorF{ 0.5 + 0.5 * n.x, 0.5 + 0.5 * n.y, 0.5 + 0.5 * n.z }.toColor();
		return (land(s.value) * (0.45 + 0.71 * Max(n.dot(light), 0.0f))).toColor();
	});
	return { Texture{ relief }, Texture{ normals } };
}

struct FlowPath
{
	std::array<Float2, 96> points;
	ColorF color;
};

Array<FlowPath> MakePaths(const PerlinNoiseF& noise)
{
	// The field is stationary. Integrate each path once using the midpoint rule.
	const auto step = [&](Float2 p)
	{
		return noise.octaveMeanWithGradient(p / 96.0f, { 3, 0.36f }).curl2D() * 2.2f;
	};
	DefaultRNG rng{ 23 };
	Array<FlowPath> paths(1400);
	for (auto& path : paths)
	{
		Float2 p{ RandomVec2(RectF{ -56, -56, PanelSize.x + 112, PanelSize.y + 112 }, rng) };
		const float h = noise.octaveMean0_1(p / 96.0f, { 3, 0.36f });
		path.color = ColorF{ 0.23, 0.87, 0.94 }.lerp(ColorF{ 1.0, 0.73, 0.35 }, Clamp(4 * h - 1.5f, 0.0f, 1.0f));
		for (auto& point : path.points)
		{
			point = p;
			p += step(p + step(p) * 0.5f);
		}
	}
	return paths;
}

void DrawFlow(const Array<FlowPath>& paths, LineString& trail, double time)
{
	const ScopedViewport2D viewport{ 28, 418, PanelSize };
	Rect{ PanelSize }.draw(Arg::top = ColorF{ 0.05, 0.17, 0.24 }, Arg::bottom = ColorF{ 0.06, 0.08, 0.18 });
	const double period = static_cast<double>(paths.front().points.size() - trail.size());
	for (size_t i = 0; i < paths.size(); ++i)
	{
		const auto& path = paths[i];
		const double age = std::fmod(time * 40 + i * 31, period);
		const size_t k = static_cast<size_t>(age);
		for (size_t j = 0; j < trail.size(); ++j)
		{
			trail[j] = path.points[k + j].lerp(path.points[k + j + 1], static_cast<float>(age - k));
		}
		const double fade = Min(1.0, Min(age, period - age) / 8);
		trail.draw(1.5, ColorF{ path.color, 0 }, ColorF{ path.color, fade });
		Circle{ trail.back(), 1.3 }.draw(ColorF{ 1.0, 0.95, 0.8, fade });
	}
}

void MakeWater(const PerlinNoiseF& noise, Image& water, float time)
{
	constexpr float dx = 0.024f, dy = 0.062f, speed = 0.39f;
	const Float3 halfVector = Float3{ 0.18f, -0.48f, 0.86f }.normalized();
	noise.batchOctaveMeanWithGradient(water.begin(), water.size(),
		0.0f, 0.0f, dx, dy, speed * time, { 3, 0.39f }, [&](const auto& s)
	{
		const auto g = s.gradient;
		const Float3 n = Float3{ -14 * dx * g.x, -14 * dy * g.y, 1.0f }.normalized();
		const float rise = speed * g.z;
		const float tint = Clamp(0.42f + 0.62f * s.value - 0.45f * n.y + 0.22f * rise, 0.0f, 1.0f);
		const ColorF blue = ColorF{ 0.03, 0.10, 0.26 }.lerp(ColorF{ 0.19, 0.84, 0.85 }, tint);
		const float glint = std::pow(Max(n.dot(halfVector), 0.0f), 52.0f);
		return (blue + ColorF{ 1.0, 0.76, 0.52 } * glint).toColor();
	});
}

void Main()
{
	Window::Resize(1200, 704);
	Scene::Configure(SceneConfig::Fixed({ 1200, 704 }));
	Scene::SetBackground(Color{ 13, 22, 34 });
	const Font title{ 28, Typeface::Heavy }, label{ 18, Typeface::Bold }, note{ 16, Typeface::Medium };
	const ColorF accent{ 0.45, 0.86, 0.82 };
	const PerlinNoiseF noise{ 42 };
	const Terrain low = MakeTerrain(noise, 2), high = MakeTerrain(noise, 6);
	const auto paths = MakePaths(noise);
	LineString trail(18);
	Image water{ PanelSize / 2 };
	DynamicTexture surface{ water.size() };
	bool automatic = true, normals = false;

	while (System::Update())
	{
		const double t = Scene::Time();
		if (KeySpace.down()) { Scene::SetPaused(not Scene::IsPaused()); }
		if (KeyN.down()) { automatic = false; normals = not normals; }
		if (KeyA.down()) { automatic = true; }
		if (automatic) { normals = (std::fmod(t, 4.0) >= 2.0); }

		title(U"Perlin gradients").draw(28, 12);
		note(U"N   Switch view       A   Auto       Space   ", Scene::IsPaused() ? U"Resume" : U"Pause")
			.draw(Anchor::TopRight, 1172, 24, accent);
		for (const int32 x : { 28, 612 })
		{
			const Terrain& terrain = (x == 28 ? low : high);
			label(normals ? U"Normal map" : U"Shaded relief").draw(x, 68);
			note(x == 28 ? U"2 octaves" : U"6 octaves").draw(Anchor::TopRight, x + PanelSize.x, 70, accent);
			(normals ? terrain.normals : terrain.relief).draw(x, 105);
		}
		label(U"Curl noise").draw(28, 381);
		note(U"Rotated 2D gradient").draw(Anchor::TopRight, 588, 383, accent);
		DrawFlow(paths, trail, t);
		label(U"Ripples").draw(612, 381);
		note(U"Animated 3D slice").draw(Anchor::TopRight, 1172, 383, accent);
		if (not Scene::IsPaused())
		{
			MakeWater(noise, water, static_cast<float>(t));
			if (not surface.fill(water)) { return; }
		}
		surface.scaled(2).draw(612, 418);
	}
}
```
