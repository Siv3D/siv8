# pragma once

namespace
{
	inline void DrawStorybook(const Font& display, const Font& menu)
	{
		const ColorF ink{ U"#24142A" }, wine{ U"#661B32" }, ruby{ U"#E9464C" }, copper{ U"#A35B39" };
		const ColorF gold{ U"#F8BD5E" }, ivory{ U"#FFF5BF" }, pine{ U"#103B42" }, jade{ U"#4FA692" };
		DefaultRNG rng{ 1751 };
		Rect{ 1440, 560 }.draw(ink);
		Ellipse{ 397, 257, 520, 340 }.draw(wine, ink);
		const auto star = Shape2D::NStar(4, 6, 1.6);
		for (int32 y = 60; y < 520; y += 40)
		{
			for (int32 x = 62 + y % 80; x < 740; x += 80) { star.draw({ x, y }, gold.withAlpha(0.13)); }
		}

		// The painted miniature inside the pointed arch.
		Rect{ 766, 48, 546, 464 }.draw(Arg::top = wine, Arg::bottom = gold);
		const Vec2 sun{ 1039, 282 };
		Circle{ sun, 207 }.draw(ivory, gold.withAlpha(0));
		for (int32 i = 0; i < 64; ++i)
		{
			const Vec2 ray = Vec2{ 0, -189 }.rotated(i * 360_deg / 64);
			Triangle{ sun, sun + ray, sun + ray.rotated(0.041) }.draw(gold, ivory.withAlpha(0.08), ivory.withAlpha(0.08));
		}
		Circle{ sun, 139 }.drawFrame(1, ivory);
		Circle{ sun, 130 }.draw(ivory, gold);
		for (int32 i = 0; i < 18; ++i)
		{
			const int32 x = Random(833, 1245, rng), y = Random(184, 315, rng);
			Ellipse{ x, y, Random(22, 65, rng), Random(1, 4, rng) }.draw(ivory.withAlpha(0.54));
		}
		for (int32 x = 826; x <= 1252; x += 71)
		{
			const int32 y = Random(253, 348, rng);
			Triangle{ x - 60, 383, x, y, x + 60, 383 }.draw(wine, copper, wine);
		}
		Rect{ 766, 381, 546, 131 }.draw(pine);

		// Spires, banners and rows of gilded lancet windows.
		const auto tower = [&](int32 x, int32 y, int32 r, int32 h, int32 rows)
		{
			Rect{ x - r, y, r * 2, 395 - y }.draw(Arg::left = wine, Arg::right = ink);
			Rect{ x - r, y, 3, 395 - y }.draw(copper);
			Rect{ x - r - 4, y, r * 2 + 8, 8 }.draw(ink).drawFrame(1, gold);
			Triangle{ x - r - 8, y, x, y - h, x + r + 8, y }.draw(ruby, ruby, wine);
			Triangle{ x, y - h, x + r + 8, y, x - 3, y }.draw(wine);
			if (h > 45)
			{
				Line{ x, y - h, x, y - h - 27 }.draw(2, gold);
				Triangle{ x, y - h - 24, x + (x < 1039 ? -31 : 31), y - h - 16, x, y - h - 9 }.draw(ruby);
			}
			Circle{ x, y - h - (h > 45 ? 27 : 0), 3 }.draw(ivory);
			for (int32 row = y + 21; row < y + 34 * rows; row += 34)
			{
				for (int32 col = x - r + 9; col <= x + r - 9; col += 14)
				{
					RoundRect{ col - 3, row, 6, 16, 3 }.draw(Arg::top = ivory, Arg::bottom = copper);
				}
			}
		};
		tower(1039, 204, 37, 92, 1);
		tower(963, 241, 24, 74, 1);
		tower(1118, 225, 24, 81, 2);
		tower(1004, 295, 24, 45, 0);
		tower(1074, 295, 24, 45, 0);
		Shape2D::NStar(8, 15, 6, { 1039, 272 }).draw(gold);
		Rect{ 925, 318, 228, 80 }.draw(Arg::top = wine, Arg::bottom = ink);
		for (int32 x = 926; x < 1150; x += 18) { Rect{ x, 307, 12, 12 }.draw(wine); }
		Rect{ 925, 320, 228, 2 }.draw(copper);
		for (int32 x : { 970, 989, 1089, 1108 }) { RoundRect{ x - 4, 339, 8, 23, 4 }.draw(gold); }
		tower(918, 307, 23, 49, 1);
		tower(1160, 299, 23, 63, 2);
		RoundRect{ 1013, 332, 52, 81, 26 }.draw(Arg::top = gold, Arg::bottom = ivory).drawFrame(4, copper);
		Circle{ 1039, 371, 82 }.draw(ivory.withAlpha(0.44), gold.withAlpha(0));
		Quad{ 1014, 392, 1064, 392, 1198, 512, 880, 512 }.draw(ivory, gold, copper, gold);
		for (int32 i = 0; i < 12; ++i)
		{
			const int32 d = (i * i / 2 + 4 * i);
			Rect{ 1013 - d, 393 + d, 52 + d * 2, 2 }.draw(wine.withAlpha(0.44));
		}
		for (const int32 side : { -1, 1 })
		{
			const Transformer2D mirror{ Mat3x2::Scale(side, 1, { 1039, 0 }) };
			for (int32 i = 0; i < 39; ++i)
			{
				const int32 y = 398 + i * 3, x = Random(794, 973 - i * 3, rng), h = Random(38, 95, rng) + (970 - x) / 3;
				for (int32 j = 0; j < 3; ++j)
				{
					const int32 w = 10 + j * 7, base = y - h * (2 - j) / 5;
					Triangle{ x - w, base, x, base - h * 0.6, x + w, base }.draw(ink, i % 2 ? jade : pine, pine);
				}
			}
			const Bezier2 arch{ { 766, 272 }, { 766, 131 }, { 1039, 48 } };
			for (int32 i = 0; i < 40; ++i)
			{
				const Vec2 a = arch.pointAt(i / 40.0), b = arch.pointAt((i + 1) / 40.0);
				Quad{ a, { a.x, 47 }, { b.x, 47 }, b }.draw(ink);
			}
			arch.draw(8, copper).draw(3, gold);
			Line{ 766, 272, 766, 512 }.draw(8, copper).draw(3, gold);
		}
		Line{ 763, 512, 1315, 512 }.draw(8, copper).draw(3, gold);

		// Gilt lettering and a ribbon for the selected menu item.
		const TextEffect::VerticalGradient foil{ ivory, gold, 0.26, 0.7 };
		const auto title = [&](StringView word, double size, int32 y)
		{
			const auto label = display(word);
			label.drawBaseAt(size, 399, y + 6, copper);
			label.drawBaseAt(size, 399, y, foil);
		};
		title(U"BRIAR", 173, 215);
		title(U"KEEP", 173, 323);
		for (const int32 y : { 85, 370 })
		{
			Line{ 182, y, 616, y }.draw(1, gold);
			Circle{ 399, y, 17 }.draw(wine).drawFrame(2, gold);
			Shape2D::NStar(8, 14, 6, { 399, y }).draw(gold);
		}
		Rect{ 148, 419, 152, 50 }.draw(gold);
		for (int32 x : { 148, 300 }) { Triangle{ x, 419, x, 469, x + (x == 148 ? -19 : 19), 444 }.draw(gold); }
		menu(U"New Game").drawAt(24, 224, 443, ink);
		menu(U"Continue").drawAt(24, 410, 443, ivory);
		menu(U"Settings").drawAt(24, 584, 443, ivory);

		// Reuse the same flowering corner on all four sides of the binding.
		Rect{ 16, 16, 1408, 528 }.drawFrame(4, copper);
		Rect{ 25, 25, 1390, 510 }.drawFrame(1, gold);
		for (const int32 sx : { -1, 1 })
		{
			for (const int32 sy : { -1, 1 })
			{
				const Transformer2D mirror{ Mat3x2::Scale(sx, sy, { 720, 280 }) };
				for (const Vec2 end : { Vec2{ 230, 45 }, Vec2{ 54, 250 } })
				{
					if (sx < 0 && end.y == 45) { continue; }
					const Bezier2 stem{ { 45, 45 }, { 109, 109 }, end };
					stem.draw(2, gold);
					for (int32 i = 2; i <= 9; ++i)
					{
						const Vec2 p = stem.pointAt(i / 10.0);
						const Vec2 v = (stem.pointAt(i / 10.0 + 0.05) - p).withLength(15).rotated(i % 2 ? 0.7 : -0.7);
						Ellipse{ p + v, 6, 15 }.drawRotated(v.getAngle(), jade, pine);
						Line{ p, p + v * 1.6 }.draw(1, gold);
					}
				}
				for (int32 i = 0; i < 6; ++i)
				{
					Circle{ Vec2{ 61, 61 } + Vec2{ 15, 0 }.rotated(i * 60_deg), 11 }.draw(ruby, wine).drawFrame(1, gold);
				}
				Circle{ 61, 61, 9 }.draw(gold);
			}
		}
	}
}
