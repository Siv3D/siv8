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
# include <Siv3D/ImageFilter.hpp>
# include "ThirdParty/nanobench/nanobench.h"
# include <limits>
# include <sstream>

namespace
{
	Image FilterPattern(const Size size)
	{
		return Image{ size, Arg::generator = [](const int32 x, const int32 y)
			{
				return Color{ (29 * x + 17 * y), (83 * x - 29 * y), 81, (151 * x + 37 * y) }.premultiplied();
			} };
	}

	// Deliberately evaluate every tap in the full 2D kernel.
	double ReferenceAlpha(const ImageView src, const Point p, const Size radius, const ImageBorder border, const bool gaussian)
	{
		const auto index = [border](int32 value, const int32 size)
		{
			while ((value < 0) || (size <= value))
			{
				switch (border)
				{
				case ImageBorder::Clamp:
					return std::clamp(value, 0, (size - 1));
				case ImageBorder::Mirror:
					value = ((value < 0) ? (-1 - value) : (2 * size - 1 - value));
					break;
				case ImageBorder::Repeat:
					value += ((value < 0) ? size : -size);
					break;
				default:
					return -1;
				}
			}
			return value;
		};

		const auto weight = [gaussian](const int32 d, const int32 r)
		{
			const double t = (d / (0.3 * r + 0.5));
			return (gaussian ? std::exp(-t * t * 0.5) : 1.0);
		};
		double alpha = 0.0, total = 0.0;
		for (int32 y = -radius.y; y <= radius.y; ++y)
		{
			const int32 iy = index((p.y + y), src.height());
			for (int32 x = -radius.x; x <= radius.x; ++x)
			{
				const int32 ix = index((p.x + x), src.width());
				const double w = (weight(y, radius.y) * weight(x, radius.x));
				total += w;
				if ((0 <= ix) && (0 <= iy))
				{
					alpha += (src[iy][ix].a * w);
				}
			}
		}
		return (alpha / total);
	}
}

TEST_CASE("ImageFilter.blur.border_and_workspace")
{
	using namespace ImageProcessing;
	BlurWorkspace work;
	for (const Size size : { Size{ 1, 1 }, Size{ 1, 5 }, Size{ 7, 3 }, Size{ 5, 1 } })
	{
		const Image src = FilterPattern(size);
		Image dst{ size };
		for (const Size radius : { Size{ 0, 0 }, Size{ 1, 0 }, Size{ 0, 4 }, Size{ 6, 5 }, Size{ 2, 2 } })
		{
			for (const auto border : { ImageBorder::Transparent, ImageBorder::Clamp, ImageBorder::Mirror, ImageBorder::Repeat })
			{
				for (const bool gaussian : { false, true })
				{
					CAPTURE(size, radius, static_cast<int32>(border), gaussian);
					REQUIRE((gaussian
						? GaussianBlur(src, dst, radius, border, IsAlphaPremultiplied::Yes, &work)
						: BoxBlur(src, dst, radius, border, IsAlphaPremultiplied::Yes, &work)));
					for (int32 y = 0; y < size.y; ++y)
					{
						for (int32 x = 0; x < size.x; ++x)
						{
							const double expected = ReferenceAlpha(src, Point{ x, y }, radius, border, gaussian);
							CHECK(std::abs(dst[y][x].a - expected) < 0.501);
						}
					}
				}
			}
		}
	}

	BlurWorkspace moved{ std::move(work) };
	const Image single{ 1, Color{ 20, 40, 90, 128 } };
	Image dst{ 1 };
	for (auto workspace : { &work, &moved })
	{
		REQUIRE(GaussianBlur(single, dst, 2, ImageBorder::Mirror, IsAlphaPremultiplied::Yes, workspace));
		CHECK(dst == single);
		REQUIRE(BoxBlur(single, dst, 1, ImageBorder::Transparent, IsAlphaPremultiplied::Yes, workspace));
		CHECK(dst[0][0] == Color(2, 4, 10, 14));
	}
}

