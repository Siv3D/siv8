//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
//
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
//
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Renderer2DCommon.hpp"
# include <algorithm>
# include <array>
# include <bit>
# include <concepts>
# include <cstddef>

namespace
{
	// Passing a pattern directly must not require two implicit user-defined conversions.
	template <class T>
	concept DrawablePattern = std::convertible_to<const T&, Brush2D> && requires(const Polygon& polygon, const T& paint)
	{
		polygon.draw(paint);
		polygon.drawFrame(2, paint);
	};

	template <class... T>
	constexpr bool DrawablePatterns = (DrawablePattern<T> && ...);

	static_assert(DrawablePatterns<PatternParameters, Pattern::PolkaDot, Pattern::Stripe, Pattern::Grid,
		Pattern::Checker, Pattern::Triangle, Pattern::HexGrid, Pattern::Halftone, Pattern::Wave,
		Pattern::Ripple, Pattern::Weave, Pattern::Truchet, Pattern::DashedGrid, Pattern::Burst,
		Pattern::Zigzag, Pattern::Brick, Pattern::PixelTile, Pattern::Motif, Pattern::Spiral,
		Pattern::Scales, Pattern::PolarGrid, Pattern::LinearGradient, Pattern::RadialGradient>);

	static_assert(requires(const Rect& rect, const ColorF& color, const std::array<ColorF, 4>& corners)
	{
		rect.draw();
		rect.draw(Palette::White);
		rect.draw(color);
		rect.draw(corners);
	});
}

TEST_CASE("PatternParameters.packing")
{
	constexpr PatternParameters pattern{
		.primaryColor = { 0.9f, 0.8f, 0.7f, 0.6f },
		.backgroundColor = { 0.1f, 0.2f, 0.3f, 0.4f },
		.uvTransform = { 2, 3, 4, 5, 6, 7 },
		.param0 = 0.25f,
		.param1 = 0.75f,
		.type = PatternType::Checker,
		.extraParams = { -2.0f, 0.125f, 0.5f, 4.0f },
	};
	constexpr auto packed = pattern.toFloat4Array();
	static_assert(noexcept(pattern.toFloat4Array()));
	static_assert(packed[0] == Float4{ 2, 3, 6, 7 });
	static_assert(packed[1] == Float4{ 4, 5, 0.25f, 0.75f });
	static_assert(packed.size() == 4);
	static_assert(sizeof(packed) == 64);
	static_assert(packed[3] == pattern.extraParams);
	CHECK(packed[2] == pattern.backgroundColor);

	// Reconstruct the shader's affine mapping, including its translation.
	const Float2 point{ 11, 13 };
	const Float2 uv = (packed[0].zw() + point.x * packed[0].xy() + point.y * packed[1].xy());
	CHECK(uv == pattern.uvTransform.transformPoint(point));

	constexpr auto defaults = PatternParameters{}.toFloat4Array();
	CHECK(defaults[0] == Float4{ 1, 0, 0, 0 });
	CHECK(defaults[1] == Float4{ 0, 1, 0, 0 });
	CHECK(defaults[2] == Float4{ 0, 0, 0, 0 });
	CHECK(defaults[3] == Float4{ 0, 0, 0, 0 });

	// Singular and reflected UV transforms are packed without scale compensation.
	for (const Mat3x2 transform : { Mat3x2::Scale(0), Mat3x2::Scale(-2, 3).translated(5, -7) })
	{
		auto p = pattern;
		p.uvTransform = transform;
		const auto data = p.toFloat4Array();
		CHECK(data[0].zw() + point.x * data[0].xy() + point.y * data[1].xy()
			== transform.transformPoint(point));
		CHECK(data[1].zw() == packed[1].zw());
		CHECK(data[2] == packed[2]);
		CHECK(data[3] == packed[3]);
	}
}

TEST_CASE("PatternParameters.effect_constants")
{
	static_assert(sizeof(PSEffectConstants2D) == 64);
	static_assert(offsetof(PSEffectConstants2D, patternUVTransform) == 0);
	static_assert(offsetof(PSEffectConstants2D, patternBackgroundColor) == 32);
	static_assert(offsetof(PSEffectConstants2D, patternExtraParams) == 48);

	PSEffectConstants2D constants{};
	CHECK(constants.patternExtraParams == Float4{ 0, 0, 0, 0 });
	const PatternParameters pattern{
		.backgroundColor = { 0.2f, 0.3f, 0.4f, 0.5f },
		.uvTransform = { 2, 3, 4, 5, 6, 7 },
		.param0 = 8,
		.param1 = 9,
		.extraParams = { -1, 2, -3, 4 },
	};
	const auto packed = pattern.toFloat4Array();
	constants.setPattern(packed);
	CHECK(constants.patternUVTransform[0] == packed[0]);
	CHECK(constants.patternUVTransform[1] == packed[1]);
	CHECK(constants.patternBackgroundColor == packed[2]);
	CHECK(constants.patternExtraParams == packed[3]);
	constants.setPattern(PatternParameters{}.toFloat4Array());
	CHECK(constants.patternExtraParams == Float4{ 0, 0, 0, 0 });
}

TEST_CASE("Pattern.origin_and_offset")
{
	const Vec2 offset{ 0.375, -0.25 };
	const auto check = [&](auto paint, const PatternType type)
	{
		CAPTURE(static_cast<int32>(type));
		// The final argument of existing aggregate initializers is still in pattern units.
		CHECK(paint.offset == offset);
		CHECK(paint.origin == Vec2{ 0, 0 });
		const PatternParameters original = paint;
		CHECK(original.type == type);

		for (const Vec2 origin : { Vec2{ 0, 0 }, Vec2{ -37.5, 23 } })
		{
			paint.origin = origin;
			const PatternParameters packed = paint;
			if (origin.isZero())
			{
				CHECK(packed.uvTransform == original.uvTransform);
			}
			CHECK(packed.param0 == original.param0);
			CHECK(packed.param1 == original.param1);
			for (const Vec2 cell : { Vec2{ 0, 0 }, Vec2{ -2, 3 }, Vec2{ 1, -4 } })
			{
				const Vec2 point = (origin + (cell * paint.scale).rotated(paint.angle));
				const Vec2 uv = packed.uvTransform.transformPoint(point);
				CHECK(uv.x == Catch::Approx(cell.x - offset.x).margin(0.00001));
				CHECK(uv.y == Catch::Approx(cell.y - offset.y).margin(0.00001));
			}
		}
	};

	check(Pattern::Checker{ {}, {}, 24, 1, 0.5, 17_deg, offset }, PatternType::Checker);
	check(Pattern::Grid{ {}, {}, 20, 0.4, -31_deg, offset }, PatternType::Grid);
	check(Pattern::HexGrid{ {}, {}, 16, 0.5, 90_deg, offset }, PatternType::HexGrid);
	check(Pattern::PolkaDot{ {}, {}, 24, 0.6, 17_deg, offset }, PatternType::PolkaDot);
	check(Pattern::Stripe{ {}, {}, 20, 0.5, -31_deg, offset }, PatternType::Stripe);
	check(Pattern::Triangle{ {}, {}, 16, 90_deg, offset }, PatternType::Triangle);
}

TEST_CASE("Pattern.halftone_packing")
{
	const Pattern::Halftone defaults;
	const PatternParameters packedDefaults = defaults;
	CHECK(packedDefaults.type == PatternType::Halftone);
	CHECK(packedDefaults.param0 == 0.0f);
	CHECK(packedDefaults.param1 == Catch::Approx(2.0 / 3.0));
	CHECK(packedDefaults.extraParams.w == 0.0f);
	static_assert(noexcept(static_cast<PatternParameters>(defaults)));

	for (const double angle : { 0.0, 45_deg, -31_deg })
	{
		for (const double pitch : { 12.0, 36.0, 80.0 })
		{
			Pattern::Halftone p{
				.primary = ColorF{ 0.2, 0.4, 0.6, 0.8 },
				.background = ColorF{ 0.9, 0.7, 0.5, 0.3 },
				.pitch = pitch, .minRadius = 2, .maxRadius = pitch / 2,
				.angle = angle, .origin = { -37, 23 },
				.start = { 17, -61 }, .end = { 137, 119 },
			};
			const PatternParameters packed = p;
			CHECK(packed.primaryColor == p.primary.toFloat4());
			CHECK(packed.backgroundColor == p.background.toFloat4());
			CHECK(packed.param0 == Catch::Approx(4.0 / pitch));
			CHECK(packed.param1 == 1.0f);
			const auto field = [&](const Vec2 point)
			{
				const Float2 uv = packed.uvTransform.transformPoint(point);
				return (uv.x * packed.extraParams.x + uv.y * packed.extraParams.y + packed.extraParams.z);
			};
			// An independent drawing-space projection is the public contract.
			for (const double t : { -0.5, 0.0, 0.25, 0.5, 1.0, 1.5 })
			{
				const Vec2 point = (p.start + (p.end - p.start) * t);
				CHECK(field(point) == Catch::Approx(t).margin(0.00001));
				CHECK(field(point + Vec2{ -180, 120 }) == Catch::Approx(t).margin(0.00001));
			}
			// Include negative cells and ensure origin is a dot center, not a cell corner.
			for (const Vec2 cell : { Vec2{ -3, -2 }, Vec2{ 0, 0 }, Vec2{ 2, 4 } })
			{
				const Vec2 center = (p.origin + (cell * pitch).rotated(angle));
				const Float2 uv = packed.uvTransform.transformPoint(center);
				CHECK(uv.x == Catch::Approx(cell.x + 0.5).margin(0.00001));
				CHECK(uv.y == Catch::Approx(cell.y + 0.5).margin(0.00001));
			}
			p.start = { -80, 40 };
			p.end = { 10, 40 };
			const PatternParameters movedField = p;
			CHECK(movedField.uvTransform == packed.uvTransform);
			CHECK(movedField.extraParams != packed.extraParams);
			p.minRadius = p.maxRadius;
			const PatternParameters constantRadius = p;
			CHECK(constantRadius.param0 == constantRadius.param1);
			p.minRadius = p.maxRadius = 0;
			const PatternParameters zeroRadius = p;
			CHECK(zeroRadius.param0 == 0.0f);
			CHECK(zeroRadius.param1 == 0.0f);
		}
	}
}

namespace
{
	uint32 TruchetReferenceHash(const int32 x, const int32 y, const uint32 seed)
	{
		const uint32 kx = std::bit_cast<uint32>(static_cast<float>(x) + 0.5f);
		const uint32 ky = (std::bit_cast<uint32>(static_cast<float>(y) + 0.5f) ^ static_cast<uint32>(y < 0));
		uint32 h = ((kx * 0x9E3779B9u) ^ (ky * 0x85EBCA6Bu) ^ seed);
		h ^= (h >> 16);
		h *= 0x7FEB352Du;
		h ^= (h >> 15);
		h *= 0x846CA68Bu;
		h ^= (h >> 16);
		return h;
	}
}

TEST_CASE("Pattern.truchet_packing")
{
	using Layout = Pattern::Truchet::Layout;
	const Pattern::Truchet defaults;
	static_assert(noexcept(static_cast<PatternParameters>(defaults)));
	for (const uint32 seed : { 0u, 1u, 0x10000u, 0x80000000u, 0x7FC00001u, 0xFFFFFFFFu })
	{
		for (const Layout layout : { Layout::Random, Layout::Uniform, Layout::Alternating })
		{
			const PatternParameters packed = Pattern::Truchet{ .layout = layout, .seed = seed };
			CHECK(packed.type == PatternType::Truchet);
			CHECK((static_cast<uint32>(packed.extraParams.x) | (static_cast<uint32>(packed.extraParams.y) << 16)) == seed);
			CHECK(packed.extraParams.z == static_cast<float>(layout));
			CHECK(packed.extraParams.w == 0.0f);
			CHECK(packed.extraParams == packed.extraParams); // No NaN seeds in state comparisons.
		}
	}
	for (const double angle : { 0.0, 45_deg, -31_deg })
	{
		const Pattern::Truchet p{ .primary = ColorF{ 0.2, 0.4, 0.6, 0.8 },
			.background = ColorF{ 0.9, 0.7, 0.5, 0.3 },
			.pitch = 32, .thickness = 8, .angle = angle, .origin = { -37, 23 } };
		const PatternParameters packed = p;
		CHECK(packed.primaryColor == p.primary.toFloat4());
		CHECK(packed.backgroundColor == p.background.toFloat4());
		CHECK(packed.param0 == 0.25f);
		CHECK(packed.param1 == 0.0f);
		for (const Vec2 cell : { Vec2{ -3, -2 }, Vec2{ 0, 0 }, Vec2{ 1, 0 }, Vec2{ 2, 4 } })
		{
			const Float2 uv = packed.uvTransform.transformPoint(p.origin + (cell * p.pitch).rotated(angle));
			CHECK(uv.x == Catch::Approx(cell.x).margin(0.00001));
			CHECK(uv.y == Catch::Approx(cell.y).margin(0.00001));
		}
	}
	CHECK(static_cast<PatternParameters>(Pattern::Truchet{ .thickness = 0 }).param0 == 0.0f);
	CHECK(static_cast<PatternParameters>(Pattern::Truchet{ .pitch = 32, .thickness = 32 }).param0 == 1.0f);

	// Fixed unsigned-32-bit port vectors: coordinate keys are IEEE-754 cell centers.
	CHECK(TruchetReferenceHash(0, 0, 0) == 0x5FB971A6u);
	CHECK(TruchetReferenceHash(-1, -1, 0) == 0xC72FDFB5u);
	CHECK(TruchetReferenceHash(1, 0, 0) == 0xAECF142Du);
	CHECK(TruchetReferenceHash(-1, 0, 0) == 0x639B032Bu);
	CHECK(TruchetReferenceHash(-3, 2, 1) == 0x40F4689Fu);
	CHECK(TruchetReferenceHash(17, -9, 0x10000u) == 0xF5511A92u);
	CHECK(TruchetReferenceHash(0, 0, 0x80000000u) == 0x639B032Bu);
	CHECK(TruchetReferenceHash(3, 7, 0xFFFFFFFFu) == 0x2263AF31u);
}

TEST_CASE("Pattern.dashed_grid_packing")
{
	const Pattern::DashedGrid p{
		.primary = ColorF{ 0.2, 0.4, 0.6, 0.8 }, .background = ColorF{ 0.9, 0.7, 0.5, 0.3 },
		.pitch = 32, .thickness = 3, .dashesPerCell = 5, .dashRatio = 0.375,
		.angle = -31_deg, .origin = { -37, 23 } };
	static_assert(noexcept(static_cast<PatternParameters>(p)));
	const PatternParameters packed = p;
	CHECK(packed.type == PatternType::DashedGrid);
	CHECK(packed.primaryColor == p.primary.toFloat4());
	CHECK(packed.backgroundColor == p.background.toFloat4());
	CHECK(packed.param0 == 3.0f / 32);
	CHECK(packed.param1 == 0.375f);
	CHECK(packed.extraParams == Float4{ 5, 0, 0, 0 });
	for (const Vec2 cell : { Vec2{ 0, 0 }, Vec2{ -3, 2 }, Vec2{ 1, -4 } })
	{
		const Float2 uv = packed.uvTransform.transformPoint(p.origin + (cell * p.pitch).rotated(p.angle));
		CHECK(uv.x == Catch::Approx(cell.x).margin(0.00001));
		CHECK(uv.y == Catch::Approx(cell.y).margin(0.00001));
	}
}

TEST_CASE("Pattern.burst_packing")
{
	const Pattern::Burst p{
		.primary = ColorF{ 0.2, 0.4, 0.6, 0.8 }, .background = ColorF{ 0.9, 0.7, 0.5, 0.3 },
		.rayCount = 7, .rayRatio = 0.375, .center = { -37, 23 }, .angle = -31_deg };
	static_assert(noexcept(static_cast<PatternParameters>(p)));
	const PatternParameters packed = p;
	CHECK(packed.type == PatternType::Burst);
	CHECK(packed.primaryColor == p.primary.toFloat4());
	CHECK(packed.backgroundColor == p.background.toFloat4());
	CHECK(packed.param0 == Catch::Approx(p.rayCount / Math::TwoPi));
	CHECK(packed.param1 == 0.375f);
	CHECK(packed.extraParams == Float4{ 0, 0, 0, 0 });
	for (const Vec2 v : { Vec2{ 0, 0 }, Vec2{ 0, -24 }, Vec2{ 19, 8 } })
	{
		const Float2 uv = packed.uvTransform.transformPoint(p.center + v.rotated(p.angle));
		CHECK(uv.x == Catch::Approx(v.x).margin(0.00001));
		CHECK(uv.y == Catch::Approx(v.y).margin(0.00001));
	}
}

