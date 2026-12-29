# pragma once

namespace
{
	inline void DrawDive(const Font& pixel)
	{
		// The sprites share a ten-colour palette and a 360 by 140 grid.
		constexpr ColorF colors[]{
			ColorF{ U"#070F31" }, ColorF{ U"#233069" }, ColorF{ U"#3265AD" }, ColorF{ U"#38E8EC" }, ColorF{ U"#FFFFE5" },
			ColorF{ U"#FFDF45" }, ColorF{ U"#FD8A25" }, ColorF{ U"#B44232" }, ColorF{ U"#C23881" }, ColorF{ U"#FF78AB" }
		};
		const auto& [ink, dusk, deep, cyan, white, gold, orange, rust, plum, pink] = colors;
		const auto block = [](int32 x, int32 y, int32 w, int32 h, ColorF color)
		{
			Rect{ x * 4, y * 4, w * 4, h * 4 }.draw(color);
		};
		const auto sprite = [&](int32 x, int32 y, int32 scale, std::initializer_list<StringView> rows)
		{
			for (const auto row : rows)
			{
				for (int32 i = 0; const auto ch : row)
				{
					if (ch != U'.') { block(x + i * scale, y, scale, scale, colors[ch - U'0']); }
					++i;
				}
				y += scale;
			}
		};

		// Shafts of sunlight and a school of fish behind the reef.
		DefaultRNG rng{ 8348 };
		Rect{ 1440, 560 }.draw(Arg::top = ColorF{ U"#0DD7CB" }, Arg::bottom = ColorF{ U"#141553" });
		for (int32 y = 20; y < 123; ++y)
		{
			for (const int32 x : { 57, 74, 103, 193, 215, 266, 332, 341 })
			{
				block(x - y / 2, y, (x % 3 ? 18 : 6), 1, white.withAlpha((123 - y) * 0.0011));
			}
		}
		for (int32 i = 0; i < 185; ++i)
		{
			const Point p{ Random(1, 358, rng), Random(20, 132, rng) };
			block(p.x, p.y, 1, 1, cyan.withAlpha(0.45));
		}
		for (int32 i = 0; i < 10; ++i)
		{
			const Point p{ 174 + i * 8, 35 + (i * 13 % 20) };
			block(p.x, p.y, 6, 2, dusk.withAlpha(0.65));
			block(p.x + 1, p.y - 1, 3, 4, dusk.withAlpha(0.65));
			block(p.x + 6, p.y - 1, 2, 4, dusk.withAlpha(0.65));
		}
		for (int32 x = 0; x < 360; x += 5)
		{
			const int32 y = Random(95, 106, rng) - Max(0, 48 - Min(x, 355 - x));
			block(x, y, 5, 140 - y, ink.withAlpha(0.28));
		}
		const auto ridge = [](int32 x) { return 122 - Max(0, 43 - Min(x, 360 - x)) + static_cast<int32>(5 * std::sin(x * 0.087)); };
		for (const int32 x : { 4, 59, 123, 198, 217, 287, 312, 340 })
		{
			sprite(x, ridge(x + 6) - 26, 2, { U"...3", U"..32", U"..32", U"..23", U"...23...3", U"...23..32",
				U"3..23..32", U"32.32.32", U".32.3.32", U"..32332", U"...322", U"...23", U"...23", U"...32", U"...32" });
		}
		for (const int32 x : { 2, 36, 134, 187, 262, 328 })
		{
			sprite(x, ridge(x + 11) - 23, 2, { U"...9", U"...9", U"9..98", U"9...8..9", U"98..8.98", U".8988.8",
				U"...8988...9", U"....8....98", U"....898888", U".....88", U".....88", U"....888", U"....88", U"....88" });
		}
		for (int32 x = 0; x < 360; x += 3)
		{
			const int32 top = ridge(x) + Random(-2, 2, rng);
			block(x, top, 3, 140 - top, ink);
			block(x, top, 3, Random(8, 13, rng), dusk);
			block(x, top, 3, Random(4, 8, rng), deep);
			block(x, top, 3, 2, cyan.withAlpha(0.7));
			block(x + 1, top + Random(4, 12, rng), 1, 2, ink);
		}

		// Headlight, propeller wake and the salvage sub.
		for (int32 i = 0; i < 99; ++i)
		{
			const int32 half = (2 + i / 4);
			block(124 + i, 81 - half, 1, half * 2, gold.withAlpha((99 - i) * 0.004));
		}
		for (const Point p : { Point{ 15, 43 }, Point{ 34, 54 }, Point{ 23, 65 }, Point{ 40, 74 }, Point{ 32, 81 } })
		{
			sprite(p.x, p.y, 1, { U".33", U"4..3", U"3..3", U".33" });
		}
		sprite(50, 51, 2, {
			U"..............0000000", U"..............0445770",
			U"..............0770000", U"..............010",
			U"............00000000", U"............04555560",
			U"............06666660", U".............00000000000000",
			U"..01..000000555555555555555500", U".043004660554444445500000555550",
			U".0430066054455555550111110555550", U"..0207605555555555012333210555550",
			U"...007705500005550123444321055550", U"...107055013310550134443331055550000",
			U"...0010550132105501343111210555504450", U"..02070555000055501331111110555504450",
			U".04301055555555550122111311055550000", U".03300106677777666011111110666660",
			U"..00.0006666667766602222206666660", U"........066666666666000006666660",
			U".........0777777777777777777770", U"..........00077777777777777000",
			U".............00000000000000"
		});
		sprite(266, 41, 2, {
			U".........000000", U".......0089999800",
			U".....00899999999800", U"....0899444999449980",
			U"...089444999999999980", U"...099449999999499990",
			U"..08999999999999999980", U"..08999999999999999980",
			U".0899999999999999999980", U".0899990099999900999980",
			U".0899990099999900999980", U".0889940099999900499880",
			U".0889999999889999999880", U".0888999999999999998880",
			U"..08888888888888888880", U"...001800188881008100",
			U"....090..088880..090", U"...090...090090...090",
			U"...080...090090...080", U"....090.090..090.090",
			U"....080.080..080.080", U".....0...0....0...0"
		});
		for (const Point p : { Point{ 180, 72 }, Point{ 208, 80 }, Point{ 236, 88 } })
		{
			sprite(p.x, p.y, 1, {
				U"...444444", U"..43344334", U".4333443334", U"433334433334", U"444444444444",
				U".3223443223", U"..32344323", U"...334433", U"....2332", U".....33"
			});
		}
		sprite(141, 73, 1, { U"...4", U"...4", U"..454", U"4455544", U"..454", U"...4", U"...4" });
		const auto shadow = TextStyle::Shadow({ 4, 4 }, ink);
		pixel(U"CHAIN x3").drawBase(shadow, 112.0 / 3, 524, 212, white);
		pixel(U"+500").drawBase(shadow, 224.0 / 3, 524, 264, gold);

		// A 56 px em gives Jersey 10 capitals a 30 px height.
		block(0, 0, 360, 19, ink);
		block(0, 19, 360, 1, cyan);
		pixel(U"SCORE").drawBase(56, 36, 52, gold);
		pixel(U"024850").drawBase(224.0 / 3, 172, 56, white);
		pixel(U"DEPTH").drawBase(56, 416, 52, cyan);
		pixel(U"086 M").drawBase(224.0 / 3, 552, 56, white);
		pixel(U"OXYGEN").drawBase(56, 764, 52, cyan);
		for (int32 i = 0; i < 15; ++i) { block(231 + i * 4, 6, 3, 7, i < 11 ? cyan : dusk); }
		for (int32 x : { 308, 324, 340 })
		{
			sprite(x, 5, 1, { U".999...999", U"94499099999", U"94999999999", U"99999999999", U".999999999",
				U"..9999999", U"...99999", U"....999", U".....9" });
		}
	}
}
