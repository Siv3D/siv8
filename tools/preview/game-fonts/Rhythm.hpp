# pragma once

namespace
{
	inline void DrawRhythm(const Font& hit, const Font& hud)
	{
		const ColorF ink{ U"#0C0828" }, violet{ U"#722AFF" }, blue{ U"#33F4FF" };
		const ColorF pink{ U"#FF388B" }, lemon{ U"#FFED6F" }, white{ 1 };
		DefaultRNG rng{ 128 };

		// Two banks of lights and a mirrored spectrum behind the playfield.
		Rect{ 1440, 560 }.draw(Arg::top = ink, Arg::bottom = ColorF{ U"#430F79" });
		for (const int32 side : { -1, 1 })
		{
			const ColorF neon = (side < 0) ? blue : pink;
			const Vec2 origin{ 720 + side * 286, 275 };
			Circle{ origin, 432 }.draw(violet, violet.withAlpha(0));
			for (int32 i = 0; i < 14; ++i)
			{
				Circle{ origin, 208 + i * 11 }.drawFrame(i % 6 ? 1 : 4, neon.withAlpha(i % 6 ? 0.21 : 0.55));
			}
			for (int32 i = 0; i < 31; ++i)
			{
				const int32 x = (720 + side * (707 - 14 * i));
				const int32 height = (3 + (i * 17 % 7) + (i * 9 % 8));
				for (int32 j = 0; j < height; ++j)
				{
					Rect{ x - 5, 364 - 10 * j, 10, 7 }.draw(neon.lerp(white, j / 23.0));
				}
				Rect{ x - 5, 378, 10, 8 * height }.draw(Arg::top = neon.withAlpha(0.36), Arg::bottom = neon.withAlpha(0));
			}
			for (int32 i = 0; i < 64; ++i)
			{
				const Vec2 p{ 720 + side * Random(40, 707, rng), Random(132, 540, rng) };
				Line{ p, p.movedBy(side * 35, -18) }.draw(2, neon.withAlpha(0), neon.withAlpha(0.52));
			}
		}

		// All lane boundaries, notes and key caps share the same perspective.
		const auto point = [](double lane, double y) { return Vec2{ 720 + (lane - 2.5) * (44 + 0.31 * y), y }; };
		const auto strip = [&](double l, double r, double y0, double y1)
		{
			return Quad{ point(l, y0), point(r, y0), point(r, y1), point(l, y1) };
		};
		for (int32 lane = 0; lane < 5; ++lane)
		{
			const auto fill = (lane % 2 ? ColorF{ U"#251B56" } : ink).withAlpha(0.96);
			strip(lane, lane + 1, 0, 560).draw(fill);
			Line{ point(lane, 0), point(lane, 560) }.draw(2, white.withAlpha(0.22));
		}
		for (const int32 y : { 24, 56, 97, 149, 216, 305, 425 })
		{
			Line{ point(0, y), point(5, y) }.draw(2, white.withAlpha(0.19));
		}
		for (const int32 edge : { 0, 5 })
		{
			const auto neon = edge ? pink : blue;
			const Line rail{ point(edge, 0), point(edge, 560) };
			rail.draw(25, neon.withAlpha(0.23)).draw(8, neon).draw(2, white);
		}
		const auto note = [&](int32 lane, int32 y, ColorF color)
		{
			const double h = (6 + y * 0.034);
			strip(lane + 0.06, lane + 0.94, y, y + h).draw(color);
			strip(lane + 0.06, lane + 0.94, y, y + h * 0.32).draw(white);
			Ellipse{ point(lane + 0.5, y), (39 + 0.24 * y), h * 2 }.draw(color.withAlpha(0.5), color.withAlpha(0));
		};
		note(1, 24, blue);
		note(2, 63, lemon);
		note(4, 99, pink);
		note(0, 306, blue);
		note(3, 354, pink);
		strip(0, 5, 422, 429).draw(white);
		const StringView keys[] = { U"D", U"F", U"SPACE", U"J", U"K" };
		for (int32 lane = 0; lane < 5; ++lane)
		{
			const ColorF color = (lane < 2) ? blue : (lane == 2) ? lemon : pink;
			const Vec2 p = point(lane + 0.5, 425);
			const bool active = (lane == 1 || lane == 4);
			const auto key = strip(lane + 0.04, lane + 0.96, 453, 531);
			key.draw(active ? color : ink).drawFrame(3, color);
			hud(keys[lane]).drawBaseAt(27, point(lane + 0.5, 492).movedBy(0, hud.capHeight(27) / 2), active ? ink : white);
			if (not active) { continue; }

			Ellipse{ p, 139, 189 }.draw(color.withAlpha(0.65), color.withAlpha(0));
			for (int32 i = 0; i < 30; ++i)
			{
				const Vec2 d{ Random(-85, 85, rng), Random(-106, -24, rng) };
				Line{ p + d * 0.43, p + d }.draw(3, color.withAlpha(0), white);
			}
			note(lane, 414, color);
			Shape2D::NStar(4, 49, 8, p, 9_deg).draw(white);
		}

		// Reserve the center for the transient judgment. Keep the counters upright.
		Rect{ 1440, 152 }.draw(Arg::top = ink, Arg::bottom = ink.withAlpha(0));
		for (int32 i = 0; i < 5; ++i)
		{
			const int32 h = (18 + (i * 31 % 51));
			RoundRect{ 49 + 13 * i, 76 - h / 2, 8, h, 4 }.draw(blue.lerp(pink, i / 4.0));
		}
		hit(U"NEON TIDE").drawBase(50, 135, 76);
		hud(U"EXPERT   /   154 BPM").drawBase(22, 139, 112, blue);
		hud(U"SCORE").drawBase(22, Arg::right = Vec2{ 1390, 54 }, pink);
		hud(U"00842180").drawBase(61, Arg::right = Vec2{ 1390, 113 });
		const auto style = TextStyle::RoundOutlineShadow(0, 4, ink, { 0, 6 }, violet);
		const TextEffect::VerticalGradient shine{ white, lemon, 0.39, 0.68 };
		hit(U"PERFECT!").drawAt(style, 116, 720, 191, shine);
		hud(U"128").drawBaseAt(96, 720, 321);
		hud(U"COMBO").drawBaseAt(26, 720, 360, blue);
	}
}