TEST_CASE("Pattern.weave_packing")
{
	const Pattern::Weave defaults;
	static_assert(noexcept(static_cast<PatternParameters>(defaults)));
	for (const double angle : { 0.0, 45_deg, -31_deg })
	{
		const Pattern::Weave p{ .primary = ColorF{ 0.2, 0.4, 0.6, 0.8 },
			.background = ColorF{ 0.9, 0.7, 0.5, 0.3 },
			.pitch = 32, .thickness = 12, .gap = 3, .angle = angle, .origin = { -37, 23 } };
		const PatternParameters packed = p;
		CHECK(packed.type == PatternType::Weave);
		CHECK(packed.primaryColor == p.primary.toFloat4());
		CHECK(packed.backgroundColor == p.background.toFloat4());
		CHECK(packed.param0 == 0.375f);
		CHECK(packed.param1 == 0.5625f);
		CHECK(packed.extraParams == Float4{ 0, 0, 0, 0 });
		for (const Vec2 cell : { Vec2{ -3, -2 }, Vec2{ 0, 0 }, Vec2{ 1, 0 }, Vec2{ 2, 4 } })
		{
			const Float2 uv = packed.uvTransform.transformPoint(p.origin + (cell * p.pitch).rotated(angle));
			CHECK(uv.x == Catch::Approx(cell.x).margin(0.00001));
			CHECK(uv.y == Catch::Approx(cell.y).margin(0.00001));
		}
	}
	for (const double width : { 0.0, 12.0, 32.0 })
	{
		Pattern::Weave p{ .pitch = 32, .thickness = width, .gap = 0 };
		const PatternParameters grid = p;
		CHECK(grid.param0 == grid.param1);
		p.gap = (p.pitch - width) / 2;
		CHECK(static_cast<PatternParameters>(p).param1 == 1.0f);
	}
}

TEST_CASE("Pattern.ripple_packing")
{
	const Pattern::Ripple defaults;
	static_assert(noexcept(static_cast<PatternParameters>(defaults)));
	for (const double pitch : { 8.0, 24.0, 80.0 })
	{
		for (const double offset : { -35.0, 0.0, 13.0 })
		{
			const Pattern::Ripple p{
				.primary = ColorF{ 0.2, 0.4, 0.6, 0.8 },
				.background = ColorF{ 0.9, 0.7, 0.5, 0.3 },
				.pitch = pitch, .thickness = 3, .center = { -37, 23 }, .radiusOffset = offset,
			};
			const PatternParameters packed = p;
			CHECK(packed.type == PatternType::Ripple);
			CHECK(packed.primaryColor == p.primary.toFloat4());
			CHECK(packed.backgroundColor == p.background.toFloat4());
			CHECK(packed.param0 == Catch::Approx(3.0 / pitch));
			CHECK(packed.param1 == Catch::Approx(offset / pitch));
			CHECK(packed.extraParams == Float4{ 0, 0, 0, 0 });
			for (const double radius : { 0.0, 5.0, 27.0, 100.0 })
			{
				for (const double angle : { 0.0, 90_deg, -37_deg })
				{
					const Vec2 point = p.center + Vec2{ radius, 0 }.rotated(angle);
					const Float2 uv = packed.uvTransform.transformPoint(point);
					CHECK(uv.length() == Catch::Approx(radius / pitch).margin(0.00001));
				}
			}
		}
		for (const double thickness : { 0.0, pitch })
		{
			const PatternParameters packed = Pattern::Ripple{ .pitch = pitch, .thickness = thickness };
			CHECK(packed.param0 == static_cast<float>(thickness / pitch));
		}
	}
}

TEST_CASE("Pattern.wave_packing")
{
	const Pattern::Wave defaults;
	const PatternParameters packedDefaults = defaults;
	CHECK(packedDefaults.type == PatternType::Wave);
	CHECK(packedDefaults.extraParams.yzw() == Float3{ 0, 0, 0 });
	static_assert(noexcept(static_cast<PatternParameters>(defaults)));
	for (const double angle : { 0.0, 90_deg, -31_deg })
	{
		for (const double wavelength : { 16.0, 80.0, 200.0 })
		{
			Pattern::Wave p{
				.primary = ColorF{ 0.2, 0.4, 0.6, 0.8 },
				.background = ColorF{ 0.9, 0.7, 0.5, 0.3 },
				.pitch = 32, .thickness = 7, .amplitude = 5,
				.wavelength = wavelength, .angle = angle, .origin = { -37, 23 },
			};
			const PatternParameters packed = p;
			CHECK(packed.primaryColor == p.primary.toFloat4());
			CHECK(packed.backgroundColor == p.background.toFloat4());
			CHECK(packed.param0 == Catch::Approx(p.thickness / p.pitch));
			CHECK(packed.param1 == Catch::Approx(p.amplitude / p.pitch));
			CHECK(packed.extraParams.x == Catch::Approx(Math::TwoPi * p.amplitude / p.wavelength));
			// Reconstruct centerline points in drawing coordinates, including negative periods.
			for (const double phase : { -2.25, -1.0, 0.0, 0.25, 0.5, 2.75 })
			{
				for (const int32 row : { -2, 0, 3 })
				{
					const Vec2 point = p.origin + Vec2{ phase * wavelength,
						p.amplitude * std::sin(Math::TwoPi * phase) + row * p.pitch }.rotated(angle);
					const Float2 uv = packed.uvTransform.transformPoint(point);
					CHECK(uv.x == Catch::Approx(phase).margin(0.00001));
					CHECK(uv.y == Catch::Approx(p.amplitude / p.pitch * std::sin(Math::TwoPi * phase) + row).margin(0.00001));
				}
			}
			p.amplitude = 0;
			p.thickness = 0;
			const PatternParameters empty = p;
			CHECK(empty.param0 == 0.0f);
			CHECK(empty.param1 == 0.0f);
			CHECK(empty.extraParams == Float4{ 0, 0, 0, 0 });
			p.thickness = p.pitch;
			CHECK(static_cast<PatternParameters>(p).param0 == 1.0f);
		}
	}
}

TEST_CASE("Pattern.tile_and_radial_packing")
{
	const Vec2 origin{ -37, 23 };
	const double angle = -31_deg;
	const auto pack = [&](auto paint, const PatternType type, const Vec2 period, const double shift = 0.0)
	{
		CAPTURE(static_cast<int32>(type));
		static_assert(noexcept(static_cast<PatternParameters>(paint)));
		paint.primary = ColorF{ 0.2, 0.4, 0.6, 0.8 };
		paint.background = ColorF{ 0.9, 0.7, 0.5, 0.3 };
		const PatternParameters p = paint;
		CHECK(p.type == type);
		CHECK(p.primaryColor == paint.primary.toFloat4());
		CHECK(p.backgroundColor == paint.background.toFloat4());
		for (const Vec2 cell : { Vec2{ 0, 0 }, Vec2{ -2, 3 }, Vec2{ 1, -4 } })
		{
			const Float2 uv = p.uvTransform.transformPoint(origin + (cell * period).rotated(angle));
			CHECK(uv.x == Catch::Approx(cell.x + shift).margin(0.00001));
			CHECK(uv.y == Catch::Approx(cell.y + shift).margin(0.00001));
		}
		return p;
	};

	const auto zigzag = pack(Pattern::Zigzag{ .pitch = 24, .thickness = 6, .amplitude = 8,
		.wavelength = 32, .angle = angle, .origin = origin }, PatternType::Zigzag, { 32, 24 });
	CHECK(zigzag.param0 == Catch::Approx(std::sqrt(2.0) / 4)); // 45-degree slopes.
	CHECK(zigzag.param1 == Catch::Approx(1.0 / 3));

	const auto brick = pack(Pattern::Brick{ .size = { 32, 16 }, .thickness = 4, .rowOffset = 0.25,
		.variation = 0.125, .angle = angle, .origin = origin, .seed = 0xFEDC1234u },
		PatternType::Brick, { 32, 16 });
	CHECK(brick.param0 == 0.125f);
	CHECK(brick.param1 == 0.25f);
	CHECK(brick.extraParams == Float4{ 0x1234, 0xFEDC, 0.25f, 0.125f });

	const auto tile = pack(Pattern::PixelTile{ .rows = { 0x80, 0x01, 0xFF, 0, 0xAB, 0x35, 0xF0, 0xEA },
		.pixelSize = 3, .angle = angle, .origin = origin }, PatternType::PixelTile, { 3, 3 });
	CHECK(tile.param0 == 28.0f / 64);
	CHECK(tile.extraParams == Float4{ 0x0180, 0x00FF, 0x35AB, 0xEAF0 });

	using Shape = Pattern::Motif::Shape;
	const auto motif = pack(Pattern::Motif{ .shape = Shape::Diamond, .pitch = 32, .size = 16,
		.motifAngle = 90_deg, .rowOffset = 0.25, .angle = angle, .origin = origin },
		PatternType::Motif, { 32, 32 }, 0.5);
	CHECK(motif.param0 == 0.25f);
	CHECK(motif.param1 == static_cast<float>(Shape::Diamond));
	CHECK(Abs(motif.extraParams.x) < 0.00001f);
	CHECK(motif.extraParams.yzw() == Float3{ 1, 0.25f, 0.125f });

	const auto scales = pack(Pattern::Scales{ .radius = 36, .ringCount = 4, .ringRatio = 0.25,
		.angle = angle, .origin = origin }, PatternType::Scales, { 36, 36 });
	CHECK(scales.param0 == 4.0f);
	CHECK(scales.param1 == 0.25f);
	CHECK(scales.extraParams.x == 0.296875f);

	const auto spiral = pack(Pattern::Spiral{ .pitch = 12, .bandRatio = 0.25, .armCount = 5,
		.clockwise = false, .center = origin, .angle = angle }, PatternType::Spiral, { 12, 12 });
	CHECK(spiral.param0 == 0.25f);
	CHECK(spiral.param1 == Catch::Approx(-5 / Math::TwoPi));

	const auto polar = pack(Pattern::PolarGrid{ .pitch = 32, .thickness = 4, .rayCount = 7,
		.center = origin, .angle = angle }, PatternType::PolarGrid, { 32, 32 });
	CHECK(polar.param0 == 0.125f);
	CHECK(polar.param1 == 7.0f);
	CHECK(polar.extraParams.x == Catch::Approx(7 / Math::TwoPi));
	CHECK(polar.extraParams.y == Catch::Approx(Math::TwoPi / 7));
}

TEST_CASE("Pattern.gradient_packing")
{
	constexpr Vec2 start{ 4, -9 }, axis{ -6, 8 };
	constexpr ColorF first{ 1, 0, 0, 0.75 }, last{ 0, 0, 1, 0.25 };
	constexpr PatternParameters linear = Pattern::LinearGradient{
		.start = start, .end = start + axis, .startColor = first, .endColor = last };
	constexpr PatternParameters radial = Pattern::RadialGradient{
		.center = start, .radius = 10, .innerColor = first, .outerColor = last };
	CHECK(linear.type == PatternType::LinearGradient);
	CHECK(radial.type == PatternType::RadialGradient);
	for (const auto& p : { linear, radial })
	{
		CHECK(p.primaryColor == first.toFloat4());
		CHECK(p.backgroundColor == last.toFloat4());
	}
	// UVs retain the full projection and distance. Only the pixel shader clamps them.
	for (const double t : { -0.5, 0.0, 0.25, 1.0, 1.5 })
	{
		const Vec2 point = (start + axis * t);
		CHECK(linear.uvTransform.transformPoint(point + Vec2{ 8, 6 }).x == Catch::Approx(t).margin(1e-6));
		CHECK(radial.uvTransform.transformPoint(point).length() == Catch::Approx(Abs(t)).margin(1e-6));
	}
	constexpr PatternParameters collapsed = Pattern::LinearGradient{ .start = start, .end = start };
	constexpr PatternParameters zero = Pattern::RadialGradient{ .center = start, .radius = 0 };
	CHECK(collapsed.uvTransform == Mat3x2{ 0, 0, 0, 0, 1, 0 });
	CHECK(zero.uvTransform == collapsed.uvTransform);
}

# if SIV3D_PLATFORM(WINDOWS) || SIV3D_PLATFORM(MACOS)

namespace
{
	PatternParameters MakeTestPattern(const PatternType type)
	{
		const ColorF primary{ Palette::White };
		const ColorF background{ Palette::Black };
		const Vec2 offset{ 0.13, 0.23 };
		switch (type)
		{
		case PatternType::PolkaDot:
			return Pattern::PolkaDot{ primary, background, 24, 0.6, 17_deg, offset };
		case PatternType::Stripe:
			return Pattern::Stripe{ primary, background, 24, 0.5, 17_deg, offset };
		case PatternType::Grid:
			return Pattern::Grid{ primary, background, 24, 0.4, 17_deg, offset };
		case PatternType::DashedGrid:
			return Pattern::DashedGrid{ .primary = primary, .background = background,
				.pitch = 32, .thickness = 6, .dashesPerCell = 2, .dashRatio = 0.625, .angle = 17_deg, .origin = offset };
		case PatternType::Checker:
			return Pattern::Checker{ primary, background, 24, 1, 1, 17_deg, offset };
		case PatternType::Triangle:
			return Pattern::Triangle{ primary, background, 24, 17_deg, offset };
		case PatternType::Halftone:
			return Pattern::Halftone{ .primary = primary, .background = background,
				.pitch = 24, .minRadius = 3, .maxRadius = 10, .angle = 17_deg,
				.origin = offset, .start = { 0, 0 }, .end = { 72, 64 } };
		case PatternType::Wave:
			return Pattern::Wave{ .primary = primary, .background = background,
				.pitch = 24, .thickness = 8, .amplitude = 6, .wavelength = 48,
				.angle = 17_deg, .origin = offset };
		case PatternType::Ripple:
			return Pattern::Ripple{ .primary = primary, .background = background,
				.pitch = 24, .thickness = 8, .center = { 36, 32 }, .radiusOffset = 3 };
		case PatternType::Burst:
			return Pattern::Burst{ .primary = primary, .background = background,
				.rayCount = 7, .rayRatio = 0.4, .center = { 36, 32 }, .angle = 17_deg };
		case PatternType::Weave:
			return Pattern::Weave{ .primary = primary, .background = background,
				.pitch = 24, .thickness = 10, .gap = 3, .angle = 17_deg, .origin = offset };
		case PatternType::Truchet:
			return Pattern::Truchet{ .primary = primary, .background = background,
				.pitch = 24, .thickness = 8, .angle = 17_deg, .origin = offset };
		case PatternType::Zigzag:
			return Pattern::Zigzag{ .primary = primary, .background = background, .pitch = 32,
				.thickness = 8, .amplitude = 8, .wavelength = 32, .angle = 17_deg, .origin = offset };
		case PatternType::Brick:
			return Pattern::Brick{ .primary = primary, .background = background, .size = { 32, 20 },
				.thickness = 6, .rowOffset = 0.25, .angle = 17_deg, .origin = offset };
		case PatternType::PixelTile:
			return Pattern::PixelTile{ .primary = primary, .background = background,
				.pixelSize = 6, .angle = 17_deg, .origin = offset };
		case PatternType::Motif:
			return Pattern::Motif{ .primary = primary, .background = background, .shape = Pattern::Motif::Shape::Diamond,
				.pitch = 32, .size = 24, .motifAngle = 12_deg, .angle = 17_deg, .origin = offset };
		case PatternType::Scales:
			return Pattern::Scales{ .primary = primary, .background = background,
				.radius = 28, .ringCount = 2, .ringRatio = 0.5, .angle = 17_deg, .origin = offset };
		case PatternType::Spiral:
			return Pattern::Spiral{ .primary = primary, .background = background,
				.pitch = 32, .bandRatio = 0.5, .armCount = 2, .center = { 36, 32 }, .angle = 17_deg };
		case PatternType::PolarGrid:
			return Pattern::PolarGrid{ .primary = primary, .background = background,
				.pitch = 24, .thickness = 6, .rayCount = 4, .center = { 36, 32 }, .angle = 17_deg };
		case PatternType::LinearGradient:
			return Pattern::LinearGradient{ .start = { 12, 16 }, .end = { 60, 48 }, .startColor = primary, .endColor = background };
		case PatternType::RadialGradient:
			return Pattern::RadialGradient{ .center = { 36, 32 }, .radius = 28, .innerColor = primary, .outerColor = background };
		default:
			return Pattern::HexGrid{ primary, background, 24, 0.5, 17_deg, offset };
		}
	}

