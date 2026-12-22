# One glyph in five forms

Compare the bitmap, MSDF, outline, polygon and front of an extruded mesh from
one [font](../../Siv3D/include/Siv3D/Font.hpp). The lower views project the same
[Mesh3D](../../Siv3D/include/Siv3D/Mesh3D.hpp) onto the screen at twice the size.

## Run

On Apple Silicon, run from the repository root. On Windows, use `python` in a
VS x64 developer shell.

```sh
python3 app-dev/run.py Test/Manual/Glyph.md
```

1. Use **Left** and **Right** to cycle through 海, B, 8, g, j and a space.
2. Hold **A** or **D** to turn the lower views around the vertical axis.
   Press **F** for a straight view from the negative Z side.

## Expected results

- Each orange dot marks the origin on the baseline. The blue tick marks the
  next origin, and the faint rectangle shows the glyph bounds without padding.
  Compare the left bearing and height across the row. Small differences at
  rasterized edges are normal. The tails of g and j extend below the baseline.
- The mesh front matches the polygon, including the separate strokes of 海
  and the two holes in B and 8. The back reads in reverse. Blue walls join
  the faces along both the outer and inner contours. The wireframe shows
  every triangle, including those behind the front face.
- The space keeps its advance, with empty views and zero triangles.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

constexpr int32 BaseSize = 144;

// Looking from -Z, flip Y once to turn the mesh origin into a screen baseline.
void Project(const MeshGlyph& glyph, double angle, Mesh2D& view)
{
	const auto& mesh = glyph.mesh;
	const float pivot = (glyph.advance * 0.5f);
	const float cosY = static_cast<float>(std::cos(angle));
	const float sinY = static_cast<float>(std::sin(angle));
	const auto isCap = [](const Vertex3D& v) { return std::abs(v.normal.z) > 0.5f; };
	view.vertices.resize(mesh.vertexCount());
	for (size_t i = 0; i < mesh.vertexCount(); ++i)
	{
		const auto& v = mesh.vertices[i];
		const float x = pivot + (v.pos.x - pivot) * cosY + v.pos.z * sinY;
		const ColorF color = isCap(v) ? ColorF{ 1.0 } : ColorF{ 0.2, 0.65, 0.94 };
		view.vertices[i].set(x, -v.pos.y, color.toFloat4());
	}

	// With only a Y rotation, the visible cap covers any overlapping walls.
	view.indices.clear();
	view.indices.reserve(mesh.triangleCount());
	for (const bool cap : { false, true })
	{
		for (const auto t : mesh.indices)
		{
			if (isCap(mesh.vertices[t.i0]) != cap) { continue; }
			const auto a = view.vertices[t.i0].pos;
			const auto b = view.vertices[t.i1].pos;
			const auto c = view.vertices[t.i2].pos;
			if ((b - a).cross(c - a) > 0)
			{
				view.indices.push_back({ static_cast<uint16>(t.i0), static_cast<uint16>(t.i1), static_cast<uint16>(t.i2) });
			}
		}
	}
}

struct GlyphSample
{
	GlyphInfo bitmap, msdf;
	Texture pixels, distances;
	OutlineGlyph outline;
	PolygonGlyph polygon;
	MeshGlyph extrusion;
	Mesh2D front;
	DrawableText details;

	GlyphSample(const Font& font, const Font& label, char32 ch)
	{
		const auto b = font.generateBitmapGlyph(ch);
		const auto m = font.generateMSDFGlyph(ch);
		bitmap = b;
		msdf = m;
		if (b.image) { pixels = Texture{ b.image, TextureDesc::NoMipmap }; }
		if (m.image) { distances = Texture{ m.image, TextureDesc::SDF }; }
		outline = font.generateOutlineGlyph(ch);
		polygon = font.generatePolygonGlyph(ch);
		extrusion = polygon.toMeshGlyph(20.0);
		const auto& mesh = extrusion.mesh;
		if (mesh.vertexCount() > Mesh2D::MaxVertexCount || not mesh.validate())
		{
			throw Error{ U"Cannot project this glyph into a single Mesh2D" };
		}
		Project(extrusion, 0, front);
		details = label((ch == U' ') ? U"Space"_s : String(1, ch),
			U"      Polygon width  ", polygon.width, U"      Advance  ", polygon.advance,
			U"      Depth  20      Triangles  ", mesh.triangleCount());
	}
};