TEST_CASE("ImageFilter.alpha_representations")
{
	using namespace ImageProcessing;
	Image straight{ 7, 1, Color{ 0, 0, 255, 0 } };
	straight[0][3] = Color{ 255, 0, 0, 127 };
	Image pma = straight;
	pma.premultiplyAlpha();
	for (const bool gaussian : { false, true })
	{
		const auto blur = [gaussian](ImageView src, int32 radius, IsAlphaPremultiplied premultiplied)
		{
			return (gaussian
				? GaussianBlur(src, radius, ImageBorder::Clamp, premultiplied)
				: BoxBlur(src, radius, ImageBorder::Clamp, premultiplied));
		};
		CHECK(blur(straight, 0, IsAlphaPremultiplied::No) == straight);
		const Image filtered = blur(straight, 2, IsAlphaPremultiplied::No);
		const Image premultiplied = blur(pma, 2, IsAlphaPremultiplied::Yes);
		for (int32 x = 0; x < straight.width(); ++x)
		{
			const uint8 a = premultiplied[0][x].a;
			CHECK(filtered[0][x] == Color((a ? 255 : 0), 0, 0, a));
			CHECK(premultiplied[0][x] == Color(a, 0, 0, a));
		}
	}

	CHECK(Sharpen(straight, 1, 1.0, ImageBorder::Clamp, IsAlphaPremultiplied::No) == straight);
	Image step{ 3, 1, Color{ 4, 127 } };
	step[0][1] = Color{ 96, 127 };
	const Image sharp = Sharpen(step, 1, 4.0);
	CHECK(sharp[0][1] == Color(127, 127));
	CHECK(sharp[0][0] == Color(0, 127));
	CHECK(Sharpen(step, 1, 0.0) == step);
}

TEST_CASE("ImageFilter.isolated_views_and_overlap")
{
	using namespace ImageProcessing;
	const Image atlas = FilterPattern(Size{ 16, 13 });
	const Rect cell{ 2, 3, 9, 7 };
	const Image isolated = atlas(cell).cloned();

	const auto check = [&](const Image& expected, auto filter)
	{
		Image separate{ 19, 12, Color{ 222, 0, 15, 244 } };
		const Rect output{ 5, 3, 9, 7 };
		Image reference = separate;
		expected.overwrite(reference(output));
		REQUIRE(filter(atlas(cell), separate(output)));
		CHECK(separate == reference);

		for (const Point shift : { Point{ 0, 0 }, Point{ 1, 0 }, Point{ 1, 2 }, Point{ -1, -1 }, Point{ 1, 3 }, Point{ -1, -3 } })
		{
			CAPTURE(shift);
			Image actual = atlas;
			reference = atlas;
			expected.overwrite(reference(cell.movedBy(shift)));
			REQUIRE(filter(actual(cell), actual(cell.movedBy(shift))));
			CHECK(actual == reference);
		}
	};
	check(GaussianBlur(isolated, 3), [](ImageView src, MutableImageView dst) { return GaussianBlur(src, dst, 3); });
	check(BoxBlur(isolated, 3), [](ImageView src, MutableImageView dst) { return BoxBlur(src, dst, 3); });
	check(Sharpen(isolated, 3), [](ImageView src, MutableImageView dst) { return Sharpen(src, dst, 3); });
	for (const int32 radius : { 1, 2, 3, 4, 5 })
	{
		CAPTURE(radius);
		check(DilateAlpha(isolated, radius), [=](ImageView src, MutableImageView dst) { return DilateAlpha(src, dst, radius); });
		check(ErodeAlpha(isolated, radius), [=](ImageView src, MutableImageView dst) { return ErodeAlpha(src, dst, radius); });
		check(OutlineAlpha(isolated, radius), [=](ImageView src, MutableImageView dst) { return OutlineAlpha(src, dst, radius); });
	}
	check(Sobel(isolated), [](ImageView src, MutableImageView dst) { return Sobel(src, dst); });
	CHECK(SignedDistanceField(atlas(cell)) == SignedDistanceField(isolated));
}

