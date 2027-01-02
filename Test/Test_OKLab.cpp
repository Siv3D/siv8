//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <type_traits>

TEST_CASE("OKLab.value")
{
	static_assert(HasLerp<OKLab>);
	static_assert(not std::is_convertible_v<Color, OKLab>);
	static_assert(not std::is_convertible_v<ColorF, OKLab>);
	static_assert(not std::is_convertible_v<OKLab, Color>);
	static_assert(not std::is_convertible_v<OKLab, ColorF>);

	constexpr OKLab from{ 0.25, -0.125, 0.25 };
	constexpr OKLab to{ 0.75, 0.125, 0.0, 0.0 };
	static_assert(OKLab{} == OKLab{ 0.0, 0.0, 0.0, 1.0 });
	static_assert(from.alpha == 1.0);
	static_assert(from.lerp(to, 0.0) == from);
	static_assert(from.lerp(to, 1.0) == to);
	static_assert(Math::Lerp(from, to, 0.5) == OKLab{ 0.5, 0.0, 0.125, 0.5 });
	static_assert(from.lerp(to, 1.5) == OKLab{ 1.0, 0.25, -0.125, -0.5 });

	CHECK(from.withAlpha(0.0) == OKLab{ 0.25, -0.125, 0.25, 0.0 });
	CHECK(from.withAlpha(0.0) != from);
	CHECK(Format(from) == U"(0.25, -0.125, 0.25, 1)");
	CHECK(from.distanceFrom(from.withAlpha(0.0)) == 0.0);
	CHECK(OKLab{ 0.5, 0.0, 0.0 }.distanceFrom(OKLab{ 0.53, -0.04, 0.12, 0.0 }) == Test::Approx(0.13));
}

TEST_CASE("OKLab.FromLCH")
{
	CHECK(OKLab::FromLCH(0.7, 0.0, 135.0) == OKLab{ 0.7, 0.0, 0.0 });
	CHECK(OKLab::FromLCH(0.7, 0.15, 0.0) == OKLab{ 0.7, 0.15, 0.0 });
	for (const double hue : { -90.0, 270.0, 630.0 })
	{
		const OKLab lab = OKLab::FromLCH(0.7, 0.15, hue, 0.25);
		CHECK(lab.l == 0.7);
		CHECK(lab.a == Test::Approx(0.0).epsilon(1e-12));
		CHECK(lab.b == Test::Approx(-0.15).epsilon(1e-12));
		CHECK(lab.alpha == 0.25);
	}
}

TEST_CASE("OKLab.sRGB")
{
	const OKLab red = Palette::Red.toOKLab();
	CHECK(red.l == Test::Approx(0.62795536).epsilon(1e-7));
	CHECK(red.a == Test::Approx(0.22486306).epsilon(1e-7));
	CHECK(red.b == Test::Approx(0.12584630).epsilon(1e-7));

	const OKLab gray = ColorF{ 0.5, 0.25 }.toOKLab();
	CHECK(gray.l == Test::Approx(0.59818073).epsilon(1e-7));
	CHECK(gray.a == 0.0);
	CHECK(gray.b == 0.0);
	CHECK(gray.alpha == 0.25);
	const OKLab linearGray = OKLab::FromLinearSRGB(ColorF{ 0.125 });
	CHECK(linearGray.l == Test::Approx(0.5));
	CHECK(linearGray.a == 0.0);
	CHECK(linearGray.b == 0.0);
	CHECK(OKLab{ 0.5, 0.0, 0.0, 0.25 }.toLinearSRGB() == ColorF{ 0.125, 0.25 });

	constexpr uint8 values[] = { 0, 1, 10, 11, 128, 254, 255 };
	for (const uint8 r : values)
	{
		for (const uint8 g : values)
		{
			for (const uint8 b : values)
			{
				const Color color{ r, g, b, 123 };
				CHECK(color.toOKLab().toColor() == color);
			}
		}
	}

	const ColorF transparent{ 0.125, 0.25, 0.75, 0.0 };
	const ColorF restored = transparent.toOKLab().toColorF();
	CHECK(restored.r == Test::Approx(transparent.r).epsilon(1e-6));
	CHECK(restored.g == Test::Approx(transparent.g).epsilon(1e-6));
	CHECK(restored.b == Test::Approx(transparent.b).epsilon(1e-6));
	CHECK(restored.a == 0.0);
}

TEST_CASE("OKLab.display_gamut")
{
	const OKLab blue = Palette::Blue.toOKLab();
	const OKLab midpoint = Palette::Lime.toOKLab().lerp(blue, 0.5);
	CHECK(midpoint.toLinearSRGB().r == Test::Approx(-0.08198920).epsilon(1e-6));
	CHECK(midpoint.toColorF().r == 0.0);
	CHECK(midpoint.toColor() == Color{ 0, 170, 191 });
	CHECK(blue.lerp(Palette::White.toOKLab(), 0.001).toColor() == Color{ 0, 2, 255 });

	// The first LMS component is negative, so the forward transform needs a signed cube root.
	const ColorF linear{ -0.25, 0.01, 1.25, 0.5 };
	const OKLab lab = OKLab::FromLinearSRGB(linear);
	const ColorF raw = lab.toLinearSRGB();
	CHECK(raw.r == Test::Approx(linear.r).epsilon(1e-6));
	CHECK(raw.g == Test::Approx(linear.g).epsilon(1e-6));
	CHECK(raw.b == Test::Approx(linear.b).epsilon(1e-6));
	CHECK(raw.a == linear.a);
	const ColorF display = lab.toColorF();
	CHECK(display.r == 0.0);
	CHECK(display.g == Test::Approx(0.09985282).epsilon(1e-6));
	CHECK(display.b == Test::Approx(1.0));
	CHECK(display.b <= 1.0);
	CHECK(display.a == 0.5);
	CHECK(lab.toColor() == display.toColor());
}

TEST_CASE("OKLab.keyframe_alpha")
{
	const OKLab start = Palette::Red.toOKLab();
	const OKLab end = Palette::Lime.toOKLab().withAlpha(0.0);
	const KeyframeTrack<OKLab> track{ { 0s, start }, { 1s, end }, { 2s, start, EaseOutBack } };
	CHECK(track(0s) == start);
	CHECK(track(500ms).toColor() == Color{ 208, 168, 0, 128 });
	CHECK(track(1s).toColor() == Color{ 0, 255, 0, 0 });

	const OKLab overshoot = track(1750ms);
	CHECK(overshoot.alpha > 1.0);
	CHECK(overshoot.toLinearSRGB().a == overshoot.alpha);
	CHECK(overshoot.toColorF().a == 1.0);
	CHECK(start.lerp(end, 1.5).toColorF().a == 0.0);
}
