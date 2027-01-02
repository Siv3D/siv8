# Night Garden | Gradient placement and moving prints

Compare RGB and OKLab interpolation in [GradientRamp](../../Siv3D/include/Siv3D/GradientRamp.hpp)
on leaves and tickets, then put the same colors into a print that bends with the leaf.
The ticket switches between prepared [brushes](../../Siv3D/include/Siv3D/Brush2D.hpp)
while the moving light uses a new center each frame.
The [contour study](Spline2DBuilder.md) uses the same shoulder and tip controls.

## Steps

1. Match the six stops along the top to the linear and radial fills.
   Hold Space to pause the light, then hold O to switch from RGB to OKLab.
   Watch the moving light in the third column. Hold Z for a zero-length
   axis and radius, Tab to inspect the triangles or M for two-color patterns.
2. Press G. Watch the dark spine and pairs of dots while the wind
   changes direction. Hold Space to pause, C to curl the tips, or R for the
   straight rest pose. Hold Tab to see the matching sections. Hold D to
   try a built-in dot pattern recorded once in a render texture. Hold B
   to replace the texture with a radial brush whose center moves each frame.
   With B held, try O again to compare the two kinds of interpolation.
3. Hold P to see the printed ticket. While holding P, switch its gradient
   with G, hold M for two colors or curl the leaves with C. Release P to
   resume the comparison.
4. Hold W to record the ticket once in a [Layer2D](../../Siv3D/include/Siv3D/Layer2D.hpp)
   and wave the paper. Release W, then hold M and press W again to record
   the two-color version. Hold Space to pause either motion.

## Expected results

- Violet and coral extend beyond the linear axis. The radial fill fans
  out from the hole in the ticket. The last column tilts the axis and adds
  a warm highlight that fades to transparent. With Z held, each fill shows
  its final color throughout and the highlight disappears.
- The colors flow across triangle boundaries. Holes and cutouts stay clear
  in all three columns, including when switching to two colors.
- O changes the colors between the six stops without moving the stops.
  The highlight still fades smoothly. The two-color patterns and recorded
  prints keep their original colors.
- With R held, the first two prints agree. In motion the first leaf moves
  through a stationary design. The second carries the print with it, even
  when the tip curls. The third fits the central half of the print to each
  row, narrowing the spine near both ends. Try D to see the same effect
  on the spacing of the dots. With B held, the first leaf moves across
  circular bands. On the second the bands bend with the leaf. The third
  compresses the bands near the tip. Hold B and R together to check that
  the first two agree at rest.
- In the ticket preview the three leaves carry the same print at different
  angles and sizes. Switching the ticket gradient leaves the prints alone.
