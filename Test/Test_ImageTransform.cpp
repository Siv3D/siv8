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
	namespace IP = s3d::ImageProcessing;

	Image Numbered(const Size size)
	{
		return Image{ size, Arg::generator = [w = size.x](const int32 x, const int32 y)
			{
				return Color{ (x + 1), (y + 1), ((x + y * w) % 256) };
			} };
	}
}

TEST_CASE("ImageTransform.sampling")
{
	constexpr Color clear{ 0, 0 };
	constexpr Color red{ 255, 0, 0 };
	constexpr Color blue{ 0, 0, 255 };
	Image parent{ 7, 3, Color{ 0, 255, 0 } };
	const auto stripe = parent(1, 1, 2, 1);
	stripe[0, 0] = red;
	stripe[0, 1] = blue;

	CHECK(IP::GetPixel({}, { 0, 0 }, ImageBorder::Repeat) == clear);
	CHECK(IP::GetPixel(stripe, { -1, 0 }) == clear);
	CHECK(IP::GetPixel(stripe, { 0, 1 }, ImageBorder::Clamp) == red);
	CHECK(IP::GetPixel(stripe, { -1, -11 }, ImageBorder::Repeat) == blue);
	CHECK(IP::GetPixel(stripe, { -1, 0 }, ImageBorder::Mirror) == red);
	CHECK(IP::GetPixel(stripe, { 2, 0 }, ImageBorder::Mirror) == blue);
	CHECK(IP::GetPixel(stripe, { 3, 0 }, ImageBorder::Mirror) == red);
	CHECK(IP::GetPixel(stripe, { std::numeric_limits<int32>::min(), 0 }, ImageBorder::Repeat) == red);

	CHECK(IP::SamplePixel({}, { 0.5, 0.5 }).toColor() == clear);
	CHECK(IP::SamplePixel(stripe, { 0.5, 0.5 }).toColor() == red);
	CHECK(IP::SamplePixel(stripe, { 0.5, 0.0 }).toColor() == Color{ 128, 0, 0, 128 });
	CHECK(IP::SamplePixel(stripe, { 1.0, 0.5 }).toColor() == Color{ 128, 0, 128 });
	CHECK(IP::SamplePixel(stripe, { 0.0, 0.5 }, ImageBorder::Repeat).toColor() == Color{ 128, 0, 128 });
	CHECK(IP::SamplePixel(stripe, { -0.5, 0.5 }, ImageBorder::Mirror).toColor() == red);
	CHECK(IP::SamplePixel(stripe, { 2.0, 0.5 }, ImageBorder::Mirror).toColor() == blue);
	CHECK(IP::SamplePixel(stripe, { -3.0, -5.0 }, ImageBorder::Clamp).toColor() == red);

	stripe[0, 1] = Color{ 0, 0, 255, 0 };
	const ColorF half = IP::SamplePixel(stripe, { 1.0, 0.5 }, ImageBorder::Transparent, IsAlphaPremultiplied::No);
	CHECK(half == ColorF{ 1.0, 0.0, 0.0, 0.5 });
	CHECK(IP::SamplePixel(stripe, { 1.5, 0.5 }, ImageBorder::Clamp, IsAlphaPremultiplied::No).toColor() == clear);
}

TEST_CASE("ImageTransform.clip_padding")
{
	constexpr Color fill{ 7, 17, 27, 128 };
	const Image src = Numbered({ 3, 2 });
	const Image padded = IP::Padded(src, 2, fill);
	Image expected{ 7, 6, fill };
	src.overwrite(expected, { 2, 2 });
	CHECK(padded == expected);
	CHECK(IP::Padded(src, 0) == src);
	CHECK(IP::Padded(src, -1).isEmpty());
	CHECK(IP::Padded(src, std::numeric_limits<int32>::max()).isEmpty());
	CHECK(IP::Clipped(src, { 1, 0, 2, 2 }) == src(1, 0, 2, 2).cloned());
	CHECK(IP::Clipped(src, { 0, 0, -1, 1 }).isEmpty());
	CHECK(IP::Clipped(src, { std::numeric_limits<int32>::min(), 0, 2, 3 }) == Image{ 2, 3, Color{ 0, 0 } });

	Image parent = Numbered({ 11, 7 });
	Image original = parent;
	const auto region = parent(2, 2, 6, 3);
	REQUIRE(IP::Clipped(region, region, { -2, 1 }, fill));
	original(2, 2, 6, 3).fill(fill);
	const Image reference = Numbered({ 11, 7 });
	reference(2, 3, 4, 2).overwrite(original, { 4, 2 });
	CHECK(parent == original);
	CHECK_FALSE(IP::Clipped({}, region, { 0, 0 }));
	CHECK(parent == original);
}

