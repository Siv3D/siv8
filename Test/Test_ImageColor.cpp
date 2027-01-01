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
# include <Siv3D/ImageProcessing.hpp>
# include "ThirdParty/nanobench/nanobench.h"
# include <sstream>

namespace
{
	constexpr IsAlphaPremultiplied StraightAlpha = IsAlphaPremultiplied::No;

	Image ColorPattern(const Size size)
	{
		return Image{ size, Arg::generator = [](const int32 x, const int32 y)
		{
			return Color{ (13 * x + y) % 256, (5 * x + 37 * y) % 256, (23 * x + 61 * y) % 256, (x + y) % 5 * 57 };
		} };
	}
}

TEST_CASE("ImageColor.points")
{
	using namespace ImageProcessing;
	const Image src{ 2, 1, Color{ 64, 127, 192, 128 } };
	CHECK(Grayscale(src)[0, 0] == Color{ 115, 128 });
	CHECK(Negate(src, StraightAlpha)[0, 0] == Color{ 191, 128, 63, 128 });
	CHECK(Brighten(src, -100, StraightAlpha)[0, 0] == Color{ 0, 27, 92, 128 });
	CHECK(Brighten(src, 100, StraightAlpha)[0, 0] == Color{ 164, 227, 255, 128 });
	CHECK(GammaCorrect(src, 2, StraightAlpha)[0, 0] == Color{ 128, 180, 221, 128 });
	CHECK(Posterize(src, 2, StraightAlpha)[0, 0] == Color{ 0, 0, 255, 128 });
	CHECK(Posterize(src, 3, StraightAlpha)[0, 0] == Color{ 128, 128, 255, 128 });
	CHECK(AdjustContrast(src, 0, StraightAlpha)[0, 0] == Color{ 128, 128 });
	CHECK(AdjustSaturation(src, 0, StraightAlpha) == Grayscale(src));
	CHECK(AdjustSaturation(src, 1, StraightAlpha) == src);
	CHECK(Sepia(src, StraightAlpha)[0, 0] == Color{ 159, 142, 110, 128 });
	CHECK(Threshold(src, 115, StraightAlpha)[0, 0] == Color{ 0, 128 });
	CHECK(Threshold(src, 114, StraightAlpha)[0, 0] == Color{ 255, 128 });

	Image pma{ 3, 1, Color{ 32, 64, 96, 128 } };
	pma[0, 1] = Color{ 0, 0 };
	pma[0, 2] = Color{ 255 };
	CHECK(Negate(pma)[0, 0] == Color{ 96, 64, 32, 128 });
	CHECK(Negate(pma)[0, 1] == Color{ 0, 0 });
	CHECK(AdjustSaturation(pma, 4)[0, 0] == Color{ 0, 82, 128, 128 });
	CHECK(Threshold(pma, 100)[0, 0] == Color{ 128, 128 });
	CHECK(Threshold(pma, 120)[0, 0] == Color{ 0, 128 });
	CHECK(Brighten(pma, 255)[0, 1] == Color{ 0, 0 });
	CHECK(Posterize(pma, 256) == pma);
	CHECK(AdjustContrast(pma, 1) == pma);
	CHECK(GammaCorrect(pma, 1) == pma);
	CHECK(Sepia(pma)[0, 0] == Color{ 80, 71, 55, 128 });

	std::array<uint8, 256> lut;
	for (size_t i = 0; i < lut.size(); ++i)
	{
		lut[i] = static_cast<uint8>(255 - i);
	}
	CHECK(ApplyLUT(pma, lut) == Negate(pma));
	CHECK(ApplyLUT(src, lut, StraightAlpha) == Negate(src, StraightAlpha));
}

