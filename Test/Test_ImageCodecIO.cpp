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

TEST_CASE("ImageCodecIO.short_write")
{
	const Image image{ 3, 2, Color{ 40, 80, 120 } };
	const auto check = [&](const IImageEncoder& encoder)
	{
		CAPTURE(encoder.name());
		const Blob expected = encoder.encode(image);
		REQUIRE(expected);

		const int64 total = expected.ssize();
		for (const int64 limit : { int64{ 0 }, int64{ 1 }, (total - 1) })
		{
			CAPTURE(limit);
			Test::LimitedWriter writer{ limit };
			CHECK_FALSE(encoder.encode(image, writer));
			CHECK(writer.shortWrites == 1);
			CHECK(writer.size() == limit);
		}

		Test::LimitedWriter writer{ expected.ssize() };
		CHECK(encoder.encode(image, writer));
		CHECK(writer.getBlob() == expected);
	};

	check(BMPEncoder{});
	check(TGAEncoder{});
	check(JPEGEncoder{});
	check(PNGEncoder{});
	check(PPMEncoder{});
}

TEST_CASE("ImageCodecIO.chunked_embedded_image")
{
	Image image{ 3, 2, Color{ 40, 80, 120 } };
	image[0][1] = Color{ 255, 0, 0 };

	const auto check = [&](const IImageEncoder& encoder, const IImageDecoder& decoder)
	{
		CAPTURE(encoder.name());
		const Blob encoded = encoder.encode(image);
		REQUIRE(encoded);
		Blob packed{ "PACK", 4 };
		packed.append(encoded);
		auto reader = std::make_unique<Test::ChunkedReader>(packed, packed.ssize());
		REQUIRE(reader->setPos(4) == 4);
		const auto info = decoder.getImageInfo(*reader, {});
		REQUIRE(info);
		CHECK(info->size == image.size());
		CHECK(reader->getPos() == 4);

		const Image decoded = decoder.decode(std::move(reader), {}, PremultiplyAlpha::No);
		REQUIRE(decoded.size() == image.size());
		if (encoder.imageFormat() == ImageFormat::JPEG)
		{
			const auto reference = decoder.decode(std::make_unique<MemoryReader>(encoded), {}, PremultiplyAlpha::No);
			CHECK(decoded == reference);
		}
		else
		{
			CHECK(decoded == image);
		}

		auto stopped = std::make_unique<Test::ChunkedReader>(encoded, 5);
		CHECK_FALSE(decoder.getImageInfo(*stopped, {}));
		CHECK_FALSE(decoder.decode(std::move(stopped), {}, PremultiplyAlpha::No));
	};

	check(BMPEncoder{}, BMPDecoder{});
	check(TGAEncoder{}, TGADecoder{});
	check(JPEGEncoder{}, JPEGDecoder{});
	check(PNGEncoder{}, PNGDecoder{});
	check(PPMEncoder{}, PPMDecoder{});
}

TEST_CASE("ImageCodecIO.incomplete_pixel_data")
{
	const Image image{ 2, 2, Color{ 40, 80, 120 } };
	const auto check = [&](const IImageEncoder& encoder, const IImageDecoder& decoder)
	{
		CAPTURE(encoder.name());
		const Blob encoded = encoder.encode(image);
		REQUIRE(encoded);
		auto stopped = std::make_unique<Test::ChunkedReader>(encoded, (encoded.ssize() - 1));
		CHECK_FALSE(decoder.decode(std::move(stopped), {}, PremultiplyAlpha::No));
	};

	check(BMPEncoder{}, BMPDecoder{});
	check(TGAEncoder{}, TGADecoder{});
	check(JPEGEncoder{}, JPEGDecoder{});
	check(PPMEncoder{}, PPMDecoder{});
}

TEST_CASE("ImageCodecIO.embedded_bmp_with_gap_before_pixels")
{
	const Image image{ 3, 2, Color{ 40, 80, 120 } };
	Blob bmp = BMPEncoder{}.encode(image);
	constexpr size_t headerSize = 54;
	REQUIRE(bmp.size() > headerSize);

	// Increase bfSize and bfOffBits to include an extra byte after the header.
	bmp[2] = static_cast<Byte>(bmp.size() + 1);
	bmp[10] = static_cast<Byte>(headerSize + 1);
	Blob packed{ "PACK", 4 };
	packed.append(bmp.data(), headerSize);
	packed.append(".", 1);
	packed.append((bmp.data() + headerSize), (bmp.size() - headerSize));

	auto reader = std::make_unique<MemoryReader>(std::move(packed));
	REQUIRE(reader->setPos(4) == 4);
	CHECK(BMPDecoder{}.decode(std::move(reader), {}, PremultiplyAlpha::No) == image);
}