TEST_CASE("ImageTransform.orientation")
{
	for (const Size size : { Size{ 1, 1 }, Size{ 3, 1 }, Size{ 4, 3 }, Size{ 33, 39 }, Size{ 37, 32 } })
	{
		CAPTURE(size);
		const Image src = Numbered(size);
		const Image mirror = IP::Mirror(src);
		const Image flip = IP::Flip(src);
		const Image half = IP::Rotate90(src, 2);
		const Image left = IP::Rotate90(src, -1);
		const Image right = IP::Rotate90(src, 5);
		REQUIRE(left.size() == Size{ size.y, size.x });
		REQUIRE(right.size() == left.size());
		CHECK(IP::Rotate90(src, 4) == src);
		for (int32 y = 0; y < size.y; ++y)
		{
			for (int32 x = 0; x < size.x; ++x)
			{
				CHECK(mirror[y, size.x - 1 - x] == src[y, x]);
				CHECK(flip[size.y - 1 - y, x] == src[y, x]);
				CHECK(half[size.y - 1 - y, size.x - 1 - x] == src[y, x]);
				CHECK(left[size.x - 1 - x, y] == src[y, x]);
				CHECK(right[x, size.y - 1 - y] == src[y, x]);
			}
		}
		Image inPlace = src;
		REQUIRE(IP::Rotate90(inPlace, inPlace, -2));
		CHECK(inPlace == half);
		REQUIRE(IP::Mirror(inPlace, inPlace));
		CHECK(inPlace == flip);
		REQUIRE(IP::Flip(inPlace, inPlace));
		CHECK(inPlace == src);
	}
}

TEST_CASE("ImageTransform.quarter_turn_views")
{
	Image original = Numbered({ 75, 72 });
	for (auto& c : original)
	{
		c.a = static_cast<uint8>(255 - c.b);
	}
	for (const int32 turns : { 1, -1 })
	{
		const auto check = [turns](const ImageView src, Image& target, const Point pos)
		{
			CAPTURE(turns, src.size(), pos);
			Image expected = target;
			for (int32 y = 0; y < src.height(); ++y)
			{
				for (int32 x = 0; x < src.width(); ++x)
				{
					const Point p = ((turns == 1)
						? Point{ (src.height() - 1 - y), x }
						: Point{ y, (src.width() - 1 - x) });
					expected[pos + p] = src[y, x];
				}
			}

			REQUIRE(IP::Rotate90(src, target(pos, src.height(), src.width()), turns));
			CHECK(target == expected);
		};

		Image square = Numbered({ 64, 64 });
		check(square, square, { 0, 0 });
		for (const int32 n : { 1, 2, 3, 4, 7, 8, 9, 10, 11, 31, 32, 33, 63, 64, 65, 66 })
		{
			Image atlas = original;
			check(atlas(1, 2, n), atlas, { 1, 2 });
		}

		Image other{ 43, 38, Color{ 9, 19, 29, 39 } };
		check(original(1, 2, 33, 37), other, { 3, 1 });
		Image shifted = original;
		check(shifted(1, 2, 33), shifted, { 2, 3 });

		// The same start address does not imply the same region for a rectangle.
		for (const Point pos : { Point{ 3, 1 }, Point{ 1, 2 } })
		{
			Image atlas = original;
			check(atlas(1, 2, 33, 37), atlas, pos);
		}
	}
}

