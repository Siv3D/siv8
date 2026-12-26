# Lighting across terrain tiles

Compare two adjacent [height fields](../../Siv3D/include/Siv3D/Mesh3D.hpp)
with a shared column of vertices. One [Perlin noise](../../Siv3D/include/Siv3D/PerlinNoise.hpp)
batch supplies both panels. The left pair of meshes receives just the heights.
The right pair also receives the height derivatives per column and row.
The example projects each mesh onto the XZ plane and draws its triangles with
`Mesh2D`, using the returned vertex normals for lighting.

## Run

Run from the repository root on Apple Silicon. On Windows, use `python` in
a VS x64 developer shell. Open `siv8-capture/frame-000000.png` under the
reported output directory.

```sh
python3 app-dev/run.py Test/Manual/Mesh3DHeightField.md --capture 0
```

## Expected results

- The same hills appear in both panels, with the join at the vertical center
  line of each. The largest angle between matching edge normals is positive
  on the left and zero on the right.
- The outlined areas show the same location. Look at the center of each 5×
  detail. On the left, each tile estimates the slope from its own side of
  the join, producing a jump in brightness. On the right, illumination
  continues across the join. The triangles are still visible at this scale.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

constexpr Size TileGrid{ 71, 81 };
constexpr SizeF TileSpan{ 70, 80 };
constexpr float HeightScale = 72.0f;

struct Tiles
{
	Mesh3D left, right;
};

// Keep the shared column in both meshes. Each tile has 70 intervals in X.
Grid<HeightFieldSample> Tile(const Grid<HeightFieldSample>& field, int32 firstColumn)
{
	return Grid<HeightFieldSample>{ TileGrid, Arg::generator = [&](Point p)
	{
		return field[p.y][firstColumn + p.x];
	} };
}

float Illumination(Float3 normal)
{
	static const Float3 light = Float3{ -0.85f, 0.55f, 0.25f }.normalized();
	return 0.31f + 0.89f * Max(0.0f, normal.dot(light));
}

Mesh2D Project(const Mesh3D& mesh, float centerX)
{
	if (mesh.vertexCount() != TileGrid.area<size_t>() || not mesh.validate())
	{
		throw Error{ U"Invalid terrain tile" };
	}
	const ColorGradient land{
		{ 0.30, Color{ 41, 94, 117 } }, { 0.42, Color{ 74, 160, 151 } },
		{ 0.50, Color{ 174, 193, 141 } }, { 0.57, Color{ 238, 190, 117 } },
		{ 0.64, Color{ 224, 126, 95 } }, { 0.73, Color{ 254, 240, 211 } }
	};
	Mesh2D view{ mesh.vertexCount(), mesh.triangleCount() };
	for (size_t i = 0; i < mesh.vertexCount(); ++i)
	{
		const auto& v = mesh.vertices[i];
		const ColorF color = land(v.pos.y / HeightScale) * Illumination(v.normal);
		view.vertices[i].set({ centerX + v.pos.x, -v.pos.z }, color.toFloat4());
	}
	for (size_t i = 0; i < mesh.triangleCount(); ++i)
	{
		const auto t = mesh.indices[i];
		view.indices[i] = { static_cast<uint16>(t.i0), static_cast<uint16>(t.i1), static_cast<uint16>(t.i2) };
	}
	return view;
}

struct Panel
{
	Mesh2D left, right;
	double maxAngle = 0;
	int32 detailRow = 0;
};

Panel Prepare(const Tiles& tiles)
{
	Panel panel{ Project(tiles.left, -35), Project(tiles.right, 35) };
	float peak = -1;
	for (int32 y = 0; y < TileGrid.y; ++y)
	{
		const auto a = tiles.left.vertices[y * TileGrid.x + TileGrid.x - 1].normal;
		const auto b = tiles.right.vertices[y * TileGrid.x].normal;
		const double radians = std::atan2(a.cross(b).length(), a.dot(b));
		panel.maxAngle = Max(panel.maxAngle, Math::ToDegrees(radians));
		const float gap = std::abs(Illumination(a) - Illumination(b));
		if (gap > peak)
		{
			peak = gap;
			panel.detailRow = Clamp(y, 5, TileGrid.y - 6);
		}
	}
	return panel;
}

void DrawPanel(const Panel& panel, int32 x, int32 row)
{
	{
		const ScopedViewport2D viewport{ x, 108, 560, 320 };
		const Transformer2D view{ Mat3x2::Scale(4).translated(280, 160) };
		panel.left.draw();
		panel.right.draw();
	}
	Rect{ x + 224, 108 + 4 * row - 18, 112, 36 }.drawFrame(1.5, Palette::White);
	{
		const ScopedViewport2D viewport{ x, 494, 560, 180 };
		const Transformer2D view{ Mat3x2::Scale(20).translated(280, 90 + 20 * (40 - row)) };
		panel.left.draw();
		panel.right.draw();
	}
}

void Main()
{
	Window::Resize(1200, 704);
	Scene::Configure(SceneConfig::Fixed({ 1200, 704 }));
	Scene::SetBackground(Color{ 13, 22, 34 });
	const Font title{ 28, Typeface::Heavy }, label{ 19, Typeface::Bold }, note{ 16, Typeface::Medium };
	const ColorF accent{ 0.45, 0.86, 0.82 };

	const PerlinNoiseF noise{ 42 };
	constexpr float step = 1.0f / 24;
	Grid<HeightFieldSample> field{ Size{ 141, 81 } };
	noise.batchOctaveMean0_1WithGradient(field.begin(), field.size(),
		0.73f, 1.11f, step, step, { 4, 0.46f }, [](const auto& s)
	{
		return HeightFieldSample{ s.value * HeightScale, s.gradient * (step * HeightScale) };
	});
	const auto left = Tile(field, 0);
	const auto right = Tile(field, TileGrid.x - 1);
	const auto height = [](const HeightFieldSample& s) { return s.height; };
	const Panel differences = Prepare({
		Mesh3D::HeightField(left.map(height), TileSpan),
		Mesh3D::HeightField(right.map(height), TileSpan) });
	const Panel gradients = Prepare({
		Mesh3D::HeightField(left, TileSpan),
		Mesh3D::HeightField(right, TileSpan) });

	while (System::Update())
	{
		title(U"Terrain tile lighting").draw(28, 12);
		note(U"2 tiles     /     81 shared vertices     /     4 octaves").draw(Anchor::TopRight, 1172, 24, accent);
		for (const int32 x : { 28, 612 })
		{
			const Panel& panel = (x == 28 ? differences : gradients);
			label(x == 28 ? U"Height differences" : U"Analytic gradients").draw(x, 66);
			note(U"Max normal gap   {:.1f}°"_fmt(panel.maxAngle)).draw(Anchor::TopRight, x + 560, 69, accent);
			label(U"Shared edge").draw(x, 449);
			note(U"5× detail").draw(Anchor::TopRight, x + 560, 452, accent);
			DrawPanel(panel, x, differences.detailRow);
		}
	}
}
```