TEST_CASE("ImageColor.premultiplied_rounding")
{
	using namespace ImageProcessing;
	const Image src{ 256, Arg::generator = [](const int32 alpha, const int32 value)
	{
		return Color{ value, (255 - value), ((value + 1) % 256), alpha };
	} };
	Image straight = src;
	for (auto& c : straight)
	{
		c = c.unpremultiplied();
	}

	// Scramble adjacent entries so a one-step rounding difference is visible.
	std::array<uint8, 256> lut;
	for (size_t i = 0; i < lut.size(); ++i)
	{
		lut[i] = static_cast<uint8>(i * 137);
	}
	Image expected = ApplyLUT(straight, lut, StraightAlpha);
	expected.premultiplyAlpha();
	CHECK(ApplyLUT(src, lut) == expected);
	CHECK(GrayscaleHistogram(src) == GrayscaleHistogram(straight, StraightAlpha));
	expected = AdaptiveThreshold(straight, 3, -2, StraightAlpha);
	expected.premultiplyAlpha();
	CHECK(AdaptiveThreshold(src, 3, -2) == expected);
}

TEST_CASE("ImageColor.otsu_and_adaptive")
{
	using namespace ImageProcessing;
	Image src{ 9, 7, Color{ 0, 0 } };
	src(3, 2, 3, 1).fill(Color{ 100, 128 }); // Straight gray 199.
	src[3, 4] = Color{ 80 };
	src[3, 5] = Color{ 90 };
	const auto histogram = GrayscaleHistogram(src);
	CHECK(histogram[0] == 0);
	CHECK(histogram[199] == 3);
	CHECK(histogram[80] == 1);
	const auto threshold = OtsuThreshold(src);
	CHECK(threshold == 90);
	CHECK(Threshold(src, threshold)[2, 3] == Color{ 128, 128 });
	CHECK(Threshold(src, threshold)[3, 5] == Color{ 0 });
	CHECK(OtsuThreshold(src(3, 2, 3, 1)) == 0);
	CHECK(OtsuThreshold(ImageView{}) == 0);

	const Image pattern = ColorPattern({ 11, 9 });
	for (const int32 radius : { 0, 1, 3, 20 })
	{
		const auto roi = pattern(1, 2, 7, 4);
		Image result = roi.cloned();
		REQUIRE(AdaptiveThreshold(result, result, radius, -3, StraightAlpha));
		for (int32 y = 0; y < roi.height(); ++y)
		{
			for (int32 x = 0; x < roi.width(); ++x)
			{
				int32 count = 0, sum = 0;
				for (int32 j = Max(0, (y - radius)); j <= Min((roi.height() - 1), (y + radius)); ++j)
				{
					for (int32 i = Max(0, (x - radius)); i <= Min((roi.width() - 1), (x + radius)); ++i)
					{
						if (roi[j, i].a)
						{
							sum += roi[j, i].grayscale8();
							++count;
						}
					}
				}
				const bool white = (count && ((sum / count + 3) < roi[y, x].grayscale8()));
				CHECK(result[y, x] == Color{ (white ? 255 : 0), roi[y, x].a });
			}
		}
	}
}

TEST_CASE("ImageColor.mosaic")
{
	using namespace ImageProcessing;
	Image image{ 3, 3, Color{ 0, 0, 255, 0 } };
	image[0, 0] = Color{ 255, 0, 0 };
	image[1, 0] = Color{ 0, 255, 0, 128 };
	const Image result = Mosaic(image, 2, StraightAlpha);
	CHECK(result[0, 0] == Color{ 170, 85, 0, 96 });
	CHECK(result[1, 1] == result[0, 0]);
	CHECK(result[1, 2] == Color{ 0, 0 });
	CHECK(result[2, 2] == image[2, 2]);
	CHECK(Mosaic(image, 1, StraightAlpha) == image);

	image.premultiplyAlpha();
	CHECK(Mosaic(image, 2)[0, 0] == Color{ 64, 32, 0, 96 });
	CHECK(Mosaic(image, Size{ 1, 3 })[0, 0] == Color{ 85, 43, 0, 128 });
	CHECK(Mosaic(image, 1000) == Image(3, 3, Color{ 28, 14, 0, 43 }));
}