	struct PatternFrame
	{
		Image image;
		FrameMetrics metrics;
	};

	// Integrate the rectangle wave in drawing units, independently of the shader's ramp.
	double BandCoverage(const double distance, const double pitch, const double width, const double footprint)
	{
		const auto integral = [=](const double x)
		{
			const double t = (x + width * 0.5);
			const double periods = std::floor(t / pitch);
			return (periods * width + Min(t - periods * pitch, width));
		};
		return ((integral(distance + footprint * 0.5) - integral(distance - footprint * 0.5)) / footprint);
	}

	template <class Draw>
	PatternFrame CapturePatternDraw(Draw&& draw)
	{
		const ColorF background = Scene::GetBackground();
		const ScopeExit restore{ [&] { Scene::SetBackground(background); } };
		Scene::SetBackground(Palette::Black);
		const Transformer2D cameraScope{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D localScope{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedViewport2D viewport{ none };
		const ScopedScissorRect2D scissor{ none };
		const ScopedColorMul2D colorMul{ Palette::White, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D colorAdd{ 0.0, ScopedColorAdd2D::Target::Set };
		const ScopedRenderStates2D states{ BlendState::Default2D, RasterizerState::Default2D };
		REQUIRE(System::Update());
		draw();
		ScreenCapture::RequestCurrentFrame();
		REQUIRE(System::Update());
		REQUIRE(ScreenCapture::HasNewFrame());
		Image image = ScreenCapture::GetFrame();
		REQUIRE(image.width() >= 520);
		REQUIRE(image.height() >= 360);
		return { std::move(image), Profiler::GetFrameMetrics() };
	}

	Image CapturePattern(const PatternParameters& pattern, const Mat3x2& local,
		const Mat3x2& camera = Mat3x2::Identity())
	{
		return CapturePatternDraw([&]
		{
			const Transformer2D cameraScope{ camera, Transformer2D::Target::SetCamera };
			const Transformer2D localScope{ local, Transformer2D::Target::SetLocal };
			RectF{ 0, 0, 72, 64 }.draw(pattern);
		}).image;
	}

	void CheckCorrespondingInterior(const Image& reference, const Image& actual,
		const Mat3x2& transform)
	{
		int32 whiteCount = 0;
		int32 blackCount = 0;
		int32 mismatches = 0;
		for (int32 y = 3; y < 61; ++y)
		{
			for (int32 x = 3; x < 69; ++x)
			{
				const Color expected = reference[y + 20][x + 20];
				if ((expected != Palette::White) && (expected != Palette::Black))
				{
					continue;
				}
				bool interior = true;
				for (int32 dy = -1; dy <= 1; ++dy)
				{
					for (int32 dx = -1; dx <= 1; ++dx)
					{
						interior &= (reference[y + 20 + dy][x + 20 + dx] == expected);
					}
				}
				if (not interior)
				{
					continue;
				}
				(expected == Palette::White) ? ++whiteCount : ++blackCount;
				const Float2 pixel = transform.transformPoint(Float2{ x + 0.5f, y + 0.5f });
				const Color color = actual[static_cast<int32>(pixel.y)][static_cast<int32>(pixel.x)];
				// Sampling/filtering at transformed edges need not be byte-identical.
				if ((Abs(int32(color.r) - int32(expected.r)) > 8)
					|| (Abs(int32(color.g) - int32(expected.g)) > 8)
					|| (Abs(int32(color.b) - int32(expected.b)) > 8))
				{
					++mismatches;
				}
			}
		}
		CHECK(whiteCount > 20);
		CHECK(blackCount > 20);
		CHECK(mismatches == 0);
	}

	// Different triangle widths can move the interpolated position across an RGBA8
	// rounding boundary. Only opaque, antialiased grayscale edges may differ.
	bool SameFilteredEdge(const Color a, const Color b)
	{
		const auto isEdge = [](const Color c)
		{
			return ((c.a == 255) && (0 < c.r) && (c.r < 255) && (c.r == c.g) && (c.g == c.b));
		};
		return ((a == b) || (isEdge(a) && isEdge(b) && (Abs(int32(a.r) - int32(b.r)) == 1)));
	}

	void CheckBandState(const PatternParameters& p, const PatternParameters& other)
	{
		// Power-of-two triangle widths also allow a byte-exact check against a single rectangle.
		for (const bool exact : { true, false })
		{
			const int32 w = (exact ? 64 : 40);
			const int32 split = (exact ? (w / 2) : w);
			const int32 change = (10 + 2 * split);
			const int32 end = (change + 3 * w);
			CAPTURE(w, split);
			const auto draw = [&]
			{
				RectF{ 10, 10, split, 64 }.draw(p);
				RectF{ 10 + split, 10, split, 64 }.draw(p);
				RectF{ change, 10, w, 64 }.draw(other);
				RectF{ change + w, 10, w, 64 }.draw(Pattern::Wave{});
				RectF{ change + 2 * w, 10, w, 64 }.draw(p);
			};
			const auto expected = CapturePatternDraw(draw);
			CHECK(expected.metrics.drawCalls == 4);
			for (int32 frame = 0; frame < 2; ++frame)
			{
				const auto actual = CapturePatternDraw(draw);
				CHECK(actual.image == expected.image);
				CHECK(actual.metrics.drawCalls == expected.metrics.drawCalls);
			}
			const auto uninterrupted = CapturePatternDraw([&] { RectF{ 10, 10, end - 10, 64 }.draw(p); });
			int32 differences = 0, mismatches = 0;
			for (int32 y = 10; y < 74; ++y)
			{
				for (int32 x = 10; x < end; ++x)
				{
					const Color a = expected.image[y][x], b = uninterrupted.image[y][x];
					if ((x < change) || (end - w <= x))
					{
						mismatches += (exact ? (a != b) : !SameFilteredEdge(a, b));
					}
					else if (x < change + w)
					{
						differences += (a != b);
					}
				}
			}
			CHECK(mismatches == 0);
			CHECK(differences > 100);
		}
	}
}

TEST_CASE("Pattern.gradient_rendering")
{
	const Polygon half{ { Vec2{ 0, 0 }, Vec2{ 32, 0 }, Vec2{ 32, 64 }, Vec2{ 0, 64 } } };
	const ColorF first{ 1, 0, 0, 0.75 }, last{ 0, 0, 1, 0.25 };
	const auto frame = CapturePatternDraw([&]
	{
		Rect{ 0, 0, 416, 160 }.draw(ColorF{ 0, 1, 0 });
		const Transformer2D camera{ Mat3x2::Translate(16, 16), Transformer2D::Target::SetCamera };
		const auto draw = [&](const int32 x, const int32 y, const auto& paint)
		{
			// Both shapes share one field in drawing coordinates, before stretching.
			const Transformer2D local{ Mat3x2::Scale(3, 1).translated(x, y) };
			RectF{ 0, 0, 32, 64 }.draw(paint);
			half.draw(Vec2{ 32, 0 }, paint);
		};
		for (const bool zero : { false, true })
		{
			const int32 y = (zero ? 80 : 0);
			const Vec2 start{ 16.5, 16.5 };
			draw(0, y, Pattern::LinearGradient{ .start = start, .end = zero ? start : Vec2{ 48.5, 48.5 },
				.startColor = first, .endColor = last });
			draw(208, y, Pattern::RadialGradient{ .center = { 32.5, 32.5 }, .radius = zero ? 0.0 : 16.0,
				.innerColor = first, .outerColor = last });
		}
	});

	for (const bool radial : { false, true })
	{
		for (const bool zero : { false, true })
		{
			CAPTURE(radial, zero);
			int32 maxError = 0;
			for (int32 y = 0; y < 64; ++y)
			{
				for (int32 x = 0; x < 64; ++x)
				{
					const double u = radial ? (std::hypot(x - 32, y - 32) / 16) : ((x + y - 32) / 64.0);
					const double t = (zero ? 1.0 : Clamp(u, 0.0, 1.0));
					// PMA interpolation over green exposes both the RGB weights and the surviving background.
					const double r = (0.75 * (1 - t)), b = (0.25 * t);
					const Color expected = ColorF{ r, 1 - r - b, b }.toColor();
					const Color actual = frame.image[16 + (zero ? 80 : 0) + y][17 + (radial ? 208 : 0) + 3 * x];
					maxError = Max(maxError, Abs(int32(actual.r) - expected.r));
					maxError = Max(maxError, Abs(int32(actual.g) - expected.g));
					maxError = Max(maxError, Abs(int32(actual.b) - expected.b));
				}
			}
			CHECK(maxError <= 1);
		}
	}
}

TEST_CASE("Pattern.hex_grid_coverage")
{
	constexpr std::array widths{ 0.0, 0.1, 0.2, 0.4, 2.0 };
	constexpr int32 size = 96;
	const auto frame = CapturePatternDraw([&]
	{
		for (int32 column = 0; column < 5; ++column)
		{
			const double width = widths[column];
			const Transformer2D local{ Mat3x2::Translate(column * size, 0) };
			Rect{ 0, 0, size, size }.draw(Pattern::HexGrid{ .scale = 24, .thicknessScale = width });
			Rect{ 0, size, size, size }.draw(Pattern::HexGrid{ .thicknessScale = width,
				.angle = 17_deg, .offset = { 0.025, 0.025 } });
			Rect{ 0, size * 2, size, size }.draw(Pattern::HexGrid{ .scale = 0.75, .thicknessScale = width });
		}
	});
	for (int32 column = 0; column < 5; ++column)
	{
		// The interior is a similar hexagon whose apothem shrinks by half the line width.
		const double inner = (1.0 - widths[column] * 0.5);
		const double expected = (1.0 - inner * inner);
		for (int32 row = 0; row < 3; ++row)
		{
			CAPTURE(column, row);
			int32 sum = 0, maxError = 0;
			for (int32 y = 0; y < size; ++y)
			{
				for (int32 x = 0; x < size; ++x)
				{
					const int32 value = frame.image[row * size + y][column * size + x].r;
					sum += value;
					maxError = Max(maxError, Abs(value - static_cast<int32>(std::lround(expected * 255))));
				}
			}
			if ((row == 2) || (expected == 0) || (expected == 1))
			{
				CHECK(maxError <= 1);
			}
			// Allow partial cells at the edges of the sample.
			CHECK(Abs(sum / (255.0 * size * size) - expected) < 0.015);
		}
	}
}

TEST_CASE("Pattern.band_coverage")
{
	constexpr std::array widths{ 0.0, 0.5, 1.0, 2.0, 15.5, 16.0 };
	const auto frame = CapturePatternDraw([&]
	{
		for (int32 column = 0; column < 4; ++column)
		{
			const double phase = (column * 0.25);
			const Vec2 offset{ phase / 16, phase / 16 };
			const Vec2 origin{ 8 + phase, 8 + phase };
			int32 y = 16;
			for (const double width : widths)
			{
				const Transformer2D transform{ Mat3x2::Translate(16 + 96 * column, y) };
				RectF{ 0, 0, 16, 16 }.draw(Pattern::Stripe{ .scale = 16, .thicknessScale = width / 8, .offset = offset });
				RectF{ 16, 0, 16, 16 }.draw(Pattern::Wave{ .pitch = 16, .thickness = width, .amplitude = 0, .origin = origin });
				RectF{ 32, 0, 16, 16 }.draw(Pattern::Grid{ .scale = 16, .thicknessScale = width / 8, .offset = offset });
				RectF{ 48, 0, 16, 16 }.draw(Pattern::Weave{ .pitch = 16, .thickness = width, .gap = 0, .origin = origin });
				RectF{ 64, 0, 16, 16 }.draw(Pattern::Ripple{ .pitch = 16, .thickness = width,
					.center = { 64, 0.5 }, .radiusOffset = origin.x });
				RectF{ 80, 0, 16, 16 }.draw(Pattern::Zigzag{ .pitch = 16, .thickness = width,
					.amplitude = 0, .origin = origin });
				y += 16;
			}
		}
		// More than one period per pixel falls back to the mean coverage.
		RectF{ 16, 128, 32, 16 }.draw(Pattern::Stripe{ .scale = 0.75, .thicknessScale = 0.5 });
	});
	for (int32 column = 0; column < 4; ++column)
	{
		const int32 x = (16 + 96 * column);
		const double center = (8 + column * 0.25);
		int32 y = 16;
		for (const double width : widths)
		{
			INFO(column);
			INFO(width);
			int32 maxError = 0, sum = 0;
			const auto compare = [&](const Color color, const double coverage)
			{
				maxError = Max(maxError, Abs(int32(color.r) - static_cast<int32>(std::lround(255 * coverage))));
			};
			for (int32 i = 0; i < 16; ++i)
			{
				const double distance = (i + 0.5 - center);
				const double band = BandCoverage(distance, 16, width, 1);
				const double grid = Max(band, BandCoverage(0.5 - center, 16, width, 1));
				compare(frame.image[y][x + i], band);
				compare(frame.image[y + i][x + 16], band);
				compare(frame.image[y][x + 32 + i], grid);
				compare(frame.image[y][x + 48 + i], grid);
				compare(frame.image[y][x + 64 + i], BandCoverage(distance, 16, width, std::sqrt(2.0)));
				compare(frame.image[y + i][x + 80], band);
				sum += frame.image[y][x + i].r;
			}
			CHECK(maxError <= 1);
			// Only the two boundary pixels can contribute a half-level rounding error each.
			CHECK(Abs(sum - 255 * width) <= 1);
			y += 16;
		}
	}
	for (int32 x = 16; x < 48; ++x)
	{
		CHECK(Abs(int32(frame.image[132][x].r) - 64) <= 1);
	}
}

TEST_CASE("Pattern.dashed_grid_rendering")
{
	const std::array<Pattern::DashedGrid, 7> grids{{
		{ .pitch = 32, .thickness = 3, .dashesPerCell = 4, .dashRatio = 0.625, .origin = { 32.25, 32.75 } },
		// One dash per cell leaves isolated crosses.
		{ .pitch = 32, .thickness = 3, .dashesPerCell = 1, .dashRatio = 0.625, .origin = { 32.25, 32.75 } },
		{ .pitch = 32, .thickness = 0 },
		{ .pitch = 32, .dashRatio = 0 },
		{ .pitch = 32, .dashRatio = 1 },
		{ .pitch = 32, .thickness = 32, .dashRatio = 1 },
		{ .pitch = 32, .dashesPerCell = 48, .dashRatio = 0.25 }, // Only the dashes are subpixel.
	}};
	const auto frame = CapturePatternDraw([&]
	{
		for (size_t i = 0; i < grids.size(); ++i)
		{
			RectF{ 16.0 + 64 * i, 16, 64, 64 }.draw(grids[i]);
		}
	});
	for (size_t i = 0; i < grids.size(); ++i)
	{
		CAPTURE(i);
		const auto& p = grids[i];
		const double period = (p.pitch / p.dashesPerCell);
		const auto band = [&](const double d) { return BandCoverage(d, p.pitch, p.thickness, 1); };
		const auto dash = [&](const double d)
		{
			return ((period < 1) ? p.dashRatio : BandCoverage(d, period, p.dashRatio * period, 1));
		};
		const int32 left = (16 + 64 * static_cast<int32>(i));
		int32 maxError = 0;
		for (int32 y = 16; y < 80; ++y)
		{
			for (int32 x = left; x < left + 64; ++x)
			{
				const double dx = (x + 0.5 - p.origin.x), dy = (y + 0.5 - p.origin.y);
				const double coverage = Max(band(dx) * dash(dy), band(dy) * dash(dx));
				maxError = Max(maxError, Abs(int32(frame.image[y][x].r) - static_cast<int32>(std::lround(255 * coverage))));
			}
		}
		CHECK(maxError <= 1);
	}
	// Changing only the dash count must split the batch and restore the old count.
	CheckBandState(grids[0], grids[1]);
}

TEST_CASE("Pattern.burst_rendering")
{
	const auto frame = CapturePatternDraw([&]
	{
		const Pattern::Burst cross{ .rayCount = 4, .rayRatio = 0.25, .center = { 81, 80 } };
		RectF{ 16, 16, 64, 128 }.draw(cross);
		RectF{ 80, 16, 64, 128 }.draw(cross);
		RectF{ 160, 16, 128, 128 }.draw(Pattern::Burst{
			.rayCount = 3, .rayRatio = 0.25, .center = { 224.5, 80.5 } });
		RectF{ 304, 16, 128, 128 }.draw(Pattern::Burst{
			.rayCount = 1, .rayRatio = 0.25, .center = { 288.5, 80.5 }, .angle = 90_deg });
		RectF{ 16, 160, 128, 128 }.draw(Pattern::Burst{
			.rayCount = 64, .rayRatio = 0.375, .center = { 80.5, 224.5 } });
		RectF{ 160, 160, 128, 128 }.draw(Pattern::Burst{
			.background = Palette::Red, .rayRatio = 0, .center = { 224.5, 224.5 } });
		RectF{ 304, 160, 128, 128 }.draw(Pattern::Burst{
			.background = Palette::Red, .rayRatio = 1, .center = { 368.5, 224.5 } });
	});
	CHECK(frame.metrics.drawCalls == 6);
	const Image& image = frame.image;
	// Adjacent fragments straddle the atan2 seam inside the downward ray.
	CHECK(image[128][80] == Palette::White);
	CHECK(image[128][81] == Palette::White);
	// Three rays point up, lower right and lower left. The exact center uses the mean.
	CHECK(image[24][224] == Palette::White);
	CHECK(image[108][272] == Palette::White);
	CHECK(image[108][176] == Palette::White);
	CHECK(image[128][224] == Palette::Black);
	CHECK(Abs(int32(image[80][224].r) - 64) <= 1);
	// A clockwise quarter turn aims the single ray right from outside the rectangle.
	CHECK(image[80][320] == Palette::White);
	CHECK(image[40][320] == Palette::Black);
	CHECK(Abs(int32(image[128][336].r) - 128) <= 1); // On the 45-degree edge.
	// At radius 4 a pixel spans several periods. At radius 48 the ray is resolved.
	CHECK(Abs(int32(image[224][84].r) - 96) <= 1);
	CHECK(image[224][128] == Palette::White);
	for (const Point offset : { Point{ 0, 0 }, Point{ 0, -48 }, Point{ 10, -48 } })
	{
		CHECK(image[Point{ 224, 224 } + offset] == Palette::Red);
		CHECK(image[Point{ 368, 224 } + offset] == Palette::White);
	}
}

TEST_CASE("Pattern.zigzag_brick_and_scales_rendering")
{
	const auto frame = CapturePatternDraw([&]
	{
		RectF{ 16, 16, 128, 128 }.draw(Pattern::Zigzag{ .pitch = 32, .thickness = 4,
			.amplitude = 8, .wavelength = 32, .origin = { 64.5, 64.5 } });
		RectF{ 160, 16, 128, 128 }.draw(Pattern::Brick{ .size = { 32, 16 }, .thickness = 2,
			.rowOffset = 0.25, .origin = { 224, 80 } });
		RectF{ 304, 16, 128, 128 }.draw(Pattern::Scales{ .radius = 32, .ringCount = 4,
			.ringRatio = 0.5, .origin = { 368.5, 80.5 } });
		RectF{ 160, 160, 128, 128 }.draw(Pattern::Brick{ .size = { 32, 16 }, .thickness = 0,
			.rowOffset = 0, .variation = 1, .origin = { 224, 224 }, .seed = 0x80000001u });
		RectF{ 304, 160, 128, 128 }.draw(Pattern::Scales{ .radius = 0.5, .ringCount = 3, .ringRatio = 0.35 });
	});
	const Image& image = frame.image;
	// Probe both slopes and their vertices. A diagonal band projects to sqrt(2) times its normal width.
	int32 maxError = 0;
	for (int32 i = 0; i < 64; ++i)
	{
		const int32 center = (72 - Abs(i % 32 - 16));
		for (int32 dy = -8; dy <= 8; ++dy)
		{
			const double expected = BandCoverage(dy, 32, 4 * std::sqrt(2.0), 2);
			const int32 actual = image[center + dy][32 + i].r;
			maxError = Max(maxError, Abs(actual - static_cast<int32>(std::lround(255 * expected))));
		}
	}
	CHECK(maxError <= 1);
	for (int32 row = -4; row < 4; ++row)
	{
		CAPTURE(row);
		const int32 x = (224 + 8 * row), y = (80 + 16 * row);
		CHECK(image[y + 8][x] == Palette::White);
		CHECK(image[y + 8][x + 8] == Palette::Black);
		CHECK(image[y][x + 8] == Palette::White);
		// Seeded tones include the high seed bits and negative rows.
		const uint32 hash = TruchetReferenceHash(0, row, 0x80000001u);
		const double tone = ((hash & 0xFFFFu) / 65536.0);
		CHECK(Abs(int32(image[224 + 16 * row + 8][240].r) - static_cast<int32>(std::lround(tone * 255))) <= 1);
	}
	// The next row starts half a radius lower and one radius to the right.
	for (const Point top : { Point{ 368, 48 }, Point{ 400, 64 } })
	{
		for (const int32 offset : { 2, 10, 18 })
		{
			CHECK(image[top.y + offset][top.x] == Palette::White);
			CHECK(image[top.y + offset + 4][top.x] == Palette::Black);
		}
	}
	CHECK(Abs(image[224][368].r / 255.0 - 0.43) < 0.01);
}

TEST_CASE("Pattern.pixel_tile_rendering")
{
	constexpr std::array<uint8, 8> rows{ 0x80, 0x01, 0xFF, 0, 0xAB, 0x35, 0xF0, 0xEA };
	const auto frame = CapturePatternDraw([&]
	{
		for (const int32 size : { 1, 3 })
		{
			const Transformer2D transform{ Mat3x2::Translate(64 * size, 64) };
			RectF{ -48, -48, 96, 96 }.draw(Pattern::PixelTile{ .rows = rows, .pixelSize = static_cast<double>(size) });
		}
		RectF{ 320, 16, 64, 64 }.draw(Pattern::PixelTile{ .rows = rows, .pixelSize = 0.125 });
		// A two-dot footprint centered on a dot covers half of each neighboring dot.
		RectF{ 16, 128, 64, 64 }.draw(Pattern::PixelTile{ .rows = { 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80 },
			.pixelSize = 0.5, .origin = { 0.25, 0 } });
		RectF{ 80, 128, 64, 64 }.draw(Pattern::PixelTile{ .rows = { 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80 },
			.pixelSize = 0.5, .origin = { -0.25, 0 } });
	});
	// Every bit must survive at 1:1, with identical wrapping on either side of the origin.
	for (const int32 size : { 1, 3 })
	{
		CAPTURE(size);
		int32 errors = 0;
		for (int32 y = 0; y < 96; ++y)
		{
			for (int32 x = 0; x < 96; ++x)
			{
				const bool ink = ((rows[(y / size) % 8] & (0x80 >> ((x / size) % 8))) != 0);
				errors += (frame.image[y + 16][64 * size - 48 + x] != (ink ? Palette::White : Palette::Black));
			}
		}
		CHECK(errors == 0);
	}
	CHECK(Abs(int32(frame.image[32][352].r) - 112) <= 1); // 28 of 64 bits.
	CHECK(Abs(int32(frame.image[128][16].r) - 128) <= 1);
	CHECK(Abs(int32(frame.image[128][80].r) - 64) <= 1);
	CHECK(Abs(int32(frame.image[128][83].r) - 64) <= 1); // Wrap from column 7 to column 0.
}

TEST_CASE("Pattern.motif_rendering")
{
	using Shape = Pattern::Motif::Shape;
	constexpr std::array shapes{ Shape::Plus, Shape::Diamond, Shape::Star, Shape::Sparkle, Shape::Heart, Shape::Flower };
	const auto frame = CapturePatternDraw([&]
	{
		for (size_t i = 0; i < shapes.size(); ++i)
		{
			const int32 x = (48 + 80 * static_cast<int32>(i));
			for (const int32 y : { 48, 128 })
			{
				RectF{ x - 32, y - 32, 64, 64 }.draw(Pattern::Motif{ .shape = shapes[i], .pitch = 64,
					.size = 48, .motifAngle = (y == 48 ? 0_deg : 90_deg), .origin = { x + 0.5, y + 0.5 } });
			}
			RectF{ x - 32, 176, 64, 64 }.draw(Pattern::Motif{ .shape = shapes[i], .pitch = 0.5, .size = 0.375 });
		}
		RectF{ 16, 256, 128, 96 }.draw(Pattern::Motif{ .shape = Shape::Diamond, .pitch = 32,
			.size = 8, .rowOffset = 0.25, .origin = { 48.5, 272.5 } });
	});
	const Image& image = frame.image;
	for (size_t i = 0; i < shapes.size(); ++i)
	{
		CAPTURE(i);
		const int32 x = (48 + 80 * static_cast<int32>(i));
		CHECK(image[48][x] == Palette::White);
		int32 sum = 0, outside = 0, maxError = 0;
		for (int32 dy = -31; dy <= 31; ++dy)
		{
			for (int32 dx = -31; dx <= 31; ++dx)
			{
				const int32 a = image[48 + dy][x + dx].r;
				const int32 b = image[128 + dx][x - dy].r;
				sum += a;
				outside += (((dx * dx + dy * dy) > (25 * 25)) && (a != 0));
				maxError = Max(maxError, Abs(a - b));
			}
		}
		CHECK(outside == 0);
		CHECK(maxError <= 1);
		// A subpixel lattice must reproduce the mean of its resolved counterpart.
		CHECK(Abs(sum / (64.0 * 64) - image[208][x].r) < 1);
	}
	CHECK(image[336][64] == Palette::White); // The row shift accumulates over two rows.
	CHECK(image[336][48] == Palette::Black);
}

TEST_CASE("Pattern.spiral_and_polar_grid_rendering")
{
	const auto frame = CapturePatternDraw([&]
	{
		for (const bool clockwise : { true, false })
		{
			const int32 x = (clockwise ? 80 : 224);
			RectF{ x - 64, 16, 128, 128 }.draw(Pattern::Spiral{ .pitch = 32, .bandRatio = 0.25,
				.armCount = 1, .clockwise = clockwise, .center = { x + 0.5, 80.5 } });
		}
		for (const int32 x : { 336, 416 })
		{
			RectF{ x - 32, 16, 64, 128 }.draw(Pattern::Spiral{ .pitch = 32, .bandRatio = 0.25,
				.armCount = 1, .clockwise = true, .center = { x + 0.5, 80.5 }, .angle = (x == 336 ? 90_deg : 270_deg) });
		}
		RectF{ 16, 160, 128, 128 }.draw(Pattern::PolarGrid{ .pitch = 32, .thickness = 4,
			.rayCount = 4, .center = { 80.5, 224.5 } });
		RectF{ 160, 160, 128, 128 }.draw(Pattern::PolarGrid{ .pitch = 32, .thickness = 4,
			.rayCount = 1, .center = { 224.5, 224.5 }, .angle = 90_deg });
		RectF{ 304, 160, 128, 128 }.draw(Pattern::PolarGrid{ .pitch = 32, .thickness = 0.5,
			.rayCount = 32, .center = { 368.5, 224.5 } });
	});
	const Image& image = frame.image;
	for (const int32 x : { 80, 224 })
	{
		const int32 sign = (x == 80 ? 1 : -1);
		CHECK(Abs(int32(image[80][x].r) - 64) <= 1);
		CHECK(image[80][x + sign * 40] == Palette::White);
		CHECK(image[80][x - sign * 40] == Palette::Black);
		CHECK(image[128][x - 1] == Palette::White); // Across the atan2 seam.
		CHECK(image[128][x + 1] == Palette::White);
	}
	// The clockwise arm 40 pixels to the right rotates down at 90 degrees and up at 270.
	CHECK(image[120][336] == Palette::White);
	CHECK(image[40][336] == Palette::Black);
	CHECK(image[40][416] == Palette::White);
	CHECK(image[120][416] == Palette::Black);
	// The ray width is independent of distance from the center.
	CHECK(image[224][80] == Palette::White);
	for (const int32 radius : { 16, 48 })
	{
		CHECK(image[224 + radius][81] == Palette::White);
		CHECK(image[224 + radius][83] == Palette::Black);
		CHECK(image[224][224 + radius] == Palette::White);
		CHECK(image[224][224 - radius] == Palette::Black);
	}
	CHECK(image[224][192] == Palette::White); // Ring on the side without a ray.
	CHECK(image[224][368] == Palette::White); // Dense subpixel spokes also cover the exact pole.
	CHECK(image[224][369] == Palette::White);
}

TEST_CASE("Pattern.tile_and_radial_limits_and_continuity")
{
	const PatternParameters empty[]{
		Pattern::Zigzag{ .thickness = 0 }, Pattern::Brick{ .thickness = 0, .variation = 0 },
		Pattern::PixelTile{ .rows = {} }, Pattern::Motif{ .size = 0 },
		Pattern::Scales{ .ringRatio = 0 }, Pattern::Spiral{ .bandRatio = 0 }, Pattern::PolarGrid{ .thickness = 0 },
	};
	const PatternParameters full[]{
		Pattern::Zigzag{ .pitch = 16, .thickness = 16 }, Pattern::Brick{ .size = { 32, 16 }, .thickness = 16 },
		Pattern::PixelTile{ .rows = { 255, 255, 255, 255, 255, 255, 255, 255 } },
		Pattern::Scales{ .ringRatio = 1 }, Pattern::Spiral{ .bandRatio = 1 },
		Pattern::PolarGrid{ .pitch = 16, .thickness = 16 },
	};
	// Compare a continuous paint with split geometry, an empty interval and the restored paint.
	const auto draw = [&](const bool split)
	{
		for (size_t i = 0; i < std::size(empty); ++i)
		{
			const Transformer2D transform{ Mat3x2::Translate(16 + 64 * static_cast<int32>(i), 16) };
			const auto pattern = MakeTestPattern(empty[i].type);
			if (split)
			{
				RectF{ 0, 0, 32, 64 }.draw(pattern);
				Triangle{ 32, 0, 64, 0, 32, 64 }.draw(pattern);
				Triangle{ 64, 0, 64, 64, 32, 64 }.draw(pattern);
				auto other = empty[i];
				other.backgroundColor = ColorF{ Palette::Red }.toFloat4();
				RectF{ 0, 64, 64, 64 }.draw(other);
				RectF{ 0, 128, 64, 128 }.draw(pattern);
			}
			else
			{
				RectF{ 0, 0, 64, 256 }.draw(pattern);
			}
		}
		for (size_t i = 0; i < std::size(full); ++i)
		{
			const RectF rect{ 16 + 64 * static_cast<int32>(i), 288, 64, 64 };
			if (split) { rect.draw(full[i]); }
			else { rect.draw(Palette::White); }
		}
	};
	Image expected = CapturePatternDraw([&] { draw(false); }).image;
	Rect{ 16, 80, 64 * static_cast<int32>(std::size(empty)), 64 }.overwrite(expected, Palette::Red);
	const auto actual = CapturePatternDraw([&] { draw(true); });
	CHECK(actual.metrics.drawCalls == static_cast<int64>(3 * std::size(empty) + std::size(full)));
	CHECK(actual.image == expected);
}

TEST_CASE("Pattern.checker_and_polka_dot_filtering")
{
	const auto frame = CapturePatternDraw([&]
	{
		// Only the axis with zero intensity is minified.
		{
			const Transformer2D transform{ Mat3x2::Scale(1, 1.0 / 32) };
			RectF{ 0, 0, 96, 512 }.draw(Pattern::Checker{ .horizontalIntensity = 0 });
		}
		{
			const Transformer2D transform{ Mat3x2::Scale(1.0 / 32, 1) };
			RectF{ 0, 16, 512, 96 }.draw(Pattern::Checker{ .verticalIntensity = 0 });
		}
		RectF{ 32, 32, 16, 16 }.draw(Pattern::PolkaDot{ .scale = 16, .radiusScale = 0,
			.offset = { 0.5 / 16, 0.5 / 16 } });
		RectF{ 48, 32, 16, 16 }.draw(Pattern::PolkaDot{ .scale = 16, .radiusScale = 0.125,
			.offset = { 1.0 / 16, 1.0 / 16 } });
		// The dot center is half a cell from the drawing-space origin.
		RectF{ 64, 32, 16, 16 }.draw(Pattern::PolkaDot{ .scale = 16, .radiusScale = 0.125,
			.origin = { 65, 33 } });
		for (const int32 x : { 120, 152 })
		{
			RectF{ x - 8, 40, 16, 16 }.draw(Pattern::Halftone{
				.pitch = 24, .minRadius = 4, .maxRadius = 4, .angle = (x == 120 ? 0_deg : 45_deg),
				.origin = { x, 48 } });
		}
	});
	for (int32 i = 0; i < 96; ++i)
	{
		CHECK(frame.image[8][i] == ((i / 16) % 2 ? Palette::Black : Palette::White));
		CHECK(frame.image[16 + i][8] == ((i / 16) % 2 ? Palette::White : Palette::Black));
	}
	CHECK(frame.image[40][40] == Palette::Black);
	// Rotating the lattice about a dot must not broaden its antialiasing.
	for (int32 y = 40; y < 56; ++y)
	{
		for (int32 x = 112; x < 128; ++x)
		{
			CHECK(Abs(int32(frame.image[y][x].r) - int32(frame.image[y][x + 32].r)) <= 1);
		}
	}
	// All four samples lie on the same circle. Its radius equals the filter half-width.
	for (const int32 y : { 40, 41 })
	{
		for (const int32 x : { 56, 57 })
		{
			CHECK(Abs(int32(frame.image[y][x].r) - 128) <= 1);
			CHECK(Abs(int32(frame.image[y][x + 16].r) - 128) <= 1);
		}
	}
}

TEST_CASE("Pattern.truchet_rendering")
{
	using Layout = Pattern::Truchet::Layout;
	const Pattern::Truchet base{ .primary = Palette::White, .background = Palette::Black,
		.pitch = 32, .thickness = 10, .origin = { 128, 128 } };
	for (int32 variation = 0; variation < 8; ++variation)
	{
		INFO(variation);
		auto p = base;
		if (variation == 1) { p.layout = Layout::Uniform; }
		if (variation == 2) { p.layout = Layout::Alternating; }
		if (variation == 3) { p.angle = -31_deg; p.seed = 0x10000u; }
		if (variation == 4) { p.seed = 0x7FC00001u; }
		if (variation == 5) { p.seed = 0xFFFFFFFFu; }
		if (variation == 6) { p.thickness = 0; }
		if (variation == 7) { p.thickness = p.pitch; }
		const auto frame = CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(p); });
		if (variation == 0)
		{
			// Opposite cells (0,0) and (-1,-1) must no longer always mirror each other.
			CHECK(frame.image[139][139] == Palette::White);
			CHECK(frame.image[116][116] == Palette::Black);
		}
		int32 white = 0, black = 0, mismatches = 0;
		for (int32 y = 12; y < 248; y += 2)
		{
			for (int32 x = 12; x < 248; x += 2)
			{
				const Vec2 q = (Vec2{ x + 0.5, y + 0.5 } - p.origin).rotated(-p.angle);
				const int32 column = static_cast<int32>(std::floor(q.x / p.pitch));
				const int32 row = static_cast<int32>(std::floor(q.y / p.pitch));
				const bool flip = (p.layout == Layout::Random ? ((TruchetReferenceHash(column, row, p.seed) & 1u) != 0)
					: (p.layout == Layout::Alternating && (column + row) % 2 != 0));
				const Vec2 corner = Vec2{ column, row } * p.pitch;
				const Vec2 centerA = corner + Vec2{ (flip ? p.pitch : 0), 0 };
				const Vec2 centerB = corner + Vec2{ (flip ? 0 : p.pitch), p.pitch };
				const double distance = Min(Abs(q.distanceFrom(centerA) - p.pitch / 2),
					Abs(q.distanceFrom(centerB) - p.pitch / 2));
				const Color actual = frame.image[y][x];
				if ((p.thickness == 0) || (distance > p.thickness / 2 + 3))
				{
					++black;
					mismatches += (actual != Palette::Black);
				}
				else if ((p.thickness == p.pitch) || (distance < p.thickness / 2 - 3))
				{
					++white;
					mismatches += (actual != Palette::White);
				}
			}
		}
		CHECK(mismatches == 0);
		CHECK((variation == 6 ? white == 0 : white > 100));
		CHECK((variation == 7 ? black == 0 : black > 100));
	}

	for (const Layout layout : { Layout::Random, Layout::Uniform, Layout::Alternating })
	{
		auto p = base;
		p.layout = layout;
		p.origin = { 128.5, 128.5 };
		p.seed = 0xFFFFFFFFu;
		const auto frame = CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(p); });
		// Both orientations meet at every edge midpoint, including negative cells.
		for (int32 y = 32; y <= 192; y += 32)
		{
			for (int32 x = 32; x <= 192; x += 32)
			{
				CHECK(frame.image[y + 16][x] == Palette::White);
				CHECK(frame.image[y][x + 16] == Palette::White);
				CHECK(frame.image[y][x] == Palette::Black);
			}
		}
		if (layout != Layout::Random)
		{
			p.seed = 0;
			CHECK(CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(p); }).image == frame.image);
		}
	}
	for (const bool full : { false, true })
	{
		auto p = base;
		p.thickness = (full ? p.pitch : 0);
		p.primary = ColorF{ 0.8, 0.3, 0.1, 0.5 };
		p.background = ColorF{ 0.2, 0.4, 0.6, 0.5 };
		const auto actual = CapturePatternDraw([&]
		{
			RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
			RectF{ 10, 10, 240, 240 }.draw(p);
		});
		const auto expected = CapturePatternDraw([&]
		{
			RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
			RectF{ 10, 10, 240, 240 }.draw(full ? p.primary : p.background);
		});
		CHECK(actual.image == expected.image);
	}
}

