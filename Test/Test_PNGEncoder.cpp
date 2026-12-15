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

# include "CodecIOTest.hpp"

static_assert(PNGFilter::Fast == (PNGFilter::None_ | PNGFilter::Sub | PNGFilter::Up));
static_assert(PNGFilter::All == (PNGFilter::Fast | PNGFilter::Avg | PNGFilter::Paeth));
static_assert(PNGFilter::Default == PNGFilter::Fast);
static_assert(PNGEncoder::DefaultCompressionLevel == 2);
static_assert(PNGEncoder::DefaultGray16CompressionLevel == 6);

TEST_CASE("PNGEncoder.rgba_defaults")
{
	const PNGEncoder encoder;
	Image image{ 32, 16, Color{ 12, 34, 56, 78 } };
	image[0][0] = Color{ 255, 128, 55, 0 };
	image[15][31] = Palette::Red;
	const Blob expected = encoder.encode(image, PNGFilter::Fast, 2);
	REQUIRE(expected);
	CHECK(encoder.encode(image) == expected);
	CHECK(image.encodePNG() == expected);
	CHECK(ImageEncoder::Encode(image, ImageFormat::PNG) == expected);
	MemoryWriter writer;
	REQUIRE(ImageEncoder::Encode(image, ImageFormat::PNG, writer));
	CHECK(writer.getBlob() == expected);

	const auto path = Test::OutputPath(U"png/default.png");
	REQUIRE(image.save(path));
	CHECK(Blob{ path } == expected);
	CHECK(Image{ path, PremultiplyAlpha::No } == image);
}

TEST_CASE("PNGEncoder.filter_and_compression_level")
{
	const PNGEncoder encoder;
	const Image image{ 48, 32, Color{ 23, 51, 94, 128 } };
	const auto path = Test::OutputPath(U"png/explicit.png");
	for (const auto [filter, level] : { std::pair{ PNGFilter::None_, 0 }, std::pair{ PNGFilter::None_, 1 },
		std::pair{ PNGFilter::All, 6 }, std::pair{ PNGFilter::Sub, 9 } })
	{
		CAPTURE(filter, level);
		const Blob bytes = encoder.encode(image, filter, level);
		REQUIRE(bytes);
		CHECK(image.encodePNG(filter, level) == bytes);
		MemoryWriter writer;
		REQUIRE(encoder.encode(image, writer, filter, level));
		CHECK(writer.getBlob() == bytes);
		REQUIRE(encoder.save(image, path, filter, level));
		CHECK(Blob{ path } == bytes);
		CHECK(Image{ path, PremultiplyAlpha::No } == image);
	}
	CHECK(image.encodePNG(PNGFilter::Sub) == encoder.encode(image, PNGFilter::Sub, 2));
	CHECK(image.encodePNG(PNGFilter::Sub, 1) != image.encodePNG(PNGFilter::None_, 1));
	CHECK(image.encodePNG(PNGFilter::Sub, 0) != image.encodePNG(PNGFilter::Sub, 9));
}

TEST_CASE("PNGEncoder.gray16_round_trip")
{
	const Grid<uint16> pixels = { { 0x0001, 0x00FF, 0x1234 }, { 0xABCD, 0xFF00, 0xFFFF } };
	const PNGEncoder encoder;
	const auto path = Test::OutputPath(U"png/gray16.png");
	REQUIRE(encoder.save(pixels, path));
	const Blob bytes = encoder.encode(pixels);
	REQUIRE(bytes);
	CHECK(bytes == encoder.encode(pixels, PNGFilter::All, 6));
	MemoryWriter writer;
	REQUIRE(encoder.encode(pixels, writer));
	CHECK(writer.getBlob() == bytes);
	CHECK(Blob{ path } == bytes);
	const auto decoded = PNGDecoder{}.decodeGray16(path);
	REQUIRE(decoded.size() == pixels.size());
	CHECK(decoded == pixels);

	const Blob uncompressed = encoder.encode(pixels, PNGFilter::None_, 0);
	REQUIRE(uncompressed);
	CHECK(PNGDecoder{}.decodeGray16(std::make_unique<MemoryReader>(uncompressed)) == pixels);
}

TEST_CASE("PNGEncoder.invalid_input_does_not_write")
{
	const PNGEncoder encoder;
	const Image image{ 2, 3, Palette::Red };
	const Grid<uint16> gray{ { 0x1234 } };
	const auto path = Test::OutputPath(U"png/preserve.png");
	const Blob original = image.encodePNG();
	REQUIRE(original.save(path));
	MemoryWriter writer;
	for (const int32 level : { -1, 10 })
	{
		CAPTURE(level);
		CHECK_FALSE(image.encodePNG(PNGFilter::Fast, level));
		CHECK_FALSE(encoder.encode(image, writer, PNGFilter::Fast, level));
		CHECK_FALSE(encoder.save(image, path, PNGFilter::Fast, level));
		CHECK_FALSE(encoder.encode(gray, PNGFilter::All, level));
		CHECK_FALSE(encoder.encode(gray, writer, PNGFilter::All, level));
		CHECK_FALSE(encoder.save(gray, path, PNGFilter::All, level));
	}
	CHECK_FALSE(encoder.save(Image{}, path));
	CHECK_FALSE(encoder.save(Grid<uint16>{}, path));
	CHECK(writer.size() == 0);
	CHECK(Blob{ path } == original);
}
