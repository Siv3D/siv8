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
# include <algorithm>
# include <array>
# include <chrono>
# include <iostream>

static_assert(PPMEncoder::DefaultFormat == PPMType::AsciiRGB);
static_assert(PPMType::Ascii01 == PPMType::P1);
static_assert(PPMType::AsciiGray == PPMType::P2);
static_assert(PPMType::AsciiRGB == PPMType::P3);
static_assert(PPMType::Binary01 == PPMType::P4);
static_assert(PPMType::BinaryGray == PPMType::P5);
static_assert(PPMType::BinaryRGB == PPMType::P6);

namespace
{
	[[nodiscard]]
	MemoryViewReader View(const std::string_view bytes)
	{
		return MemoryViewReader{ bytes.data(), bytes.size() };
	}

	[[nodiscard]]
	Blob Bytes(const std::string_view bytes)
	{
		return Blob{ bytes.data(), bytes.size() };
	}
}

TEST_CASE("PPM.defaults_and_explicit_format")
{
	const PPMEncoder encoder;
	Image image{ 4, 1 };
	image[0][0] = Color{ 255, 0, 0, 0 };
	image[0][1] = Color{ 0, 255, 0, 63 };
	image[0][2] = Color{ 127 };
	image[0][3] = Color{ 128 };

	constexpr std::string_view text = "P3\n4 1\n255\n255 0 0 0 255 0 127 127 127 128 128 128\n";
	const Blob p3 = Bytes(text);
	CHECK(encoder.encode(image) == p3);
	CHECK(ImageEncoder::Encode(image, ImageFormat::PPM) == p3);
	MemoryWriter writer;
	REQUIRE(ImageEncoder::Encode(image, ImageFormat::PPM, writer));
	CHECK(writer.getBlob() == p3);

	const auto check = [&](const FilePathView name, const PPMType type, const Blob& expected)
	{
		CAPTURE(name, type);
		const auto path = Test::OutputPath(name);
		REQUIRE(image.save(path));
		CHECK(Blob{ path } == expected);
		CHECK(encoder.encode(image, type) == expected);
	};
	check(U"ppm/rgb.ppm", PPMType::P3, p3);
	check(U"ppm/rgb.pnm", PPMType::P3, p3);
	check(U"ppm/gray.PGM", PPMType::P2, Bytes("P2\n4 1\n255\n76 149 127 128\n"));
	check(U"ppm/bits.pbm", PPMType::P1, Bytes("P1\n4 1\n1 0 1 0\n"));
	CHECK(encoder.encode(image, PPMType::P4) == Bytes("P4\n4 1\n\xA0"));
	CHECK(encoder.encode(image, PPMType::P5) == Bytes("P5\n4 1\n255\n\x4C\x95\x7F\x80"));

	const Blob p6 = Bytes("P6\n4 1\n255\n\xFF\0\0\0\xFF\0\x7F\x7F\x7F\x80\x80\x80"sv);
	const auto path = Test::OutputPath(U"ppm/override.pbm");
	REQUIRE(encoder.save(image, path, PPMType::P6));
	CHECK(Blob{ path } == p6);
	image[0][0].a = 255;
	image[0][1].a = 255;
	CHECK(Image{ path } == image);
	CHECK(Image{ View(text), PremultiplyAlpha::No, ImageFormat::PPM } == image);
}

TEST_CASE("PPM.short_auto_detection")
{
	// The entire file is smaller than IImageDecoder::RequiredHeaderBytes.
	constexpr std::string_view data = "P6\n1 1\n255\n\n# ";
	static_assert(data.size() == 14);
	const Image expected{ 1, 1, Color{ 10, 35, 32 } };
	const auto path = Test::OutputPath(U"ppm/short.png");
	const Blob blob = Bytes(data);
	REQUIRE(blob.save(path));
	CHECK(Image{ path } == expected);

	Test::ChunkedReader reader{ "PACKP6\n1 1\n255\n\n# " };
	REQUIRE(reader.setPos(4) == 4);
	const auto info = ImageDecoder::GetImageInfo(reader);
	REQUIRE(info);
	CHECK(info->size == expected.size());
	CHECK(info->imageFormat == ImageFormat::PPM);
	CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8);
	CHECK_FALSE(info->isAnimated);
	CHECK(reader.getPos() == 4);
	CHECK(Image{ std::move(reader) } == expected);

	Test::ChunkedReader stopped{ blob, 12 };
	CHECK_FALSE(ImageDecoder::GetImageInfo(stopped));
	CHECK_FALSE(Image{ std::move(stopped) });
	CHECK(Image{ View("P3 1 1 1 1 0 1") } == Image{ 1, 1, Color{ 255, 0, 255 } });
}