TEST_CASE("Pattern.truchet_arc_edges")
{
	using Layout = Pattern::Truchet::Layout;
	for (const Layout layout : { Layout::Random, Layout::Uniform, Layout::Alternating })
	{
		for (const double pitch : { 64.0, 8.0, 4.0 })
		{
			for (const double angle : { 0.0, 31_deg })
			{
				// The second width also exercises the meeting of the two bands near
				// the cell center, where the distances to the circle centers are equal.
				for (const double ratio : { 0.25, (std::sqrt(2.0) - 1.0) })
				{
					INFO(static_cast<int32>(layout));
					INFO(pitch);
					INFO(angle);
					INFO(ratio);
					const Pattern::Truchet p{ .primary = Palette::White, .background = Palette::Black,
						.pitch = pitch, .thickness = pitch * ratio, .angle = angle,
						.origin = { 128.5, 128.5 }, .layout = layout, .seed = 0xFFFFFFFFu };
					const auto frame = CapturePatternDraw([&] { RectF{ 16, 16, 240, 240 }.draw(p); });
					// Integrate the band at the nearest arc in drawing pixels.
					const double footprint = (std::sqrt(2.0) * (Abs(std::cos(angle)) + Abs(std::sin(angle))));
					int32 edgePixels = 0, maxError = 0;
					for (int32 y = 18; y < 254; ++y)
					{
						for (int32 x = 18; x < 254; ++x)
						{
							const Vec2 point = (Vec2{ x + 0.5, y + 0.5 } - p.origin).rotated(-angle);
							const int32 column = static_cast<int32>(std::floor(point.x / pitch));
							const int32 row = static_cast<int32>(std::floor(point.y / pitch));
							const bool flip = (layout == Layout::Random ? ((TruchetReferenceHash(column, row, p.seed) & 1u) != 0)
								: (layout == Layout::Alternating && (column + row) % 2 != 0));
							const Vec2 corner = Vec2{ column, row } * pitch;
							const Vec2 centerA = corner + Vec2{ (flip ? pitch : 0), 0 };
							const Vec2 centerB = corner + Vec2{ (flip ? 0 : pitch), pitch };
							const double distance = Min(Abs(point.distanceFrom(centerA) - pitch / 2),
								Abs(point.distanceFrom(centerB) - pitch / 2));
							const double coverage = BandCoverage(distance, pitch, p.thickness, footprint);
							const int32 expected = static_cast<int32>(std::lround(255 * coverage));
							edgePixels += ((0 < expected) && (expected < 255));
							const Color actual = frame.image[y][x];
							maxError = Max(maxError, Abs(int32(actual.r) - expected));
							maxError = Max(maxError, Abs(int32(actual.g) - expected));
							maxError = Max(maxError, Abs(int32(actual.b) - expected));
						}
					}
					CHECK(edgePixels > 100);
					// One conversion unit covers float shader vs. double reference
					// rounding; apply the same bound to the entire sampled region.
					CHECK(maxError <= 1);
				}
			}
		}
	}
}

