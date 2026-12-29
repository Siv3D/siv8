# pragma once

namespace
{
	inline void DrawDepartures(const Font& narrow, const Font& caption)
	{
		const ColorF ink{ U"#07161B" }, mint{ U"#61F7CE" }, white{ U"#F1F5EB" }, orange{ U"#FFAE50" };
		const ColorF steel{ U"#324952" }, bright{ U"#AAC2C2" };

		// Platform wall behind the sign.
		Rect{ 1440, 384 }.draw(Arg::top = steel, Arg::bottom = ink);
		Rect{ 0, 175, 1440, 30 }.draw(ColorF{ U"#21716D" });
		Rect{ 0, 209, 1440, 4 }.draw(ColorF{ U"#54ADA3" });
		for (int32 x = 60; x < 1440; x += 120)
		{
			Rect{ x, 0, 2, 384 }.draw(ink.withAlpha(0.5));
			Rect{ x + 2, 0, 1, 384 }.draw(white.withAlpha(0.1));
		}
		for (int32 x : { 96, 1344 })
		{
			for (int32 y : { 52, 332 })
			{
				Circle{ x, y, 5 }.draw(ink).drawFrame(1, bright.withAlpha(0.3));
			}
		}
		RoundRect{ 134, 32, 1172, 334, 6 }.draw(ink);
		const ScopedViewport2D viewport{ 140, 32, 1160, 320 };
		Rect{ 0, 0, 1160, 320 }.draw(Arg::top = ColorF{ U"#203743" }, Arg::bottom = ColorF{ U"#0B1D26" });
		RoundRect{ 13, 13, 1134, 294, 12 }.draw(ink).drawFrame(2, steel);
		Rect{ 34, 32, 1092, 55 }.draw(ColorF{ U"#132D33" });
		Rect{ 34, 32, 10, 55 }.draw(mint);
		narrow(U"湾岸線").draw(37, Anchor::MiddleLeft, 60, 59, mint);
		caption(U"BAY LINE").draw(20, Anchor::MiddleLeft, 164, 60, mint);
		Rect{ 293, 42, 2, 35 }.draw(steel);
		caption(U"発車案内").draw(24, Anchor::MiddleLeft, 318, 59, white);
		caption(U"DEPARTURES").draw(17, Anchor::MiddleLeft, 432, 60, bright);
		for (int32 x = 820; x < 918; x += 16)
		{
			Quad{ x, 76, x + 12, 43, x + 20, 43, x + 8, 76 }.draw(steel);
		}
		Rect{ 953, 32, 173, 55 }.draw(mint);
		narrow(U"03").draw(47, Anchor::MiddleLeft, 980, 59, ink);
		narrow(U"番線").draw(34, Anchor::MiddleLeft, 1046, 59, ink);

		narrow(U"23:58").draw(85, Anchor::MiddleLeft, 42, 158, orange);
		RoundRect{ 266, 119, 133, 78, 5 }.draw(orange);
		narrow(U"最終").drawAt(58, 332, 158, ink);
		const auto destination = narrow(U"海底都市中央行き");
		if (destination.region(92).w > 580)
		{
			throw Error{ U"Destination overlaps the arrow" };
		}
		destination.draw(92, Anchor::MiddleLeft, 431, 158, white);
		for (int32 x : { 1030, 1068 })
		{
			Line{ x, 129, x + 26, 158 }.draw(9, mint);
			Line{ x + 26, 158, x, 187 }.draw(9, mint);
		}
		for (int32 y = 99; y < 218; y += 4)
		{
			Rect{ 34, y, 1092, 1 }.draw(ink.withAlpha(0.14));
		}
		Rect{ 34, 227, 1092, 2 }.draw(steel);
		narrow(U"次は").draw(32, Anchor::MiddleLeft, 42, 263, mint);
		narrow(U"第七埠頭").draw(39, Anchor::MiddleLeft, 113, 263, white);
		caption(U"PIER 7").draw(18, Anchor::MiddleLeft, 253, 265, bright);
		Rect{ 381, 261, 720, 5 }.draw(steel);
		Rect{ 381, 261, 144, 5 }.draw(mint);
		for (int32 x = 381; x <= 1101; x += 144)
		{
			Circle{ x, 263, 9 }.draw(ink).drawFrame(4, x <= 525 ? mint : bright);
		}
		Circle{ 525, 263, 21 }.drawFrame(2, mint);
		Circle{ 525, 263, 5 }.draw(mint);
	}
}
