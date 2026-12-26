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
# include "ThirdParty/nanobench/nanobench.h"
# include <limits>
# include <sstream>

namespace
{
	constexpr SpriteSheetLayout Layout{ { 3, 2 }, 3, 2, 1 };
	static_assert(Layout.size() == Size{ 15, 8 });
	static_assert(Layout.region(0) == Rect{ 1, 1, 3, 2 });
	static_assert(Layout.region(3) == Rect{ 1, 5, 3, 2 });
	static_assert(Layout.region(5) == Rect{ 11, 5, 3, 2 });
	static_assert(Layout.region(-1) == Rect{ 0, 0, 0, 0 });
	static_assert(Layout.region(6) == Rect{ 0, 0, 0, 0 });
	static_assert(SpriteSheetLayout{ { 10, 20 }, 4 }.region(2) == Rect{ 20, 0, 10, 20 });
	static_assert(SpriteSheetLayout{ { 1, 1 }, Image::MaxWidth, Image::MaxHeight }.size()
		== Size{ Image::MaxWidth, Image::MaxHeight });

	static_assert(requires (const Texture& texture)
	{
		{ texture(Layout.region(0)) } -> std::same_as<TextureRegion>;
	});

	Image SheetPattern(const Size size)
	{
		return Image{ size, Arg::generator = [](const int32 x, const int32 y)
		{
			return Color{ (13 * x + y) % 256, (x + 29 * y) % 256, (23 * x + 7 * y) % 256,
				(37 * x + 11 * y) % 256 }.premultiplied();
		} };
	}
}

TEST_CASE("SpriteSheetLayout.invalid")
{
	constexpr int32 limit = std::numeric_limits<int32>::max();
	for (const SpriteSheetLayout layout : {
		SpriteSheetLayout{}, SpriteSheetLayout{ { 1, 1 }, 0, 3 }, SpriteSheetLayout{ { 2, 2 }, 1, -1 },
		SpriteSheetLayout{ { 2, 2 }, 1, 1, -1 }, SpriteSheetLayout{ { Image::MaxWidth, 1 }, 1, 1, 1 },
		SpriteSheetLayout{ { 1, 1 }, 1, Image::MaxHeight + 1 }, SpriteSheetLayout{ { limit, limit }, limit, limit, limit } })
	{
		CHECK(layout.size() == Size{ 0, 0 });
		CHECK(layout.region(0) == Rect{ 0, 0, 0, 0 });
	}
}

TEST_CASE("SpriteSheetLayout.independent_cells")
{
	Image atlas{ Layout.size(), Color{ 0, 0 } };
	for (int32 i = 0; i < 6; ++i)
	{
		ImageProcessing::Generate(atlas(Layout.region(i)), [i](int32 x, int32 y)
			{
				return Color{ (i + 1), x, y };
			});
	}

	for (int32 y = 0; y < atlas.height(); ++y)
	{
		for (int32 x = 0; x < atlas.width(); ++x)
		{
			const int32 u = ((x % 5) - 1), v = ((y % 4) - 1);
			const int32 frame = ((y / 4) * 3 + (x / 5));
			const bool inside = ((0 <= u) && (u < 3) && (0 <= v) && (v < 2));
			CHECK(atlas[y, x] == (inside ? Color{ (frame + 1), u, v } : Color{ 0, 0 }));
		}
	}
}

TEST_CASE("SpriteSheetLayout.isolated_mipmaps")
{
	const SpriteSheetLayout layout{ { 12, 8 }, 2, 1, 4 };
	Image atlas{ layout.size(), Color{ 0, 255, 0 } };
	const Color red{ 210, 0, 0, 210 }, blue{ 0, 0, 255 };
	atlas(layout.region(0)).fill(red);
	atlas(layout.region(1)).fill(blue);
	const auto levels = ImageProcessing::GenerateMipmaps(atlas, layout);
	REQUIRE(levels.size() == 2);
	for (int32 i = 0; i < 2; ++i)
	{
		const int32 factor = (2 << i);
		const SpriteSheetLayout scaled{ layout.cellSize / factor, 2, 1, 4 / factor };
		Image expected{ scaled.size(), Color{ 0, 0 } };
		expected(scaled.region(0)).fill(red);
		expected(scaled.region(1)).fill(blue);
		CHECK(levels[i] == expected);
	}
	CHECK(ImageProcessing::GenerateMipmaps(atlas, layout, 1).size() == 1);
	CHECK(ImageProcessing::GenerateMipmaps(atlas, SpriteSheetLayout{ { 18, 14 }, 2, 1, 1 }).empty());
	CHECK(ImageProcessing::GenerateMipmaps(atlas(0, 0, 3), layout).empty());
	const Texture texture{ atlas, levels };
	CHECK(texture.mipLevels() == 3);
}