TEST_CASE("Pattern.truchet_transforms_and_state")
{
	const Pattern::Truchet p{
		.primary = Palette::White, .background = Palette::Black,
		.pitch = 24, .thickness = 8, .origin = { -7, -11 }, .seed = 1,
	};
	const Image reference = CapturePattern(p, Mat3x2::Translate(20, 20));
	for (const Mat3x2 transform : {
		Mat3x2::Translate(233, 97), Mat3x2{ 0, 1, -1, 0, 250, 120 },
		Mat3x2::Scale(3).translated(240, 110), Mat3x2::Scale(3, 1).translated(240, 110),
		Mat3x2::Scale(-1, 1).translated(240, 110),
		Mat3x2::ShearX(0.5f).translated(240, 110) })
	{
		INFO(transform);
		CheckCorrespondingInterior(reference, CapturePattern(p, transform), transform);
	}
	const Mat3x2 local = Mat3x2::Scale(3, 1);
	const Mat3x2 camera{ 0, 1, -1, 0, 250, 100 };
	CheckCorrespondingInterior(reference, CapturePattern(p, local, camera), local * camera);
	const auto split = CapturePatternDraw([&]
	{
		const ScopedViewport2D viewport{ 20, 20, 100, 100 };
		RectF{ 0, 0, 29, 64 }.draw(p);
		Triangle{ 29, 0, 72, 0, 29, 64 }.draw(p);
		Triangle{ 72, 0, 72, 64, 29, 64 }.draw(p);
	});
	CHECK(split.image == reference);
	CHECK(split.metrics.drawCalls == 1);

	auto other = p;
	other.seed = 0x10001u;
	CheckBandState(p, other);
}

TEST_CASE("Pattern.weave_rendering")
{
	const Pattern::Weave base{ .primary = Palette::White, .background = Palette::Black,
		.pitch = 40, .thickness = 16, .gap = 8, .origin = { 128, 128 } };
	for (int32 variation = 0; variation < 6; ++variation)
	{
		INFO(variation);
		auto p = base;
		if (variation == 1) { p.angle = -31_deg; }
		if (variation == 2) { p.gap = 0; }
		if (variation == 3) { p.gap = (p.pitch - p.thickness) / 2; }
		if (variation == 4) { p.thickness = 0; }
		if (variation == 5) { p.thickness = p.pitch; p.gap = 0; }
		const auto frame = CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(p); });
		int32 white = 0, black = 0, mismatches = 0;
		for (int32 y = 12; y < 248; y += 2)
		{
			for (int32 x = 12; x < 248; x += 2)
			{
				const Vec2 q = (Vec2{ x + 0.5, y + 0.5 } - p.origin).rotated(-p.angle);
				const int32 column = static_cast<int32>(std::floor(q.x / p.pitch + 0.5));
				const int32 row = static_cast<int32>(std::floor(q.y / p.pitch + 0.5));
				const double dx = Abs(q.x - column * p.pitch), dy = Abs(q.y - row * p.pitch);
				const double halfWidth = (p.thickness / 2), outer = (halfWidth + p.gap);
				const bool empty = (p.thickness == 0), full = (p.thickness == p.pitch);
				// Exclude all geometric edges and parity boundaries from the solid-interior oracle.
				if (not empty && not full && (Abs(dx - halfWidth) < 3 || Abs(dy - halfWidth) < 3
					|| Abs(dx - outer) < 3 || Abs(dy - outer) < 3
					|| (p.pitch / 2 - dx) < 3 || (p.pitch / 2 - dy) < 3)) { continue; }
				const bool verticalOver = (((column + row) % 2) == 0);
				const bool foreground = (not empty && (full || (verticalOver
					? ((dx < halfWidth) || (dy < halfWidth && dx > outer))
					: ((dy < halfWidth) || (dx < halfWidth && dy > outer)))));
				foreground ? ++white : ++black;
				mismatches += (frame.image[y][x] != (foreground ? Palette::White : Palette::Black));
			}
		}
		CHECK(mismatches == 0);
		CHECK((variation == 4 ? white == 0 : white > 50));
		CHECK((variation == 5 ? black == 0 : black > 50));
	}

	// Maximum gap ends at the half-cell boundary; the changing parity must be filtered.
	auto maximum = base;
	maximum.gap = (maximum.pitch - maximum.thickness) / 2;
	maximum.origin = { 128.5, 128.5 };
	const auto edge = CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(maximum); });
	CHECK(edge.image[128][148].r > 0);
	CHECK(edge.image[128][148].r < 255);
	CHECK(edge.image[128][144] == Palette::Black);
	CHECK(edge.image[128][152] == Palette::White);

	for (const bool full : { false, true })
	{
		auto p = base;
		p.thickness = (full ? p.pitch : 0);
		p.gap = 0;
		p.primary = ColorF{ 0.8, 0.3, 0.1, 0.5 };
		p.background = ColorF{ 0.2, 0.4, 0.6, 0.5 };
		const auto actual = CapturePatternDraw([&]
		{
			RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
			RectF{ 10, 10, 240, 240 }.draw(p);
		});
		const auto expected = CapturePatternDraw([&]
		{
			RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
			RectF{ 10, 10, 240, 240 }.draw(full ? p.primary : p.background);
		});
		CHECK(actual.image == expected.image);
	}
}

TEST_CASE("Pattern.weave_transforms_and_state")
{
	const Pattern::Weave p{
		.primary = Palette::White, .background = Palette::Black,
		.pitch = 24, .thickness = 10, .gap = 3, .origin = { -7, -11 },
	};
	const Image reference = CapturePattern(p, Mat3x2::Translate(20, 20));
	for (const Mat3x2 transform : {
		Mat3x2::Translate(233, 97), Mat3x2{ 0, 1, -1, 0, 250, 120 },
		Mat3x2::Scale(3).translated(240, 110), Mat3x2::Scale(3, 1).translated(240, 110),
		Mat3x2::Scale(-1, 1).translated(240, 110),
		Mat3x2::ShearX(0.5f).translated(240, 110) })
	{
		INFO(transform);
		CheckCorrespondingInterior(reference, CapturePattern(p, transform), transform);
	}
	const Mat3x2 local = Mat3x2::Scale(3, 1);
	const Mat3x2 camera{ 0, 1, -1, 0, 250, 100 };
	CheckCorrespondingInterior(reference, CapturePattern(p, local, camera), local * camera);
	const auto split = CapturePatternDraw([&]
	{
		const ScopedViewport2D viewport{ 20, 20, 100, 100 };
		RectF{ 0, 0, 29, 64 }.draw(p);
		Triangle{ 29, 0, 72, 0, 29, 64 }.draw(p);
		Triangle{ 72, 0, 72, 64, 29, 64 }.draw(p);
	});
	CHECK(split.image == reference);
	CHECK(split.metrics.drawCalls == 1);
	PatternParameters extra = p;
	extra.extraParams = { 17, -6, 23, 42 };
	CHECK(CapturePattern(extra, Mat3x2::Translate(20, 20)) == reference);

	auto other = p;
	other.gap = 6;
	const auto draw = [&]
	{
		RectF{ 10, 10, 40, 64 }.draw(p);
		RectF{ 50, 10, 40, 64 }.draw(p);
		RectF{ 90, 10, 40, 64 }.draw(other);
		RectF{ 130, 10, 40, 64 }.draw(Pattern::Wave{});
		RectF{ 170, 10, 40, 64 }.draw(p);
	};
	const auto expected = CapturePatternDraw(draw);
	CHECK(expected.metrics.drawCalls == 4);
	for (int32 frame = 0; frame < 2; ++frame)
	{
		const auto actual = CapturePatternDraw(draw);
		CHECK(actual.image == expected.image);
		CHECK(actual.metrics.drawCalls == expected.metrics.drawCalls);
	}
	const auto uninterrupted = CapturePatternDraw([&] { RectF{ 10, 10, 200, 64 }.draw(p); });
	int32 differences = 0, mismatches = 0;
	for (int32 y = 10; y < 74; ++y)
	{
		for (int32 x = 10; x < 210; ++x)
		{
			if ((x < 90) || (170 <= x))
			{
				mismatches += (expected.image[y][x] != uninterrupted.image[y][x]);
			}
			else if (x < 130)
			{
				differences += (expected.image[y][x] != uninterrupted.image[y][x]);
			}
		}
	}
	CHECK(mismatches == 0);
	CHECK(differences > 100);
}

