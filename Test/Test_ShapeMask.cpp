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

namespace IP = s3d::ImageProcessing;

TEST_CASE("ShapeMask.holes_origin_and_closed_contours")
{
	const Size size{ 27, 21 };
	const Vec2 origin{ 11.5, 9.5 };
	const auto outer = RectF{ -10, -8, 20, 16 }.outer();
	const auto hole = RectF{ -3, -3, 6, 6 }.outer().reversed();
	const Polygon polygon{ outer, { hole } };
	REQUIRE(polygon);

	Image atlas{ 53, 37, Color{ 42 } };
	const auto cell = atlas(7, 9, size);
	for (const EnableAntialiasing aa : { EnableAntialiasing::No, EnableAntialiasing::Yes })
	{
		const ShapeMaskOptions fill{ .origin = origin, .antialiasing = aa };
		const ShapeMaskOptions frame{ .origin = origin, .thickness = 2.5, .antialiasing = aa };
		Image expected{ size, Color{ 0, 0 } };
		polygon.overwrite(expected, origin, Palette::White, aa);
		REQUIRE(IP::ShapeMask(polygon, cell, fill));
		CHECK(cell.cloned() == expected);
		CHECK(cell[9, 11] == Color{ 0, 0 });
		CHECK(IP::ShapeMask(polygon, size, fill) == expected);

		expected.fill(Color{ 0, 0 });
		polygon.overwriteFrame(expected, origin, 2.5, Palette::White, aa);
		REQUIRE(IP::ShapeMask(polygon, cell, frame));
		CHECK(cell.cloned() == expected);

		expected.fill(Color{ 0, 0 });
		ImageDraw::ClosedLineString(expected, outer, origin, 2.5, Palette::White, ImagePixel::BlendMode::Overwrite, aa);
		REQUIRE(IP::ShapeMask(outer, cell, frame));
		CHECK(cell.cloned() == expected);
		REQUIRE(IP::ShapeMask(outer, cell, fill));
		CHECK(cell[9, 11] == Palette::White);
	}
	REQUIRE(IP::ShapeMask(std::span<const Vec2>{}, cell));
	CHECK(cell.cloned() == Image{ size, Color{ 0, 0 } });
	CHECK(std::count(atlas.begin(), atlas.end(), Color{ 42 }) == (53 * 37 - size.area()));
	CHECK_FALSE(IP::ShapeMask(polygon, MutableImageView{}));
}

TEST_CASE("ShapeMask.star_to_texture")
{
	const SpriteSheetLayout layout{ { 64, 64 }, 2, 1, 2 };
	Image atlas{ layout.size(), Color{ 0, 0 } };
	const auto star = Shape2D::Star(22);
	const auto fill = atlas(layout.region(0));
	const auto frame = atlas(layout.region(1));
	REQUIRE(IP::ShapeMask(star, fill));
	REQUIRE(IP::ShapeMask(star, frame, { .thickness = 3 }));
	CHECK(fill[32, 32] == Palette::White);
	CHECK(frame[32, 32] == Color{ 0, 0 });
	const Image originalFrame = frame.cloned();

	Image outlined = IP::DilateAlpha(fill, 2);
	REQUIRE(IP::Tint(fill, fill, Color{ 255, 64, 120 }));
	IP::SourceOver(fill, outlined);
	REQUIRE(IP::GaussianBlur(outlined, fill, 1));
	CHECK(frame.cloned() == originalFrame);
	CHECK(fill[32, 32] == Color{ 255, 64, 120 });
	CHECK(std::ranges::all_of(atlas, [](const Color c) { return (c.r == c.a) && (c.g <= c.a) && (c.b <= c.a); }));
	CHECK(std::ranges::any_of(atlas, [](const Color c) { return (0 < c.a) && (c.a < 255); }));

	const Texture texture{ atlas, TextureDesc::NoMipmap };
	REQUIRE(texture);
	const RenderTexture target{ texture.size(), texture.format() };
	RenderTextureOps::Copy(texture, target);
	Image copy;
	REQUIRE(target.readAsImage(copy));
	CHECK(copy == atlas);
}
