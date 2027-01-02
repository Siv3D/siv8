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
# include "../Siv3D/src/Siv3D/Clipboard/IClipboard.hpp"
# include <array>

TEST_CASE("ImageCodecIO.clipboard_white_background")
{
	static_assert(requires (const Image& image, ImageView view, MutableImageView writable)
	{
		Clipboard::SetImage(image);
		Clipboard::SetImage(view);
		Clipboard::SetImage(writable, IsAlphaPremultiplied::No);
		Clipboard::SetImage(Image{});
	});

	// Exercise the Windows fallback format without changing the system clipboard.
	Image source{ 4, 2, Color{ 255, 0, 255 } };
	source[0][1] = Color{ 255, 128, 0, 128 };
	source[0][2] = Color{ 1, 2, 3 };
	source[1][1] = Color{ 10, 20, 30, 0 };
	source[1][2] = Color{ 0, 255, 0, 64 };
	const auto view = source(1, 0, 2, 2);
	constexpr std::array<uint8, 16> expected = {
		127, 191, 255, 3, 2, 1, 0, 0,
		255, 255, 255, 191, 255, 191, 0, 0
	};
	std::array<uint8, 16> actual;
	actual.fill(42);
	s3d::detail::WriteClipboardDIB24(view, IsAlphaPremultiplied::No, actual.data(), 8);
	CHECK(actual == expected);
	source.premultiplyAlpha();
	actual.fill(42);
	s3d::detail::WriteClipboardDIB24(view, IsAlphaPremultiplied::Yes, actual.data(), 8);
	CHECK(actual == expected);
}

TEST_CASE("ImageCodecIO.still_alpha_and_strided_rows")
{
	Image atlas{ 7, 5, Palette::Purple };
	const auto cell = atlas(2, 1, 4, 4);
	cell.fill(Color{ 0, 0 });
	Circle{ 2, 2, 1.75 }.paint(cell, Color{ 255, 96, 32, 160 });
	cell[0, 0] = Color{ 0, 0 };
	cell[3, 3] = Color{ 1, 0, 1, 1 };
	const Image pma = cell.cloned();
	Image straight = pma;
	straight.unpremultiplyAlpha();
	straight[0, 0] = Color{ 9, 10, 11, 0 };

	for (const ImageFormat format : { ImageFormat::PNG, ImageFormat::WebP, ImageFormat::TIFF, ImageFormat::TGA })
	{
		CAPTURE(format);
		const Blob encoded = ImageEncoder::Encode(cell, format);
		REQUIRE(encoded);
		CHECK(Image{ MemoryReader{ encoded }, PremultiplyAlpha::Yes, format } == pma);
		const Blob raw = ImageEncoder::Encode(straight, format, IsAlphaPremultiplied::No);
		REQUIRE(raw);
		CHECK(Image{ MemoryReader{ raw }, PremultiplyAlpha::No, format } == straight);
		MemoryWriter writer;
		REQUIRE(ImageEncoder::Encode(cell, format, writer));
		CHECK(writer.getBlob() == encoded);
	}
	CHECK(cell.cloned() == pma);
	CHECK(atlas[4, 6] == Palette::Purple);
	CHECK(straight.encodePNG(IsAlphaPremultiplied::No) == PNGEncoder{}.encode(straight, IsAlphaPremultiplied::No));
	const auto path = Test::OutputPath(U"image-codec/alpha.png");
	REQUIRE(straight.save(path, IsAlphaPremultiplied::No));
	CHECK(Image{ path, PremultiplyAlpha::No } == straight);
	REQUIRE(Image{ path }.save(path));
	CHECK(Image{ path } == pma);
}

TEST_CASE("ImageCodecIO.strided_encoders")
{
	const Image atlas{ 11, 9, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ x * 20, y * 20, x + y, 160 }.premultiplied();
	} };
	const ImageView view = atlas(3, 1, 8, 8);
	const Image copy = view.cloned();
	for (const auto format : { ImageFormat::BMP, ImageFormat::JPEG, ImageFormat::PPM, ImageFormat::BCn, ImageFormat::GIF })
	{
		CAPTURE(format);
		const Blob expected = ImageEncoder::Encode(copy, format);
		REQUIRE(expected);
		CHECK(ImageEncoder::Encode(view, format) == expected);
	}
	for (const auto format : { PPMType::P4, PPMType::P5, PPMType::P6 })
	{
		CHECK(PPMEncoder{}.encode(view, format) == PPMEncoder{}.encode(copy, format));
	}
	CHECK(WebPEncoder{}.encodeLossy(view) == WebPEncoder{}.encodeLossy(copy));
}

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