TEST_CASE("Pattern.ripple_rendering")
{
	const Pattern::Ripple base{
		.primary = Palette::White, .background = Palette::Black,
		.pitch = 24, .thickness = 8, .center = { 128, 128 },
	};
	for (int32 variation = 0; variation < 6; ++variation)
	{
		INFO(variation);
		auto p = base;
		if (variation == 1) { p.center = { -30, 70 }; }
		if (variation == 2) { p.radiusOffset = 7; }
		if (variation == 3) { p.radiusOffset = -7; }
		if (variation == 4) { p.thickness = 0; }
		if (variation == 5) { p.thickness = p.pitch; }
		const auto frame = CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(p); });
		int32 white = 0, black = 0, mismatches = 0;
		for (int32 y = 12; y < 248; y += 2)
		{
			for (int32 x = 12; x < 248; x += 2)
			{
				const double radius = Vec2{ x + 0.5, y + 0.5 }.distanceFrom(p.center);
				const double nearestRadius = (p.radiusOffset + std::round((radius - p.radiusOffset) / p.pitch) * p.pitch);
				const double distance = Abs(radius - nearestRadius);
				const Color actual = frame.image[y][x];
				if ((p.thickness == 0) || (distance > p.thickness * 0.5 + 3))
				{
					++black;
					mismatches += (actual != Palette::Black);
				}
				else if ((p.thickness == p.pitch) || (distance < p.thickness * 0.5 - 3))
				{
					++white;
					mismatches += (actual != Palette::White);
				}
			}
		}
		CHECK(mismatches == 0);
		CHECK((variation == 4 ? white == 0 : white > 100));
		CHECK((variation == 5 ? black == 0 : black > 100));
	}

	// The center lies at the intersection of a 2x2 fragment quad with equal radii.
	// A radius derivative would vanish here; an edge must still be filtered.
	auto centered = base;
	centered.pitch = 8;
	centered.thickness = 2;
	centered.radiusOffset = (std::sqrt(0.5) + 1.0);
	const auto centerFrame = CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(centered); });
	const Color centerPixel = centerFrame.image[127][127];
	CHECK(centerPixel.r > 0);
	CHECK(centerPixel.r < 255);
	CHECK(centerPixel.a == 255);
	CHECK(centerPixel == centerFrame.image[127][128]);
	CHECK(centerPixel == centerFrame.image[128][127]);
	CHECK(centerPixel == centerFrame.image[128][128]);

	for (const bool full : { false, true })
	{
		auto p = centered;
		p.thickness = (full ? p.pitch : 0);
		p.primary = ColorF{ 0.8, 0.3, 0.1, 0.5 };
		p.background = ColorF{ 0.2, 0.4, 0.6, 0.5 };
		const auto actual = CapturePatternDraw([&]
		{
			RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
			RectF{ 10, 10, 240, 240 }.draw(p);
		});
		const auto expected = CapturePatternDraw([&]
		{
			RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
			RectF{ 10, 10, 240, 240 }.draw(full ? p.primary : p.background);
		});
		CHECK(actual.image == expected.image);
	}

	// Offset periodicity includes negative phases. Ignore only 1-level AA rounding.
	const Image reference = CapturePattern(base, Mat3x2::Translate(20, 20));
	for (const double periods : { -2.0, 1.0, 3.0 })
	{
		auto p = base;
		p.radiusOffset = (periods * p.pitch);
		const Image actual = CapturePattern(p, Mat3x2::Translate(20, 20));
		int32 mismatches = 0;
		for (size_t i = 0; i < actual.pixelCount(); ++i)
		{
			mismatches += (Abs(int32(actual.data()[i].r) - int32(reference.data()[i].r)) > 1
				|| actual.data()[i].a != reference.data()[i].a);
		}
		CHECK(mismatches == 0);
	}
}

TEST_CASE("Pattern.ripple_transforms_and_state")
{
	const Pattern::Ripple p{
		.primary = Palette::White, .background = Palette::Black,
		.pitch = 24, .thickness = 10, .center = { 36, 32 }, .radiusOffset = 3,
	};
	const Image reference = CapturePattern(p, Mat3x2::Translate(20, 20));
	for (const Mat3x2 transform : {
		Mat3x2::Translate(233, 97), Mat3x2{ 0, 1, -1, 0, 250, 120 },
		Mat3x2::Scale(3).translated(240, 110), Mat3x2::Scale(3, 1).translated(240, 110),
		Mat3x2::Scale(-1, 1).translated(240, 110),
		Mat3x2::ShearX(0.5f).translated(240, 110) })
	{
		INFO(transform);
		CheckCorrespondingInterior(reference, CapturePattern(p, transform), transform);
	}
	const Mat3x2 local = Mat3x2::Scale(3, 1);
	const Mat3x2 camera{ 0, 1, -1, 0, 250, 100 };
	CheckCorrespondingInterior(reference, CapturePattern(p, local, camera), local * camera);
	const auto split = CapturePatternDraw([&]
	{
		const ScopedViewport2D viewport{ 20, 20, 100, 100 };
		RectF{ 0, 0, 29, 64 }.draw(p);
		Triangle{ 29, 0, 72, 0, 29, 64 }.draw(p);
		Triangle{ 72, 0, 72, 64, 29, 64 }.draw(p);
	});
	CHECK(split.image == reference);
	CHECK(split.metrics.drawCalls == 1);
	PatternParameters extra = p;
	extra.extraParams = { 17, -6, 23, 42 };
	CHECK(CapturePattern(extra, Mat3x2::Translate(20, 20)) == reference);

	auto other = p;
	other.radiusOffset += 9;
	CheckBandState(p, other);
}

TEST_CASE("Pattern.wave_rendering")
{
	const Pattern::Wave base{
		.primary = Palette::White, .background = Palette::Black,
		.pitch = 32, .thickness = 10, .amplitude = 6,
		.wavelength = 80, .angle = 0, .origin = { 128.5, 128.5 },
	};
	for (int32 variation = 0; variation < 5; ++variation)
	{
		INFO(variation);
		auto p = base;
		if (variation == 1) { p.angle = -31_deg; }
		if (variation == 2) { p.amplitude = 0; }
		if (variation == 3) { p.thickness = 0; }
		if (variation == 4) { p.thickness = p.pitch; }
		const auto frame = CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(p); });
		int32 white = 0, black = 0, mismatches = 0;
		for (int32 y = 12; y < 248; y += 2)
		{
			for (int32 x = 12; x < 248; x += 2)
			{
				const Vec2 q = (Vec2{ x + 0.5, y + 0.5 } - p.origin).rotated(-p.angle);
				const double phase = (Math::TwoPi * q.x / p.wavelength);
				const double height = (q.y - p.amplitude * std::sin(phase));
				const double slope = (Math::TwoPi * p.amplitude / p.wavelength * std::cos(phase));
				const double halfWidth = (p.thickness * 0.5 * std::sqrt(1 + slope * slope));
				const double distance = Abs(height - std::round(height / p.pitch) * p.pitch);
				const Color actual = frame.image[y][x];
				// Check solid interiors; the edge filter is intentionally not a CPU pixel oracle.
				if ((p.thickness == 0) || (distance > halfWidth + 3))
				{
					++black;
					mismatches += (actual != Palette::Black);
				}
				else if ((p.thickness == p.pitch) || (distance < halfWidth - 3))
				{
					++white;
					mismatches += (actual != Palette::White);
				}
			}
		}
		CHECK(mismatches == 0);
		CHECK((variation == 3 ? white == 0 : white > 100));
		CHECK((variation == 4 ? black == 0 : black > 100));
	}

	// Equal affine phase and width must reduce exactly to the existing Stripe filter.
	auto straight = base;
	straight.amplitude = 0;
	straight.angle = 90_deg;
	const PatternParameters wave = straight;
	auto stripe = wave;
	stripe.type = PatternType::Stripe;
	stripe.uvTransform = { wave.uvTransform._12, 0, wave.uvTransform._22, 0,
		wave.uvTransform._32 + 0.5f, 0 };
	CHECK(CapturePattern(wave, Mat3x2::Translate(20, 20))
		== CapturePattern(stripe, Mat3x2::Translate(20, 20)));

	// Zero-width and full-width endpoints retain normal premultiplied color compositing.
	for (const bool full : { false, true })
	{
		auto p = base;
		p.thickness = (full ? p.pitch : 0);
		p.primary = ColorF{ 0.8, 0.3, 0.1, 0.5 };
		p.background = ColorF{ 0.2, 0.4, 0.6, 0.5 };
		const auto actual = CapturePatternDraw([&]
		{
			RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
			RectF{ 10, 10, 240, 240 }.draw(p);
		});
		const auto expected = CapturePatternDraw([&]
		{
			RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
			RectF{ 10, 10, 240, 240 }.draw(full ? p.primary : p.background);
		});
		CHECK(actual.image == expected.image);
	}
}

TEST_CASE("Pattern.wave_transforms_and_state")
{
	const Pattern::Wave p{
		.primary = Palette::White, .background = Palette::Black,
		.pitch = 24, .thickness = 10, .amplitude = 5, .wavelength = 64,
		.angle = 0, .origin = { -7, -11 },
	};
	const Image reference = CapturePattern(p, Mat3x2::Translate(20, 20));
	for (const Mat3x2 transform : {
		Mat3x2::Translate(233, 97), Mat3x2{ 0, 1, -1, 0, 250, 120 },
		Mat3x2::Scale(3).translated(240, 110), Mat3x2::Scale(3, 1).translated(240, 110),
		Mat3x2::Scale(-1, 1).translated(240, 110),
		Mat3x2::ShearX(0.5f).translated(240, 110) })
	{
		INFO(transform);
		CheckCorrespondingInterior(reference, CapturePattern(p, transform), transform);
	}
	const Mat3x2 local = Mat3x2::Scale(3, 1);
	const Mat3x2 camera{ 0, 1, -1, 0, 250, 100 };
	CheckCorrespondingInterior(reference, CapturePattern(p, local, camera), local * camera);
	const auto split = CapturePatternDraw([&]
	{
		const ScopedViewport2D viewport{ 20, 20, 100, 100 };
		RectF{ 0, 0, 29, 64 }.draw(p);
		Triangle{ 29, 0, 72, 0, 29, 64 }.draw(p);
		Triangle{ 72, 0, 72, 64, 29, 64 }.draw(p);
	});
	CHECK(split.image == reference);
	CHECK(split.metrics.drawCalls == 1);

	// Change only the extra vector, then restore it across another pattern shader.
	const PatternParameters paint = p;
	auto other = paint;
	other.extraParams.x = 3.0f;
	const auto draw = [&]
	{
		RectF{ 10, 10, 40, 64 }.draw(paint);
		RectF{ 50, 10, 40, 64 }.draw(paint);
		RectF{ 90, 10, 40, 64 }.draw(other);
		RectF{ 130, 10, 40, 64 }.draw(Pattern::Halftone{});
		RectF{ 170, 10, 40, 64 }.draw(paint);
	};
	const auto expected = CapturePatternDraw(draw);
	CHECK(expected.metrics.drawCalls == 4);
	for (int32 frame = 0; frame < 2; ++frame)
	{
		const auto actual = CapturePatternDraw(draw);
		CHECK(actual.image == expected.image);
		CHECK(actual.metrics.drawCalls == expected.metrics.drawCalls);
	}
	const auto uninterrupted = CapturePatternDraw([&] { RectF{ 10, 10, 200, 64 }.draw(paint); });
	int32 differences = 0, mismatches = 0;
	for (int32 y = 10; y < 74; ++y)
	{
		for (int32 x = 10; x < 210; ++x)
		{
			if ((x < 90) || (170 <= x))
			{
				mismatches += (expected.image[y][x] != uninterrupted.image[y][x]);
			}
			else if (x < 130)
			{
				differences += (expected.image[y][x] != uninterrupted.image[y][x]);
			}
		}
	}
	CHECK(mismatches == 0);
	CHECK(differences > 100);
}

TEST_CASE("Pattern.halftone_rendering")
{
	const Pattern::Halftone base{
		.primary = Palette::White, .background = Palette::Black,
		.pitch = 32, .minRadius = 0, .maxRadius = 13,
		.angle = 45_deg, .origin = { 128.5, 128.5 },
		.start = { 0, 55 }, .end = { 0, 205 },
	};
	for (int32 variation = 0; variation < 6; ++variation)
	{
		INFO(variation);
		auto p = base;
		if (variation == 1) { p.angle = 0; }
		if (variation == 2) { p.start = { 60, 0 }; p.end = { 190, 0 }; }
		if (variation == 3) { p.start = { 185, 180 }; p.end = { 65, 55 }; p.minRadius = 3; }
		if (variation == 4) { p.minRadius = p.maxRadius = p.pitch / 2; }
		if (variation == 5) { p.minRadius = p.maxRadius = 0; }
		const auto frame = CapturePatternDraw([&] { RectF{ 10, 10, 240, 240 }.draw(p); });
		int32 white = 0, black = 0, mismatches = 0;
		for (int32 y = 12; y < 248; y += 2)
		{
			for (int32 x = 12; x < 248; x += 2)
			{
				const Vec2 point{ x + 0.5, y + 0.5 };
				const Vec2 lattice = ((point - p.origin).rotated(-p.angle) / p.pitch);
				const Vec2 cell{ std::floor(lattice.x + 0.5), std::floor(lattice.y + 0.5) };
				const Vec2 center = (p.origin + (cell * p.pitch).rotated(p.angle));
				const Vec2 direction = (p.end - p.start);
				const double t = Clamp((center - p.start).dot(direction) / direction.lengthSq(), 0.0, 1.0);
				const double radius = (p.minRadius + (p.maxRadius - p.minRadius) * t * t * (3 - 2 * t));
				const double distance = point.distanceFrom(center);
				const Color actual = frame.image[y][x];
				// Compare interiors against circles in drawing space, independently of GPU packing/AA.
				if ((radius == 0) || (distance > radius + 2))
				{
					++black;
					mismatches += (actual != Palette::Black);
				}
				else if (distance < radius - 2)
				{
					++white;
					mismatches += (actual != Palette::White);
				}
			}
		}
		CHECK(mismatches == 0);
		CHECK(black > 100);
		CHECK((variation == 5 ? white == 0 : white > 100));
	}

	// A zero radius must reveal exactly the same composited background as a solid fill.
	auto zero = base;
	zero.minRadius = zero.maxRadius = 0;
	zero.background = ColorF{ 0.2, 0.4, 0.6, 0.5 };
	const auto patternBackground = CapturePatternDraw([&]
	{
		RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
		RectF{ 10, 10, 240, 240 }.draw(zero);
	});
	const auto solidBackground = CapturePatternDraw([&]
	{
		RectF{ 10, 10, 240, 240 }.draw(Palette::Green);
		RectF{ 10, 10, 240, 240 }.draw(zero.background);
	});
	CHECK(patternBackground.image == solidBackground.image);
}