TEST_CASE("ImageColor.flood_fill_and_replace")
{
	using namespace ImageProcessing;
	const Color base{ 50, 80, 100, 255 }, replacement{ 51, 80, 100, 255 };
	Image src{ 7, 5, base };
	src(3, 0, 1, 5).fill(Color{ 50, 80, 100, 253 });
	src[2, 3] = Color{ 52, 80, 100, 255 };
	src[2, 2] = replacement;
	const Image filled = FloodFill(src, Point{ 0, 0 }, replacement, 1);
	CHECK(filled[1, 2] == replacement);
	CHECK(filled[1, 3] == src[1, 3]);
	CHECK(filled[2, 3] == src[2, 3]);
	CHECK(filled[2, 4] == base);
	CHECK(ReplaceColor(src, base, replacement)[2, 4] == replacement);
	CHECK(ReplaceColor(src, base, replacement)[1, 3] == src[1, 3]);
	CHECK(FloodFill(src, Point{ 0, 0 }, base) == src);
	CHECK(FloodFill(src, Point{ 0, 0 }, replacement, 255) == Image(src.size(), replacement));

	Image diagonal{ 2, 2, Color{ 0 } };
	diagonal[0, 0] = diagonal[1, 1] = base;
	CHECK(FloodFill(diagonal, Point{ 0, 0 }, replacement)[1, 1] == base);
}

TEST_CASE("ImageColor.aliased_views")
{
	using namespace ImageProcessing;
	const Image atlas = ColorPattern({ 21, 15 });
	const Rect source{ 3, 2, 11, 7 };
	const Image input = atlas(source).cloned();
	const auto check = [&](const Image& result, auto operation)
	{
		for (const Point pos : { source.pos, Point{ 2, 1 }, Point{ 5, 3 }, Point{ 5, 1 }, Point{ 1, 4 } })
		{
			Image expected = atlas;
			result.overwrite(expected, pos);
			Image actual = atlas;
			REQUIRE(operation(actual(source), actual(pos, source.size)));
			CHECK(actual == expected);
		}

		Image dst{ 14, 10, Color{ 20 } };
		Image expected = dst;
		result.overwrite(expected, Point{ 1, 2 });
		const Color* const storage = dst.data();
		REQUIRE(operation(atlas(source), dst(1, 2, source.size)));
		CHECK(dst.data() == storage);
		CHECK(dst == expected);
	};
	check(Grayscale(input), [](ImageView src, MutableImageView dst) { return Grayscale(src, dst); });
	check(Mosaic(input, Size{ 4, 3 }, StraightAlpha), [](ImageView src, MutableImageView dst)
	{
		return Mosaic(src, dst, Size{ 4, 3 }, StraightAlpha);
	});
	check(AdaptiveThreshold(input, 2, 5, StraightAlpha), [](ImageView src, MutableImageView dst)
	{
		return AdaptiveThreshold(src, dst, 2, 5, StraightAlpha);
	});
	check(AdaptiveThreshold(input, 1, -2), [](ImageView src, MutableImageView dst)
	{
		return AdaptiveThreshold(src, dst, 1, -2);
	});
	check(FloodFill(input, Point{ 4, 3 }, Color{ 0 }, 120), [](ImageView src, MutableImageView dst)
	{
		return FloodFill(src, dst, Point{ 4, 3 }, Color{ 0 }, 120);
	});
}

TEST_CASE("ImageColor.invalid_arguments")
{
	using namespace ImageProcessing;
	const Image src{ 3, 3, Color{ 20 } };
	Image dst{ 3, 3, Color{ 123 } };
	CHECK_FALSE(Grayscale(ImageView{}, MutableImageView{}));
	CHECK_FALSE(Grayscale(src, dst(0, 0, 2)));
	CHECK_FALSE(Brighten(ImageView{}, dst, 42));
	CHECK_FALSE(Posterize(src, dst, 1));
	CHECK_FALSE(GammaCorrect(src, dst, 0));
	CHECK_FALSE(GammaCorrect(src, dst(1, 1, 2), 2.2));
	CHECK_FALSE(AdjustSaturation(src, dst, -1));
	CHECK_FALSE(AdjustContrast(src, dst, -1));
	CHECK_FALSE(AdaptiveThreshold(src, dst, -1));
	CHECK_FALSE(FloodFill(src, dst, Point{ -1, 0 }, Color{ 0 }));
	CHECK_FALSE(Mosaic(src, dst, Size{ 1, 0 }));
	CHECK(dst == Image(3, 3, Color{ 123 }));
	CHECK(Grayscale(ImageView{}).isEmpty());
	CHECK(Posterize(src, 257).isEmpty());
	CHECK(GammaCorrect(src, -1).isEmpty());
	CHECK(AdaptiveThreshold(src, -1).isEmpty());
	CHECK(FloodFill(src, Point{ 3, 2 }, Color{ 0 }).isEmpty());
	CHECK(Mosaic(src, 0).isEmpty());
}