TEST_CASE("SpriteSheetLayout.resize_and_repack")
{
	constexpr SpriteSheetLayout strip{ { 6, 4 }, 6 };
	Image source{ strip.size() + Size{ 2, 2 }, Palette::Lime };
	const auto cells = source(1, 1, strip.size());
	for (int32 i = 0; i < 6; ++i)
	{
		cells.subview(strip.region(i)).fill(Color{ (i * 20), 0, 0, 128 });
	}
	Image expected{ Layout.size(), Color{ 0, 0 } };
	for (int32 i = 0; i < 6; ++i)
	{
		expected(Layout.region(i)).fill(Color{ (i * 20), 0, 0, 128 });
	}
	using ImageProcessing::ResizeSpriteSheet;
	const Image small = ResizeSpriteSheet(cells, strip, Layout);
	CHECK(small == expected);
	CHECK(ResizeSpriteSheet(small, Layout, strip) == cells.cloned());
	constexpr SpriteSheetLayout padded{ { 6, 4 }, 6, 1, 2 };
	const Image repacked = ResizeSpriteSheet(cells, strip, padded);
	REQUIRE(repacked.size() == padded.size());
	CHECK(repacked[0, 0] == Color{ 0, 0 });
	CHECK(ResizeSpriteSheet(repacked, padded, strip) == cells.cloned());
	CHECK(ResizeSpriteSheet(source, strip, Layout).isEmpty());
	CHECK(ResizeSpriteSheet(cells, strip, { { 6, 4 }, 5 }).isEmpty());
	CHECK(ResizeSpriteSheet(cells, {}, padded).isEmpty());
	CHECK(ResizeSpriteSheet(cells, strip, {}).isEmpty());
}

TEST_CASE("SpriteSheetLayout.resize_matches_individual_cells")
{
	constexpr SpriteSheetLayout layout{ { 7, 5 }, 3, 2, 2 };
	const Image source = SheetPattern(layout.size() + Size{ 4, 2 });
	const auto cells = source(1, 1, layout.size());
	for (const Size size : { Size{ 4, 3 }, Size{ 11, 9 }, Size{ 1, 8 } })
	{
		const SpriteSheetLayout target{ size, 2, 3, 1 };
		Image expected{ target.size(), Color{ 0, 0 } };
		for (int32 i = 0; i < (layout.columns * layout.rows); ++i)
		{
			REQUIRE(ImageProcessing::Resize(cells.subview(layout.region(i)), expected(target.region(i))));
		}
		CHECK(ImageProcessing::ResizeSpriteSheet(cells, layout, target) == expected);
	}
}

TEST_CASE("SpriteSheetLayout.benchmark.resize", "[.benchmark]")
{
	// Keep both sheet sizes and the total number of filtered pixels fixed.
	const Image source = SheetPattern({ 640, 640 });
	std::ostringstream report;
	ankerl::nanobench::Bench bench;
	bench.title("ResizeSpriteSheet").unit("sheet").epochs(9)
		.minEpochTime(std::chrono::milliseconds(2)).warmup(1)
		.performanceCounters(false).output(&report);
	for (const int32 side : { 16, 256 })
	{
		const int32 count = (512 / side);
		const SpriteSheetLayout layout{ { side, side }, count, count, (side / 8) };
		const SpriteSheetLayout target{ (layout.cellSize / 2), count, count, (layout.padding / 2) };
		bench.run(std::to_string(count * count) + " cells of " + std::to_string(side) + "px", [&]
			{
				const auto image = ImageProcessing::ResizeSpriteSheet(source, layout, target);
				ankerl::nanobench::doNotOptimizeAway(image.data());
			});
	}
	std::cout << report.str();
}
