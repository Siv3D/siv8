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

# include "ImageDrawingTestHelper.hpp"

using namespace s3d::ImageDrawingTest;

static_assert(std::is_convertible_v<Image&, ImagePaintTarget>);
static_assert(std::is_convertible_v<MutableImageView, ImagePaintTarget>);
static_assert(!std::is_convertible_v<ImageView, ImagePaintTarget>);
static_assert(!std::is_convertible_v<Image&&, MutableImageView>);
static_assert(std::is_trivially_copyable_v<ImagePaintTarget>);
static_assert(!std::is_constructible_v<ImagePaintTarget, const Image&>);
static_assert(!std::is_constructible_v<ImagePaintTarget, Image&&>);
static_assert(!std::is_constructible_v<ImagePaintTarget, Image&, decltype(PremultiplyAlpha::No)>);
static_assert(!std::is_convertible_v<ImagePaintTarget, Image&>);

TEST_CASE("ImagePaintTarget.default_and_explicit_destinations")
{
	const Color ink{ 255, 0, 0, 128 }, blue{ 0, 0, 255, 128 };
	Image image{ 2, 1, Color{ 0, 0 } };
	ImageDraw::Fill(image, Rect{ 2, 1 }, blue);
	CHECK_THAT(image, ImageEquals(Image{ 2, 1, Color{ 0, 0, 128, 128 } }));
	const ImagePaintTarget target = image;
	CHECK(target.view().data() == image.data());
	CHECK(target.isAlphaPremultiplied() == IsAlphaPremultiplied::Yes);
	CHECK(target.blendMode() == ImagePixel::BlendMode::SourceOverPremultipliedDst);
	Point{ 0, 0 }.paint(image, ink);
	Rect{ 1, 0, 1, 1 }.paint(target, ink);
	CHECK_THAT(image, ImageEquals(Image{ 2, 1, Color{ 128, 0, 64, 192 } }));

	Image png{ 2, 1, Color{ 0, 0 } };
	ImageDraw::Fill(png, Rect{ 2, 1 }, blue, ImagePixel::BlendMode::SourceOverStraightDst);
	CHECK_THAT(png, ImageEquals(Image{ 2, 1, blue }));
	const ImagePaintTarget straight{ png, IsAlphaPremultiplied::No };
	CHECK(straight.isAlphaPremultiplied() == IsAlphaPremultiplied::No);
	CHECK(straight.blendMode() == ImagePixel::BlendMode::SourceOverStraightDst);
	Point{ 0, 0 }.paint({ png, IsAlphaPremultiplied::No }, ink);
	Rect{ 1, 0, 1, 1 }.paint(straight, ink);
	CHECK_THAT(png, ImageEquals(Image{ 2, 1, Color{ 170, 0, 85, 192 } }));

	const Blob encoded = png.encodePNG(IsAlphaPremultiplied::No);
	const Image decoded{ MemoryReader{ encoded }, PremultiplyAlpha::No };
	CHECK_THAT(decoded, ImageEquals(png));
}

TEST_CASE("ImagePaintTarget.recreate_after_resize")
{
	Image image;
	ImagePaintTarget target = image;
	CHECK(target.view().isEmpty());
	image.resize(5, 3, Color{ 0, 0 });
	target = image;
	REQUIRE(target.view().size() == image.size());
	Point{ 4, 2 }.paint(target, Color{ 255, 128 });
	CHECK(image[2][4] == Color{ 128, 128 });
	image.clear();
	target = image;
	CHECK(target.view().isEmpty());
}

TEST_CASE("ImagePaintTarget.local_coordinates_and_empty_views")
{
	const Color ink{ 255, 0, 0, 128 };
	const Rect region{ 3, 1, 2, 2 };
	Image atlas{ 7, 4, Palette::Blue };
	atlas(region).fill(Color{ 0, 0 });
	const ImagePaintTarget target = atlas(region);
	CHECK(target.view().data() == &atlas[1][3]);
	CHECK(target.view().bytesPerRow() == atlas.bytesPerRow());
	Point{ 0, 0 }.paint(target, ink);
	Rect{ -1, 1, 2, 3 }.overwrite(atlas(region), ink.premultiplied());
	ImageDraw::Fill(atlas(region), Rect{ 1, 1, 2, 2 }, ink);
	Point{ -1, 0 }.paint(target, ink);
	Point{ 2, 1 }.overwrite(atlas(region), ink);
	Point{ 0, 2 }.paint(target, ink);
	Point{ 0, -1 }.overwrite(atlas(region), ink);
	const auto empty = atlas(7, 4, 1, 1);
	Circle{ 0, 0, 5 }.paint(empty, ink);
	Rect{ 1, 1 }.overwrite(empty, ink);
	Point{ 0, 0 }.paint({ atlas(4, 1, 1, 1), IsAlphaPremultiplied::No }, ink);

	Image expected{ atlas.size(), Palette::Blue };
	expected[1][3] = expected[2][3] = expected[2][4] = Color{ 128, 0, 0, 128 };
	expected[1][4] = ink;
	CHECK_THAT(atlas, ImageEquals(expected));
}

