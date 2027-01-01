# pragma once

namespace
{
	inline void DrawRally(const Font& racing, const Font& chivo)
	{
		const ColorF ink{ U"#0F1E37" }, gold{ U"#FFDB32" }, red{ U"#F33527" }, shade{ U"#AA172D" };
		const ColorF sky{ U"#68DDF2" }, blue{ U"#275781" }, white{ U"#FFFEF6" };
		{
			// Keep the road, the car and its motion streaks at the same angle.
			const Transformer2D camera{ Mat3x2::Rotate(-6_deg).translated(540, 182) };
			Rect{ -600, -240, 1680, 366 }.draw(Arg::top = ColorF{ U"#138EE3" }, Arg::bottom = ColorF{ U"#D2FFF5" });
			Circle{ 656, -18, 59 }.draw(ColorF{ U"#FFF8C6" });
			for (int32 i = 0; i < 12; ++i)
			{
				const int32 x = (i * 131 % 960);
				const int32 y = (-98 + i * 43 % 121);
				Triangle{ x - 200, y + 3, x, y - 7, x + 40, y + 3 }.draw(white.withAlpha(0.7));
			}
			for (int32 x = 0; x < 1200; x += 192)
			{
				Triangle{ x - 236, 64, x, (x * 11 % 90) - 38, x + 180, 64 }.draw(ColorF{ U"#58B4D7" });
			}
			Rect{ -600, 60, 1680, 64 }.draw(Arg::top = ColorF{ U"#0073B8" }, Arg::bottom = sky);
			Rect{ -600, 124, 1680, 400 }.draw(Arg::top = ColorF{ U"#8497AB" }, Arg::bottom = ink);
			const ColorF palm{ U"#127975" };
			for (const Vec2 crown : { Vec2{ 195, -72 }, Vec2{ 800, -24 } })
			{
				Quad{ crown, crown.movedBy(5, 0), { crown.x - 24, 124 }, { crown.x - 36, 124 } }.draw(palm);
				for (int32 i = 0; i < 7; ++i)
				{
					const Vec2 v = Vec2{ 80 - 5 * i, 0 }.rotated(i * 51_deg + 12_deg);
					Bezier2{ crown, crown + v * 0.58 + Vec2{ 3, -42 }, crown + v }.drawStroke(16, [&](double t)
					{
						return StrokeSample{ 55 * t * (1 - t), palm };
					});
				}
			}
			for (int32 x = -600; x < 1100; x += 90)
			{
				Rect{ x, 82, 6, 42 }.draw(blue);
				Rect{ x, 121, 90, 20 }.draw(white);
				Quad{ x, 121, x + 45, 121, x + 27, 141, x - 18, 141 }.draw(red);
			}
			Line{ 0, 86, 1100, 86 }.draw(6, white);
			for (int32 i = 0; i < 64; ++i)
			{
				const int32 x = (i * 89 % 1200), y = (146 + i * 61 % 320);
				Line{ x - 315, y, x, y }.draw(1 + i % 4, white.withAlpha(0), white.withAlpha(0.42));
			}
			Rect{ -600, 361, 1680, 14 }.draw(white);
			Ellipse{ 389, 312, 505, 30 }.draw(ink, ink.withAlpha(0));
			Ellipse{ 434, 308, 410, 11 }.draw(ink);

			// Wing, body, windows and reflected light.
			Quad{ 81, 62, 107, 62, 130, 128, 115, 128 }.draw(ink);
			Quad{ 42, 43, 194, 52, 180, 69, 51, 66 }.draw(ink);
			Quad{ 42, 43, 118, 47, 90, 76, 48, 73 }.draw(red);
			Polygon{ { 11, 128 }, { 156, 102 }, { 266, 40 }, { 308, 30 }, { 455, 30 },
				{ 487, 40 }, { 613, 119 }, { 760, 144 }, { 818, 175 }, { 837, 214 },
				{ 829, 266 }, { 58, 266 }, { 27, 234 } }.draw(red);
			Quad{ 12, 128, 160, 103, 613, 119, 77, 147 }.draw(ColorF{ U"#FF7750" });
			Quad{ 40, 202, 796, 238, 819, 268, 57, 268 }.draw(shade);
			Quad{ 56, 255, 829, 252, 850, 284, 43, 284 }.draw(ink);
			Quad{ 265, 263, 564, 263, 539, 271, 261, 278 }.draw(red);
			Quad{ 191, 101, 287, 46, 431, 43, 548, 118 }.draw(blue, ink, ink, blue);
			Triangle{ 451, 43, 479, 48, 607, 119 }.draw(sky);
			Quad{ 451, 43, 512, 75, 607, 119, 561, 118 }.draw(blue, sky, sky, ink);
			Quad{ 338, 45, 384, 44, 309, 106, 267, 104 }.draw(sky.withAlpha(0.37));
			Quad{ 283, 45, 304, 45, 280, 106, 255, 105 }.draw(ink);
			Quad{ 300, 31, 453, 31, 470, 38, 268, 41 }.draw(white);
			Quad{ 40, 146, 136, 149, 80, 181, 39, 171 }.draw(ink);
			Line{ 40, 154, 105, 156 }.draw(6, ColorF{ U"#FF7287" });

			// Door number, side vent and front splitter.
			Quad{ 275, 122, 510, 128, 418, 248, 186, 244 }.draw(white);
			Quad{ 529, 129, 556, 130, 470, 248, 443, 248 }.draw(gold);
			racing(U"07").drawBaseAt(114, 367, 224, ink);
			Quad{ 241, 159, 300, 160, 256, 222, 208, 222 }.draw(ink);
			for (int32 y = 174; y < 213; y += 12)
			{
				Line{ 247, y, 405 - y * 0.7, y }.draw(3, blue);
			}
			Quad{ 506, 116, 528, 110, 551, 134, 533, 134 }.draw(ink);
			RoundRect{ 481, 95, 55, 23, 9 }.draw(gold);
			Quad{ 615, 120, 755, 144, 801, 168, 678, 145 }.draw(ColorF{ U"#FF895C" });
			Quad{ 683, 152, 810, 172, 825, 195, 763, 190 }.draw(ink);
			Quad{ 708, 160, 805, 175, 811, 182, 758, 178 }.draw(white);
			Quad{ 764, 210, 835, 204, 830, 243, 741, 247 }.draw(ink);
			Line{ 773, 224, 831, 220 }.draw(4, blue);
			for (const int32 x : { 160, 656 })
			{
				const Vec2 p{ x, 234 };
				Circle{ p, 91 }.drawPie(-105_deg, 210_deg, ink);
				Circle{ p, 83 }.draw(ColorF{ U"#10111E" }).drawFrame(3, blue);
				Circle{ p, 77 }.drawArc(-70_deg, 90_deg, 2, 0, blue);
				Circle{ p, 59 }.draw(ink).drawFrame(5, white);
				Circle{ p, 46 }.drawFrame(12, blue);
				for (int32 i = 0; i < 10; ++i)
				{
					const Transformer2D spin{ Mat3x2::Rotate(i * 36_deg).translated(p) };
					Quad{ 0, 0, 14, -58, 23, -54, 7, 0 }.draw(white, blue, white, white);
				}
				Circle{ p, 15 }.draw(ink).drawFrame(4, gold);
				Circle{ p, 6 }.draw(white);
			}
			Shape2D::NStar(4, 32, 5, { 804, 177 }, 12_deg).draw(white);
		}

		Quad{ 0, 0, 646, 0, 486, 560, 0, 560 }.draw(white);
		Quad{ 0, 0, 637, 0, 477, 560, 0, 560 }.draw(ink);
		Quad{ 0, 0, 637, 0, 562, 263, 0, 294 }.draw(gold);
		Rect{ 56, 42, 84, 28 }.draw(Pattern::Checker{ ink, gold, 14 });
		chivo(U"PALM BAY GP").drawBase(36, 161, 69, ink);
		racing(U"1").drawBase(257, 31, 251, ink);
		racing(U"ST").drawBase(82, 177, 150, red);
		racing(U"PLACE").drawBase(125, 149, 250, ink);
		for (int32 x = 312; x < 485; x += 35)
		{
			Quad{ x, 105, x + 22, 105, x + 7, 149, x - 15, 149 }.draw(red);
		}

		const StringView times[]{ U"01:20.761", U"01:19.508", U"01:18.243" };
		const double width = chivo(U"00:00.000").region(44, Vec2{}).w;
		for (int32 i = 0; i < 3; ++i)
		{
			const auto time = chivo(times[i]);
			if ((time.region(44, Vec2{}).w != width) || (width > 230))
			{
				throw Error{ U"Unexpected lap time width" };
			}
			const int32 y = 354 + 72 * i;
			const ColorF color = (i == 2 ? gold : white);
			chivo(U"LAP 0", i + 1).drawBase(28, 63, y, color);
			time.drawBase(44, 216, y, color);
			if (i < 2) { Rect{ 53, y + 19, 397, 2 }.draw(white.withAlpha(0.20)); }
		}
	}
}