void Main()
{
	Window::Resize(1200, 720);
	Scene::Configure(SceneConfig::Fixed({ 1200, 720 }));
	Scene::SetBackground(Color{ 16, 25, 39 });
	const Font font{ FontMethod::MSDF, BaseSize, 8, Typeface::Bold };
	const Font label{ 18, Typeface::Medium };
	const ColorF blue{ 0.4, 0.82, 1.0 }, orange{ 1.0, 0.67, 0.35 };
	const Array<DrawableText> names{ label(U"Bitmap"), label(U"MSDF"), label(U"Outline"),
		label(U"Polygon"), label(U"Mesh front") };
	const auto origin = label(U"Origin"), advance = label(U"Advance");
	const auto solid = label(U"Extrusion"), wire = label(U"Wireframe");
	const auto controls = label(U"Left / Right    Change glyph          A / D    Rotate          F    Front");

	Array<GlyphSample> samples;
	for (const char32 ch : U"海B8gj "_sv) { samples.emplace_back(font, label, ch); }
	size_t index = 0;
	double angle = 28_deg;
	Mesh2D view;
	Project(samples[index].extrusion, angle, view);

	while (System::Update())
	{
		const size_t previous = index;
		const double oldAngle = angle;
		if (KeyLeft.down()) { index = (index + samples.size() - 1) % samples.size(); }
		if (KeyRight.down()) { index = (index + 1) % samples.size(); }
		angle += (KeyD.pressed() - KeyA.pressed()) * 90_deg * Scene::DeltaTime();
		if (KeyF.down()) { angle = 0; }
		const auto& g = samples[index];
		if (index != previous || angle != oldAngle) { Project(g.extrusion, angle, view); }

		g.details.draw(Anchor::MiddleLeft, 28, 29);
		origin.draw(Anchor::MiddleLeft, 960, 29, orange);
		advance.draw(Anchor::MiddleLeft, 1070, 29, blue);
		Line{ 28, 56, 1172, 56 }.draw(ColorF{ 1.0, 0.2 });
		const GlyphInfo* forms[]{ &g.bitmap, &g.msdf, &g.outline, &g.polygon, &g.extrusion };
		Vec2 base[5];
		for (size_t i = 0; i < names.size(); ++i)
		{
			const auto& info = *forms[i];
			const double x = 120 + 240 * i;
			base[i] = { x - std::round(g.polygon.advance * 0.5), 244 };
			names[i].drawAt(x, 82, blue);
			Line{ x - 98, 244, x + 98, 244 }.draw(ColorF{ 1.0, 0.35 });
			if (info.width > 0)
			{
				RectF{ base[i] + Vec2{ info.left, -info.top }, info.width, info.height }.drawFrame(1, ColorF{ 1.0, 0.2 });
			}
			const Vec2 next = base[i].movedBy(info.advance, 0);
			Line{ next.movedBy(0, -7), next.movedBy(0, 7) }.draw(2, blue);
			Circle{ base[i], 4 }.draw(orange);
		}

		if (g.pixels) { g.pixels.draw(base[0] + g.bitmap.getBase()); }
		if (g.distances)
		{
			const ScopedCustomShader2D shader{ Font::GetPixelShader(FontMethod::MSDF) };
			Graphics2D::SetMSDFParameters(TextStyle::Default(), BaseSize);
			g.distances.draw(base[1] + g.msdf.getBase());
		}
		{
			const Transformer2D move{ Mat3x2::Translate(base[2] + g.outline.getBase()) };
			for (const auto& ring : g.outline.rings) { ring.drawClosed(1.6); }
		}
		g.polygon.polygons.draw(base[3] + g.polygon.getBase());
		g.front.draw(base[4]); // The mesh already includes the bearings.

		Line{ 28, 305, 1172, 305 }.draw(ColorF{ 1.0, 0.2 });
		solid.drawAt(300, 330, blue);
		wire.drawAt(900, 330, blue);
		const auto& glyph = g.extrusion;
		const auto zoom = Mat3x2::Scale(2).translated(300 - glyph.advance, 507 + 2 * glyph.top - glyph.height);
		{
			const Transformer2D transform{ zoom };
			view.draw();
		}
		{
			const Transformer2D transform{ zoom.translated(600, 0) };
			for (const auto t : glyph.mesh.indices)
			{
				Triangle{ view.vertices[t.i0].pos, view.vertices[t.i1].pos, view.vertices[t.i2].pos }.drawFrame(0.5, blue);
			}
		}
		controls.drawAt(600, 689);
	}
}
```
