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
# include <Siv3D/ParticleImage.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/PerlinNoise.hpp>

namespace s3d::ParticleImage
{
	namespace
	{
		[[nodiscard]]
		constexpr double Unit(const double x) noexcept
		{
			return std::clamp(x, 0.0, 1.0);
		}

		// Smooth only the distance used to expand the backing. Keep the original
		// antialiased coverage for the face, including subpixel details.
		[[nodiscard]]
		Image MakeBacking(const ImageView mask, const double radius)
		{
			const Grid<float> field = ImageProcessing::SignedDistanceField(mask);
			Image result{ mask.size() };
			for (int32 y = 0; y < mask.height(); ++y)
			{
				const float* row = field[y];
				const float* above = field[std::max(0, y - 1)];
				const float* below = field[std::min(y + 1, mask.height() - 1)];
				for (int32 x = 0; x < mask.width(); ++x)
				{
					const double neighbors = (above[x] + below[x] + row[std::max(0, x - 1)] + row[std::min(x + 1, mask.width() - 1)]);
					const double distance = (0.5 * row[x] + 0.125 * neighbors);
					const auto a = static_cast<uint8>(255 * Unit(distance + radius + 0.5) + 0.5);
					result[y][x] = Color{ a, a };
				}
			}
			return result;
		}

		// Sample the slope of a rounded surface under a soft light from the
		// upper left. Highlights follow the shape, including interior cutouts.
		[[nodiscard]]
		ColorF Gloss(const ColorF color, const Image& surface, const int32 x, const int32 y,
			const int32 step, const double strength) noexcept
		{
			const auto alpha = [&](const int32 u, const int32 v)
			{
				return (((0 <= u) && (u < surface.width()) && (0 <= v) && (v < surface.height()))
					? (surface[v][u].a / 255.0) : 0.0);
			};
			const double dx = (alpha(x + step, y) - alpha(x - step, y));
			const double dy = (alpha(x, y + step) - alpha(x, y - step));
			const double light = (0.6 * dx + 0.8 * dy);
			const double specular = Unit(1.0 - 14.0 * ((dx - 0.20) * (dx - 0.20) + (dy - 0.28) * (dy - 0.28)));
			const double white = (strength * Unit(std::max(light, 0.0) * 0.68 + specular * specular * 0.76));
			return (color * (1.0 + std::min(light, 0.0) * strength * 0.68)).lerp(ColorF{ 1, color.a }, white);
		}

		// Both layers are premultiplied.
		[[nodiscard]]
		ColorF Over(const ColorF front, const ColorF back) noexcept
		{
			const double k = (1.0 - front.a);
			return{ front.r + k * back.r, front.g + k * back.g, front.b + k * back.b, front.a + k * back.a };
		}

		[[nodiscard]]
		int32 FramesPerVariant(const SpriteSheetLayout& layout, const SheetRange& range) noexcept
		{
			if ((layout.size().x == 0) || (range.first < 0) || (range.variants <= 0))
			{
				return 0;
			}
			const int32 remaining = (layout.columns * layout.rows - range.first);
			const int32 count = range.count.value_or(remaining);
			if ((count <= 0) || (remaining < count) || (count % range.variants != 0))
			{
				return 0;
			}
			return (count / range.variants);
		}

		// Keep the validated placement independent of settings captured by the callback.
		void WriteFrames(const MutableImageView dst, const SpriteSheetLayout layout, const SheetRange range,
			const int32 length, const FunctionRef<void(MutableImageView, const SheetFrame&)> generate)
		{
			int32 cell = range.first;
			for (int32 variant = 0; variant < range.variants; ++variant)
			{
				for (int32 i = 0; i < length; ++i)
				{
					const double phase = (static_cast<double>(i) / length);
					const double progress = ((length == 1) ? 0.0 : (static_cast<double>(i) / (length - 1)));
					generate(dst.subview(layout.region(cell++)), SheetFrame{ variant, i, phase, progress });
				}
			}
		}