TEST_CASE("Pattern.halftone_transforms_and_state")
{
	const Pattern::Halftone p{
		.primary = Palette::White, .background = Palette::Black,
		.pitch = 20, .minRadius = 2, .maxRadius = 8,
		.angle = 45_deg, .origin = { -7, -11 }, .start = { 0, 0 }, .end = { 0, 60 },
	};
	const Image reference = CapturePattern(p, Mat3x2::Translate(20, 20));
	for (const Mat3x2 transform : {
		Mat3x2::Translate(233, 97), Mat3x2{ 0, 1, -1, 0, 250, 120 },
		Mat3x2::Scale(3).translated(240, 110), Mat3x2::Scale(3, 1).translated(240, 110),
		Mat3x2::Scale(-1, 1).translated(240, 110),
		Mat3x2::ShearX(0.5f).translated(240, 110),
		Mat3x2::Rotate(31_deg).scaled(2).translated(240, 110) })
	{
		INFO(transform);
		CheckCorrespondingInterior(reference, CapturePattern(p, transform), transform);
	}
	const Mat3x2 local = Mat3x2::Scale(3, 1);
	const Mat3x2 camera{ 0, 1, -1, 0, 250, 100 };
	CheckCorrespondingInterior(reference, CapturePattern(p, local, camera), local * camera);
	const auto split = CapturePatternDraw([&]
	{
		const ScopedViewport2D viewport{ 20, 20, 100, 100 };
		RectF{ 0, 0, 29, 64 }.draw(p);
		Triangle{ 29, 0, 72, 0, 29, 64 }.draw(p);
		Triangle{ 72, 0, 72, 64, 29, 64 }.draw(p);
	});
# if SIV3D_PLATFORM(WINDOWS)
	// D3D11 interpolation can differ by a few float ULPs between the translated
	// rectangle and viewport/split geometry. Permit one UNORM level only on AA
	// edges; solid interiors and alpha must still match exactly.
	REQUIRE(split.image.size() == reference.size());
	int32 splitMismatches = 0;
	for (size_t i = 0; i < reference.pixelCount(); ++i)
	{
		const Color expected = reference.data()[i];
		const Color actual = split.image.data()[i];
		const int32 tolerance = ((expected == Palette::Black || expected == Palette::White) ? 0 : 1);
		splitMismatches += ((Abs(int32(actual.r) - expected.r) > tolerance)
			|| (Abs(int32(actual.g) - expected.g) > tolerance)
			|| (Abs(int32(actual.b) - expected.b) > tolerance)
			|| (actual.a != expected.a));
	}
	CHECK(splitMismatches == 0);
# else
	CHECK(split.image == reference);
# endif
	CHECK(split.metrics.drawCalls == 1);

	auto other = p;
	other.start = { 0, 60 };
	other.end = { 0, 0 };
	const auto draw = [&]
	{
		RectF{ 10, 10, 40, 64 }.draw(p);
		RectF{ 50, 10, 40, 64 }.draw(p);
		RectF{ 90, 10, 40, 64 }.draw(other);
		RectF{ 130, 10, 40, 64 }.draw(p);
		RectF{ 170, 10, 40, 64 }.draw(Palette::Red);
		RectF{ 210, 10, 40, 64 }.draw(MakeTestPattern(PatternType::PolkaDot));
		RectF{ 250, 10, 40, 64 }.draw(p);
	};
	const auto expected = CapturePatternDraw(draw);
	CHECK(expected.metrics.drawCalls == 6);
	CHECK(expected.metrics.triangleCount == 14);
	for (int32 frame = 0; frame < 2; ++frame)
	{
		const auto actual = CapturePatternDraw(draw);
		CHECK(actual.image == expected.image);
		CHECK(actual.metrics.drawCalls == expected.metrics.drawCalls);
	}
	const auto uninterrupted = CapturePatternDraw([&] { RectF{ 10, 10, 280, 64 }.draw(p); });
	int32 differences = 0;
	for (int32 y = 10; y < 74; ++y)
	{
		for (int32 x = 10; x < 290; ++x)
		{
			if ((x < 90) || (130 <= x && x < 170) || (250 <= x))
			{
				CHECK(expected.image[y][x] == uninterrupted.image[y][x]);
			}
			else if (x < 130)
			{
				differences += (expected.image[y][x] != uninterrupted.image[y][x]);
			}
		}
	}
	CHECK(differences > 100);
}

TEST_CASE("Pattern.drawing_coordinates")
{
	const Mat3x2 transforms[]{
		Mat3x2::Translate(233, 97),
		Mat3x2{ 0, 1, -1, 0, 250, 120 }, // Exact quarter turn.
		Mat3x2::Scale(3).translated(240, 110),
		Mat3x2::Scale(3, 1).translated(240, 110),
		Mat3x2::Scale(-1, 1).translated(240, 110),
		Mat3x2::ShearX(0.5f).translated(240, 110),
		Mat3x2::Rotate(31_deg).scaled(2).translated(240, 110),
	};
	for (const PatternType type : { PatternType::PolkaDot, PatternType::Stripe,
		PatternType::Grid, PatternType::Checker, PatternType::Triangle, PatternType::HexGrid,
		PatternType::DashedGrid, PatternType::Burst, PatternType::Zigzag, PatternType::Brick,
		PatternType::PixelTile, PatternType::Motif, PatternType::Scales, PatternType::Spiral, PatternType::PolarGrid })
	{
		INFO(static_cast<int32>(type));
		const auto pattern = MakeTestPattern(type);
		const Image reference = CapturePattern(pattern, Mat3x2::Translate(20, 20));
		for (const Mat3x2& transform : transforms)
		{
			INFO(transform);
			CheckCorrespondingInterior(reference, CapturePattern(pattern, transform), transform);
		}
		// The combined local/camera mapping must carry the same pattern coordinates.
		const Mat3x2 local = Mat3x2::Scale(3, 1);
		const Mat3x2 camera{ 0, 1, -1, 0, 250, 100 };
		CheckCorrespondingInterior(reference, CapturePattern(pattern, local, camera), local * camera);
	}
}

TEST_CASE("Pattern.viewport_and_continuity")
{
	for (const PatternType type : { PatternType::PolkaDot, PatternType::Stripe,
		PatternType::Grid, PatternType::Checker, PatternType::Triangle, PatternType::HexGrid })
	{
		INFO(static_cast<int32>(type));
		const auto pattern = MakeTestPattern(type);
		const auto draw = [&](const bool viewport, const bool split, const int32 seam, const int32 width)
		{
			RectF{ 20, 180, 20, 20 }.draw(Palette::Red);
			{
				const ScopedViewport2D vp{ viewport ? Optional<Rect>{ Rect{ 137, 81, 190, 110 } } : none };
				const Transformer2D transform{ Mat3x2::Scale(2, 1).translated(
					viewport ? 7 : 144, viewport ? 9 : 90) };
				if (split)
				{
					// The seam is deliberately unrelated to the pattern period.
					RectF{ 0, 0, seam, 64 }.draw(pattern);
					Triangle{ seam, 0, width, 0, seam, 64 }.draw(pattern);
					Triangle{ width, 0, width, 64, seam, 64 }.draw(pattern);
				}
				else
				{
					RectF{ 0, 0, width, 64 }.draw(pattern);
				}
			}
			RectF{ 60, 180, 20, 20 }.draw(Palette::Blue);
		};
		const auto reference = CapturePatternDraw([&] { draw(false, false, 32, 64); });
		CHECK(reference.image[190][30] == Palette::Red);
		CHECK(reference.image[190][70] == Palette::Blue);
		for (const bool split : { false, true })
		{
			INFO(split);
			const auto actual = CapturePatternDraw([&] { draw(true, split, 32, 64); });
			CHECK(actual.image == reference.image);
			// Splitting unchanged pattern state must not split the GPU draw.
			CHECK(actual.metrics.drawCalls == reference.metrics.drawCalls);
		}

		// Repeat with unequal triangle widths. Only Grid crossed an AA rounding boundary here.
		const auto uneven = CapturePatternDraw([&] { draw(false, false, 29, 72); });
		for (const bool split : { false, true })
		{
			INFO(split);
			const auto actual = CapturePatternDraw([&] { draw(true, split, 29, 72); });
			if (split && (type == PatternType::Grid))
			{
				REQUIRE(actual.image.size() == uneven.image.size());
				CHECK(std::equal(actual.image.begin(), actual.image.end(), uneven.image.begin(), SameFilteredEdge));
			}
			else
			{
				CHECK(actual.image == uneven.image);
			}
			CHECK(actual.metrics.drawCalls == uneven.metrics.drawCalls);
		}
		// Geometry extends beyond a viewport with a nonzero origin. Clipping must
		// crop the pattern, not restart it at the viewport or leak into its neighbors.
		const auto unclipped = CapturePatternDraw([&]
		{
			const Transformer2D transform{ Mat3x2::Translate(137, 81) };
			RectF{ -20, -20, 200, 160 }.draw(pattern);
		});
		const auto clipped = CapturePatternDraw([&]
		{
			const ScopedViewport2D viewport{ 137, 81, 100, 80 };
			RectF{ -20, -20, 200, 160 }.draw(pattern);
		});
		int32 clippingMismatches = 0;
		String firstDifference;
		for (int32 y = 60; y < 190; ++y)
		{
			for (int32 x = 115; x < 280; ++x)
			{
				const bool inside = (137 <= x && x < 237 && 81 <= y && y < 161);
				const Color expected = inside ? unclipped.image[y][x] : Palette::Black;
				const Color actual = clipped.image[y][x];
				const int32 error = Max(Max(Abs(int32(actual.r) - int32(expected.r)), Abs(int32(actual.g) - int32(expected.g))),
					Max(Abs(int32(actual.b) - int32(expected.b)), Abs(int32(actual.a) - int32(expected.a))));
				// Different viewport projection sizes can round filtered pattern colors
				// by one 8-bit unit. Outside the viewport, require exact background.
				if (error > (inside ? 1 : 0))
				{
					++clippingMismatches;
					if (firstDifference.isEmpty())
					{
						firstDifference = Format(Point{ x, y }, U" expected ", expected, U" actual ", actual);
					}
				}
			}
		}
		INFO(firstDifference);
		CHECK(clippingMismatches == 0);
	}
}

TEST_CASE("Pattern.color_composition")
{
	struct Tile
	{
		PatternType type;
		bool overlap = true;
		int32 overlapTolerance = 1;
	};
	constexpr Tile tiles[]{
		{ PatternType::PolkaDot }, { PatternType::Stripe }, { PatternType::Grid }, { PatternType::Checker },
		{ PatternType::Triangle }, { PatternType::HexGrid }, { PatternType::Halftone }, { PatternType::Wave },
		{ PatternType::Ripple }, { PatternType::Weave }, { PatternType::Truchet }, { PatternType::DashedGrid },
		{ PatternType::Burst }, { PatternType::Zigzag }, { PatternType::Brick }, { PatternType::PixelTile },
		{ PatternType::Motif }, { PatternType::Scales }, { PatternType::Spiral }, { PatternType::PolarGrid },
		// Check every gradient sample once before testing the same colors with two RGBA8 writes.
		{ PatternType::LinearGradient, false }, { PatternType::RadialGradient, false },
		{ PatternType::LinearGradient, true, 2 }, { PatternType::RadialGradient, true, 2 },
	};
	constexpr int32 columns = 6, pitch = 84;
	static_assert(std::size(tiles) <= columns * 4);
	const auto origin = [](const size_t i)
	{
		return Point{ 8 + pitch * static_cast<int32>(i % columns), 32 + 80 * static_cast<int32>(i / columns) };
	};
	struct ColorCase
	{
		Float4 mul;
		Float3 add;
		float primaryAlpha;
		float backgroundAlpha;
	};
	constexpr ColorCase cases[]{
		{ { 0.8f, 0.6f, 1.1f, 0.7f }, { 0.12f, -0.08f, 0.2f }, 0.8f, 0.3f },
		{ { 0.8f, 0.6f, 1.1f, 0.7f }, { 0.12f, -0.08f, 0.2f }, 0.0f, 0.6f },
		{ { 0.8f, 0.6f, 1.1f, 0.7f }, { 0.12f, -0.08f, 0.2f }, 0.6f, 0.0f },
		{ { 0.8f, 0.6f, 1.1f, 0.7f }, { 0.12f, -0.08f, 0.2f }, 0.0f, 0.0f },
		{ { 0.8f, 0.6f, 1.1f, 0.0f }, { 0.12f, -0.08f, 0.2f }, 0.8f, 0.3f },
		{ { 1.5f, 0.75f, 2.0f, 0.65f }, { 1.2f, -0.3f, 0.4f }, 0.75f, 0.25f },
	};
	constexpr Color canvas{ 37, 61, 83 };
	for (const auto& colors : cases)
	{
		INFO("mul = " << colors.mul << ", add = " << colors.add
			<< ", alpha = " << colors.primaryAlpha << ", " << colors.backgroundAlpha);
		// Bake the public straight-color operation into both colors as a reference.
		// The shader remains responsible for coverage, PMA conversion, and blending.
		const auto bake = [&](const Float4 color)
		{
			return (color * colors.mul + Float4{ colors.add, 0.0f });
		};
		const auto draw = [&](const bool scoped)
		{
			Rect{ 8, 30, pitch * columns, 320 }.draw(canvas);
			for (size_t i = 0; i < std::size(tiles); ++i)
			{
				const Transformer2D transform{ Mat3x2::Translate(origin(i)) };
				auto pattern = MakeTestPattern(tiles[i].type);
				pattern.primaryColor = { 0.75f, 0.25f, 0.5f, colors.primaryAlpha };
				pattern.backgroundColor = { 0.125f, 0.625f, 0.875f, colors.backgroundAlpha };
				if (not scoped)
				{
					pattern.primaryColor = bake(pattern.primaryColor);
					pattern.backgroundColor = bake(pattern.backgroundColor);
				}
				const ScopedColorMul2D mul{ scoped ? ColorF{ colors.mul } : ColorF{ 1.0 } };
				const ScopedColorAdd2D add{ scoped ? colors.add : Float3{ 0.0f, 0.0f, 0.0f } };
				if (tiles[i].overlap)
				{
					RectF{ 0, 0, 72, 64 }.draw(pattern);
					RectF{ 12, 12, 72, 64 }.draw(pattern);
				}
				else
				{
					RectF{ 0, 0, pitch, 76 }.draw(pattern);
				}
			}
		};
		const auto reference = CapturePatternDraw([&] { draw(false); });
		const auto actual = CapturePatternDraw([&] { draw(true); });
		for (size_t i = 0; i < std::size(tiles); ++i)
		{
			INFO("pattern = " << static_cast<int32>(tiles[i].type) << ", overlap = " << tiles[i].overlap);
			const Point topLeft = origin(i);
			int32 differences = 0;
			int32 transparentDifferences = 0;
			for (int32 y = 0; y < 76; ++y)
			{
				for (int32 x = 0; x < pitch; ++x)
				{
					const Point p = (topLeft + Point{ x, y });
					const Color a = actual.image[p], b = reference.image[p];
					// A one-unit rounding difference can accumulate when blending twice at the same t.
					const int32 tolerance = ((12 <= x) && (x < 72) && (12 <= y) && (y < 64))
						? tiles[i].overlapTolerance : 1;
					differences += (Abs(int32(a.r) - int32(b.r)) > tolerance
						|| Abs(int32(a.g) - int32(b.g)) > tolerance || Abs(int32(a.b) - int32(b.b)) > tolerance
						|| Abs(int32(a.a) - int32(b.a)) > tolerance);
					if (((colors.primaryAlpha == 0.0f) && (colors.backgroundAlpha == 0.0f)) || (colors.mul.w == 0.0f))
					{
						transparentDifferences += ((a != canvas) || (b != canvas));
					}
				}
			}
			CHECK(differences == 0);
			CHECK(transparentDifferences == 0);
		}
	}
}

TEST_CASE("Pattern.pattern_and_color_state_restore")
{
	const auto pattern = MakeTestPattern(PatternType::PolkaDot);
	const auto draw = [&](const bool scoped)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const Transformer2D transform{ Mat3x2::Translate(30 + i * 100, 40) };
			if ((i == 1) && scoped)
			{
				const ScopedColorMul2D mul{ ColorF{ 0.8, 0.5, 0.25, 0.75 } };
				const ScopedColorAdd2D add{ ColorF{ 0.1, 0.2, 0.3 } };
				RectF{ 0, 0, 72, 64 }.draw(pattern);
			}
			else
			{
				auto p = pattern;
				if (i == 1)
				{
					p.primaryColor = Float4{ 0.9f, 0.7f, 0.55f, 0.75f };
					p.backgroundColor = Float4{ 0.1f, 0.2f, 0.3f, 0.75f };
				}
				RectF{ 0, 0, 72, 64 }.draw(p);
			}
		}
		// Empty geometry must not prevent the following valid draw from restoring state.
		{
			const Transformer2D collapsed{ Mat3x2::Scale(0) };
			RectF{ 0, 0, 72, 64 }.draw(MakeTestPattern(PatternType::Grid));
		}
		RectF{ 340, 40, 40, 40 }.draw(Palette::Green);
	};
	const auto reference = CapturePatternDraw([&] { draw(false); });
	for (int32 frame = 0; frame < 4; ++frame)
	{
		const auto actual = CapturePatternDraw([&] { draw(true); });
		// Equivalent color arithmetic can round differently by one 8-bit unit.
		int32 differences = 0;
		for (int32 y = 40; y < 104; ++y)
		{
			for (int32 x = 30; x < 380; ++x)
			{
				const Color a = actual.image[y][x], b = reference.image[y][x];
				differences += (Abs(int32(a.r) - int32(b.r)) > 1
					|| Abs(int32(a.g) - int32(b.g)) > 1 || Abs(int32(a.b) - int32(b.b)) > 1);
			}
		}
		CHECK(differences == 0);
		CHECK(actual.image[50][350] == Palette::Green);
	}
}