TEST_CASE("ImagePaintTarget.white_edges_survive_warp_and_compositing")
{
	const RoundRect shape{ 8.5, 8.5, 46, 46, 12 };
	Image icon{ 64, 64, Color{ 0, 0 } };
	Image straight = icon;
	shape.paint(icon, Palette::White);
	shape.paint({ straight, IsAlphaPremultiplied::No }, Palette::White);
	const uint8 edgeAlpha = icon[8][32].a;
	REQUIRE((0 < edgeAlpha && edgeAlpha < 255));
	CHECK(icon[8][32] == Color{ edgeAlpha, edgeAlpha });
	CHECK(straight[8][32] == Color{ 255, edgeAlpha });
	straight.premultiplyAlpha();
	CHECK_THAT(icon, ImageEquals(straight));

	const Image shifted = ImageProcessing::WarpAffine(icon, icon.size(), Mat3x2::Translate(0.5, 0.5));
	REQUIRE(shifted.size() == icon.size());
	const uint8 shiftedAlpha = shifted[8][32].a;
	REQUIRE((0 < shiftedAlpha && shiftedAlpha < edgeAlpha));
	Image dark{ icon.size(), Palette::Black }, light{ icon.size(), Palette::White };
	ImageProcessing::SourceOver(shifted, dark);
	ImageProcessing::SourceOver(shifted, light);
	CHECK(dark[8][32] == Color{ shiftedAlpha });
	CHECK(dark[32][32] == Palette::White);
	CHECK_THAT(light, ImageEquals(Image{ icon.size(), Palette::White }));
}

TEST_CASE("ImagePaintTarget.opaque_destinations_match_both_storage_modes")
{
	const Circle shape{ 9.25, 10.5, 7.25 };
	const Color ink{ 13, 147, 215, 128 };
	Image premultiplied{ 20, 20, Color{ 80, 99, 120 } };
	Image straight = premultiplied, opaque = premultiplied;
	shape.paint(premultiplied, ink);
	shape.paint({ straight, IsAlphaPremultiplied::No }, ink);
	const ImagePaintTarget target{ opaque };
	ImageDraw::Fill(target.view(), shape, ink, target.blendMode(), EnableAntialiasing::Yes, ImageDraw::DstAlpha::AssumeOpaque);
	CHECK_THAT(premultiplied, ImageEquals(straight));
	CHECK_THAT(opaque, ImageEquals(straight));
}

