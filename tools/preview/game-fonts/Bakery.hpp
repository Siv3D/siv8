# pragma once

namespace
{
	inline void DrawBakery(const Font& medium, const Font& bold, const Font& extraBold)
	{
		const ColorF cream{ U"#FFF9E6" }, gold{ U"#FFC542" }, toast{ U"#D27232" }, cocoa{ U"#813D2A" };
		const ColorF ink{ U"#4A231E" }, rose{ U"#EA5252" }, jam{ U"#AB3139" }, teal{ U"#18877E" };

		// A scalloped awning above a gingham tablecloth.
		Rect{ 1440, 560 }.draw(Arg::top = ColorF{ U"#FFE396" }, Arg::bottom = cream);
		Rect{ 1440, 366 }.draw(Pattern::PolkaDot{ cream.withAlpha(0.55), ColorF{ 0, 0 }, 32, 0.23, 45_deg });
		for (int32 x = 40; x < 1440; x += 80)
		{
			const auto stripe = (x % 160 == 40) ? rose : cream;
			Circle{ x, 26, 40 }.drawPie(90_deg, 180_deg, toast.withAlpha(0.25));
			Circle{ x, 18, 40 }.drawPie(90_deg, 180_deg, stripe);
			Rect{ x - 40, 0, 80, 19 }.draw(stripe);
			Circle{ x, 18, 32 }.drawArc(100_deg, 160_deg, 2, 0, cocoa.withAlpha(0.16));
		}
		Rect{ 0, 366, 1440, 194 }.draw(ColorF{ U"#FFD9C1" });
		for (int32 x = 0; x < 1440; x += 64) { Rect{ x, 366, 32, 194 }.draw(rose.withAlpha(0.23)); }
		for (int32 y = 382; y < 560; y += 64) { Rect{ 0, y, 1440, 32 }.draw(rose.withAlpha(0.23)); }

		// Glazed ceramic plate.
		Ellipse{ 378, 430, 331, 103 }.draw(jam.withAlpha(0.28));
		Ellipse{ 367, 408, 331, 107 }.draw(teal);
		Ellipse{ 367, 390, 331, 107 }.draw(cream).drawFrame(7, teal);
		Ellipse{ 367, 390, 313, 93 }.drawFrame(3, teal);
		Ellipse{ 367, 390, 287, 78 }.draw(ColorF{ U"#D9EEE1" });
		for (const Vec2 p : { Vec2{ 383, 425 }, Vec2{ 415, 438 }, Vec2{ 528, 421 } })
		{
			Circle{ p, 5 }.draw(gold).drawFrame(2, toast);
			Circle{ p.movedBy(9, -7), 3 }.draw(toast);
		}

		// Buns with scored crusts, chocolate faces and sugared cheeks.
		const auto bun = [&](Vec2 pos, double tilt, bool chocolate)
		{
			Ellipse{ pos.movedBy(4, 108), 142, 28 }.draw(cocoa.withAlpha(0.25), cocoa.withAlpha(0));
			const Transformer2D transform{ Mat3x2::Rotate(tilt).translated(pos) };
			const ColorF crust = chocolate ? cocoa : toast;
			const ColorF dough = chocolate ? ColorF{ U"#DD8A51" } : ColorF{ U"#FFDF7C" };
			for (int32 side : { -1, 1 })
			{
				Circle{ side * 98, -72, 47 }.draw(Arg::top = dough, Arg::bottom = crust).drawFrame(5, cocoa);
				Circle{ side * 98, -72, 27 }.draw(crust);
			}
			Ellipse{ 0, 0, 151, 123 }.draw(Arg::top = dough, Arg::bottom = cream).drawFrame(5, cocoa);
			Ellipse{ 0, -8, 150, 112 }.draw(Arg::top = dough, Arg::bottom = crust);
			Ellipse{ 0, -25, 140, 93 }.draw(dough.withAlpha(0.65), dough.withAlpha(0));
			Ellipse{ 0, -8, 140, 102 }.drawArc(LineCap::Round, -59_deg, 25_deg, 4, 3, cream.withAlpha(0.55));
			for (int32 x : { -38, 0, 38 })
			{
				const Transformer2D slash{ Mat3x2::Rotate(32_deg).translated(x, x ? -72 : -77) };
				Ellipse{ 0, 0, 8, 23 }.draw(crust);
				Ellipse{ 1, 4, 6, 19 }.draw(cream.withAlpha(0.8));
			}
			for (int32 side : { -1, 1 })
			{
				Ellipse{ 87 * side, 27, 22, 11 }.draw(ColorF{ U"#FF9686" });
				if (chocolate)
				{
					Circle{ 61 * side, 6, 13 }.drawArc(LineCap::Round, -66_deg, 132_deg, 4, 4, ink);
				}
				else
				{
					Ellipse{ 61 * side, 0, 10, 14 }.draw(ink);
					Circle{ 61 * side - 2, -5, 3 }.draw(cream);
				}
			}
			Ellipse{ 0, 29, 45, 33 }.draw(cream);
			Ellipse{ 0, 16, 13, 9 }.draw(ink);
			Line{ 0, 18, 0, 30 }.draw(4, ink);
			for (int32 x : { -10, 10 }) { Circle{ x, 29, 10 }.drawArc(LineCap::Round, 90_deg, 180_deg, 2, 2, ink); }
		};
		bun({ 498, 277 }, 9_deg, true);
		bun({ 231, 316 }, -8_deg, false);
		Shape2D::Heart(24, { 319, 120 }, -12_deg).draw(rose).drawFrame(4, cream);
		for (const Vec2 p : { Vec2{ 98, 154 }, Vec2{ 614, 123 }, Vec2{ 692, 255 }, Vec2{ 613, 401 } })
		{
			Shape2D::NStar(4, 31, 10, p, 8_deg).draw(gold).drawFrame(4, cream);
			Circle{ p.movedBy(28, -23), 5 }.draw(toast);
		}

		// Ribbon and recipe name.
		for (int32 side : { -1, 1 })
		{
			const Transformer2D fold{ Mat3x2::Scale(side, 1).translated(1050, 132) };
			Quad{ 153, -10, 229, -10, 206, 17, 153, 17 }.draw(rose);
			Quad{ 153, 17, 206, 17, 229, 44, 153, 44 }.draw(rose);
			Triangle{ 153, 44, 153, 27, 178, 27 }.draw(jam);
		}
		RoundRect{ 872, 103, 356, 56, 7 }.draw(jam);
		bold(U"新しいレシピを発見！").drawAt(28, 1054, 130, cream);
		const auto style = TextStyle::RoundOutlineShadow(0, 7, cream, { 0, 7 }, toast);
		extraBold(U"ふたごのくまパン").drawAt(style, 76, 1050, 226, cocoa);
		medium(U"はちみつとココア、ふたつでひと組。").drawAt(28, 1060, 307, ink);

		RoundRect{ 744, 408, 246, 90, 45 }.draw(cream).drawFrame(4, cocoa);
		bold(U"売り値").drawAt(21, 805, 453, cocoa);
		Circle{ 875, 454, 21 }.draw(gold).drawFrame(3, toast);
		Circle{ 875, 454, 15 }.drawFrame(2, cream);
		Rect{ 873, 446, 4, 16 }.draw(toast);
		extraBold(U"320").drawAt(35, 937, 452, ink);
		RoundRect{ 1023, 416, 328, 90, 45 }.draw(ColorF{ U"#115854" });
		RoundRect{ 1023, 406, 328, 90, 45 }.draw(teal).drawFrame(4, cream);
		bold(U"お店に並べる").drawAt(34, 1170, 450, cream);
		Triangle{ 1299, 438, 1317, 451, 1299, 464 }.draw(cream);
	}
}
