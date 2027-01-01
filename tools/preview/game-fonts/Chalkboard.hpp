# pragma once

namespace
{
	inline void DrawChalkboard(const Font& marker)
	{
		const ColorF slate{ U"#153933" }, white{ U"#FFFAE8" }, gold{ U"#FFE780" };
		const ColorF pink{ U"#FFAFAC" }, blue{ U"#A0E8EA" }, wood{ U"#75422D" };
		DefaultRNG rng{ 812 };

		// Eraser streaks and the long light from the classroom windows.
		Rect{ 1440, 560 }.draw(Arg::topLeft = ColorF{ U"#387365" }, Arg::bottomRight = slate);
		for (int32 i = 0; i < 100; ++i)
		{
			const Vec2 p{ Random(0, 1440, rng), Random(0, 540, rng) };
			const Transformer2D tilt{ Mat3x2::Rotate(Random(-0.2, 0.2, rng)).translated(p) };
			Ellipse{ 0, 0, Random(80, 260, rng), Random(4, 48, rng) }.draw(white.withAlpha(0.05), white.withAlpha(0));
		}
		for (int32 x : { -210, 30, 270 })
		{
			const ColorF ray = gold.withAlpha(0.12), fade = gold.withAlpha(0);
			Quad{ x, 0, x + 203, 0, x + 535, 542, x + 332, 542 }.draw(ray, ray, fade, fade);
		}
		const auto stroke = [](Vec2 a, Vec2 b, const ColorF& color, double width = 4)
		{
			Line{ a, b }.draw(LineCap::Round, LineCap::Round, width, color);
			Line{ a.movedBy(1, -3), b.movedBy(-2, 3) }.draw(2, color.withAlpha(0.5));
		};
		{
			const Transformer2D tilt{ Mat3x2::Rotate(-2_deg, { 400, 155 }) };
			marker(U"天文部からのお知らせ").drawAt(31, 285, 70, blue);
			stroke({ 107, 54 }, { 127, 81 }, blue);
			stroke({ 462, 51 }, { 443, 83 }, blue);
			marker(U"流れ星の観測会").drawAt(94, 428, 164, white);
			Bezier2{ { 88, 229 }, { 356, 218 }, { 765, 232 } }.draw(LineCap::Round, 6, gold);
			stroke({ 105, 239 }, { 415, 231 }, gold, 2);
			Bezier2{ { 580, 89 }, { 667, 85 }, { 764, 40 } }.draw(4, gold);
			Bezier2{ { 628, 96 }, { 698, 89 }, { 763, 57 } }.draw(2, gold);
			Shape2D::Star(30, { 566, 87 }, -15_deg).drawFrame(4, gold);
		}

		marker(U"今夜").drawAt(46, 163, 313, white);
		marker(U"19:30").drawAt(76, 365, 308, pink);
		Ellipse{ 365, 311, 124, 58 }.drawFrame(4, pink);
		Bezier2{ { 250, 276 }, { 311, 237 }, { 434, 259 } }.draw(3, pink);
		marker(U"屋上集合！").drawAt(52, 664, 310, white);
		marker(U"カギはいつもの植木鉢の下。").drawAt(38, 429, 430, gold);
		stroke({ 461, 465 }, { 623, 459 }, gold, 2);
		Circle{ 128, 438, 15 }.drawFrame(5, gold);
		stroke({ 142, 432 }, { 179, 413 }, gold, 6);
		stroke({ 166, 421 }, { 172, 432 }, gold);
		stroke({ 177, 415 }, { 183, 423 }, gold);
		Quad{ 705, 432, 759, 432, 751, 468, 714, 469 }.drawFrame(4, pink);
		stroke({ 699, 430 }, { 765, 428 }, pink, 7);
		Bezier2{ { 733, 428 }, { 735, 401 }, { 711, 398 } }.draw(4, blue);
		Bezier2{ { 731, 417 }, { 739, 392 }, { 760, 388 } }.draw(4, blue);
		Bezier2{ { 711, 398 }, { 711, 413 }, { 732, 417 } }.draw(4, blue);
		Bezier2{ { 760, 388 }, { 764, 411 }, { 731, 417 } }.draw(4, blue);

		// A chalk constellation above the telescope.
		const LineString stars{ { 825, 155 }, { 903, 108 }, { 969, 102 }, { 1033, 117 }, { 1064, 180 }, { 1163, 147 }, { 1165, 64 } };
		stars.draw(2, blue);
		stroke(stars.back(), stars[3], blue, 2);
		for (const Vec2 p : stars) { Shape2D::NStar(4, 15, 5, p).draw(gold); }
		for (const Vec2 p : { Vec2{ 824, 300 }, Vec2{ 920, 214 }, Vec2{ 1232, 91 }, Vec2{ 1172, 386 }, Vec2{ 905, 425 } })
		{
			Shape2D::NStar(4, 17, 4, p, 15_deg).drawFrame(2, white);
		}
		for (const Vec2 foot : { Vec2{ 964, 452 }, Vec2{ 1053, 466 }, Vec2{ 1136, 453 } })
		{
			stroke({ 1052, 340 }, foot, blue, 6);
		}
		{
			const Transformer2D tilt{ Mat3x2::Rotate(-28_deg).translated(1040, 300) };
			Rect{ -94, -28, 202, 56 }.drawFrame(5, white);
			Rect{ -147, -12, 53, 24 }.drawFrame(4, white);
			Rect{ 108, -37, 25, 74 }.drawFrame(5, blue);
			stroke({ -149, -18 }, { -149, 18 }, pink, 7);
			stroke({ 78, -27 }, { 77, 28 }, pink, 12);
			Shape2D::Star(17, { 0, 0 }).drawFrame(3, gold);
		}
		Circle{ 1052, 340, 12 }.draw(slate).drawFrame(5, white);

		stroke({ 1284, 45 }, { 1280, 472 }, white.withAlpha(0.6), 2);
		marker(ReadingDirection::TopToBottom, U"八月十二日").drawAt(34, 1353, 146, white);
		marker(U"日直").drawAt(24, 1352, 314, white);
		stroke({ 1318, 336 }, { 1387, 334 }, white, 2);
		marker(ReadingDirection::TopToBottom, U"星野").drawAt(34, 1352, 388, white);
		for (int32 i = 0; i < 6000; ++i)
		{
			Rect{ Random(0, 1438, rng), Random(0, 524, rng), 2, 1 }.draw((i % 2 ? white : slate).withAlpha(0.16));
		}

		// Wooden tray, chalk and an eraser.
		Rect{ 1440, 560 }.drawFrame(15, 0, wood, ColorF{ U"#A5683D" });
		Rect{ 15, 15, 1410, 14 }.draw(Arg::top = slate.withAlpha(0.65), Arg::bottom = slate.withAlpha(0));
		Rect{ 0, 524, 1440, 36 }.draw(Arg::top = ColorF{ U"#C68952" }, Arg::bottom = wood);
		Rect{ 0, 524, 1440, 5 }.draw(ColorF{ U"#F3C485" });
		Ellipse{ 963, 523, 108, 7 }.draw(slate.withAlpha(0.8), slate.withAlpha(0));
		RoundRect{ 132, 511, 86, 13, 3 }.draw(white);
		RoundRect{ 235, 511, 55, 13, 3 }.draw(pink);
		RoundRect{ 760, 511, 75, 13, 3 }.draw(gold);
		RoundRect{ 876, 497, 139, 27, 5 }.draw(Arg::left = ColorF{ U"#3A5671" }, Arg::right = ColorF{ U"#192C40" });
		RoundRect{ 874, 485, 143, 15, 4 }.draw(Arg::left = ColorF{ U"#FFA558" }, Arg::right = ColorF{ U"#C55F35" });
		RoundRect{ 926, 481, 38, 19, 2 }.draw(ColorF{ U"#B13B2E" });
	}
}