TEST_CASE("ImageTransform.overlapping_views")
{
	const Image original = Numbered({ 13, 9 });
	const auto input = original(1, 2, 5, 4);
	Image atlas = original;
	const auto src = atlas(1, 2, 5, 4);
	const auto shifted = atlas(3, 1, 5, 4);

	CHECK_FALSE(IP::Rotate90(src, shifted));
	CHECK_FALSE(IP::Mirror(src, atlas));
	CHECK_FALSE(IP::Flip({}, shifted));
	CHECK(atlas == original);

	Image expected = original;
	SECTION("reflect")
	{
		REQUIRE(IP::Mirror(src, shifted));
		IP::Mirror(input).overwrite(expected, { 3, 1 });
	}
	SECTION("resize")
	{
		REQUIRE(IP::Resize(src, atlas(2, 3, 9, 6)));
		IP::Resize(input, { 9, 6 }).overwrite(expected, { 2, 3 });
	}
	SECTION("warp")
	{
		const Mat3x2 move = Mat3x2::Translate(1, -1);
		REQUIRE(IP::WarpAffine(src, shifted, move));
		IP::Clipped(input, { -1, 1, 5, 4 }).overwrite(expected, { 3, 1 });
	}
	CHECK(atlas == expected);
}

TEST_CASE("ImageTransform.resize_and_fit")
{
	CHECK(IP::FitSize({ 3, 2 }, { 4, 4 }) == Size{ 4, 3 });
	CHECK(IP::FitSize({ 1, 99 }, { 8, 5 }) == Size{ 1, 5 });
	CHECK(IP::FitSize({ 2, 1 }, { 0, 5 }) == Size{ 0, 0 });
	const Image pattern = Numbered({ 13, 7 });
	CHECK(IP::Fit(pattern, { 5, 4 }) == IP::Resize(pattern, { 5, 3 }));
	CHECK(IP::Resize(pattern, { 0, 1 }).isEmpty());
	CHECK(IP::Resize(ImageView{}, { 1, 1 }).isEmpty());

	const Image tile = pattern(1, 2, 7, 5).cloned();
	const Image scaled = IP::Resize(tile, { 3, 4 });
	Image expected{ 9, 6, Color{ 77 } };
	Image atlas = expected;
	scaled.overwrite(expected, { 5, 1 });
	REQUIRE(IP::Resize(pattern(1, 2, 7, 5), atlas(5, 1, 3, 4)));
	CHECK(atlas == expected);

	Image straight{ 2, 1, Color{ 0, 0, 255, 0 } };
	straight[0, 0] = Color{ 255, 0, 0 };
	const Image result = IP::Resize(straight, { 1, 1 }, IsAlphaPremultiplied::No);
	REQUIRE(result.size() == Size{ 1, 1 });
	CHECK(result[0, 0].r == 255);
	CHECK(result[0, 0].b == 0);
	CHECK(((result[0, 0].a == 127) || (result[0, 0].a == 128)));
	CHECK(IP::Resize(ImageView{ straight }, { 1, 1 }, IsAlphaPremultiplied::No) == result);
	CHECK(IP::Resize(Image{ straight }, { 1, 1 }, IsAlphaPremultiplied::No) == result);
	CHECK(IP::Resize(straight, straight.size(), IsAlphaPremultiplied::No) == straight);
}

TEST_CASE("ImageTransform.resize_channels")
{
	// Filter lobes around dark and light neighbors can overshoot alpha.
	Image src{ 4, 1, Color{ 255 } };
	src[0, 1] = Color{ 0 };
	src[0, 3] = Color{ 0, 0 };
	const Image independent = IP::ResizeChannels(src, { 16, 1 });
	const Image premultiplied = IP::Resize(src, { 16, 1 });
	REQUIRE(independent.size() == Size{ 16, 1 });
	REQUIRE(premultiplied.size() == independent.size());
	for (int32 x = 0; x < 16; ++x)
	{
		const Color c = independent[0, x];
		CHECK(premultiplied[0, x] == Color{ Min(c.r, c.a), c.a });
	}

	const Color packed{ 255, 97, 129, 0 };
	const Image tile{ 4, 2, packed };
	Image atlas{ 7, 6, Color{ 0 } };
	REQUIRE(IP::ResizeChannels(tile, atlas(1, 3, 5, 2)));
	CHECK(atlas(1, 3, 5, 2).cloned() == Image{ 5, 2, packed });
	CHECK(atlas[3, 0] == Color{ 0 });
	CHECK(atlas[3, 6] == Color{ 0 });
}

