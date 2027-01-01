# pragma once

namespace
{
	inline void DrawMessages(const Font& regular, const Font& bold)
	{
		const ColorF ink{ U"#0C1029" }, ice{ U"#E3F4FF" }, aqua{ U"#58EEE8" }, red{ U"#FF355A" };
		const ColorF lilac{ U"#BCB2FE" }, pink{ U"#FF89AC" }, gold{ U"#FFCC90" };
		DefaultRNG rng{ 2347 };

		// Two layers of skyline converge on the far side of the crossing.
		Rect{ 1440, 326 }.draw(Arg::top = ColorF{ U"#182877" }, Arg::bottom = pink);
		Circle{ 440, 275, 220 }.draw(lilac, pink.withAlpha(0));
		for (int32 layer : { 0, 1 })
		{
			for (int32 x = -22; x < 1440; )
			{
				const int32 w = layer ? Random(54, 125, rng) : Random(24, 65, rng);
				const int32 y = Max(-30, Random(196, 273, rng) + layer * 68 - Abs(x + w / 2 - 442) * (layer + 1) / 2);
				const ColorF wall = layer ? ink : ColorF{ U"#454796" };
				Rect{ x, y, w, 326 - y }.draw(Arg::top = wall, Arg::bottom = layer ? ColorF{ U"#353069" } : pink);
				Rect{ x + 6, y - 12, w / 3, 12 }.draw(wall);
				Line{ x + 12, y - 31, x + 12, y }.draw(2, wall);
				Circle{ x + 12, y - 31, 2 }.draw(red);
				const ColorF light = Random(rng) < 0.5 ? aqua : gold;
				for (int32 row = y + 9; row < 320; row += 12)
				{
					for (int32 col = x + 5; col < x + w - 8; col += 11)
					{
						Rect{ col, row, 7, 5 }.draw(light.withAlpha(Random(rng) < 0.19 ? 0.76 : 0.09));
					}
				}
				if (layer) { Rect{ x, y + 32, 4, 294 - y }.draw(light); }
				x += w;
			}
		}

		// Street lights, reflections and rain on the asphalt.
		Rect{ 0, 326, 1440, 234 }.draw(Arg::top = ColorF{ U"#373671" }, Arg::bottom = ink);
		for (int32 i = 0; i < 72; ++i)
		{
			const Vec2 p{ Random(0, 1440, rng), Random(298, 326, rng) };
			const ColorF light = i % 3 ? (i % 2 ? gold : aqua) : pink;
			Circle{ p, 27 }.draw(light.withAlpha(0.7), light.withAlpha(0));
			Circle{ p, Random(1, 5, rng) }.draw(ice);
			const int32 depth = Random(45, 238, rng);
			for (int32 w : { 5, 10, 18 })
			{
				RectF{ p.x - w, 326, 2 * w, depth }.draw(Arg::top = light.withAlpha(0.25), Arg::bottom = light.withAlpha(0));
			}
		}
		for (int32 i = 1; i <= 7; ++i)
		{
			const double y = 330 + 4 * i * i, w = 80 + 1.6 * (y - 330), d = i * 5;
			Quad{ 433 - w, y, 433 + w, y, 433 + w + d * 1.6, y + d, 433 - w - d * 1.6, y + d }.draw(ice.withAlpha(0.42));
		}
		Ellipse{ 433, 509, 95, 110 }.draw(red.withAlpha(0.85), red.withAlpha(0));
		Quad{ 416, 411, 451, 411, 466, 560, 393, 560 }.draw(ink.withAlpha(0.69));
		for (int32 i = 0; i < 370; ++i)
		{
			const Vec2 p{ Random(0, 1440, rng), Random(328, 560, rng) };
			RectF{ p, Random(5, 88, rng), 1.5 }.draw((i % 3 ? ink : ice).withAlpha(0.32));
			if (i % 9 == 0) { Ellipse{ p, 19, 3 }.drawFrame(1, ice.withAlpha(0.27)); }
		}

		// Signal and a single figure beneath a red umbrella.
		for (const double y : { 0, 16, 23 })
		{
			Bezier3{ { 88, 42 + y }, { 308, 130 + y }, { 600, 102 + y }, { 794, -30 + y } }.draw(2, ink);
		}
		Rect{ 78, 0, 24, 466 }.draw(Arg::left = ink, Arg::right = ColorF{ U"#30305C" });
		Rect{ 92, 112, 142, 9 }.draw(ink);
		RoundRect{ 165, 122, 156, 58, 18 }.draw(ink).drawFrame(2, lilac);
		for (const int32 x : { 195, 243, 291 }) { Circle{ x, 151, 19 }.draw(ColorF{ U"#283457" }); }
		Circle{ 291, 151, 72 }.draw(red.withAlpha(0.88), red.withAlpha(0));
		Circle{ 291, 151, 17 }.draw(ice, red);
		Circle{ 433, 313, 148 }.draw(gold.withAlpha(0.64), gold.withAlpha(0));
		Circle{ 444, 243, 118 }.draw(red.withAlpha(0.45), red.withAlpha(0));
		Ellipse{ 433, 412, 35, 5 }.draw(ink);
		for (int32 side : { -1, 1 })
		{
			Line{ 433 + side * 6, 349, 433 + side * 10, 409 }.draw(10, ink);
			Ellipse{ 433 + side * 12, 409, 8, 4 }.draw(ink);
			Line{ 433 + side * 12, 290, 433 + side * 28, 332 }.draw(LineCap::Round, LineCap::Round, 12, ink);
		}
		Quad{ 422, 278, 444, 278, 459, 359, 407, 359 }.draw(ink);
		Ellipse{ 433, 268, 18, 26 }.draw(ink);
		Quad{ 417, 259, 449, 259, 454, 298, 412, 298 }.draw(ink);
		Line{ 419, 298, 449, 333 }.draw(2, lilac.withAlpha(0.5));
		RoundRect{ 439, 327, 21, 17, 4 }.draw(ColorF{ U"#4B2B56" }).drawFrame(1, pink);
		Line{ 444, 209, 444, 303 }.draw(3, ink);
		Ellipse{ 444, 259, 80, 48 }.drawPie(-90_deg, 180_deg, red, ColorF{ U"#EC1249" });
		Ellipse{ 444, 259, 44, 48 }.drawPie(-90_deg, 180_deg, red, pink);
		Ellipse{ 444, 259, 80, 5 }.draw(ColorF{ U"#990C41" });
		for (int32 i = 0; i < 580; ++i)
		{
			const Vec2 p{ Random(0, 1440, rng), Random(0, 560, rng) };
			Line{ p, p + Vec2{ -0.23, 1 } * Random(7, 58, rng) }.draw(1, ice.withAlpha(0), ice.withAlpha(0.45));
		}
		Rect{ 0, 392, 1440, 168 }.draw(Arg::top = ink.withAlpha(0), Arg::bottom = ink);
		Rect{ 0, 458, 278, 85 }.draw(Arg::left = ink, Arg::right = ink.withAlpha(0));
		Rect{ 44, 485, 5, 34 }.draw(red);
		bold(U"夜凪交差点").draw(27, Anchor::MiddleLeft, 65, 502, ice);

		// The latest message sits below the unread divider.
		RoundRect{ 819, 15, 563, 660, 46 }.draw(ink).drawFrame(3, lilac);
		RoundRect{ 829, 25, 543, 650, 36 }.draw(Arg::top = ColorF{ U"#242849" }, Arg::bottom = ink);
		RoundRect{ 1054, 41, 93, 9, 5 }.draw(ink);
		bold(U"23:47").drawAt(17, 893, 48, ice);
		RoundRect{ 1307, 42, 27, 12, 3 }.drawFrame(1.5, ice);
		Rect{ 1310, 45, 17, 6 }.draw(aqua);
		Circle{ 887, 106, 24 }.draw(lilac);
		bold(U"?").drawAt(32, 887, 106, ink);
		bold(U"差出人不明").draw(26, Anchor::MiddleLeft, 927, 106, ice);
		Rect{ 863, 149, 475, 1 }.draw(lilac.withAlpha(0.36));
		RoundRect{ 863, 171, 292, 57, 16 }.draw(ice);
		regular(U"赤い傘の人、見える？").draw(24, Anchor::MiddleLeft, 889, 199, ink);
		RoundRect{ 1100, 245, 238, 57, 16 }.draw(aqua);
		regular(U"うん。誰なの？").drawAt(24, 1219, 273, ink);
		for (const int32 x : { 863, 1162 }) { Rect{ x, 337, 176, 1 }.draw(pink); }
		bold(U"未読 1 件").drawAt(17, 1100, 337, pink);
		RoundRect{ 863, 372, 342, 64, 16 }.draw(ice);
		regular(U"それ、明日の君だよ。").draw(28, Anchor::MiddleLeft, 889, 404, ink);
		RoundRect{ 863, 473, 228, 57, 12 }.draw(aqua);
		bold(U"近づく").drawAt(23, 977, 501, ink);
		RoundRect{ 1110, 473, 228, 57, 12 }.drawFrame(2, lilac);
		regular(U"引き返す").drawAt(23, 1224, 501, ice);
	}
}