TEST_CASE("PPM.header_only")
{
	uint8 header[IImageDecoder::RequiredHeaderBytes]{ 'P', '3', 'x' };
	const PPMDecoder decoder;
	CHECK_FALSE(decoder.isHeader(header));
	header[2] = '\t';
	CHECK(decoder.isHeader(header));
	header[1] = '7';
	CHECK_FALSE(decoder.isHeader(header));

	const auto info = decoder.getImageInfo(View("P6\n13 7\n65535\n"));
	REQUIRE(info);
	CHECK(info->size == Size{ 13, 7 });
	CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8);
}

TEST_CASE("PPM.text_separators_and_ranges")
{
	constexpr std::string_view text = "P3#header\r\n2\t#width\r1\v15\f 000  1\n2 #pixel\n15 14 13";
	Image expected{ 2, 1 };
	expected[0][0] = Color{ 0, 17, 34 };
	expected[0][1] = Color{ 255, 238, 221 };
	CHECK(Image{ Test::ChunkedReader{ text } } == expected);

	const std::string longComment = "P2\n#" + std::string(131072, 'x') + "\n1 1 255\n42";
	CHECK(Image{ View(longComment) } == Image{ 1, 1, Color{ 42 } });
	CHECK(Image{ View("P3 1 1 255 1 2 3#end") } == Image{ 1, 1, Color{ 1, 2, 3 } });

	const Image rgb{ 1, 1, Color{ 127, 128, 255 } };
	CHECK(Image{ View("P3\n1 1\n1023\n511 512 1023") } == rgb);
	CHECK(Image{ View("P6\n1 1\n1023\n\x01\xFF\x02\x00\x03\xFF"sv) } == rgb);
	CHECK_FALSE(ImageDecoder::DecodeGray16(View("P3\n1 1\n1023\n511 512 1023")));
}

TEST_CASE("PPM.raw_separator_and_first_image")
{
	// A whitespace character after the delimiter is already a sample, including LF after CR.
	CHECK(Image{ View("P6\n1 1\n255\r\n #") } == Image{ 1, 1, Color{ 10, 32, 35 } });
	CHECK(Image{ View("P6\n1 1\n255 #\0\tP6\n1 1\n255\nXYZ"sv) } == Image{ 1, 1, Color{ 35, 0, 9 } });
	CHECK(Image{ View("P5\n1 1\n15#comment\n\x08P5\n1 1\n255\nX") } == Image{ 1, 1, Color{ 136 } });
	CHECK_FALSE(ImageDecoder::DecodeGray16(View("P5\n1 1\n255\nX")));
}

TEST_CASE("PPM.pbm_polarity_and_row_padding")
{
	Image expected{ 9, 2, Palette::White };
	expected[0][0] = Palette::Black;
	expected[0][8] = Palette::Black;
	expected[1][7] = Palette::Black;
	constexpr std::string_view p1 = "P1\n9 2\n1000 00001 00000001\t0";
	constexpr std::string_view p4 = "P4\n9 2\n\x80\xFF\x01\x7F";
	for (const auto data : { p1, p4 })
	{
		const auto info = ImageDecoder::GetImageInfo(View(data));
		REQUIRE(info);
		CHECK(info->pixelFormat == ImagePixelFormat::Gray8);
		CHECK(Image{ View(data) } == expected);
	}
	CHECK(PPMEncoder{}.encode(expected, PPMType::P4) == Bytes("P4\n9 2\n\x80\x80\x01\x00"sv));
}