TEST_CASE("ImageCodecIO.TGA.alpha")
{
	const uint8 tga[] = {
		0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 1, 0, 32, 0x28,
		55, 130, 251, 128, 40, 80, 120, 0
	};
	const TGADecoder decoder;
	const auto info = decoder.getImageInfo(MemoryViewReader{ tga, sizeof(tga) });
	REQUIRE(info);
	CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8A8);

	const Image straight = decoder.decode(std::make_unique<MemoryViewReader>(tga, sizeof(tga)), {}, PremultiplyAlpha::No);
	REQUIRE(straight.size() == Size{ 2, 1 });
	CHECK(straight[0][0] == Color{ 251, 130, 55, 128 });
	CHECK(straight[0][1] == Color{ 120, 80, 40, 0 });

	const Image pma = decoder.decode(std::make_unique<MemoryViewReader>(tga, sizeof(tga)), {}, PremultiplyAlpha::Yes);
	REQUIRE(pma.size() == straight.size());
	CHECK(pma[0][0] == straight[0][0].premultiplied());
	CHECK(pma[0][1] == Color{ 0, 0 });

	const Blob encoded = TGAEncoder{}.encode(pma);
	REQUIRE(encoded.size() == sizeof(tga));
	CHECK(encoded[17] == Byte{ 0x28 });
	CHECK(Image{ MemoryReader{ encoded }, PremultiplyAlpha::Yes, ImageFormat::TGA } == pma);
}

TEST_CASE("ImageCodecIO.TGA.strided_rows_with_opaque_prefix")
{
	Image atlas{ 21, 5, Color{ 0, 0 } };
	const auto view = atlas(1, 1, 17, 3);
	view.fill(Color{ 10, 80, 240 });
	view[1][16] = Color{ 32, 64, 128, 128 };
	view[2][7] = Color{ 0, 0 };
	view[2][15] = Color{ 1, 0, 0, 1 };
	const Image original = view.cloned();
	Image straight = original;
	straight.unpremultiplyAlpha();

	const Blob encoded = TGAEncoder{}.encode(view);
	REQUIRE(encoded);
	CHECK(Image{ MemoryReader{ encoded }, PremultiplyAlpha::No, ImageFormat::TGA } == straight);
	CHECK(view.cloned() == original);
}

TEST_CASE("ImageCodecIO.TGA.texture_path")
{
	// TGA has no leading signature. The texture loader must forward the path to the decoder.
	const FilePath path = Test::OutputPath(U"Texture/alpha.TGA");
	const Image source{ 4, 2, Color{ 180, 90, 30, 128 }.premultiplied() };
	REQUIRE(source.save(path));
	const Texture texture{ path, TextureDesc::NoMipmap };
	REQUIRE(texture);
	REQUIRE(texture.size() == source.size());

	const RenderTexture target{ texture.size(), texture.format() };
	RenderTextureOps::Copy(texture, target);
	Image actual;
	REQUIRE(target.readAsImage(actual));
	CHECK(actual == source);
}

TEST_CASE("ImageCodecIO.TGA.bgr_bottom_right_origin")
{
	const uint8 tga[] = {
		1, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 2, 0, 24, 0x10,
		'X', // Image ID
		12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1
	};
	const TGADecoder decoder;
	const auto info = decoder.getImageInfo(MemoryViewReader{ tga, sizeof(tga) });
	REQUIRE(info);
	CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8);

	const Image image = decoder.decode(std::make_unique<MemoryViewReader>(tga, sizeof(tga)), {}, PremultiplyAlpha::Yes);
	REQUIRE(image.size() == Size{ 2, 2 });
	CHECK(image[0][0] == Color{ 1, 2, 3 });
	CHECK(image[0][1] == Color{ 4, 5, 6 });
	CHECK(image[1][0] == Color{ 7, 8, 9 });
	CHECK(image[1][1] == Color{ 10, 11, 12 });
}

TEST_CASE("ImageCodecIO.BMP.top_down_rgb555")
{
	// Two rows of three 16-bit BI_RGB pixels, each followed by two bytes of padding.
	const uint8 bmp[] = {
		'B', 'M', 70, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0,
		40, 0, 0, 0, 3, 0, 0, 0, 0xFE, 0xFF, 0xFF, 0xFF, 1, 0, 16, 0,
		0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0x00, 0x7C, 0xE0, 0x03, 0x1F, 0x00, 0, 0,
		0xFF, 0x7F, 0x00, 0x80, 0x23, 0x40, 0, 0
	};
	const BMPDecoder decoder;
	const auto info = decoder.getImageInfo(MemoryViewReader{ bmp, sizeof(bmp) });
	REQUIRE(info);
	CHECK(info->size == Size{ 3, 2 });
	const Image image = decoder.decode(std::make_unique<MemoryViewReader>(bmp, sizeof(bmp)), {}, PremultiplyAlpha::Yes);
	REQUIRE(image.size() == Size{ 3, 2 });
	CHECK(image[0][0] == Color{ 255, 0, 0 });
	CHECK(image[0][1] == Color{ 0, 255, 0 });
	CHECK(image[0][2] == Color{ 0, 0, 255 });
	CHECK(image[1][0] == Color{ 255 });
	CHECK(image[1][1] == Color{ 0 });
	CHECK(image[1][2] == Color{ 132, 8, 25 });
}

