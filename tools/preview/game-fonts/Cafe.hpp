# pragma once

namespace
{
	inline void DrawCafe()
	{
		const ColorF ink{ U"#091422" }, aqua{ U"#74E1E1" }, amber{ U"#FFB663" }, cream{ U"#FFF0C3" };
		DefaultRNG rng{ 1978 };

		// The skyline and its reflection on the wet street.
		Rect{ 0, 0, 720, 188 }.draw(Arg::top = ink, Arg::bottom = ColorF{ U"#388895" });
		for (int32 x = 100; x < 720; )
		{
			const int32 w = Min(Random(23, 57, rng), (720 - x));
			const int32 y = Random(34, 111, rng);
			Rect{ x, y, w, 146 - y }.draw(ink.withAlpha(Random(0.3, 0.8, rng)));
			for (int32 row = y + 7; row < 132; row += 11)
			{
				for (int32 col = x + 5; col < x + w - 6; col += 10)
				{
					if (Random(rng) < 0.32)
					{
						Rect{ col, row, 5, 3 }.draw((Random(rng) < 0.4 ? amber : aqua).withAlpha(0.45));
					}
				}
			}
			x += w;
		}
		Rect{ 0, 146, 720, 42 }.draw(Arg::top = ColorF{ U"#235260" }, Arg::bottom = ink);
		for (int32 i = 0; i < 44; ++i)
		{
			const ColorF light = (i % 3 == 0) ? aqua : (i % 3 == 1) ? amber : ColorF{ U"#F26965" };
			const Vec2 p{ Random(132, 693, rng), Random(115, 145, rng) };
			const double r = Random(1.5, 5.2, rng);
			Circle{ p, 5 * r }.draw(light.withAlpha(0.5), light.withAlpha(0));
			Circle{ p, r }.draw(light.withAlpha(0.9), light.withAlpha(0.4));
			Ellipse{ p.x, 149, r, 34 }.draw(light.withAlpha(0.4), light.withAlpha(0));
		}

		// Rain on the glass. Leave the left side in shadow for vertical lettering.
		for (int32 i = 0; i < 225; ++i)
		{
			const Vec2 p{ Random(104, 713, rng), Random(3, 181, rng) };
			const double length = Random(3.0, 26.0, rng);
			Line{ p - Vec2{ -0.22, 1 } * Min(p.y - 1, length), p }.draw(1, aqua.withAlpha(0), ColorF{ 0.9, 0.25 });
			if (i % 4 == 0)
			{
				Ellipse{ p, 1.2, 2.2 }.draw(Arg::top = ink.withAlpha(0.3), Arg::bottom = ColorF{ 1, 0.7 });
			}
		}
		for (const int32 x : { 137, 368, 631, 708 })
		{
			Rect{ x, 0, 12, 188 }.draw(ink);
			Rect{ x, 0, 2, 188 }.draw(aqua.withAlpha(0.2));
		}
		Rect{ 0, 185, 720, 9 }.draw(ink);
		Rect{ 0, 194, 720, 206 }.draw(Arg::top = ColorF{ U"#523338" }, Arg::bottom = ink);
		Ellipse{ 352, 222, 323, 88 }.draw(ColorF{ 1, 0.5, 0.15, 0.65 }, amber.withAlpha(0));
		for (int32 i = 0; i < 90; ++i)
		{
			const RectF grain{ Random(20, 580, rng), Random(195, 294, rng), Random(7, 137, rng), 1 };
			grain.draw(((i % 2) ? amber : ink).withAlpha(0.15));
		}
		Rect{ 0, 0, 232, 400 }.draw(Arg::left = ink, Arg::right = ink.withAlpha(0));

		// Brass pendant.
		Circle{ 259, 80, 80 }.draw(amber.withAlpha(0.65), amber.withAlpha(0));
		Rect{ 257, 0, 4, 40 }.draw(ink);
		RoundRect{ 250, 29, 18, 17, 3 }.draw(Arg::left = amber, Arg::right = ink);
		Ellipse{ 259, 75, 57, 38 }.drawPie(-90_deg, 180_deg, ColorF{ U"#A45731" }, ColorF{ U"#42222A" });
		Ellipse{ 259, 75, 56, 10 }.draw(cream, amber).drawFrame(2, amber);
		Circle{ 259, 80, 12 }.draw(cream);
		Circle{ 259, 82, 49 }.draw(cream.withAlpha(0.65), amber.withAlpha(0));

		// A book under the lamp and a plant at the far end of the counter.
		const Quad cover{ 169, 212, 286, 203, 346, 222, 218, 235 };
		cover.movedBy(0, 13).draw(ink);
		Quad{ 218, 235, 344, 222, 344, 233, 218, 246 }.draw(amber, cream, amber, amber);
		Quad{ 169, 212, 218, 235, 218, 248, 169, 225 }.draw(ink);
		cover.draw(ColorF{ U"#25383E" }).drawFrame(1, amber);
		Line{ 196, 210, 249, 232 }.draw(2, amber);
		Line{ 665, 92, 665, 191 }.draw(3, ink);
		for (int32 i = 0; i < 8; ++i)
		{
			const Vec2 stem{ 665, 117 + i * 9 };
			const Vec2 tip = stem + Vec2{ (i % 2) ? 42 : -58, -38 + i * 3 };
			const Vec2 mid = (stem + tip) * 0.5;
			Quad{ stem, mid.movedBy(0, -15), tip, mid.movedBy(0, 12) }.draw(ink, ColorF{ U"#276261" }, ink, ink);
		}
		Quad{ 627, 175, 703, 175, 695, 222, 636, 222 }.draw(ColorF{ U"#774239" }, ink, ink, ink);
		Rect{ 624, 171, 82, 8 }.draw(Arg::left = ColorF{ U"#955538" }, Arg::right = ink);

		// Porcelain, coffee and steam.
		const ColorF glaze{ U"#C78559" }, shadow{ U"#573438" };
		Ellipse{ 527, 240, 121, 20 }.draw(ink, ink.withAlpha(0));
		Ellipse{ 493, 235, 87, 17 }.draw(Arg::left = glaze, Arg::right = shadow);
		Ellipse{ 493, 230, 87, 17 }.draw(shadow, glaze).drawFrame(2, cream);
		Ellipse{ 549, 193, 22, 17 }.drawFrame(9, glaze).drawFrame(2, cream);
		Ellipse{ 493, 227, 32, 8 }.draw(glaze);
		Ellipse{ 493, 168, 58, 64 }.drawPie(90_deg, 180_deg, cream, glaze);
		Ellipse{ 493, 168, 57, 63 }.drawArc(205_deg, 52_deg, 2, 1, cream);
		Ellipse{ 493, 168, 58, 15 }.draw(cream);
		Ellipse{ 493, 168, 53, 12 }.draw(ink, ColorF{ U"#733729" });
		Ellipse{ 493, 168, 50, 10 }.drawArc(272_deg, 57_deg, 1, 1, amber);
		for (const double x : { 472, 492, 512 })
		{
			Bezier3{ { x, 155 }, { x + 29, 127 }, { x - 30, 113 }, { x + 7, 81 } }
				.draw(3, Arg::start = cream.withAlpha(0.42), Arg::end = cream.withAlpha(0));
		}
	}
}