TEST_CASE("PPM.gray16_scaling_and_byte_order")
{
	const Grid<uint16> scaled = { { 256, 32768, 65279, 65535 } };
	Image gray{ 4, 1 };
	gray[0][0] = Color{ 1 };
	gray[0][1] = Color{ 128 };
	gray[0][2] = Color{ 254 };
	gray[0][3] = Color{ 255 };
	for (const auto data : { "P2\n4 1\n256\n1 128 255 256"sv, "P5\n4 1\n256\n\0\1\0\x80\0\xFF\1\0"sv })
	{
		const auto info = ImageDecoder::GetImageInfo(View(data));
		REQUIRE(info);
		CHECK(info->pixelFormat == ImagePixelFormat::Gray16);
		CHECK(Image{ View(data) } == gray);
		CHECK(ImageDecoder::DecodeGray16(Test::ChunkedReader{ data }) == scaled);
	}

	const Grid<uint16> pixels = { { 0x0001, 0x1234 }, { 0xFF00, 0xFFFF } };
	const Blob expected = Bytes("P5\n2 2\n65535\n\x00\x01\x12\x34\xFF\x00\xFF\xFF"sv);
	const auto path = Test::OutputPath(U"ppm/gray16.pgm");
	const PPMEncoder encoder;
	CHECK(encoder.encode(pixels) == expected);
	MemoryWriter writer;
	REQUIRE(encoder.encode(pixels, writer));
	CHECK(writer.getBlob() == expected);
	REQUIRE(encoder.save(pixels, path));
	CHECK(Blob{ path } == expected);
	CHECK(ImageDecoder::DecodeGray16(path) == pixels);
}

TEST_CASE("PPM.large_text_and_binary_round_trip")
{
	const Image rgb{ 521, 257, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ x & 255, y & 255, (x + y) & 255 };
	} };
	const Image gray{ rgb.size(), Arg::generator = [&](const Point p) { return Color{ rgb[p].grayscale8() }; } };
	const Image bits{ rgb.size(), Arg::generator = [&](const Point p) { return Color{ (gray[p].r < 128) ? 0 : 255 }; } };
	const PPMEncoder encoder;
	for (const auto type : { PPMType::P1, PPMType::P2, PPMType::P3, PPMType::P4, PPMType::P5, PPMType::P6 })
	{
		CAPTURE(type);
		const Blob bytes = encoder.encode(rgb, type);
		REQUIRE(bytes);
		const bool monochrome = ((type == PPMType::P1) || (type == PPMType::P4));
		const bool grayscale = ((type == PPMType::P2) || (type == PPMType::P5));
		const Image& expected = (monochrome ? bits : (grayscale ? gray : rgb));
		CHECK(Image{ MemoryViewReader{ bytes.data(), bytes.size() } } == expected);
		MemoryWriter writer;
		REQUIRE(encoder.encode(rgb, writer, type));
		CHECK(writer.getBlob() == bytes);
		Test::LimitedWriter limited{ bytes.ssize() - 1 };
		CHECK_FALSE(encoder.encode(rgb, limited, type));
		CHECK(limited.shortWrites == 1);
		if (type <= PPMType::P3)
		{
			size_t length = 0, longest = 0;
			for (const auto byte : bytes)
			{
				length = ((AsUint8(byte) == '\n') ? 0 : (length + 1));
				longest = Max(longest, length);
			}
			CHECK(longest <= 70);
			CHECK(length == 0);
		}
	}
}

