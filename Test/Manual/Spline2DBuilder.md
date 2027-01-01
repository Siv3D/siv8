# Curved outlines | Night Garden

A botanical ticket uses the same leaf definition for a fixed rosette, two
side leaves and a flexible center leaf. The ticket joins straight edges to a
row of quadratic cutouts. Both silhouettes use one closed spline each.

## Steps

1. Start with the mouse away from the ticket. Press C to straighten just the
   tip of the center leaf. Press C again, then hold Space for a breeze.
2. Move the pointer along the bottom edge. Press N to switch between 14 and
   24 cutouts. Move away from the edge.
3. Press D to show the center leaf's control handles, sampled outline and
   triangles. Move the pointer close to the outline and try C and Space again.

## Expected results

- The tip edit leaves both lower curves unchanged. The wind moves the
  shoulders less than the tip. The base stays planted and the veins follow
  the leaf. The rosette on the stub remains still.
- Only nearby cutouts deepen. There should be no gaps or doubled edges
  where they meet or at the straight closing edge on the left.
- In the overlay, gold dots mark the four joins. The white ring tracks
  the nearest point on the original curves. The triangle count can change
  without the silhouette breaking up.

## Complete code

```cpp
# include <Siv3D.hpp>

namespace
{
	Spline2D Leaf(double halfWidth, double curl, double wind)
	{
		const Vec2 root{ 0, 0 }, tip{ wind + curl, -100 };
		const Vec2 left{ -halfWidth, -30 }, right{ halfWidth, -30 };
		const Vec2 rise{ 0.36 * wind, -30 };
		const Vec2 L = left + rise, R = right + rise;
		// Match the quadratic's end derivative at each shoulder.
		const Vec2 handle = rise * (2.0 / 3);
		const Vec2 a{ 0.8 * wind - halfWidth / 3, -90 };
		const Vec2 b{ 0.8 * wind + halfWidth / 3, -90 };

		Spline2DBuilder path{ root };
		path.reserve(4);
		return path.quadTo(left, L).cubicTo(L + handle, a, tip)
			.cubicTo(b, R + handle, R).quadTo(right, root).build(CloseRing::Yes);
	}

	Polygon Ticket(int32 count, Vec2 mouse)
	{
		Spline2DBuilder path{ { 70, 82 } };
		path.reserve(count + 3);
		path.lineTo({ 1050, 82 }).lineTo({ 1050, 506 });
		const double step = 980.0 / count;
		for (int32 i = count; 0 < i; --i)
		{
			const double x = 70 + (i - 0.5) * step;
			const double distance = mouse.distanceFrom({ x, 506 });
			const double depth = 10 + 29 * Max(0.0, 1 - distance / 100);
			path.quadTo({ x, 506 - 2 * depth }, { 70 + (i - 1) * step, 506 });
		}
		return path.build(CloseRing::Yes).toPolygon(0.25);
	}

	void DrawVeins(const Spline2D& leaf, ColorF color)
	{
		// Match both sides from base to tip. Interpolate their handles as well.
		for (size_t i = 0; i < 2; ++i)
		{
			const auto& left = leaf.segment(i);
			const auto right = leaf.segment(3 - i).reversed();
			const auto axis = left.lerp(right, 0.5);
			axis.subcurve((i == 0 ? 0.06 : 0.0), (i == 0 ? 1.0 : 0.88)).draw(0.85, color);
			for (const double t : { 0.32, 0.68 })
			{
				const Vec2 base = axis.pointAt(t - 0.15);
				for (const Vec2 end : { left.pointAt(t), right.pointAt(t) })
				{
					Line{ base, axis.pointAt(t).lerp(end, 0.78) }.draw(0.55, color);
				}
			}
		}
	}

	void Inspect(const Spline2D& path, const Polygon& fill)
	{
		fill.drawWireframe(0.4, ColorF{ 0.1, 0.36 });
		for (const auto& c : path.segments())
		{
			Line{ c.p0, c.p1 }.draw(0.7, Palette::White);
			Line{ c.p3, c.p2 }.draw(0.7, Palette::White);
			for (const Vec2 p : { c.p1, c.p2 }) Circle{ p, 1.5 }.draw(Palette::White);
		}
		for (const Vec2 p : fill.outer()) Circle{ p, 0.8 }.draw(ColorF{ 0.1 });
		for (const auto& c : path.segments()) Circle{ c.p0, 2.1 }.draw(Palette::Gold);
		if (const auto hit = path.computeClosestPoint(Cursor::PosF()); hit && hit->distanceSq < 400)
		{
			Circle{ hit->point, 3 }.drawFrame(1, Palette::White);
		}
	}
}

void Main()
{
	Window::Resize(1120, 630);
	Scene::Configure(SceneConfig::Fixed({ 1120, 630 }));
	Scene::SetMSAASampleCount(MSAASampleCount::X4MSAA);
	const ColorF ink{ U"#103835" }, paper{ U"#FFECC8" }, gold{ U"#F5AB58" };
	const ColorF jade{ U"#33977A" }, lime{ U"#C9E778" }, red{ U"#DB563B" };
	Scene::SetBackground(ColorF{ U"#092725" });
	const Font title{ 84, Typeface::ChangaOne_Italic };
	const Font label{ 18, Typeface::Bold }, small{ 15, Typeface::Medium };
	const Font number{ 32, Typeface::Oxanium_ExtraBold };

	// Prepare once for the largest scale at which each part is used.
	const Polygon petal = Leaf(19, 0, 0).toPolygon().scaledFromOrigin(0.5);
	const Polygon side = Leaf(22, 5, 0).toPolygon(0.25).scaledFromOrigin(1.65);
	bool curled = true, inspect = false;
	int32 count = 14;
	double time = 0;
	Spline2D leaf;
	Polygon center, ticket;
	Vec2 previous{ 0, 0 };
	while (System::Update())
	{
		if (KeyD.down()) inspect = not inspect;
		if (leaf.isEmpty() || KeyC.down() || KeySpace.pressed())
		{
			if (KeyC.down()) curled = not curled;
			if (KeySpace.pressed()) time += Scene::DeltaTime();
			leaf = Leaf(24, curled ? 12 : 0, 18 * std::sin(time * 3));
			center = leaf.toPolygon(0.5 / 2.5);
		}
		Vec2 mouse = Cursor::PosF();
		if (100 <= Abs(mouse.y - 506)) mouse = { 0, 0 };
		if (not ticket || KeyN.down() || mouse != previous)
		{
			if (KeyN.down()) count = (count == 14 ? 24 : 14);
			ticket = Ticket(count, mouse);
			previous = mouse;
		}

		ticket.draw(Vec2{ 0, 9 }, ColorF{ 0, 0.24 });
		ticket.draw(paper);
		Line{ 852, 94, 852, 472 }.draw(LineStyle::Dashed, 2, ink);
		Circle{ 280, 285, 174 }.drawFrame(2, ink);
		Circle{ 280, 285, 165 }.draw(ink);
		Circle{ 280, 244, 94 }.draw(gold);
		for (int32 i = -6; i <= 6; ++i)
		{
			const Vec2 v = Vec2{ 0, -1 }.rotated(i * 13_deg);
			Line{ Vec2{ 280, 244 } + v * 99, Vec2{ 280, 244 } + v * 110 }.draw(2, gold);
		}
		const Vec2 root{ 280, 409 };
		for (const double sign : { -1.0, 1.0 })
		{
			side.drawTransformed(sign * 51_deg, root, jade);
			Line{ root, root + Vec2{ 0, -136 }.rotated(sign * 51_deg) }.draw(2, lime);
		}
		{
			const Transformer2D local{ Mat3x2::Scale(2.5).translated(root), TransformCursor::Yes };
			center.draw(lime);
			DrawVeins(leaf, ink);
			if (inspect) Inspect(leaf, center);
		}

		label(U"CONSERVATORY     /     07").draw(490, 135, red);
		title(U"Night").draw(486, 155, ink);
		title(U"Garden").draw(486, 232, ink);
		Line{ 490, 349, 809, 349 }.draw(1.5, ink);
		number(U"18:00").draw(490, 365, ink);
		label(U"JULY  24").draw(716, 369, ink);
		small(U"EVENING ADMISSION").draw(490, 413, ink);
		label(U"ADMIT ONE").drawAt(951, 149, ink);
		for (int32 i = 0; i < 12; ++i)
		{
			petal.drawTransformed(i * 30_deg, { 951, 252 }, red);
		}
		Circle{ 951, 252, 12 }.draw(gold);
		number(U"042").drawAt(951, 348, ink);
		for (int32 i = 0; i < 22; ++i)
		{
			Rect{ 886 + i * 6, 392, 1 + (i * 7 % 5), 40 }.draw(ink);
		}
		small(U"C    Curl          Hold SPACE    Wind          D    Inspect          N    Cutouts          Mouse    Shape the edge")
			.drawAt(560, 566, paper);
	}
}
```
