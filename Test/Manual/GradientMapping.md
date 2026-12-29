# Night Garden | Gradient placement and moving prints

Compare two independent decisions. Which point in a palette should color a
pixel? Which point in a print stays on a moving surface? The leaves use the
[contour study](Spline2DBuilder.md) with the same shoulder and tip controls.

## Steps

1. Compare the two-color fills. Hold Z for a zero-length axis and radius.
   Hold Tab to inspect the triangulation or M to compare six-color textures
   with vertex colors.
2. Press G. Watch the dark spine and pairs of dots while the wind
   changes direction. Hold Space to pause, C to curl the tips, or R for the
   straight rest pose. Hold Tab to see the matching sections. Hold D to
   try a built-in dot pattern recorded once in a render texture.
3. Hold P to see the printed ticket. While holding P, switch its gradient
   with G, hold M for six colors or curl the leaves with C. Release P to
   resume the comparison.
4. Hold W to freeze the current artwork and wave the paper. Release W to
   return to live drawing. Hold Space to pause either motion.

## Expected results

- The linear fill extends the end colors beyond the axis. The radial
  fill fans out from the hole in the ticket. The last column adds a moving
  highlight that fades to transparent over the linear fill. With Z held,
  each fill shows its final color throughout and the highlight disappears.
- With M held, vertex colors miss some of the intermediate stops, especially
  across large triangles on the ticket. The linear texture preserves the
  diagonal bands. Holes and cutouts stay clear in all three columns.
- With R held, the first two prints agree. In motion the first leaf moves
  through a stationary design. The second carries the print with it, even
  when the tip curls. The third fits the central half of the print to each
  row, narrowing the spine near both ends. Try D to see the same effect
  on the spacing of the dots.
- In the ticket preview the three leaves carry the same print at different
  angles and sizes. Switching the ticket gradient leaves the prints alone.
- The paper bends to the right of the stub. The hole stays open and still.
  The letters, leaves and scallops bend together with the colors beneath them.

## Complete code