TEST_CASE("ImageCodecIO.JPEG.minimumQualityAndMarkerPadding")
{
	const Image image{ 4, 3, Color{ 123, 45, 67 } };
	const Blob encoded = JPEGEncoder{}.encode(image, 0);
	REQUIRE(encoded.size() > 2);
	Blob padded{ encoded.data(), 2 };
	const uint8 fill = 0xFF;
	padded.append(&fill, 1);
	padded.append(encoded.data() + 2, encoded.size() - 2);
	MemoryViewReader reader{ padded.data(), padded.size() };
	const auto info = JPEGDecoder{}.getImageInfo(reader);
	REQUIRE(info);
	CHECK(info->size == image.size());
	CHECK(reader.getPos() == 0);
}

TEST_CASE("ImageCodecIO.SVG.embedded")
{
	constexpr std::string_view svg = R"(PACK<svg xmlns="http://www.w3.org/2000/svg" width="3" height="2"><rect width="3" height="2"/></svg>)";
	auto reader = std::make_unique<Test::ChunkedReader>(svg);
	REQUIRE(reader->setPos(4) == 4);
	const auto info = SVGDecoder{}.getImageInfo(*reader);
	REQUIRE(info);
	CHECK(info->size == Size{ 3, 2 });
	CHECK(reader->getPos() == 4);
	CHECK(SVGDecoder{}.decode(std::move(reader), {}, PremultiplyAlpha::No).size() == info->size);
}

TEST_CASE("ImageCodecIO.SVG.reload_shared_document")
{
	SVG svg = SVG::Parse(U"<svg width='3' height='2'/>");
	const SVG copy = svg;
	REQUIRE(copy.size() == Size{ 3, 2 });

	SECTION("missing file")
	{
		CHECK_FALSE(svg.load(Test::OutputPath(U"svg/missing.svg")));
	}
	SECTION("empty file")
	{
		const auto path = Test::OutputPath(U"svg/empty.svg");
		REQUIRE(Blob{}.save(path));
		CHECK_FALSE(svg.load(path));
	}
	SECTION("null reader") { CHECK_FALSE(svg.load(std::unique_ptr<IReader>{})); }
	SECTION("closed reader") { CHECK_FALSE(svg.load(MemoryViewReader{})); }
	SECTION("empty reader") { CHECK_FALSE(svg.load(MemoryViewReader{ "", 0 })); }
	SECTION("reader at end")
	{
		MemoryViewReader reader{ "<svg/>", 6 };
		REQUIRE(reader.setPos(reader.size()) == reader.size());
		CHECK_FALSE(svg.load(std::move(reader)));
	}
	SECTION("incomplete read with a valid SVG prefix")
	{
		const Blob bytes{ "<svg/> ", 7 };
		CHECK_FALSE(svg.load(Test::ChunkedReader{ bytes, 6 }));
	}
	SECTION("invalid document in reader") { CHECK_FALSE(svg.load(MemoryViewReader{ "text", 4 })); }
	SECTION("invalid source") { CHECK_FALSE(svg.parse(U"not an SVG")); }
	SECTION("empty source") { CHECK_FALSE(svg.parse(std::string{})); }

	CHECK(svg.isEmpty());
	CHECK(copy.isEmpty());
	CHECK(copy.size() == Size{ 0, 0 });
	CHECK(copy.render().isEmpty());

	Test::ChunkedReader reader{ "PACK<svg width='2' height='1'><rect width='2' height='1' fill='red'/></svg>" };
	REQUIRE(reader.setPos(4) == 4);
	REQUIRE(svg.load(std::move(reader)));
	CHECK(copy.size() == Size{ 2, 1 });
	CHECK(copy.render() == Image{ 2, 1, Palette::Red });
	svg.clear();
	CHECK(copy.isEmpty());
}
