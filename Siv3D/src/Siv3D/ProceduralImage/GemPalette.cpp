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

# include <algorithm>
# include <cmath>
# include "GemPalette.hpp"

namespace s3d::ProceduralImage::inline v1::detail
{
	namespace
	{
		// OKLab is used only while building the palette, never in the pixel loop.
		[[nodiscard]]
		Vec3 ToOKLab(const ColorF& srgb) noexcept
		{
			const auto rgb = srgb.srgbToLinear();
			const double l = std::cbrt(0.4122214708 * rgb.r + 0.5363325363 * rgb.g + 0.0514459929 * rgb.b);
			const double m = std::cbrt(0.2119034982 * rgb.r + 0.6806995451 * rgb.g + 0.1073969566 * rgb.b);
			const double s = std::cbrt(0.0883024619 * rgb.r + 0.2817188376 * rgb.g + 0.6299787005 * rgb.b);
			return {
				0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s,
				1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
				0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s
			};
		}

		[[nodiscard]]
		Vec3 ToLinearRGB(const double light, const double a, const double b) noexcept
		{
			const auto cube = [](double x) { return (x * x * x); };
			const double l = cube(light + 0.3963377774 * a + 0.2158037573 * b);
			const double m = cube(light - 0.1055613458 * a - 0.0638541728 * b);
			const double s = cube(light - 0.0894841775 * a - 1.2914855480 * b);
			return {
				4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s,
				-1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
				-0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s
			};
		}

		[[nodiscard]]
		Vec3 DisplayColor(const double light, const double chroma, const double hue) noexcept
		{
			if (chroma < 1e-7)
			{
				return ColorF{ light * light * light }.linearToSRGB().rgb();
			}

			// Reduce chroma at constant hue and lightness to fit the sRGB gamut.
			const auto inGamut = [](Vec3 v)
			{
				return ((-1e-7 <= std::min({ v.x, v.y, v.z })) && (std::max({ v.x, v.y, v.z }) <= 1.0000001));
			};
			const double a = (chroma * std::cos(hue));
			const double b = (chroma * std::sin(hue));
			Vec3 v = ToLinearRGB(light, a, b);

			if (not inGamut(v))
			{
				double lo = 0, hi = 1;
				for (int32 i = 0; i < 21; ++i)
				{
					const double t = ((lo + hi) * 0.5);
					(inGamut(ToLinearRGB(light, a * t, b * t)) ? lo : hi) = t;
				}
				v = ToLinearRGB(light, a * lo, b * lo);
			}

			return ColorF{ Math::Saturate(v) }.linearToSRGB().rgb();
		}

		// Leave room for shading on a black stone and highlights on a white one.
		[[nodiscard]]
		double BodyLightness(const double light) noexcept
		{
			if (light < 0.30)
			{
				const double t = (light / 0.30);
				return (0.16 + 0.14 * (0.60 * t * t + 0.40 * t));
			}
			if (0.80 < light)
			{
				const double t = ((1 - light) / 0.20);
				return (0.90 - 0.10 * (0.5 * t * t + 0.5 * t));
			}
			return light;
		}

		// Each stop describes a change relative to the body (column 3):
		// fraction of available lightness, chroma ratio, and shortest hue turn.
		struct Profile
		{
			double hue;
			std::array<Vec3, 7> steps;
		};

		[[nodiscard]]
		std::array<Profile, 6> MakeProfiles() noexcept
		{
			constexpr uint32 colors[6][7] = {
				{ 0x63121c, 0x991a24, 0xc62927, 0xed4231, 0xff6c4b, 0xff9b55, 0xffeb98 },
				{ 0x14195d, 0x202691, 0x2546d9, 0x2578ff, 0x30baff, 0x59ecff, 0xc3ffff },
				{ 0x193709, 0x285607, 0x3a9212, 0x65c81c, 0x91ec27, 0xc4fb39, 0xf6ffae },
				{ 0x370957, 0x520f89, 0x8525c2, 0xae41f4, 0xd965ff, 0xf694ff, 0xffdcff },
				{ 0x00393e, 0x005955, 0x009376, 0x01c99e, 0x13eac0, 0x4dffe1, 0xd3fff8 },
				{ 0x632911, 0x9d420b, 0xd9780d, 0xf3a014, 0xffc827, 0xffe74e, 0xfffbd2 }
			};

			std::array<Profile, 6> profiles;
			for (size_t j = 0; j < profiles.size(); ++j)
			{
				const auto lab = [&](size_t i) { return ToOKLab(Color::FromRGBA8888((colors[j][i] << 8) | 0xFF)); };
				const auto base = lab(3);
				const double hue = std::atan2(base.z, base.y);
				profiles[j].hue = hue;
				for (size_t i = 0; i < profiles[j].steps.size(); ++i)
				{
					const Vec3 p = lab(i);
					profiles[j].steps[i] = {
						(p.x - base.x) / ((i < 3) ? base.x : (1 - base.x)),
						std::hypot(p.y, p.z) / std::hypot(base.y, base.z),
						std::remainder(std::atan2(p.z, p.y) - hue, Math::TwoPi)
					};
				}
			}
			return profiles;
		}
	}

	GemPalette::GemPalette(const ColorF& color) noexcept
	{
		static const auto profiles = MakeProfiles();
		const Vec3 src = Math::Saturate(color.rgb());
		const Vec3 lab = ToOKLab(ColorF{ src });
		const double light = BodyLightness(lab.x);
		const double chroma = ((src.x == src.y) && (src.y == src.z)) ? 0.0 : std::hypot(lab.y, lab.z);
		const double hue = ((0 < chroma) ? std::atan2(lab.z, lab.y) : 0.0);
		const double vivid = Math::Smoothstep(0.012, 0.145, chroma);
		const double black = (1.0 - Math::Smoothstep(0.15, 0.52, light));

		// Circular kernel with a 24-degree spread. Desaturated colors tend
		// to the average profile so that small hue changes remain continuous.
		constexpr double spread = (Math::Pi / 7.5);
		double total = 0;
		std::array<double, 6> weights;
		for (size_t j = 0; j < profiles.size(); ++j)
		{
			weights[j] = std::exp((std::cos(hue - profiles[j].hue) - 1) / (spread * spread));
			total += weights[j];
		}

		for (size_t i = 0; i < colors.size(); ++i)
		{
			Vec3 change = Vec3::Zero();
			for (size_t j = 0; j < profiles.size(); ++j)
			{
				change += (profiles[j].steps[i] * ((1 - vivid) / 6 + vivid * weights[j] / total));
			}
			const double delta = ((i > 3) ? std::pow(change.x, 1 + black) : change.x);
			const double value = (light + delta * ((i < 3) ? light : (1 - light)));
			colors[i] = DisplayColor(value, chroma * change.y, hue + vivid * change.z);
		}

		if (light == lab.x)
		{
			colors[3] = src;
		}
	}
}