TEST_CASE("PPM.invalid_header_and_raster")
{
	for (const std::string_view data : { "", "P", "P7\n1 1\n255\nxyz", "P61 1 255 xyz", "P1 0 1 1",
		"P2 -1 1 255 1", "P3 1 16385 255 ", "P4 4294967297 1 x", "P5 1 1 0 x", "P6 1 1 65536 abc",
		"P3 1 1 255x 1 2 3", "P6 1 1 255", "P3 1 #missing height" })
	{
		CAPTURE(data);
		CHECK_FALSE(ImageDecoder::GetImageInfo(View(data), ImageFormat::PPM));
		CHECK_FALSE(Image{ View(data), PremultiplyAlpha::No, ImageFormat::PPM });
	}
	for (const std::string_view data : { "P1 2 1 02", "P1 2 1 1", "P2 1 1 255 -1", "P2 1 1 255 4294967297",
		"P3 1 1 255 1 2", "P3 1 1 15 16 0 0", "P3 1 1 255 256 0 0\n", "P3 1 1 255 1 2 3x", "P4 9 2 abc",
		"P5 1 1 15 \x10", "P5 1 1 65535 x", "P6 1 1 255 ab", "P6 1 1 256 abcdef" })
	{
		CAPTURE(data);
		CHECK_FALSE(Image{ View(data) });
	}
	CHECK_FALSE(ImageDecoder::DecodeGray16(View("P5 1 1 256 \x01\x01")));
}

TEST_CASE("PPM.invalid_output_preserves_destination")
{
	const PPMEncoder encoder;
	const Image image{ 1, 1, Palette::Black };
	const auto path = Test::OutputPath(U"ppm/preserve.ppm");
	const Blob original = Bytes("original");
	REQUIRE(original.save(path));
	MemoryWriter writer;
	const auto invalid = static_cast<PPMType>(255);
	CHECK_FALSE(encoder.encode(image, invalid));
	CHECK_FALSE(encoder.encode(image, writer, invalid));
	CHECK_FALSE(encoder.save(image, path, invalid));
	CHECK_FALSE(encoder.encode(ImageView{}, writer));
	CHECK_FALSE(encoder.save(ImageView{}, path));
	CHECK_FALSE(encoder.encode(Grid<uint16>{}, writer));
	CHECK_FALSE(encoder.save(Grid<uint16>{}, path));
	const Grid<uint16> tooWide{ (Image::MaxWidth + 1), 1 };
	CHECK_FALSE(encoder.encode(tooWide, writer));
	CHECK_FALSE(encoder.save(tooWide, path));
	CHECK(writer.size() == 0);
	CHECK(Blob{ path } == original);
}

TEST_CASE("PPM.benchmark.rgb", "[.benchmark]")
{
	const auto measure = [](auto operation)
	{
		using Clock = std::chrono::steady_clock;
		std::array<double, 5> times;
		for (double& ms : times)
		{
			const auto start = Clock::now();
			const auto result = operation();
			ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
			REQUIRE(result);
		}
		std::ranges::sort(times);
		return times[times.size() / 2];
	};

	const PPMEncoder encoder;
	const PPMDecoder decoder;
	const auto path = Test::OutputPath(U"ppm/benchmark.ppm");
	for (const Size size : { Size{ 64, 64 }, Size{ 1920, 1080 }, Size{ 3840, 2160 } })
	{
		Image image{ size };
		uint32 state = 1;
		for (auto& c : image)
		{
			// Vary digit counts without depending on the global RNG or a particular image asset.
			state = (1664525u * state + 1013904223u);
			c = Color{ (state >> 24), ((state >> 16) & 255u), ((state >> 8) & 255u) };
		}

		for (const auto type : { PPMType::P3, PPMType::P6 })
		{
			const auto encode = [&] { return encoder.encode(image, type); };
			const Blob bytes = encode();
			const auto decode = [&]
			{
				return decoder.decode(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), {}, PremultiplyAlpha::No);
			};
			const auto save = [&] { return encoder.save(image, path, type); };
			const auto load = [&] { return decoder.decode(path, PremultiplyAlpha::No); };
			REQUIRE(decode() == image);
			REQUIRE(save());
			REQUIRE(load() == image);

			std::cout << size.x << 'x' << size.y << ((type == PPMType::P3) ? " P3" : " P6")
				<< " bytes=" << bytes.size() << " capacity=" << bytes.capacity()
				<< " encode_ms=" << measure(encode) << " decode_ms=" << measure(decode)
				<< " save_ms=" << measure(save) << " load_ms=" << measure(load) << '\n';
		}
	}
}