TEST_CASE("ImagePaintTarget.premultiplied_pixel_and_row_rounding")
{
	constexpr auto mode = ImagePixel::BlendMode::SourceOverPremultipliedDst;
	// Only the destination is premultiplied.
	constexpr Color red{ 255, 0, 0, 128 }, blue{ 0, 0, 128, 128 };
	static_assert(ImagePixel::SourceOverPremultipliedDst(red, blue) == Color{ 128, 0, 64, 192 });
	static_assert(ImagePixel::SourceOverPremultipliedDstWithCoverage(red, blue, 128) == Color{ 64, 0, 96, 160 });
	static_assert(noexcept(ImagePixel::SourceOverPremultipliedDst(red, blue)));
	static_assert(noexcept(ImagePixel::SourceOverPremultipliedDstWithCoverage(red, blue, 128)));
	// Rounding the two contributions separately would produce 2 in the red channel.
	static_assert(ImagePixel::Apply(mode, Color{ 1, 0, 0, 128 }, Color{ 2, 0, 0, 128 }) == Color{ 1, 0, 0, 192 });

	constexpr size_t width = 256, height = 2, stride = width + 1, coverageStride = width + 2;
	std::array<uint8, coverageStride * height> coverage{};
	for (size_t i = 0; i < width; ++i)
	{
		coverage[i] = static_cast<uint8>(i);
		coverage[i + coverageStride] = static_cast<uint8>(255 - i);
	}

	const Image initial = PremultipliedBackground({ stride, height });
	for (const uint32 alpha : { 0u, 1u, 127u, 128u, 254u, 255u })
	{
		CAPTURE(alpha);
		const Color ink{ 255, 63, 171, alpha };
		Image expectedFull = initial, expectedPartial = initial;
		Image full = initial, partial = initial, appliedFull = initial, appliedPartial = initial;
		for (size_t y = 0; y < height; ++y)
		{
			const uint8* row = coverage.data() + y * coverageStride;
			ImagePixel::SourceOverPremultipliedDst(ink, full.data() + y * stride, width);
			ImagePixel::SourceOverPremultipliedDstWithCoverage(ink, partial.data() + y * stride, row, width);
			ImagePixel::Apply(mode, ink, appliedFull.data() + y * stride, width);
			ImagePixel::ApplyWithCoverage(mode, ink, appliedPartial.data() + y * stride, row, width);
			for (size_t x = 0; x < width; ++x)
			{
				const uint8 c = row[x];
				const Color dst = initial[y][x];
				expectedFull[y][x] = Composite(ink, dst, 255, true, IsAlphaPremultiplied::Yes);
				expectedPartial[y][x] = Composite(ink, dst, c, true, IsAlphaPremultiplied::Yes);
				CHECK(ImagePixel::SourceOverPremultipliedDst(ink, dst) == expectedFull[y][x]);
				CHECK(ImagePixel::SourceOverPremultipliedDstWithCoverage(ink, dst, c) == expectedPartial[y][x]);
				CHECK(ImagePixel::Apply(mode, ink, dst) == expectedFull[y][x]);
				CHECK(ImagePixel::ApplyWithCoverage(mode, ink, dst, c) == expectedPartial[y][x]);
			}
		}
		CHECK_THAT(full, ImageEquals(expectedFull));
		CHECK_THAT(partial, ImageEquals(expectedPartial));
		CHECK_THAT(appliedFull, ImageEquals(expectedFull));
		CHECK_THAT(appliedPartial, ImageEquals(expectedPartial));

		full = partial = appliedFull = appliedPartial = initial;
		ImagePixel::SourceOverPremultipliedDstRows(ink, full.data(), width, height, stride);
		ImagePixel::SourceOverPremultipliedDstWithCoverageRows(ink, partial.data(), coverage.data(), width, height, stride, coverageStride);
		ImagePixel::ApplyRows(mode, ink, appliedFull.data(), width, height, stride);
		ImagePixel::ApplyWithCoverageRows(mode, ink, appliedPartial.data(), coverage.data(), width, height, stride, coverageStride);
		CHECK_THAT(full, ImageEquals(expectedFull));
		CHECK_THAT(partial, ImageEquals(expectedPartial));
		CHECK_THAT(appliedFull, ImageEquals(expectedFull));
		CHECK_THAT(appliedPartial, ImageEquals(expectedPartial));
	}
}

TEST_CASE("ImagePaintTarget.premultiplied_empty_ranges_and_null_pointers")
{
	constexpr Color ink{ 255, 0, 0, 128 }, initial{ 0, 0, 128, 128 };
	constexpr uint8 coverage = 255;
	Color dst = initial;
	static_assert(noexcept(ImagePixel::SourceOverPremultipliedDst(ink, &dst, 1)));
	static_assert(noexcept(ImagePixel::SourceOverPremultipliedDstWithCoverage(ink, &dst, &coverage, 1)));
	static_assert(noexcept(ImagePixel::SourceOverPremultipliedDstRows(ink, &dst, 1, 1, 1)));
	static_assert(noexcept(ImagePixel::SourceOverPremultipliedDstWithCoverageRows(ink, &dst, &coverage, 1, 1, 1, 1)));

	ImagePixel::SourceOverPremultipliedDst(ink, nullptr, 1);
	ImagePixel::SourceOverPremultipliedDst(ink, &dst, 0);
	ImagePixel::SourceOverPremultipliedDstWithCoverage(ink, nullptr, &coverage, 1);
	ImagePixel::SourceOverPremultipliedDstWithCoverage(ink, &dst, nullptr, 1);
	ImagePixel::SourceOverPremultipliedDstWithCoverage(ink, &dst, &coverage, 0);
	ImagePixel::SourceOverPremultipliedDstRows(ink, nullptr, 1, 1, 1);
	ImagePixel::SourceOverPremultipliedDstWithCoverageRows(ink, nullptr, &coverage, 1, 1, 1, 1);
	ImagePixel::SourceOverPremultipliedDstWithCoverageRows(ink, &dst, nullptr, 1, 1, 1, 1);
	for (const Size size : { Size{ 0, 1 }, Size{ 1, 0 } })
	{
		ImagePixel::SourceOverPremultipliedDstRows(ink, &dst, size.x, size.y, 1);
		ImagePixel::SourceOverPremultipliedDstWithCoverageRows(ink, &dst, &coverage, size.x, size.y, 1, 1);
	}
	CHECK(dst == initial);
}
