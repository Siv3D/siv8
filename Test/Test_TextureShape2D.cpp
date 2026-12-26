//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

static_assert(not std::is_constructible_v<Texture, const Shape2D&, int32, int32>);
static_assert(not std::is_constructible_v<Texture, const Shape2D&, Size, double>);

namespace
{
	[[nodiscard]]
	Image ReadMask(const Texture& texture)
	{
		REQUIRE(texture);
		const RenderTexture target{ texture.size(), texture.format() };
		RenderTextureOps::Copy(texture, target);
		Image image;
		REQUIRE(target.readAsImage(image));
		return image;
	}
}

TEST_CASE("TextureShape2D.fill_keeps_origin_and_premultiplied_white")
{
	const auto star = Shape2D::Star(13);
	const Texture texture{ star, 32 };
	CHECK(texture.hasMipmaps());
	CHECK_FALSE(texture.isSRGB());

	const Image image = ReadMask(texture);
	Image expected{ 32, 32, Color{ 0, 0 } };
	star.overwrite(expected, { 16, 16 }, Palette::White);
	REQUIRE(image == expected);
	CHECK(image[16][16] == Palette::White);
	CHECK(image[0][0] == Color{ 0, 0 });
	CHECK(std::ranges::any_of(image, [](Color c) { return (0 < c.a) && (c.a < 255); }));
	CHECK(std::ranges::all_of(image, [](Color c) { return (c.r == c.a) && (c.g == c.a) && (c.b == c.a); }));

	// Copy preserves encoded bytes. Only RGB carries the sRGB transfer function.
	const Texture srgb{ star, 32, TextureDesc::NoMipmapSRGB };
	REQUIRE(srgb.isSRGB());
	for (auto& pixel : expected)
	{
		pixel = Color{ pixel.a, pixel.a }.linearToSRGB().toColor();
	}
	CHECK(ReadMask(srgb) == expected);
}

TEST_CASE("TextureShape2D.frames_and_clipped_odd_canvas")
{
	const auto shape = Shape2D::Rhombus(22, 28, { 1, -1 });
	const Size size{ 17, 33 };
	Image fill{ size, Color{ 0, 0 } };
	shape.overwrite(fill, { 8.5, 16.5 }, Palette::White);
	const Texture clipped{ shape, size, TextureDesc::NoMipmap };
	CHECK_FALSE(clipped.hasMipmaps());
	CHECK(ReadMask(clipped) == fill);

	const Texture frame{ shape, size, Arg::thickness = 2.5, TextureDesc::NoMipmap };
	CHECK_FALSE(frame.hasMipmaps());
	Image expected{ size, Color{ 0, 0 } };
	shape.overwriteFrame(expected, { 8.5, 16.5 }, 2.5, Palette::White);
	const Image image = ReadMask(frame);
	REQUIRE(image == expected);
	CHECK(image[16][8] == Color{ 0, 0 });
	CHECK(std::ranges::any_of(image, [](Color c) { return c.a == 255; }));

	const Texture square{ shape, 32, Arg::thickness = 4 };
	CHECK(square.hasMipmaps());
	Image squareFrame{ 32, 32, Color{ 0, 0 } };
	shape.overwriteFrame(squareFrame, { 16, 16 }, 4, Palette::White);
	CHECK(ReadMask(square) == squareFrame);
}

TEST_CASE("TextureShape2D.empty_mask_and_invalid_size")
{
	const auto shape = Shape2D::Star(6);
	const Image transparent{ 16, 16, Color{ 0, 0 } };
	CHECK(ReadMask(Texture{ Shape2D{}, 16 }) == transparent);
	CHECK(ReadMask(Texture{ shape, 16, Arg::thickness = 0 }) == transparent);
	CHECK(ReadMask(Texture{ shape, 16, Arg::thickness = -1.0 }) == transparent);
	CHECK_FALSE(Texture{ shape, 0 });
	CHECK_FALSE(Texture{ shape, Size{ 12, -1 }, Arg::thickness = 2 });
}
