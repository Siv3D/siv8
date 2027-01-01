# Coastal route and animated shoreline

Place a boat on a measured closed curve and animate a band between two moving
edges. The route samples, triangle indices, hull polygons and font metrics
are prepared once. Only the shoreline vertices and the boat pose change.

## Run

Run this example with [the app runner](../../app-dev/README.md#単独作例をビルドして実行).
Watch a lap, hold Space for slow motion, then hold Tab to inspect the geometry.
Press R to reset the clock and pose. For a repeatable pass use
`--fixed-fps 60 --frames 601 --capture 0,150,300,450,600`.

## Expected

- The two halves of the boat stay visible. The bow follows the route without
  a full spin when the angle crosses the negative/positive half-turn boundary.
- The two edges of the surf move independently. The band closes at the first
  section without a gap. Tab shows the cross sections and the boat's tangent.
- The timer stays on its baseline. With Tab, the horizontal guide crosses
  the middle of the capital H in SHORE. The fixed updates slow down with Space.
- The boat completes one lap in ten simulated seconds. Display interpolation
  trails the simulation by one tick, so frame 600 is just short of the start.

## Code

```cpp
# include <Siv3D.hpp>

namespace
{
	// The first point is the bow. Keep it fixed when reversing either half.
	Polygon HullHalf(double side)
	{
		Array<Vec2> points{ { 0, -25 }, { 10 * side, -4 }, { 8 * side, 17 }, { 0, 17 } };
		Geometry2D::EnsureClockwise(points);
		return Polygon{ points };
	}

	constexpr size_t Count = 192;
	static_assert((3 <= Count) && ((Count + 1) * 2 <= Mesh2D::MaxVertexCount));
}

void Main()
{
	Window::Resize(960, 540);
	Scene::SetBackground(ColorF{ U"#0C5475" });
	const ColorF ink{ U"#103553" }, sun{ U"#FFCC54" };
	const Font font{ FontMethod::MSDF, 48, Typeface::Oxanium_ExtraBold };
	const double titleY = 248 + font.capHeight(22) / 2;
	const double timerY = 284 + font.capHeight(36) / 2;
	const Polygon port = HullHalf(-1), starboard = HullHalf(1);

	const Array<Vec2> knots{ { 420, 102 }, { 666, 127 }, { 830, 253 }, { 726, 420 },
		{ 519, 399 }, { 286, 443 }, { 113, 314 }, { 190, 173 } };
	const Spline2DMeasure route{ Spline2D::FromCatmullRom(knots, CloseRing::Yes) };
	constexpr Vec2 center{ 480, 270 };
	struct Section { Vec2 position, toLand; };
	std::array<Section, Count> coast;
	LineString island;
	for (size_t i = 0; i < Count; ++i)
	{
		// Scale this star-shaped route about its centre. A large normal offset
		// would fold over at the two tight bends.
		const Vec2 p = route.pointAtDistance(route.length() * i / Count);
		const Vec2 q = p.lerp(center, 0.32);
		coast[i] = { p, (q - p) };
		island << q;
	}
	const Polygon land{ island };
	if (land.isEmpty()) { throw Error{ U"Invalid coast: {}"_fmt(Polygon::Validate(island)) }; }
	const Polygon sand = land.scaledFrom(center, 1.10);
	// One row per cross section, plus a copy of the first row at v = 1.
	Mesh2D surf = Mesh2D::Grid(SizeF{ 1, 1 }, Size{ 1, Count });
	for (size_t i = 0; i <= Count; ++i)
	{
		surf.vertices[2 * i].color = ColorF{ U"#98FBDB" }.toFloat4();
		surf.vertices[2 * i + 1].color = ColorF{ U"#1889A1" }.toFloat4();
	}

	FixedStepClock clock{ 120_Hz, 12 };
	const double speed = (route.length() / 10);
	const double start = route.sampleAtDistance(0).tangent.getAngle();
	double previous = 0, current = 0;
	double previousAngle = start, heading = start;
	while (System::Update())
	{
		if (KeyR.down())
		{
			clock.reset();
			previous = current = 0;
			previousAngle = heading = start;
		}
		const auto frame = clock.advance(Scene::DeltaTime() * (KeySpace.pressed() ? 0.2 : 1.0));
		for (int32 i = 0; i < frame.count; ++i)
		{
			previous = current;
			current += (1.0 / 120);
			previousAngle = heading;
			const auto target = route.sampleAtDistance(current * speed, DistanceMode::Wrap);
			const double turn = Math::DeltaAngle(heading, target.tangent.getAngle());
			heading += Clamp(turn, -0.025, 0.025);
		}

		const double time = Math::Lerp(previous, current, frame.alpha);
		const auto boat = route.sampleAtDistance(time * speed, DistanceMode::Wrap);
		const bool inspect = KeyTab.pressed();
		for (size_t i = 0; i < Count; ++i)
		{
			const auto& [p, toLand] = coast[i];
			const double phase = (Math::TwoPi * i / Count);
			const Vec2 a = p + toLand * (0.89 + 0.03 * std::sin(phase * 16 + time * 2));
			const Vec2 b = p + toLand * (0.48 + 0.09 * std::sin(phase * 9 - time * 3));
			surf.vertices[2 * i].pos = Float2{ a };
			surf.vertices[2 * i + 1].pos = Float2{ b };
			if ((i % 3) == 0) { Circle{ p, 2 }.draw(ColorF{ 1.0, 0.6 }); }
		}
		surf.vertices[2 * Count].pos = surf.vertices[0].pos;
		surf.vertices[2 * Count + 1].pos = surf.vertices[1].pos;

		sand.draw(ColorF{ U"#FFDB8C" });
		surf.draw();
		land.draw(ColorF{ U"#59B889" });
		if (inspect)
		{
			for (size_t i = 0; i < Count; i += 4)
			{
				Line{ surf.vertices[2 * i].pos, surf.vertices[2 * i + 1].pos }.draw(1.5, ink);
			}
			Line{ boat.point, boat.point + boat.tangent * 62 }.draw(3, sun);
		}
		{
			const double angle = Math::LerpAngle(previousAngle, heading, frame.alpha);
			const Transformer2D transform{ Mat3x2::Rotate(angle).translated(boat.point) };
			port.draw(ColorF{ U"#FF714C" });
			starboard.draw(sun);
			RectF{ -6, -6, 12, 16 }.rounded(3).draw(Palette::White);
			RectF{ -4, -4, 8, 5 }.draw(ink);
		}

		RoundRect{ 351, 226, 258, 88, 16 }.draw(ink);
		font(U"SHORE").drawBaseAt(22, Vec2{ 480, titleY }, sun);
		font(FormatTime(Duration{ time }, U"M:ss.xx")).drawBaseAt(36, Vec2{ 480, timerY });
		if (inspect) { Line{ 351, 248, 609, 248 }.draw(1, Palette::White); }
	}
}
```