- The paper bends to the right of the stub. The hole stays open and still.
  The letters, leaves and scallops bend together with the colors beneath them.
  Releasing M while holding W keeps the two-color print until W is released.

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
	RenderTexture MakePrint(const GradientRamp& colors)
	{
		RenderTexture print{ Size{ 960, 1000 }, ColorF{ 1 }, TextureFormat::R8G8B8A8_Unorm, TextureDesc::Mipmap };
		const ColorF ink{ U"#10304A" }, light{ U"#FFF4BA" };
		{
			const ScopedRenderTarget2D target{ print };
			Rect{ print.size() }.draw(colors.linear({ 480, 1000 }, { 480, 0 }));
			Line{ 480, 0, 480, 1000 }.draw(13, ink);
			for (const double side : { -1.0, 1.0 })
			{
				for (int32 i = 0; i < 8; ++i)
				{
					const double y = 160 + i * 115;
					Bezier2{ { 480, y }, { 480 + side * 106, y - 116 },
						{ 480 + side * 460, y - 160 } }.draw(9, ink);
					Circle{ 480 + side * 68, y - 10, 16 }.draw(ink);
					Circle{ 480 + side * 68, y - 10, 7 }.draw(light);
					Circle{ 480 + side * 130, y - 38, 8 }.draw(ink);
				}
			}
		}
		print.generateMips();
		return print;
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

	void DrawGradient(const Swatch& s, Vec2 offset, int32 column, double phase,
		const GradientRamp& colors, const GradientRamp& glow)
	{
		// The offset moves the polygon. Place the gradient in the same drawing coordinates.
		const bool two = KeyM.pressed();
		const bool zero = KeyZ.pressed();
		const double radius = zero ? 0.0 : s.radius;
		if (column == 1)
		{
			const Vec2 center = offset + s.center;
			const Brush2D brush = two
				? Pattern::RadialGradient{ center, radius, ColorF{ U"#FFF08B" }, ColorF{ U"#E34370" } }
				: colors.radial(center, radius);
			s.shape.draw(offset, brush);
			return;
		}

		const Vec2 start = offset + s.start;
		const Vec2 axis = s.end - s.start;
		const double tilt = (column == 2) ? (phase - 0.5) * 0.45 : 0.0;
		const Vec2 end = zero ? start : offset + s.end + Vec2{ -axis.y, axis.x } * tilt;
		const Brush2D base = two
			? Pattern::LinearGradient{ start, end, ColorF{ U"#6350DF" }, ColorF{ U"#26E1C1" } }
			: colors.linear(start, end);
		s.shape.draw(offset, base);
		if (column == 2)
		{
			const Vec2 light = start.lerp(end, phase);
			const Brush2D highlight = two
				? Pattern::RadialGradient{ light, radius * 0.65, ColorF{ 1, 0.97, 0.66 }, ColorF{ 0, 0 } }
				: glow.radial(light, radius * 0.65);
			s.shape.draw(offset, highlight);
		}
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
	const ColorGradient::Stop stops[]{
		{ 0, ColorF{ U"#8663FF" } }, { 0.26, ColorF{ U"#279FCE" } },
		{ 0.52, ColorF{ U"#3CE3AD" } }, { 0.69, ColorF{ U"#E4F77D" } },
		{ 0.81, ColorF{ U"#FFD253" } }, { 1, ColorF{ U"#FF725B" } }
	};
	const ColorGradient::Stop lightStops[]{
		{ 0, ColorF{ 1, 1, 0.9, 0.96 } }, { 0.36, ColorF{ 1, 0.86, 0.34, 0.57 } },
		{ 1, ColorF{ 1, 0.39, 0.24, 0 } }
	};
	const GradientRamp rgb{ stops }, rgbGlow{ lightStops };
	const GradientRamp lab{ stops, ColorInterpolation::OKLab };
	const GradientRamp labGlow{ lightStops, ColorInterpolation::OKLab };
	const RenderTexture veins = MakePrint(rgb);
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
	constexpr double scale = 2.7;
	const Swatch leaf{ Leaf(0, 12).toPolygon(0.125).scaledFromOrigin(scale),
		Vec2{ -12, -10 } * scale, Vec2{ 10, -90 } * scale, Vec2{ -9, -64 } * scale, 63 * scale };
	const Swatch ticket{ Ticket(), { 56, 98 }, { 244, 12 }, { 47, 49 }, 245 };
	struct TicketBrushes { Brush2D linear, radial; };
	const auto prepareTicket = [&](const GradientRamp& ramp)
	{
		return TicketBrushes{ ramp.linear(ticket.start, ticket.end), ramp.radial(ticket.center, ticket.radius) };
	};
	const TicketBrushes garden = prepareTicket(rgb), gardenLab = prepareTicket(lab);
	const ColorF sky{ U"#38B4E7" };
	const TicketBrushes skyAndGold{
		Pattern::LinearGradient{ ticket.start, ticket.end, sky, gold },
		Pattern::RadialGradient{ ticket.center, ticket.radius, sky, gold }
	};

	const StringView prints[]{ U"Stationary print", U"Follows the leaf", U"Fits each row" };
	const StringView fills[]{ U"Linear", U"Radial", U"Linear + soft light" };
	bool gradients = true;

	const auto drawTicket = [&](const Texture& print)
	{
		const ColorF ink{ U"#0B1D2B" };
		{
			const Transformer2D local{ Mat3x2::Scale(3.8).translated(70, 150) };
			const auto& brushes = KeyM.pressed() ? skyAndGold : (KeyO.pressed() ? gardenLab : garden);
			ticket.shape.draw(gradients ? brushes.radial : brushes.linear);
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
	const Vec2 origin{ 68, 148 };
	const Size size{ 1144, 430 };
	Optional<Layer2D> sheet;
	constexpr int32 Columns = 64;
	constexpr double StubEnd = 18.0 / Columns; // pin the entire last cell of the stub
	Mesh2D paperGrid = Mesh2D::Grid(size, Size{ Columns, 1 });
	double waveTime = 0;
	double time = 0;
	while (System::Update())
	{
		if (KeyG.down()) gradients = not gradients;
		const bool wave = KeyW.pressed();
		const bool record = wave && (KeyW.down() || not sheet);
		const bool preview = KeyP.pressed() || wave;
		const Texture& print = KeyD.pressed() ? dots : veins;
		if (not KeySpace.pressed() && not wave) time += Scene::DeltaTime();
		if ((preview || not gradients) && (not wave || record))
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

		if (wave)
		{
			if (record)
			{
				waveTime = 0;
				if (not sheet) sheet.emplace(size);
				sheet->render([&]
				{
					const Transformer2D local{ Mat3x2::Translate(-origin) };
					drawTicket(print);
				});
			}
			if (not KeySpace.pressed()) waveTime += Scene::DeltaTime();
			for (auto& v : paperGrid.vertices)
			{
				const double u = Max(0.0, (v.tex.x - StubEnd) / (1 - StubEnd));
				const double dy = 64 * u * Min(1.0, 2 * waveTime) * std::sin(8 * u - 4 * waveTime);
				v.pos.y = static_cast<float>(size.y * v.tex.y + dy);
			}
			paperGrid.draw(origin, sheet->getTexture());
			continue;
		}
		if (preview)
		{
			drawTicket(print);
			continue;
		}

		title(U"Night Garden").draw(52, 22, paper);
		const double phase = 0.5 + 0.46 * std::sin(time * Math::HalfPi);
		const GradientRamp& colors = KeyO.pressed() ? lab : rgb;
		const GradientRamp& glow = KeyO.pressed() ? labGlow : rgbGlow;
		Optional<Brush2D> live;
		if (not gradients && KeyB.pressed())
		{
			live = colors.radial({ 0, -20 - 60 * phase }, 45);
		}
		if (gradients && not KeyM.pressed())
		{
			RoundRect{ 456, 50, 368, 12, 6 }.draw(colors.linear({ 462, 56 }, { 818, 56 }));
			for (const auto& stop : stops)
			{
				const Circle point{ 462 + 356 * stop.position, 56, 8 };
				point.draw(stop.color);
				point.drawFrame(1.5, paper);
			}
		}
		const StringView mode = KeyO.pressed() ? U"SIX COLORS   /   OKLab" : U"SIX COLORS   /   RGB";
		note(gradients ? (KeyM.pressed() ? U"TWO COLORS" : mode) : U"PRINTS IN MOTION").drawAt(1114, 56, gold);
		Line{ 56, 104, 1224, 104 }.draw(1, muted.withAlpha(0.4));
		for (int32 i = 0; i < 3; ++i)
		{
			const double x = 232 + 408 * i;
			if (gradients)
			{
				const Vec2 root{ x, 404 }, corner{ x - 150, 444 };
				DrawGradient(leaf, root, i, phase, colors, glow);
				DrawGradient(ticket, corner, i, phase, colors, glow);
				if (KeyTab.pressed())
				{
					leaf.shape.drawWireframe(root, 0.8, ColorF{ 1, 0.3 });
					ticket.shape.drawWireframe(corner, 0.45, ColorF{ 1, 0.3 });
				}
			}
			else
			{
				const Transformer2D local{ Mat3x2::Scale(4).translated(x, 550) };
				if (live)
				{
					// PrintUV maps this rectangle to [0, 1] at rest.
					if (i == 0) moving[i].draw(*live);
					else moving[i].draw(*live, RectF{ -48, -100, 96, 100 });
				}
				else
				{
					moving[i].draw(print);
				}
				if (KeyTab.pressed()) Wire(moving[i]);
			}
		}
		for (int32 i = 0; i < 3; ++i)
		{
			label(gradients ? fills[i] : prints[i]).drawAt(232 + 408 * i, 608, paper);
		}
		Line{ 56, 650, 1224, 650 }.draw(1, muted.withAlpha(0.4));
		note(gradients ? U"G    Moving prints    SPACE    Pause    O    OKLab    Z    Zero    M    Two colors    TAB    Triangles    P    Ticket    W    Wave"
			: U"G    Gradients    SPACE    Pause    C    Curl    R    Rest    D    Dots    B    Brush    TAB    Triangles    P    Ticket    W    Wave")
			.drawAt(640, 683, muted);
	}
}
```
