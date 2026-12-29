# pragma once

namespace
{
	inline void DrawCombat(const Font& skill, const Font& victory, const Font& shout)
	{
		{
			const ScopedViewport2D viewport{ 0, 0, 720, 540 };
			const ColorF ink{ U"#080E25" }, mist{ U"#77ECFF" }, gold{ U"#FFCB80" };
			Rect{ 720, 540 }.draw(Arg::top = ink, Arg::bottom = ColorF{ U"#316586" });
			Circle{ 252, 182, 300 }.draw(mist.withAlpha(0.55), mist.withAlpha(0));
			Circle{ 252, 182, 145 }.drawFrame(1, gold.withAlpha(0.5));
			Circle{ 252, 182, 134 }.draw(Arg::top = ColorF{ U"#FFF8D9" }, Arg::bottom = gold);
			for (int32 i = 0; i < 12; ++i)
			{
				const double x = (i * 113 % 415);
				Ellipse{ x, 104.0 + i * 15, 56.0 + (i * 47 % 140), 2.5 }.draw(ink.withAlpha(0.15));
			}

			// Moonlit gate and the stone steps leading up to it.
			for (int32 i = 0; i < 8; ++i)
			{
				const double x = (i * 112.0 - 72);
				Triangle{ x - 215, 435, x, 223.0 + (i * 61 % 109), x + 195, 435 }.draw(ColorF{ U"#16314E" });
			}
			for (const int32 x : { 165, 321 })
			{
				Rect{ x, 171, 18, 210 }.draw(ink);
				Rect{ x - 4, 340, 26, 50 }.draw(ink);
			}
			Rect{ 132, 212, 240, 11 }.draw(ink);
			Rect{ 238, 169, 28, 50 }.draw(ink);
			Bezier2{ { 122, 166 }, { 252, 191 }, { 382, 166 } }.draw(14, ink);
			Bezier2{ { 94, 142 }, { 252, 181 }, { 410, 142 } }.draw(21, ink);
			Rect{ 0, 372, 720, 168 }.draw(ink);
			for (int32 i = 0; i < 10; ++i)
			{
				Rect{ 177 - 9 * i, 372 + i * (7 + i), 150 + 18 * i, 3 }.draw(mist.withAlpha(0.23));
			}

			const Bezier2 cut{ { -50, 470 }, { 290, 362 }, { 529, 99 } };
			for (const double width : { 55, 22, 6 })
			{
				cut.drawStroke(48, [&](double t)
				{
					return StrokeSample{ width * 4 * t * (1 - t), (width == 6 ? ColorF{ 1 } : mist.withAlpha(6 / width)) };
				});
			}
			for (int32 i = 0; i < 44; ++i)
			{
				const Vec2 p = cut.pointAt(i / 44.0) + Vec2{ 0, (i * 97 % 151) - 75.0 };
				Line{ p, p + Vec2{ 18, -12 } }.draw(1.5, gold.withAlpha(0), gold);
			}
			skill(ReadingDirection::TopToBottom, U"雷霆一閃").drawAt(TextStyle::Shadow({ 3, 5 }, ink), 106, 600, 270);
		}
		{
			const ScopedViewport2D viewport{ 720, 0, 720, 540 };
			const ColorF ink{ U"#240E37" }, sun{ U"#FFF464" }, red{ U"#E21D3E" };
			const Vec2 center{ 356, 282 };
			Circle{ center, 480 }.draw(sun, red);
			Rect{ 720, 540 }.draw(Pattern::PolkaDot{ ink.withAlpha(0.23), ColorF{ 0, 0 }, 9, 0.64, 45_deg });
			for (int32 i = 0; i < 72; ++i)
			{
				const Vec2 v = Vec2{ 1, 0 }.rotated(i * 5_deg);
				const Vec2 tip = center + v * (100 + i * 73 % 155);
				const Vec2 edge = center + v * 500;
				const Vec2 half = v.rotated(90_deg) * (3 + i * 17 % 19);
				Triangle{ tip, edge - half, edge + half }.draw(i % 3 ? sun : ink);
			}
			for (const Vec2 p : { Vec2{ 105, 196 }, Vec2{ 563, 86 }, Vec2{ 505, 413 } })
			{
				Shape2D::NStar(4, 42, 13, p, 12_deg).draw().drawFrame(5, ink);
			}
			const Transformer2D tilt{ Mat3x2::Rotate(-8_deg).translated(center) };
			shout(U"まだまだっ！").drawAt(TextStyle::RoundOutlineShadow(0, 7, ink, { 4, 6 }, ink), 53, -40, -134);
			auto style = TextStyle::RoundOutlineShadow(0, 5, ink, { 4, 8 }, ink);
			style.characterSpacing = 9;
			const TextEffect::VerticalGradient fire{ Palette::White, ColorF{ U"#FFAB00" }, 0.32, 0.85 };
			victory(U"逆転勝利！").drawAt(style, 116, 0, 8, fire);
		}
	}
}