TEST_CASE("ImageFilter.sobel")
{
	using namespace ImageProcessing;
	Image step{ 5, 1, Color{ 0, 128 } };
	step[0][2] = step[0][3] = step[0][4] = Color{ 128, 128 };
	const Image edge = Sobel(step);
	CHECK(edge[0][0] == Color(0, 0));
	CHECK(edge[0][1] == Color(128, 128));
	CHECK(edge[0][2] == Color(128, 128));
	CHECK(edge[0][3] == Color(0, 0));
	CHECK(edge[0][4] == Color(0, 0));
	CHECK(Sobel(step, ImageChannel::Alpha) == Image(step.size(), Color{ 0, 0 }));
	const Image repeat = Sobel(step, ImageChannel::Red, ImageBorder::Repeat);
	CHECK(repeat[0][0] == Color(128, 128));
	CHECK(repeat[0][4] == Color(128, 128));

	Image point{ 3, Color{ 0, 0 } };
	point[1][1] = Color{ 255 };
	const Image halo = Sobel(point, ImageChannel::Alpha);
	CHECK(halo[1][1] == Color(0, 0));
	CHECK(halo[0][1] == Color(128, 128));
	CHECK(halo[0][0] == Color(90, 90));
}

TEST_CASE("ImageFilter.alpha_extrema_and_outline")
{
	using namespace ImageProcessing;
	constexpr Size ramp{ 35, 38 };
	for (const Size size : { Size{ 1, 1 }, Size{ 1, 7 }, Size{ 6, 1 }, Size{ 2, 3 }, Size{ 9, 6 }, Size{ 67, 9 }, ramp })
	{
		Image src = FilterPattern(size);
		if (size == ramp)
		{
			// Keep extrema distinct across multiple full windows and a short tail.
			Generate(src, [](const int32 x, const int32 y) { return Color{ 0, (3 * x + 4 * y) }; });
		}
		src[0][0] = Color{ 51, 136 };
		for (const int32 radius : { 0, 1, 2, 3, 4, 5, 8, 10 })
		{
			CAPTURE(size, radius);
			const Image dilated = DilateAlpha(src, radius);
			const Image eroded = ErodeAlpha(src, radius);
			const Image outline = OutlineAlpha(src, radius);
			for (int32 y = 0; y < src.height(); ++y)
			{
				for (int32 x = 0; x < src.width(); ++x)
				{
					int32 lo = 255, hi = 0;
					for (int32 j = (y - radius); j <= (y + radius); ++j)
					{
						for (int32 i = (x - radius); i <= (x + radius); ++i)
						{
							const int32 a = (src.indexInBounds(Point{ i, j }) ? src[j][i].a : 0);
							lo = std::min(lo, a);
							hi = std::max(hi, a);
						}
					}

					CHECK(dilated[y][x] == Color(hi, hi));
					CHECK(eroded[y][x] == Color(lo, lo));
					const int32 edge = (hi - src[y][x].a);
					CHECK(outline[y][x] == Color(edge, edge));
				}
			}
		}
	}
}

TEST_CASE("ImageFilter.signed_distance")
{
	using namespace ImageProcessing;
	const Image src = FilterPattern(Size{ 11, 8 });
	Grid<float> field;
	for (const uint8 threshold : { uint8{ 0 }, uint8{ 128 }, uint8{ 237 }, uint8{ 255 } })
	{
		REQUIRE(SignedDistanceField(src, field, threshold));
		REQUIRE(field.size() == src.size());
		for (int32 y = 0; y < src.height(); ++y)
		{
			for (int32 x = 0; x < src.width(); ++x)
			{
				const bool inside = (threshold <= src[y][x].a);
				double nearest = std::numeric_limits<double>::infinity();
				for (int32 j = -1; j <= src.height(); ++j)
				{
					for (int32 i = -1; i <= src.width(); ++i)
					{
						const bool other = (src.indexInBounds(Point{ i, j }) && (threshold <= src[j][i].a));
						if (inside != other)
						{
							nearest = std::min(nearest, std::hypot((y - j), (x - i)));
						}
					}
				}
				const double distance = (std::isfinite(nearest) ? (nearest - 0.5) : std::hypot(src.width(), src.height()));
				CHECK(field[y][x] == Test::Approx(inside ? distance : -distance));
			}
		}
	}
	const Image transparent{ 3, 4, Color{ 255, 0 } };
	CHECK(SignedDistanceField(transparent) == Grid<float>(3, 4, -5.0f));
}

