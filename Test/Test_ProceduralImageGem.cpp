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
# include <Siv3D/ProceduralImageGem.hpp>

namespace PI = s3d::ProceduralImage::v1;

TEST_CASE("ProceduralImage.gem_dimensions_and_rectangular_view")
{
	CHECK_FALSE(PI::Gem(-1));
	CHECK_FALSE(PI::Gem(0));
	CHECK_FALSE(PI::Gem(Image::MaxWidth + 1));
	CHECK_FALSE(PI::Gem(MutableImageView{}));
	CHECK(PI::Gem(1).size() == Size{ 1, 1 });

	const Color guard{ 255, 0, 255, 0 };
	Image atlas{ 64, 52, guard };
	for (const Size size : { Size{ 47, 19 }, Size{ 19, 41 } })
	{
		const auto cell = atlas(7, 5, size);
		Image expected{ size, Palette::Yellow };
		REQUIRE(PI::Gem(cell));
		REQUIRE(PI::Gem(expected));
		CHECK(cell.cloned() == expected);
		CHECK(cell[0, 0] == Color{ 0, 0 });
		CHECK(cell[size.y / 2, size.x / 2].a == 255);
		const auto bounds = ImageProcessing::AlphaBounds(cell);
		REQUIRE(bounds);
		CHECK(bounds->w > (size.x * 3 / 4));
		CHECK(bounds->h > (size.y * 3 / 4));
		cell.fill(guard);
		CHECK(std::ranges::all_of(atlas, [=](Color c) { return (c == guard); }));
	}
}

TEST_CASE("ProceduralImage.gem_fast_preserves_coverage_for_all_shapes")
{
	const DefaultRNG saved = GetDefaultRNG();
	const auto premultiplied = [](Color c)
	{
		return (c.r <= c.a) && (c.g <= c.a) && (c.b <= c.a) && (c.a <= 128);
	};
	for (const auto shape : { PI::GemShape::Round, PI::GemShape::Oval, PI::GemShape::Rough,
		PI::GemShape::Sliver, PI::GemShape::Grain, PI::GemShape::Chips })
	{
		CAPTURE(shape);
		PI::GemOptions options{ .color = ColorF{ 0.18, 0.5, 0.92, 0.5 }, .shape = shape, .seed = 3 };
		const Image high = PI::Gem(23, options);
		Image dst{ 23, Palette::Red };
		REQUIRE(PI::Gem(dst, options));
		CHECK(dst == high);
		CHECK(std::ranges::any_of(high, [](Color c) { return (c.a == 128); }));
		CHECK(std::ranges::any_of(high, [](Color c) { return (0 < c.a) && (c.a < 128); }));
		CHECK(std::ranges::all_of(high, premultiplied));

		options.quality = PI::GemQuality::Fast;
		dst.fill(Palette::Red);
		REQUIRE(PI::Gem(dst, options));
		CHECK(std::ranges::equal(high, dst, [](Color a, Color b) { return (a.a == b.a); }));
		CHECK(std::ranges::all_of(dst, premultiplied));
	}
	const Image rough = PI::Gem(23, { .shape = PI::GemShape::Rough, .seed = 3 });
	CHECK(rough != PI::Gem(23, { .shape = PI::GemShape::Rough, .seed = 4 }));
	CHECK(rough != PI::Gem(23, { .shape = PI::GemShape::Sliver, .seed = 3 }));
	CHECK(GetDefaultRNG() == saved);
}

TEST_CASE("ProceduralImage.gem_base_color_and_opacity")
{
	const Image white = PI::Gem(20, { .color = Palette::White });
	const Image black = PI::Gem(20, { .color = Palette::Black });
	CHECK(white != black);
	CHECK(std::ranges::equal(white, black, [](Color a, Color b)
	{
		return (a.a == b.a) && (a.r == a.g) && (a.g == a.b) && (b.r == b.g) && (b.g == b.b);
	}));
	const Image red = PI::Gem(20, { .color = ColorF{ 1, 0, 0 } });
	CHECK(std::ranges::any_of(red, [](Color c) { return (c.r > c.b); }));
	CHECK(PI::Gem(20, { .color = ColorF{ 2, -1, 0, 2 } }) == red);
	CHECK(PI::Gem(20, { .color = ColorF{ 1, 0 } }) == Image{ 20, Color{ 0, 0 } });
}