TEST_CASE("ImageTransform.warp")
{
	const Image src = Numbered({ 3, 3 });
	CHECK(IP::WarpAffine(src, { 3, 3 }, Mat3x2::Identity()) == src);
	CHECK(IP::WarpPerspective(src, { 3, 3 }, Mat3x3::Identity()) == src);
	CHECK(IP::Rotate(src, Math::HalfPi) == IP::Rotate90(src));
	Image dst = src;
	CHECK_FALSE(IP::WarpAffine(src, dst, Mat3x2::Scale(0)));
	CHECK_FALSE(IP::WarpPerspective(src, dst, Mat3x3{ Mat3x2::Scale(0) }));
	CHECK_FALSE(IP::Rotate(src, dst(0, 0, 2), 0.0));
	CHECK(dst == src);

	// Forward map (x, y) -> (x, y) / (1 + 2x). The inverse has a pole at x = 0.5.
	const Mat3x3 projective{ 1, 0, 2, 0, 1, 0, 0, 0, 1 };
	REQUIRE(IP::WarpPerspective(src, dst, projective, ImageBorder::Repeat));
	CHECK(dst[0, 0] == Color{ 0, 0 });
	CHECK(dst[0, 1] == IP::SamplePixel(src, { -0.75, -0.25 }, ImageBorder::Repeat).toColor());

	Image edge{ 2, 1, Color{ 32, 128, 255, 0 } };
	edge[0, 0] = Color{ 0, 255, 0 };
	REQUIRE(IP::WarpAffine(edge, edge, Mat3x2::Translate(0.5, 0), ImageBorder::Transparent, IsAlphaPremultiplied::No));
	CHECK(edge == Image{ 2, 1, Color{ 0, 255, 0, 128 } });
}

TEST_CASE("ImageTransform.benchmark.rotate90", "[.benchmark]")
{
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;
	for (const Size size : { Size{ 64, 64 }, Size{ 1024, 1024 }, Size{ 1920, 1080 }, Size{ 2048, 2048 } })
	{
		const Image src = Numbered(size);
		Image dst{ size.y, size.x };
		std::ostringstream report;
		Bench bench;
		bench.title(std::to_string(size.x) + "x" + std::to_string(size.y))
			.unit("pixel").batch(src.pixelCount()).epochs(9)
			.minEpochTime(std::chrono::milliseconds(2)).warmup(1)
			.performanceCounters(false).output(&report);
		bench.run("90/new", [&] { doNotOptimizeAway(IP::Rotate90(src)); });
		bench.run("90/reuse", [&] { doNotOptimizeAway(IP::Rotate90(src, dst)); });
		bench.run("270/new", [&] { doNotOptimizeAway(IP::Rotate90(src, -1)); });
		bench.run("270/reuse", [&] { doNotOptimizeAway(IP::Rotate90(src, dst, -1)); });
		if (size.x == size.y)
		{
			bench.run("90/in place", [&] { doNotOptimizeAway(IP::Rotate90(dst, dst)); });
			bench.run("270/in place", [&] { doNotOptimizeAway(IP::Rotate90(dst, dst, -1)); });
		}

		const auto input = src(1, 1, size.x - 3, size.y - 3);
		const auto output = dst(1, 1, input.height(), input.width());
		bench.batch(input.pixelCount());
		bench.run("90/ROI", [&] { doNotOptimizeAway(IP::Rotate90(input, output)); });
		bench.run("270/ROI", [&] { doNotOptimizeAway(IP::Rotate90(input, output, -1)); });
		if (size.x == size.y)
		{
			bench.run("90/ROI in place", [&] { doNotOptimizeAway(IP::Rotate90(output, output)); });
			bench.run("270/ROI in place", [&] { doNotOptimizeAway(IP::Rotate90(output, output, -1)); });
		}
		std::cout << report.str();
	}
}