TEST_CASE("ImageCodecIO.invalid_tga_and_bmp_headers")
{
	const ScopedLogSilencer silence;
	const auto reject = [](const IImageDecoder& decoder, Blob bytes, const size_t offset, const uint8 value)
	{
		CAPTURE(decoder.name(), offset, value);
		bytes[offset] = Byte{ value };
		MemoryViewReader reader{ bytes.data(), bytes.size() };
		CHECK_FALSE(decoder.getImageInfo(reader, {}));
		CHECK(reader.getPos() == 0);
		CHECK_FALSE(decoder.decode(std::make_unique<MemoryReader>(std::move(bytes)), {}, PremultiplyAlpha::Yes));
	};

	const Image image{ 1, 1, Color{ 255 } };
	const Blob tga = TGAEncoder{}.encode(image);
	REQUIRE(tga.size() >= 18);
	reject(TGADecoder{}, tga, 1, 1); // Color map
	reject(TGADecoder{}, tga, 2, 10); // RLE
	reject(TGADecoder{}, tga, 12, 0); // Width 0
	reject(TGADecoder{}, tga, 15, 0x40); // Height 16385
	reject(TGADecoder{}, tga, 16, 16); // Unsupported depth
	reject(TGADecoder{}, tga, 17, 0x40); // Interleaved rows

	Blob bmp = BMPEncoder{}.encode(image);
	REQUIRE(bmp.size() >= 54);
	reject(BMPDecoder{}, bmp, 0, 0); // Signature
	reject(BMPDecoder{}, bmp, 10, 53); // Pixel offset in header
	reject(BMPDecoder{}, bmp, 14, 12); // DIB header size
	reject(BMPDecoder{}, bmp, 19, 0x40); // Width 16385
	reject(BMPDecoder{}, bmp, 22, 0); // Height 0
	reject(BMPDecoder{}, bmp, 26, 2); // Plane count
	reject(BMPDecoder{}, bmp, 28, 12); // Unsupported depth
	reject(BMPDecoder{}, bmp, 30, 3); // BI_BITFIELDS
	bmp[22] = Byte{ 0 };
	reject(BMPDecoder{}, bmp, 25, 0x80); // Height INT32_MIN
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

TEST_CASE("ImageCodecIO.SVG.render_bounds")
{
	const SVG svg = SVG::Parse(U"<svg width='8' height='4'><rect width='4' height='4' fill='red'/></svg>");
	CHECK(svg.render().size() == Size{ 8, 4 });
	CHECK(svg.render(20, none).size() == Size{ 20, 10 });
	CHECK(svg.render(none, 3).size() == Size{ 6, 3 });
	CHECK(svg.render(30, 5).size() == Size{ 10, 5 });
	CHECK(svg.render(Size{ 1, 1 }).size() == Size{ 1, 1 });

	const Color background{ 0, 0, 255, 128 };
	const Image image = svg.render(Size{ 12, 12 }, background);
	REQUIRE(image.size() == Size{ 12, 6 });
	CHECK(image[5][5] == Palette::Red);
	CHECK(image[5][6] == background.premultiplied());
	const Image straight = svg.render(12, none, background, PremultiplyAlpha::No);
	REQUIRE(straight.size() == image.size());
	CHECK(straight[5][6] == background);

	const SVG fractional = SVG::Parse(U"<svg width='3.5' height='2.5'/>");
	CHECK(fractional.render().size() == Size{ 4, 3 });
	CHECK(fractional.render(7, none).size() == Size{ 7, 5 });
}

TEST_CASE("ImageCodecIO.SVG.invalid_dimensions")
{
	const SVG svg = SVG::Parse(U"<svg width='8' height='4'/>");
	CHECK_FALSE(svg.render(0, none));
	CHECK_FALSE(svg.render(none, -1));
	CHECK_FALSE(svg.render(Size{ -1, 4 }));
	CHECK_FALSE(svg.render(none, Image::MaxHeight));
	CHECK_FALSE(svg.render((Image::MaxWidth + 1), none));

	for (const std::string_view source : { "<svg width='0' height='1'/>", "<svg width='1' height='16385'/>",
		"<svg width='4294967296' height='1'/>" })
	{
		CAPTURE(source);
		const MemoryViewReader reader{ source.data(), source.size() };
		CHECK_FALSE(SVGDecoder{}.getImageInfo(reader));
		CHECK_FALSE(SVG::Parse(std::string{ source }).render());
	}

	const SVG wide = SVG::Parse(U"<svg width='32768' height='2'/>");
	CHECK(wide.render(Image::MaxWidth, none).size() == Size{ Image::MaxWidth, 1 });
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
