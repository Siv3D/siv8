# pragma once

namespace
{
	inline void DrawWhale(const Font& novel)
	{
		const ColorF ink{ U"#071831" }, dusk{ U"#135266" }, mist{ U"#70CFCF" };
		const ColorF paper{ U"#FFF7DD" }, gold{ U"#F7C577" }, vermilion{ U"#CE483B" };
		DefaultRNG rng{ 627 };

		// A moon rising behind a migrating whale.
		Rect{ 1440, 440 }.draw(Arg::top = ink, Arg::bottom = ColorF{ U"#318F9A" });
		Rect{ 0, 440, 1440, 120 }.draw(dusk);
		const Vec2 moon{ 582, 222 };
		Circle{ moon, 480 }.draw(mist.withAlpha(0.9), mist.withAlpha(0));
		for (int32 i = 0; i < 345; ++i)
		{
			const Vec2 p{ Random(12, 1427, rng), Random(2, 390, rng) };
			const double radius = Random(0.4, 1.6, rng), alpha = Random(0.2, 0.9, rng);
			if ((108 < p.x) && (p.x < 216)) { continue; }
			Circle{ p, radius }.draw(paper.withAlpha(alpha));
			if (i % 19 == 0) { Shape2D::NStar(4, 6, 1.2, p).draw(gold); }
		}
		Circle{ moon, 207 }.drawFrame(1, gold.withAlpha(0.45));
		Circle{ moon, 177 }.drawFrame(1, paper.withAlpha(0.7));
		Circle{ moon, 169 }.draw(paper, gold);
		for (int32 i = 0; i < 48; ++i)
		{
			Ellipse{ Random(265, 1020, rng), Random(270, 390, rng), Random(18, 157, rng), Random(1, 4, rng) }
				.draw(paper.withAlpha(0.36));
		}

		// Pair two cubic curves to shade the body, flukes and pectoral fin.
		const auto ribbon = [](const Bezier3& a, const Bezier3& b, ColorF top, ColorF bottom)
		{
			for (int32 i = 0; i < 48; ++i)
			{
				const double t = (i / 48.0), u = ((i + 1) / 48.0);
				Quad{ a.pointAt(t), a.pointAt(u), b.pointAt(u), b.pointAt(t) }.draw(top, top, bottom, bottom);
			}
		};
		const Bezier3 back{ { 335, 160 }, { 385, 105 }, { 535, 66 }, { 677, 125 } };
		const Bezier3 belly{ { 335, 160 }, { 351, 227 }, { 453, 306 }, { 677, 254 } };
		const Bezier3 jaw{ { 335, 160 }, { 429, 145 }, { 523, 236 }, { 677, 254 } };
		ribbon({ { 714, 150 }, { 766, 171 }, { 777, 106 }, { 811, 120 } },
			{ { 714, 150 }, { 762, 185 }, { 777, 204 }, { 811, 120 } }, dusk, ink);
		ribbon(back, jaw, dusk, ink);
		ribbon(jaw, belly, mist, paper);
		for (int32 i = 1; i < 8; ++i)
		{
			const double t = (i / 8.0);
			Bezier3{ jaw.p0, jaw.p1.lerp(belly.p1, t), jaw.p2.lerp(belly.p2, t), jaw.p3 }.draw(1.4, dusk);
		}
		ribbon({ { 677, 125 }, { 824, 175 }, { 890, 241 }, { 945, 190 } },
			{ { 677, 254 }, { 778, 230 }, { 900, 271 }, { 945, 202 } }, dusk, ink);
		ribbon({ { 944, 204 }, { 923, 173 }, { 884, 136 }, { 913, 68 } },
			{ { 944, 204 }, { 981, 144 }, { 914, 132 }, { 913, 68 } }, ink, dusk);
		ribbon({ { 937, 203 }, { 956, 139 }, { 1017, 151 }, { 1070, 140 } },
			{ { 937, 203 }, { 984, 217 }, { 1047, 184 }, { 1070, 140 } }, dusk, ink);
		ribbon({ { 519, 200 }, { 651, 188 }, { 650, 301 }, { 738, 337 } },
			{ { 519, 200 }, { 558, 250 }, { 661, 335 }, { 738, 337 } }, ink, dusk);
		back.draw(2, mist);
		for (int32 i = 0; i < 150; ++i)
		{
			const Vec2 p = back.pointAt(Random(0.17, 1.0, rng));
			Circle{ p.movedBy(0, Random(4, 31, rng)), Random(0.6, 2.1, rng) }.draw(mist.withAlpha(0.6));
		}
		Circle{ 463, 167, 5 }.draw(gold);
		Circle{ 464, 166, 3 }.draw(ink);

		// Ridges recede into clouds. Keep the outer columns dark for vertical type.
		for (int32 layer = 0; layer < 3; ++layer)
		{
			const ColorF color = dusk.lerp(ink, layer * 0.37);
			const int32 y = (415 + layer * 53);
			for (int32 x = -120; x < 1440; x += 60)
			{
				const int32 peak = (y - Random(24, 99, rng) + (x % 7));
				Triangle{ x - 168, y, x, peak, x + 210, y }.draw(color);
			}
			Rect{ 0, y, 1440, 560 - y }.draw(color);
			for (int32 i = 0; i < 90; ++i)
			{
				Ellipse{ Random(0, 1440, rng), Random(y - 43, y, rng), Random(34, 176, rng), Random(3, 10, rng) }
					.draw(mist.withAlpha(0.22), mist.withAlpha(0));
			}
		}
		Quad{ 0, 447, 445, 472, 556, 560, 0, 560 }.draw(ink);
		Quad{ 295, 486, 475, 455, 533, 461, 441, 503 }.draw(ink);
		for (const int32 x : { 136, 182, 241, 280, 316, 349 })
		{
			const int32 h = Random(47, 146, rng);
			for (int32 i = 0; i < 5; ++i)
			{
				const int32 y = (480 - h + h * i / 6);
				Triangle{ x, y, x + 12 + i * 3, y + h / 2, x - 12 - i * 3, y + h / 2 }.draw(ink);
			}
		}
		Circle{ 465, 415, 6 }.draw(ink);
		Quad{ 460, 420, 468, 420, 473, 449, 453, 449 }.draw(ink);
		Line{ 461, 448, 459, 460 }.draw(4, ink);
		Line{ 467, 448, 470, 459 }.draw(4, ink);
		Bezier3{ { 469, 421 }, { 448, 427 }, { 430, 406 }, { 413, 419 } }.draw(5, vermilion);

		Rect{ 0, 0, 391, 560 }.draw(Arg::left = ink, Arg::right = ink.withAlpha(0));
		Rect{ 925, 0, 515, 560 }.draw(Arg::left = ink.withAlpha(0), Arg::right = ink);
		constexpr auto vertical = ReadingDirection::TopToBottom;
		Rect{ 1300, 67, 48, 131 }.draw(vermilion).drawFrame(1, gold);
		novel(vertical, U"第三章").drawAt(28, 1324, 132, paper);
		TextStyle title;
		title.characterSpacing = 10;
		novel(vertical, U"鯨の渡る夜").drawAt(title, 78, 1209, 278, paper);
		novel(vertical, U"あの夜、空は海になった。").draw(26, Anchor::TopCenter, 191, 72, paper);
		novel(vertical, U"「……聞こえる？」").draw(26, Anchor::TopCenter, 139, 151, paper);
	}
}