TEST_CASE("ImageFilter.invalid")
{
	using namespace ImageProcessing;
	const Image src = FilterPattern(Size{ 9, 6 });
	Image dst = src;
	CHECK_FALSE(GaussianBlur(ImageView{}, dst, 1));
	CHECK_FALSE(BoxBlur(src, dst(0, 0, 3), 1));
	CHECK_FALSE(Sharpen(src, dst, 1, -1.0));
	const double nan = std::numeric_limits<double>::quiet_NaN();
	CHECK_FALSE(Sharpen(src, dst, 1, nan));
	CHECK(Sharpen(src, 1, nan).isEmpty());
	CHECK_FALSE(ErodeAlpha(src, dst, -1));
	CHECK_FALSE(DilateAlpha(src, dst, 16385));
	CHECK_FALSE(OutlineAlpha(src, dst(0, 0, 3), 1));
	CHECK(dst == src);
	CHECK(GaussianBlur(src, Size{ 0, -1 }).isEmpty());
	CHECK(BoxBlur(src, 16385).isEmpty());
	CHECK(SignedDistanceField(ImageView{}).isEmpty());
}

TEST_CASE("ImageFilter.benchmark.blur", "[.benchmark]")
{
	using namespace ImageProcessing;
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;
	for (const Size size : { Size{ 64, 64 }, Size{ 513, 512 }, Size{ 1920, 1080 } })
	{
		const Image src = FilterPattern(size);
		Image dst{ size };
		BlurWorkspace workspace;
		std::ostringstream report;
		Bench bench;
		bench.title(std::to_string(size.x) + "x" + std::to_string(size.y))
			.unit("pixel").batch(src.pixelCount()).epochs(7).minEpochTime(std::chrono::milliseconds(2))
			.warmup(1).performanceCounters(false).output(&report);
		bench.run("Gaussian r=4 / fresh", [&] { doNotOptimizeAway(GaussianBlur(src, 4)); });
		bench.run("Gaussian r=4 / reuse", [&]
		{
			doNotOptimizeAway(GaussianBlur(src, dst, 4, ImageBorder::Transparent, IsAlphaPremultiplied::Yes, &workspace));
		});
		CHECK(dst == GaussianBlur(src, 4));
		bench.run("Box r=16 / reuse", [&]
		{
			doNotOptimizeAway(BoxBlur(src, dst, 16, ImageBorder::Transparent, IsAlphaPremultiplied::Yes, &workspace));
		});
		std::cout << report.str();
	}
}

TEST_CASE("ImageFilter.benchmark.alpha_extrema", "[.benchmark]")
{
	using namespace ImageProcessing;
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;
	for (const Size size : { Size{ 64, 64 }, Size{ 513, 512 }, Size{ 1920, 1080 } })
	{
		std::ostringstream report;
		Bench bench;
		bench.title(std::to_string(size.x) + "x" + std::to_string(size.y))
			.unit("pixel").batch(size.area()).epochs(7).minEpochTime(std::chrono::milliseconds(2))
			.warmup(1).performanceCounters(false).output(&report);
		for (const int32 inset : { 0, 1 })
		{
			const Image src = FilterPattern(Size{ (size.x + 2 * inset), size.y });
			Image dst{ (size.x + 4 * inset), size.y };
			const auto input = src(inset, 0, size);
			const auto output = dst((3 * inset), 0, size);
			for (const int32 radius : { 1, 2, 3, 4, 8, 32 })
			{
				const auto suffix = (" r=" + std::to_string(radius) + (inset ? " / ROI" : " / image"));
				bench.run("Dilate" + suffix, [&] { doNotOptimizeAway(DilateAlpha(input, output, radius)); });
				bench.run("Erode" + suffix, [&] { doNotOptimizeAway(ErodeAlpha(input, output, radius)); });
				bench.run("Outline" + suffix, [&] { doNotOptimizeAway(OutlineAlpha(input, output, radius)); });
			}
		}
		std::cout << report.str();
	}
}