namespace
{
	void DrawWarpedTexture(const Texture& texture, const Quad& target)
	{
		const Quad source = RectF{ 0, 0, texture.size() }.asQuad();
		const Mat3x2 affine = (Graphics2D::GetLocalTransform() * Graphics2D::GetCameraTransform());
		const auto warp = Mat3x3::TryHomography(
			Quad{ affine.transformPoint(source.p0), affine.transformPoint(source.p1), affine.transformPoint(source.p2), affine.transformPoint(source.p3) },
			Quad{ affine.transformPoint(target.p0), affine.transformPoint(target.p1), affine.transformPoint(target.p2), affine.transformPoint(target.p3) });
		REQUIRE(warp);
		const ScopedQuadWarp2D scopedWarp{ *warp };
		texture.draw();
	}
}

TEST_CASE("Pattern.batch_boundaries_and_mixed_shaders")
{
	Image pixels{ 2, 2, Palette::Red };
	pixels[0][1] = Palette::Blue;
	pixels[1][0] = Palette::Green;
	pixels[1][1] = Palette::Yellow;
	const Texture texture{ pixels };
	REQUIRE(texture);
	const auto draw = [&]
	{
		const auto pattern = MakeTestPattern(PatternType::Stripe);
		const Transformer2D transform{ Mat3x2::Translate(33, 27) };
		RectF{ 0, 0, 72, 64 }.draw(pattern);
		texture.resized(40, 40).draw(100, 0);
		Circle{ 190, 32, 28 }.draw(pattern);
		RectF{ 240, 0, 40, 40 }.draw(Palette::Blue);
		const Quad quad{ 300, 0, 360, 10, 350, 64, 310, 56 };
		DrawWarpedTexture(texture, quad);
		Circle{ 40, 120, 28 }.drawArc(LineCap::Round, 0, 270_deg, 8, 8, pattern);
		LineString{ Vec2{ 100, 100 }, Vec2{ 160, 140 }, Vec2{ 220, 100 } }
			.draw(LineCap::Round, 16, pattern);
		RectF{ 270, 100, 72, 64 }.draw(MakeTestPattern(PatternType::Checker));
	};
	const auto reference = CapturePatternDraw(draw);
	CHECK(reference.image[40][280] == Palette::Blue);
	for (const int32 rectangles : { 16380, 16381, 16382, 16383, 16384, 32765 })
	{
		INFO(rectangles);
		const auto actual = CapturePatternDraw([&]
		{
			for (int32 i = 0; i < rectangles; ++i)
			{
				RectF{ -10, -10, 1, 1 }.draw();
			}
			draw();
		});
		CHECK(actual.image == reference.image);
		CHECK(actual.metrics.triangleCount == reference.metrics.triangleCount + rectangles * 2);
	}

	// Equal pattern state batches; alternating with solid/texture/quad warp requires
	// one draw per state, with no extra draw introduced by the dedicated Pattern VS.
	for (const bool mixed : { false, true })
	{
		const auto frame = CapturePatternDraw([&]
		{
			const auto pattern = MakeTestPattern(PatternType::Checker);
			for (int32 i = 0; i < 8; ++i)
			{
				const double y = 20 + i * 36;
				RectF{ 20, y, 32, 32 }.draw(pattern);
				if (mixed)
				{
					RectF{ 60, y, 32, 32 }.draw(Palette::Red);
					texture.resized(32, 32).draw(100, y);
					DrawWarpedTexture(texture, Quad{ 140, y, 172, y, 172, y + 32, 140, y + 32 });
				}
			}
		});
		CHECK(frame.metrics.drawCalls == (mixed ? 32 : 1));
		CHECK(frame.metrics.triangleCount == (mixed ? 64 : 16));
	}
}

TEST_CASE("Pattern.extra_parameters")
{
# if SIV3D_PLATFORM(WINDOWS)
	const std::string source = R"(
cbuffer Effects : register(b1) { float4 padding[3]; float4 extra; };
float4 ReadExtra() : SV_TARGET
{
    return float4(extra.xyz * extra.w, 1);
}
)";
	const PixelShader ps = PixelShader::HLSL(source, U"ReadExtra");
# else
	const std::string source = R"(
#include <metal_stdlib>
using namespace metal;
struct Varying { float4 position [[position]]; float4 colorPMA; float2 uv; };
fragment float4 ReadExtra(Varying input [[stage_in]], constant float4* effects [[buffer(1)]])
{
    const float4 extra = effects[3];
    return float4(extra.xyz * extra.w, 1);
}
)";
	const PixelShader ps = PixelShader::MSL(source, U"ReadExtra");
# endif
	REQUIRE(ps);
	const Texture texture{ Image{ 2, 2, Palette::White } };
	REQUIRE(texture);
	const Float4 a{ 1.0f, 0.5f, 0.25f, 0.5f };
	const Float4 b{ 0.25f, 0.5f, 1.0f, 0.75f };
	const std::array<Float4, 6> values{ Float4{ 0, 0, 0, 0 }, a, a, b, a, Float4{ 0, 0, 0, 0 } };
	const auto checkColor = [](const Color color, const Float4 value)
	{
		const Color expected = ColorF{ value.x * value.w, value.y * value.w, value.z * value.w }.toColor();
		CHECK(Abs(int32(color.r) - expected.r) <= 1);
		CHECK(Abs(int32(color.g) - expected.g) <= 1);
		CHECK(Abs(int32(color.b) - expected.b) <= 1);
		CHECK(color.a == 255);
	};

	for (int32 frameIndex = 0; frameIndex < 2; ++frameIndex)
	{
		const auto frame = CapturePatternDraw([&]
		{
			auto pattern = MakeTestPattern(PatternType::PolkaDot);
			{
				const ScopedCustomShader2D shader{ ps };
				for (size_t i = 0; i < values.size(); ++i)
				{
					pattern.extraParams = values[i];
					RectF{ 20.0 + i * 70, 20, 60, 60 }.draw(pattern);
				}
			}
			DrawWarpedTexture(texture, Quad{ 20, 130, 80, 135, 75, 185, 25, 180 });
			const ScopedCustomShader2D shader{ ps };
			pattern.extraParams = a;
			RectF{ 100, 130, 60, 60 }.draw(pattern);
		});
		for (size_t i = 0; i < values.size(); ++i)
		{
			checkColor(frame.image[40][40 + i * 70], values[i]);
		}
		CHECK(frame.image[150][50] == Palette::White);
		checkColor(frame.image[150][120], a);
		// The equal A states batch, but changing only the fourth vector splits a draw.
		CHECK(frame.metrics.drawCalls == 7);
		CHECK(frame.metrics.triangleCount == 16);
	}

	const auto builtIns = [&](const bool extra)
	{
		return CapturePatternDraw([&]
		{
			for (int32 i = 0; i < 6; ++i)
			{
				auto pattern = MakeTestPattern(static_cast<PatternType>(i));
				if (extra)
				{
					pattern.extraParams = ((i % 2) ? a : b);
				}
				RectF{ 20.0 + (i % 3) * 120, 20.0 + (i / 3) * 120, 72, 64 }.draw(pattern);
			}
		});
	};
	const auto reference = builtIns(false);
	const auto actual = builtIns(true);
	CHECK(actual.image == reference.image);
	CHECK(actual.metrics.drawCalls == reference.metrics.drawCalls);
}

TEST_CASE("Pattern.custom_shader_contract")
{
# if SIV3D_PLATFORM(WINDOWS)
	const std::string source = R"(
struct Vertex { float2 position : POSITION; float2 uv : TEXCOORD0; float4 color : COLOR0; };
cbuffer Constants : register(b0) { row_major float3x4 transform; float4 colorMul; };
struct Varying { float4 position : SV_POSITION; float4 colorPMA : COLOR0; float2 uv : TEXCOORD0; };
Varying ShiftPattern(Vertex input)
{
    const float2 pos = input.position + float2(23, 0);
    Varying result;
    result.position = mul(float3(pos, 1), transform);
    result.colorPMA = input.color * colorMul;
    result.colorPMA.rgb *= result.colorPMA.a;
    result.uv = input.position;
    return result;
}
float4 Coordinates(Varying input) : SV_TARGET
{
    return float4(frac(input.uv / 32.0f), 0, 1);
}
)";
	const VertexShader vs = VertexShader::HLSL(source, U"ShiftPattern");
	const PixelShader ps = PixelShader::HLSL(source, U"Coordinates");
# else
	const std::string source = R"(
#include <metal_stdlib>
using namespace metal;
struct Vertex { float2 pos; float2 uv; float4 color; };
struct Constants { float3x4 transform; float4 colorMul; };
struct Varying { float4 position [[position]]; float4 colorPMA; float2 uv; };
vertex Varying ShiftPattern(uint id [[vertex_id]], constant Vertex* vertices [[buffer(0)]],
                           constant Constants& c [[buffer(1)]])
{
    const float2 pos = vertices[id].pos + float2(23, 0);
    Varying result;
    result.position = (c.transform * float3(pos, 1));
    result.colorPMA = vertices[id].color * c.colorMul;
    result.colorPMA.rgb *= result.colorPMA.a;
    result.uv = vertices[id].pos;
    return result;
}
fragment float4 Coordinates(Varying input [[stage_in]])
{
    return float4(fract(input.uv / 32.0f), 0, 1);
}
)";
	const VertexShader vs = VertexShader::MSL(source, U"ShiftPattern");
	const PixelShader ps = PixelShader::MSL(source, U"Coordinates");
# endif
	REQUIRE(vs);
	REQUIRE(ps);
	const auto pattern = MakeTestPattern(PatternType::Triangle);
	const auto draw = [&](const bool custom)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const Transformer2D transform{ Mat3x2::Translate(30 + i * 120, 40) };
			if (custom && i == 1)
			{
				const ScopedCustomShader2D shader{ vs };
				RectF{ 0, 0, 72, 64 }.draw(pattern);
			}
			else
			{
				const Transformer2D shift{ Mat3x2::Translate(i == 1 ? 23 : 0, 0) };
				RectF{ 0, 0, 72, 64 }.draw(pattern);
			}
		}
	};
	const auto reference = CapturePatternDraw([&] { draw(false); });
	for (int32 frame = 0; frame < 4; ++frame)
	{
		const auto actual = CapturePatternDraw([&] { draw(true); });
		CHECK(actual.image == reference.image);
	}
	const auto diagnostic = CapturePatternDraw([&]
	{
		{
			const Transformer2D transform{ Mat3x2::Translate(30, 40) };
			const ScopedCustomShader2D shader{ ps };
			RectF{ 0, 0, 72, 64 }.draw(pattern);
		}
		{
			const Transformer2D transform{ Mat3x2::Translate(150, 40) };
			const ScopedCustomShader2D shader{ vs, ps };
			RectF{ 0, 0, 72, 64 }.draw(pattern);
		}
		const Transformer2D transform{ Mat3x2::Translate(270, 40) };
		RectF{ 0, 0, 72, 64 }.draw(pattern);
	});
	// Pixel centers (10.5, 20.5) map to (10.5/32, 20.5/32), independently of
	// which VS supplies the coordinates. A normal texture UV would fail this check.
	for (const int32 origin : { 30, 173 })
	{
		const Color color = diagnostic.image[60][origin + 10];
		CHECK(Abs(int32(color.r) - 84) <= 1);
		CHECK(Abs(int32(color.g) - 163) <= 1);
		CHECK(color.b == 0);
	}
	for (int32 y = 40; y < 104; ++y)
	{
		for (int32 x = 270; x < 342; ++x)
		{
			REQUIRE(diagnostic.image[y][x] == reference.image[y][x]);
		}
	}
}

namespace
{
	// Exercise distinct shape/geometry builders using the same paint argument for
	// an ordinary white coverage mask and the actual pattern.
	void DrawPatternShape(const int32 shape, const auto& paint)
	{
		const RectF rect{ 8, 8, 56, 48 };
		const Circle circle{ 36, 32, 25 };
		const Ellipse ellipse{ 36, 32, 28, 22 };
		switch (shape)
		{
		case 0: Triangle{ 8, 8, 64, 8, 36, 56 }.draw(paint); break;
		case 1: rect.draw(paint); break;
		case 2: rect.drawFrame(10, paint); break;
		case 3: circle.draw(paint); break;
		case 4: circle.drawFrame(10, paint); break;
		case 5: circle.drawPie(15_deg, 270_deg, paint); break;
		case 6: circle.drawArc(LineCap::Round, 15_deg, 270_deg, 8, 4, paint); break;
		case 7: circle.drawSegment(90_deg, 30, paint); break;
		case 8: ellipse.draw(paint); break;
		case 9: ellipse.drawFrame(10, paint); break;
		case 10: ellipse.drawPie(15_deg, 270_deg, paint); break;
		case 11: SuperEllipse{ 36, 32, 28, 22, 4 }.draw(paint); break;
		case 12: Quad{ 8, 8, 64, 12, 60, 56, 12, 52 }.draw(paint); break;
		case 13: rect.rounded(10).draw(paint); break;
		case 14: rect.rounded(10).drawFrame(10, paint); break;
		case 15:
			Polygon{ { Vec2{ 8, 8 }, Vec2{ 64, 8 }, Vec2{ 52, 56 }, Vec2{ 12, 52 } } }
				.draw(Vec2{ 3, -2 }, paint);
			break;
		case 16:
			Polygon{ { Vec2{ -24, -20 }, Vec2{ 24, -20 }, Vec2{ 24, 20 }, Vec2{ -24, 20 } } }
				.drawTransformed(17_deg, Vec2{ 36, 32 }, paint);
			break;
		case 17:
			Shape2D{ { Float2{ 8, 8 }, Float2{ 64, 8 }, Float2{ 36, 56 } }, { TriangleIndex{ 0, 1, 2 } } }
				.drawFrame(10, paint);
			break;
		case 18:
			LineString{ Vec2{ 8, 16 }, Vec2{ 36, 48 }, Vec2{ 64, 16 } }.draw(LineCap::Round, 14, paint);
			break;
		default:
			// Rounded joins use the triangulated closed-line path.
			Quad{ 8, 8, 64, 8, 64, 56, 8, 56 }.drawFrame(10, paint, JoinStyle::Round);
			break;
		}
	}
}

TEST_CASE("Pattern.shape_paths")
{
	const auto pattern = MakeTestPattern(PatternType::Checker);
	const auto draw = [&](const int32 kind)
	{
		for (int32 i = 0; i < 20; ++i)
		{
			const Transformer2D transform{ Mat3x2::Scale(1.1, 1.2)
				.translated(20 + (i % 5) * 100, 20 + (i / 5) * 110) };
			if (kind == 0)
			{
				RectF{ 0, 0, 80, 72 }.draw(pattern);
			}
			else if (kind == 1)
			{
				DrawPatternShape(i, ColorF{ Palette::White });
			}
			else
			{
				DrawPatternShape(i, pattern);
			}
		}
	};
	const auto reference = CapturePatternDraw([&] { draw(0); });
	const auto mask = CapturePatternDraw([&] { draw(1); });
	const auto actual = CapturePatternDraw([&] { draw(2); });
	REQUIRE(actual.image.height() >= 440);
	for (int32 shape = 0; shape < 20; ++shape)
	{
		INFO(shape);
		int32 whiteSamples = 0, blackSamples = 0, mismatches = 0;
		for (int32 y = 22 + (shape / 5) * 110; y < 103 + (shape / 5) * 110; ++y)
		{
			for (int32 x = 22 + (shape % 5) * 100; x < 107 + (shape % 5) * 100; ++x)
			{
				bool interior = true;
				const Color expected = reference.image[y][x];
				if ((expected != Palette::White) && (expected != Palette::Black))
				{
					continue;
				}
				for (int32 dy = -1; dy <= 1; ++dy)
				{
					for (int32 dx = -1; dx <= 1; ++dx)
					{
						interior &= (mask.image[y + dy][x + dx] == Palette::White
							&& reference.image[y + dy][x + dx] == expected);
					}
				}
				if (interior)
				{
					(expected == Palette::White) ? ++whiteSamples : ++blackSamples;
					mismatches += (actual.image[y][x] != expected);
				}
			}
		}
		CHECK(whiteSamples > 5);
		CHECK(blackSamples > 5);
		CHECK(mismatches == 0);
	}
}

# endif