TEST_CASE("ImageColor.benchmark.views", "[.benchmark]")
{
	using namespace ImageProcessing;
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;
	for (const Size size : { Size{ 64, 64 }, Size{ 127, 63 }, Size{ 1920, 1080 } })
	{
		const Image src = ColorPattern(size);
		Image dst{ size.x + 6, size.y };
		const auto view = dst(3, 0, size);
		std::ostringstream report;
		Bench bench;
		bench.title(std::to_string(size.x) + "x" + std::to_string(size.y))
			.unit("pixel").batch(src.pixelCount()).epochs(9)
			.minEpochTime(std::chrono::milliseconds(2)).warmup(1)
			.performanceCounters(false).output(&report);
		bench.run("Grayscale/new", [&] { const auto image = Grayscale(src); doNotOptimizeAway(image.data()); });
		bench.run("Grayscale/view", [&] { Grayscale(src, view); doNotOptimizeAway(view.data()); });
		bench.run("Mosaic/view", [&] { Mosaic(src, view, 8, StraightAlpha); doNotOptimizeAway(view.data()); });
		bench.run("AdaptiveThreshold/view", [&] { AdaptiveThreshold(src, view, 8, 0, StraightAlpha); doNotOptimizeAway(view.data()); });
		std::cout << report.str();
	}
}

TEST_CASE("ImageColor.benchmark.alpha", "[.benchmark]")
{
	using namespace ImageProcessing;
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;
	std::array<uint8, 256> lut;
	for (size_t i = 0; i < lut.size(); ++i)
	{
		lut[i] = static_cast<uint8>((i * i + 127) / 255);
	}
	for (const Size size : { Size{ 127, 63 }, Size{ 1920, 1080 } })
	{
		const Image mask = ColorPattern(size);
		for (const int32 offset : { 0, 1 })
		{
			Image source{ size.x + offset, size.y }, output{ size.x + 3 * offset, size.y };
			const auto src = source(offset, 0, size);
			const auto dst = output(3 * offset, 0, size);
			for (const bool opaque : { false, true })
			{
				Generate(src, [&](const int32 x, const int32 y)
				{
					const int32 alpha = (opaque ? 255 : ((37 * x + 13 * y) % 256));
					return mask[y, x].withA(alpha).premultiplied();
				});
				std::ostringstream report;
				Bench bench;
				bench.title(std::to_string(size.x) + "x" + std::to_string(size.y)
					+ (offset ? " ROI" : " contiguous") + (opaque ? " opaque" : " varying alpha"))
					.unit("pixel").batch(src.pixelCount()).epochs(9)
					.minEpochTime(std::chrono::milliseconds(2)).warmup(1)
					.performanceCounters(false).output(&report);
				bench.run("ApplyLUT", [&] { doNotOptimizeAway(ApplyLUT(src, dst, lut)); });
				bench.run("MultiplyAlpha", [&] { doNotOptimizeAway(MultiplyAlpha(src, dst, mask)); });
				bench.run("ReplaceAlpha", [&] { doNotOptimizeAway(ReplaceAlpha(src, dst, mask)); });
				bench.run("AdaptiveThreshold", [&] { doNotOptimizeAway(AdaptiveThreshold(src, dst, 8)); });
				std::cout << report.str();
			}
		}
	}
}