```cpp
# include <Siv3D.hpp>

namespace
{
	Spline2D Leaf(double wind, double curl)
	{
		const Vec2 left{ -24, -30 }, right{ 24, -30 };
		const Vec2 rise{ 0.36 * wind, -30 }, h = rise * (2.0 / 3);
		const Vec2 L = left + rise, R = right + rise;
		const Vec2 root{ 0, 0 }, tip{ wind + curl, -100 };
		Spline2DBuilder path{ root };
		path.reserve(4);
		return path.quadTo(left, L)
			.cubicTo(L + h, { 0.8 * wind - 8, -90 }, tip)
			.cubicTo({ 0.8 * wind + 8, -90 }, R + h, R)
			.quadTo(right, root).build(CloseRing::Yes);
	}

	// One continuous pattern, including the area outside the leaf at rest.
	Texture MakePrint(const ColorGradient& colors)
	{
		Image image{ 960, 1000, Arg::generator0_1 = [&](Vec2 uv)
		{
			return colors(1 - uv.y).premultiplied().toColor();
		} };
		const Color ink{ U"#10304A" }, light{ U"#FFF4BA" };
		Line{ 480, 0, 480, 1000 }.paint(image, 13, ink);
		for (const double side : { -1.0, 1.0 })
		{
			for (int32 i = 0; i < 8; ++i)
			{
				const double y = 160 + i * 115;
				Bezier2{ { 480, y }, { 480 + side * 106, y - 116 },
					{ 480 + side * 460, y - 160 } }.paint(image, 9, ink);
				Circle{ 480 + side * 68, y - 10, 16 }.paint(image, ink);
				Circle{ 480 + side * 68, y - 10, 7 }.paint(image, light);
				Circle{ 480 + side * 130, y - 38, 8 }.paint(image, ink);
			}
		}
		return Texture{ image };
	}

	constexpr int32 Steps = 14; // per half, for this shape at up to 4x
	constexpr int32 Across = 8; // extra columns for the width-fitted print
	using Points = std::array<Float2, (Across + 1) * (2 * Steps + 1)>;
	using Trio = std::array<Mesh2D, 3>;

	Float2 PrintUV(Float2 p)
	{
		return { 0.5f + p.x / 96, 1 + p.y / 100 };
	}

	Points SampleLeaf(const Spline2D& leaf)
	{
		// The two edges have equal y at matching t. Store the tip in row 0.
		Points points;
		for (int32 i = 0; i < 2; ++i)
		{
			const auto& left = leaf.segment(i);
			const auto right = leaf.segment(3 - i).reversed();
			for (int32 j = (i ? 1 : 0); j <= Steps; ++j)
			{
				const double t = (1.0 * j / Steps);
				const Vec2 L = left.pointAt(t), R = right.pointAt(t);
				const int32 row = (2 * Steps - (i * Steps + j));
				for (int32 col = 0; col <= Across; ++col)
				{
					points[row * (Across + 1) + col] = Float2{ L.lerp(R, 1.0 * col / Across) };
				}
			}
		}
		return points;
	}

	Trio PreparePrints(const Points& rest)
	{
		Trio meshes;
		for (auto& m : meshes) m = Mesh2D::Grid(SizeF{ 1, 1 }, Size{ Across, 2 * Steps });
		for (size_t i = 0; i < rest.size(); ++i)
		{
			const Float2 uv = PrintUV(rest[i]);
			meshes[1].vertices[i].tex = uv;
			auto& fit = meshes[2].vertices[i].tex;
			// Give coincident vertices at the tips a single UV.
			fit = { (fit.y == 0 || fit.y == 1) ? 0.5f : 0.25f + 0.5f * fit.x, uv.y };
		}
		return meshes;
	}

	Polygon Ticket()
	{
		Spline2DBuilder path{ { 0, 0 } };
		path.lineTo({ 300, 0 }).lineTo({ 300, 112 });
		for (int32 i = 10; 0 < i; --i)
		{
			path.quadTo({ 30 * i - 15, 91 }, { 30 * (i - 1), 112 });
		}
		Polygon ticket = path.build(CloseRing::Yes).toPolygon(0.125);
		if (not ticket.addHole(Circle{ 47, 49, 19 }, PointsPerCircle{ 64 })) throw Error{ U"Invalid ticket" };
		return ticket;
	}

	struct Swatch
	{
		Polygon shape;
		Vec2 start, end, center;
		double radius;
	};

	void DrawGradient(const Swatch& s, int32 column, double phase)
	{
		const bool zero = KeyZ.pressed();
		const double radius = zero ? 0.0 : s.radius;
		if (column == 1)
		{
			s.shape.draw(Pattern::RadialGradient{ s.center, radius, ColorF{ U"#FFF08B" }, ColorF{ U"#E34370" } });
			return;
		}

		s.shape.draw(Pattern::LinearGradient{ s.start, zero ? s.start : s.end,
			ColorF{ U"#6350DF" }, ColorF{ U"#26E1C1" } });
		if (column == 2)
		{
			const Vec2 light = s.start.lerp(s.end, phase);
			s.shape.draw(Pattern::RadialGradient{ light, radius * 0.65, ColorF{ 1, 0.97, 0.66 }, ColorF{ 0, 0 } });
		}
	}

	// The optional six-color comparison uses the same shapes and axes.
	constexpr int32 Samples = 512;

	Trio PrepareGradients(const Swatch& s, const ColorGradient& colors)
	{
		const auto& [shape, from, to, center, radius] = s;
		// Map the two ends to the first and last texel centers. Leave
		// the projection unclamped until the sampler sees each pixel.
		const Vec2 d = to - from;
		const Vec2 k = d * ((Samples - 1.0) / Samples / d.lengthSq());
		const Mat3x2 uv{ static_cast<float>(k.x), 0, static_cast<float>(k.y), 0,
			static_cast<float>(0.5 / Samples - from.dot(k)), 0.5f };
		Mesh2D colored = shape.toMesh2D();
		for (auto& v : colored.vertices)
		{
			const double t = (Vec2{ v.pos } - from).dot(d) / d.lengthSq();
			v.color = colors(t).toFloat4();
		}
		const RectF square{ center.x - radius, center.y - radius, 2 * radius, 2 * radius };
		return { std::move(colored), shape.toMesh2D(uv), shape.toMesh2D(square) };
	}

	void Wire(const Mesh2D& mesh)
	{
		for (const auto& [a, b, c] : mesh.indices)
		{
			const auto& v = mesh.vertices;
			Triangle{ v[a].pos, v[b].pos, v[c].pos }.drawFrame(0.45, ColorF{ 1, 0.27 });
		}
	}
}

void Main()
{
	Window::Resize(1280, 720);
	Scene::Configure(SceneConfig::Fixed({ 1280, 720 }));
	Scene::SetMSAASampleCount(MSAASampleCount::X4MSAA);
	Scene::SetBackground(ColorF{ U"#0B1D2B" });

	const ColorF paper{ U"#FFF3D8" }, gold{ U"#FFBE76" }, muted{ U"#9CBBC3" };
	const Font title{ 46, Typeface::ChangaOne_Italic }, label{ 24, Typeface::Bold };
	const Font note{ 17, Typeface::Medium }, headline{ 94, Typeface::ChangaOne_Italic };
	const ColorGradient colors{
		{ 0, ColorF{ U"#8663FF" } }, { 0.26, ColorF{ U"#279FCE" } },
		{ 0.52, ColorF{ U"#3CE3AD" } }, { 0.69, ColorF{ U"#E4F77D" } },
		{ 0.81, ColorF{ U"#FFD253" } }, { 1, ColorF{ U"#FF725B" } }
	};
	const Texture veins = MakePrint(colors);
	const RenderTexture dots{ Size{ 384, 400 }, ColorF{ 1 } };
	{
		const ScopedRenderTarget2D target{ dots };
		Rect{ dots.size() }.draw(Arg::top = gold, Arg::bottom = ColorF{ U"#EA526E" });
		Rect{ dots.size() }.draw(Pattern::PolkaDot{ .primary = ColorF{ U"#10304A" },
			.scale = 32, .radiusScale = 0.7, .offset = { 0.5, 0.5 } });
	}
	const Points base = SampleLeaf(Leaf(0, 0));
	const Points bent = SampleLeaf(Leaf(18, 0));
	const Points curled = SampleLeaf(Leaf(0, 12));
	Trio moving = PreparePrints(base);
	const Texture ramp{ Image{ Samples, 1, Arg::generator = [&](int32 x, int32)
	{
		return colors(x / (Samples - 1.0)).premultiplied().toColor();
	} }, TextureDesc::NoMipmap };
	const Texture radial{ Image{ Samples, Arg::generator0_1 = [&](Vec2 uv)
	{
		return colors(2 * uv.distanceFrom({ 0.5, 0.5 })).premultiplied().toColor();
	} } };
	const Swatch leaf{ Leaf(0, 12).toPolygon(0.125), { -12, -10 }, { 10, -90 }, { -9, -64 }, 63 };
	const Swatch ticket{ Ticket(), { 56, 98 }, { 244, 12 }, { 47, 49 }, 245 };
	const auto leafMeshes = PrepareGradients(leaf, colors);
	const auto ticketMeshes = PrepareGradients(ticket, colors);

	const StringView prints[]{ U"Stationary print", U"Follows the leaf", U"Fits each row" };
	const StringView fills[]{ U"Linear", U"Radial", U"Linear + soft light" };
	const StringView textures[]{ U"Vertex colors", U"Linear texture", U"Radial texture" };
	bool gradients = true;

	const auto drawTicket = [&](const Texture& print)
	{
		const ColorF ink{ U"#0B1D2B" };
		{
			const Transformer2D local{ Mat3x2::Scale(3.8).translated(70, 150) };
			if (KeyM.pressed())
			{
				if (gradients) ticketMeshes[2].draw(radial);
				else ticketMeshes[1].draw(ramp);
			}
			else
			{
				const ColorF sky{ U"#38B4E7" };
				if (gradients) ticket.shape.draw(Pattern::RadialGradient{ ticket.center, ticket.radius, sky, gold });
				else ticket.shape.draw(Pattern::LinearGradient{ ticket.start, ticket.end, sky, gold });
			}
			Circle{ 47, 49, 21 }.drawFrame(0.5, ink);
		}
		Line{ 383, 162, 383, 529 }.draw(LineStyle::Dashed, 2, ink);
		label(U"ADMIT ONE").drawAt(249, 212, ink);
		for (int32 i = 0; i < 24; ++i)
		{
			Rect{ 168 + i * 7, 454, 1 + (i * 7 % 5), 34 }.draw(ink);
		}
		note(U"NO.  0042").drawAt(249, 511, ink);
		label(U"CONSERVATORY     /     07").draw(438, 202, ink);
		headline(U"Night").draw(432, 222, ink);
		headline(U"Garden").draw(432, 305, ink);
		Line{ 438, 434, 781, 434 }.draw(2, ink);
		label(U"JULY  24").draw(438, 460, ink);
		label(U"18:00").draw(705, 460, ink);
		Circle{ 1001, 350, 170 }.drawFrame(2, ink);
		Circle{ 1001, 350, 161 }.draw(ink);
		Circle{ 1001, 303, 81 }.draw(paper);
		for (const double angle : { -55_deg, 55_deg, 0.0 })
		{
			const double s = (angle == 0 ? 2.4 : 1.32);
			const Transformer2D local{ Mat3x2::Scale(s).rotated(angle).translated(1001, 464) };
			moving[1].draw(print);
		}
	};

	// Keep a two-pixel margin for filtering at the cut edges.
	const Size size{ 1144, 430 };
	MSRenderTexture sheet;
	constexpr int32 Columns = 64;
	constexpr double StubEnd = 18.0 / Columns; // pin the entire last cell of the stub
	Mesh2D paperGrid = Mesh2D::Grid(size, Size{ Columns, 1 });
	double waveTime = 0;
	double time = 0;
	while (System::Update())
	{
		if (KeyG.down()) gradients = not gradients;
		const bool preview = KeyP.pressed() || KeyW.pressed();
		const Texture& print = KeyD.pressed() ? dots : veins;
		if (not KeySpace.pressed() && not KeyW.pressed()) time += Scene::DeltaTime();
		if ((preview || not gradients) && (not KeyW.pressed() || KeyW.down()))
		{
			const bool rest = KeyR.pressed();
			const float wind = (rest ? 0.0f : static_cast<float>(std::sin(time * Math::HalfPi)));
			const float curl = (not rest && KeyC.pressed()) ? 1.0f : 0.0f;
			// The control points depend linearly on wind and curl. At fixed t
			// we can blend the sampled poses instead of rebuilding the curves.
			for (size_t i = 0; i < base.size(); ++i)
			{
				const Float2 p = base[i] + (bent[i] - base[i]) * wind + (curled[i] - base[i]) * curl;
				for (auto& mesh : moving) mesh.vertices[i].pos = p;
				moving[0].vertices[i].tex = PrintUV(p);
			}
		}

		if (KeyW.pressed())
		{
			if (KeyW.down())
			{
				waveTime = 0;
				if (not sheet) sheet = MSRenderTexture{ size };
				if (not sheet) throw Error{ U"Cannot create the ticket surface" };
				{
					const ScopedRenderTarget2D target{ sheet.clear(ColorF{ 0, 0 }) };
					const ScopedRenderStates2D blend{ BlendState::Default2D
						.sourceAlpha(BlendFactor::One).destinationAlpha(BlendFactor::OneMinusSourceAlpha) };
					const Transformer2D local{ Mat3x2::Translate(-68, -148) };
					drawTicket(print);
				}
				sheet.resolve();
			}
			if (not KeySpace.pressed()) waveTime += Scene::DeltaTime();
			for (auto& v : paperGrid.vertices)
			{
				const double u = Max(0.0, (v.tex.x - StubEnd) / (1 - StubEnd));
				const double dy = 64 * u * Min(1.0, 2 * waveTime) * std::sin(8 * u - 4 * waveTime);
				v.pos.y = static_cast<float>(size.y * v.tex.y + dy);
			}
			paperGrid.draw({ 68, 148 }, sheet);
			continue;
		}
		if (preview)
		{
			drawTicket(print);
			continue;
		}

		title(U"Night Garden").draw(52, 22, paper);
		const bool multi = KeyM.pressed();
		const double phase = 0.5 + 0.46 * std::sin(time * Math::HalfPi);
		note(gradients ? (multi ? U"SIX COLORS" : U"TWO COLORS") : U"PRINTS IN MOTION").drawAt(1114, 56, gold);
		Line{ 56, 104, 1224, 104 }.draw(1, muted.withAlpha(0.4));
		for (int32 i = 0; i < 3; ++i)
		{
			const double x = 232 + 408 * i;
			if (gradients)
			{
				const auto draw = [&](const Swatch& s, const Mesh2D& mesh, double scale, double px, double py)
				{
					const Transformer2D local{ Mat3x2::Scale(scale).translated(px, py) };
					if (not multi) DrawGradient(s, i, phase);
					else if (i == 0) mesh.draw();
					else mesh.draw(i == 1 ? ramp : radial);
					if (KeyTab.pressed()) Wire(mesh);
				};
				draw(leaf, leafMeshes[i], 2.7, x, 404);
				draw(ticket, ticketMeshes[i], 1, x - 150, 444);
			}
			else
			{
				const Transformer2D local{ Mat3x2::Scale(4).translated(x, 550) };
				moving[i].draw(print);
				if (KeyTab.pressed()) Wire(moving[i]);
			}
			label(gradients ? (multi ? textures[i] : fills[i]) : prints[i]).drawAt(x, 608, paper);
		}
		Line{ 56, 650, 1224, 650 }.draw(1, muted.withAlpha(0.4));
		note(gradients ? U"G    Moving prints       SPACE    Pause       Z    Zero       M    Six colors       TAB    Triangles       P    Ticket       W    Wave"
			: U"G    Gradients        SPACE    Pause        C    Curl        R    Rest        D    Dots        TAB    Triangles        P    Ticket        W    Wave")
			.drawAt(640, 683, muted);
	}
}
```