		template <class Options>
		[[nodiscard]]
		Image MakeSheet(const SpriteSheetLayout& layout, Options& options, bool (*draw)(MutableImageView, const Options&))
		{
			const double start = (options.phase - std::floor(options.phase));
			return GenerateSheet(layout, [&](const MutableImageView cell, const SheetFrame& frame)
			{
				options.phase = (start + frame.phase);
				draw(cell, options);
			});
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Brush
	//
	////////////////////////////////////////////////////////////////

	Image Brush(const int32 size, const BrushOptions& options)
	{
		Image result{ size };
		Brush(result, options);
		return result;
	}

	bool Brush(const MutableImageView dst, const BrushOptions& options)
	{
		if (not dst)
		{
			return false;
		}
		const double width = Unit(options.width);
		if (width == 0.0)
		{
			dst.fill(Color{ 0, 0 });
			return true;
		}
		const double bend = std::clamp(options.bend, -1.0, 1.0);
		const double taper = Unit(options.taper), dry = Unit(options.dryness);
		const PerlinNoise noise{ options.seed };
		DefaultRNG paper{ options.seed };
		const double halfPixel = (0.5 / dst.height());
		const double fibers = std::min(52.0, 0.22 * dst.height() * width);
		ImageProcessing::Generate0_1(dst, [&](const double u, const double v)
		{
			const double t = ((u - 0.05) / 0.90);
			const double x = (2 * t - 1);
			const double y = (v - 0.50 - 0.20 * bend * (2 * x * x - 1));
			const double radius = (0.26 * width * (1 - taper * t * t));
			const double half = std::max(halfPixel, radius);
			if ((t <= 0) || (1 <= t) || (std::abs(y) > 1.25 * half))
			{
				return Color{ 0, 0 };
			}

			// Work in the moving bundle of bristles so streaks converge
			// towards the tip instead of crossing the painted edge.
			const double s = (y / half + 0.08 * noise.noise(4 * t, 1.4));
			const double strand = noise.noise(2.3 * t, s * fibers);
			const double lock = noise.noise(1.2 * t, s * 5.5);
			const double side = (1 - std::abs(s) + dry * (0.13 * strand + 0.19 * lock));
			const double end = (std::min(t - 0.05 * s * s, (1 - t) * 0.65) - 0.05 + dry * (0.07 * strand + 0.05 * lock));
			const double edge = Unit(0.5 + std::min(side * half * dst.height(), end * dst.width()));
			const double load = (1.0 - dry * (0.60 + 0.55 * t + 0.22 * s * s
				- 0.92 * strand - 0.58 * lock + 0.36 * (paper.generateReal() - 0.5)));
			const auto a = static_cast<uint8>(255 * edge * (radius / half) * Unit(0.48 + load * 2.8) + 0.5);
			return Color{ a, a };
		});
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Paint
	//
	////////////////////////////////////////////////////////////////

	PaintOptions PaintOptions::Sticker()
	{
		return{
			.gradient = { { 0.14, Color{ 255, 243, 132 } }, { 0.52, Color{ 255, 147, 88 } }, { 0.90, Color{ 243, 56, 126 } } },
			.gloss = 0.95,
			.outline = 0.026,
			.shadowColor = ColorF{ 0.28, 0.08, 0.31, 0.50 },
			.shadowOffset = Vec2{ 0, 0.028 },
			.shadowBlur = 0.058
		};
	}

	PaintOptions PaintOptions::Gold()
	{
		return{
			.gradient = {
				{ 0.10, Color{ 255, 219, 95 } }, { 0.35, Color{ 255, 250, 202 } },
				{ 0.46, Color{ 255, 202, 64 } }, { 0.49, Color{ 165, 78, 16 } },
				{ 0.63, Color{ 242, 166, 45 } }, { 0.80, Color{ 255, 246, 149 } },
				{ 0.96, Color{ 199, 96, 24 } } },
			.angle = 0.42,
			.gloss = 0.85,
			.grain = 0.14,
			.outline = 0.014,
			.outlineColor = ColorF{ 0.68, 0.34, 0.05 }
		};
	}

	bool Paint(const MutableImageView image, const PaintOptions& options)
	{
		if (not image)
		{
			return false;
		}

		const int32 w = image.width(), h = image.height();
		const double scale = std::min(w, h);
		const double outline = (std::clamp(options.outline, 0.0, 0.25) * scale);
		const double gloss = Unit(options.gloss), grain = Unit(options.grain);
		const int32 step = std::max(1, static_cast<int32>(scale * 0.018 + 0.5));
		const Point offset{
			static_cast<int32>(std::round(std::clamp(options.shadowOffset.x, -1.0, 1.0) * scale)),
			static_cast<int32>(std::round(std::clamp(options.shadowOffset.y, -1.0, 1.0) * scale)) };

		const Image backing = (outline > 0.0 ? MakeBacking(image, outline) : Image{});
		const Image surface = (gloss > 0.0 ? ImageProcessing::GaussianBlur(image, step * 6) : Image{});
		Image shadow;
		if (options.shadowColor.a > 0.0)
		{
			const auto radius = static_cast<int32>(std::clamp(options.shadowBlur, 0.0, 0.5) * scale + 0.5);
			shadow = ImageProcessing::GaussianBlur((backing ? ImageView{ backing } : ImageView{ image }), radius);
		}

		DefaultRNG random{ options.seed };
		const double dx = (-std::sin(options.angle) / w), dy = (std::cos(options.angle) / h);
		for (int32 y = 0; y < h; ++y)
		{
			const double base = (0.5 + (y + 0.5 - 0.5 * h) * dy);
			const ColorF rowColor = options.gradient(base);
			for (int32 x = 0; x < w; ++x)
			{
				Color& pixel = image[y][x];
				ColorF output{ 0, 0 };
				const double shade = ((grain > 0) ? (random.generateReal() - 0.5) * grain : 0.0);
				if (pixel.a)
				{
					ColorF color = (dx == 0.0 ? rowColor : options.gradient(base + (x + 0.5 - 0.5 * w) * dx));
					if (surface)
					{
						color = Gloss(color, surface, x, y, step, gloss);
					}
					if (grain > 0)
					{
						color = color.lerp(ColorF{ (shade > 0 ? 1.0 : 0.0), color.a }, std::abs(shade));
					}
					color.a *= (pixel.a / 255.0);
					output = color.premultiplied();
				}
				if (backing && (output.a < 1.0))
				{
					ColorF rim = options.outlineColor;
					rim.a *= (backing[y][x].a / 255.0);
					output = Over(output, rim.premultiplied());
				}
				if (shadow && (output.a < 1.0))
				{
					const Point p{ x - offset.x, y - offset.y };
					if ((0 <= p.x) && (p.x < w) && (0 <= p.y) && (p.y < h))
					{
						ColorF tint = options.shadowColor;
						tint.a *= (shadow[p].a / 255.0);
						output = Over(output, tint.premultiplied());
					}
				}
				pixel = output.toColor();
			}
		}
		return true;
	}

	Image Painted(Image image, const PaintOptions& options)
	{
		Paint(image, options);
		return image;
	}

	////////////////////////////////////////////////////////////////
	//
	//	GenerateSheet
	//
	////////////////////////////////////////////////////////////////

	Image GenerateSheet(const SpriteSheetLayout& layout, const FunctionRef<void(MutableImageView, const SheetFrame&)> generate,
		const SheetRange& range)
	{
		const int32 length = FramesPerVariant(layout, range);
		if (length == 0)
		{
			return{};
		}
		Image atlas{ layout.size(), Color{ 0, 0 } };
		WriteFrames(atlas, layout, range, length, generate);
		return atlas;
	}

	bool GenerateSheet(const MutableImageView dst, const SpriteSheetLayout& layout,
		const FunctionRef<void(MutableImageView, const SheetFrame&)> generate, const SheetRange& range)
	{
		const int32 length = FramesPerVariant(layout, range);
		if ((length == 0) || (dst.size() != layout.size()))
		{
			return false;
		}
		WriteFrames(dst, layout, range, length, generate);
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	SmokeSheet, WispSheet, FlameSheet, ShockwaveSheet, LightningSheet
	//
	////////////////////////////////////////////////////////////////

	Image SmokeSheet(const SpriteSheetLayout& layout, SmokeOptions options)
	{
		return MakeSheet(layout, options, Smoke);
	}

	Image WispSheet(const SpriteSheetLayout& layout, WispOptions options)
	{
		return MakeSheet(layout, options, Wisp);
	}

	Image FlameSheet(const SpriteSheetLayout& layout, FlameOptions options)
	{
		return MakeSheet(layout, options, Flame);
	}

	Image ShockwaveSheet(const SpriteSheetLayout& layout, ShockwaveOptions options)
	{
		return MakeSheet(layout, options, Shockwave);
	}

	Image LightningSheet(const SpriteSheetLayout& layout, LightningOptions options)
	{
		return MakeSheet(layout, options, Lightning);
	}
}
