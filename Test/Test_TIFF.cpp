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
# include <array>

static_assert(TIFFEncoder::DefaultCompression == TIFFCompression::LZW);

namespace
{
	[[nodiscard]]
	MemoryViewReader View(const Blob& bytes)
	{
		return MemoryViewReader{ bytes.data(), bytes.size() };
	}

	// Fixtures independent of TIFFEncoder. Pixels and indirect values follow the header.
	enum class Layout { Classic, BigEndian, BigTIFF };

	struct Field
	{
		uint16 tag;
		uint32 valueOrOffset;
		uint32 count = 1;
		uint16 type = 3; // SHORT
	};

	[[nodiscard]]
	Blob Fixture(const std::string_view payload, const std::initializer_list<Field> fields,
		const Layout layout = Layout::Classic, const std::initializer_list<Field> second = {})
	{
		const bool bigEndian = (layout == Layout::BigEndian);
		const bool bigTIFF = (layout == Layout::BigTIFF);
		const size_t offsetBytes = (bigTIFF ? 8 : 4);
		Blob bytes;
		const auto put = [&](const uint64 value, const size_t length)
		{
			for (size_t i = 0; i < length; ++i)
			{
				const size_t index = (bigEndian ? (length - 1 - i) : i);
				bytes.push_back(static_cast<Byte>((value >> (8 * index)) & 255));
			}
		};
		const auto directory = [&](const std::initializer_list<Field> entries, const bool more)
		{
			put(entries.size(), (bigTIFF ? 8 : 2));
			for (const auto [tag, value, count, type] : entries)
			{
				put(tag, 2);
				put(type, 2);
				put(count, offsetBytes);
				const bool leftAlign = (bigEndian && (type == 3) && (count == 1));
				put(leftAlign ? (value << 16) : value, offsetBytes);
			}
			put(more ? (bytes.size() + offsetBytes) : 0, offsetBytes);
		};

		put(bigEndian ? 0x4D4D : 0x4949, 2);
		put(bigTIFF ? 43 : 42, 2);
		if (bigTIFF)
		{
			put(8, 2);
			put(0, 2);
		}
		const size_t alignment = (bigTIFF ? 8 : 2);
		const size_t directoryOffset = (bytes.size() + offsetBytes + payload.size() + alignment - 1) & ~(alignment - 1);
		put(directoryOffset, offsetBytes);
		bytes.append(payload.data(), payload.size());
		while (bytes.size() < directoryOffset)
		{
			bytes.push_back(Byte{ 0 });
		}
		directory(fields, (second.size() != 0));
		if (second.size())
		{
			directory(second, false);
		}
		return bytes;
	}

	// Check the actual compression and alpha tags even if a wrong selection would round-trip.
	[[nodiscard]]
	uint16 ShortTag(const Blob& bytes, const uint16 tag)
	{
		const auto word = [&](const size_t pos)
		{
			REQUIRE((pos + 2) <= bytes.size());
			return static_cast<uint16>(AsUint8(bytes[pos]) | (AsUint8(bytes[pos + 1]) << 8));
		};
		REQUIRE(word(0) == 0x4949);
		REQUIRE(word(2) == 42);
		const size_t offset = (word(4) | (static_cast<size_t>(word(6)) << 16));
		const uint16 count = word(offset);
		for (size_t i = 0; i < count; ++i)
		{
			const size_t pos = (offset + 2 + 12 * i);
			if (word(pos) == tag)
			{
				return word(pos + 8);
			}
		}
		FAIL("Missing TIFF tag " << tag);
	}
}

TEST_CASE("TIFF.rgba_registration_and_stream_offsets")
{
	Image image{ 3, 1, Palette::Red };
	image[0][1] = Color{ 111, 222, 33, 128 };
	image[0][2] = Color{ 150, 50, 30, 0 };
	const Blob bytes = ImageEncoder::Encode(image, ImageFormat::TIFF, IsAlphaPremultiplied::No);
	REQUIRE(bytes);
	CHECK(ShortTag(bytes, 259) == 5); // LZW
	CHECK(ShortTag(bytes, 338) == 2); // unassociated alpha
	CHECK(Image{ View(bytes), PremultiplyAlpha::No } == image);
	CHECK_FALSE(ImageDecoder::DecodeGray16(View(bytes)));

	MemoryWriter writer;
	REQUIRE(writer.write("PACK", 4) == 4);
	REQUIRE(ImageEncoder::Encode(image, ImageFormat::TIFF, writer, IsAlphaPremultiplied::No));
	const Blob& packet = writer.getBlob();
	Test::ChunkedReader reader{ packet, packet.ssize() };
	REQUIRE(reader.setPos(4) == 4);
	const auto info = ImageDecoder::GetImageInfo(reader);
	REQUIRE(info);
	CHECK(info->imageFormat == ImageFormat::TIFF);
	CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8A8);
	CHECK(info->size == image.size());
	CHECK(reader.getPos() == 4);
	image.premultiplyAlpha();
	CHECK(Image{ std::move(reader) } == image);
}

TEST_CASE("TIFF.compression_and_multiple_strips")
{
	const Image rgb{ 521, 257, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ x & 255, y & 255, (x + y) & 255 };
	} };
	Image rgba = rgb;
	rgba[256][520].a = 127;
	const Grid<uint16> gray{ 256, 256, Arg::generator = [](const int32 x, const int32 y)
	{
		return static_cast<uint16>((y << 8) | x);
	} };
	const TIFFEncoder encoder;
	for (const auto [compression, tag] : { std::pair{ TIFFCompression::Uncompressed, 1 },
		std::pair{ TIFFCompression::LZW, 5 }, std::pair{ TIFFCompression::Deflate, 8 },
		std::pair{ TIFFCompression::PackBits, 32773 } })
	{
		CAPTURE(compression);
		const Blob bytes = encoder.encode(rgb, compression);
		REQUIRE(bytes);
		CHECK(ShortTag(bytes, 259) == tag);
		CHECK(ShortTag(bytes, 277) == 3);
		CHECK(Image{ View(bytes) } == rgb);
		Image source = rgba;
		MemoryWriter writer;
		REQUIRE(encoder.encode(source, writer, compression, IsAlphaPremultiplied::No));
		CHECK(source == rgba);
		CHECK(Image{ View(writer.getBlob()), PremultiplyAlpha::No } == rgba);
		Grid<uint16> samples = gray;
		const Blob values = encoder.encode(samples, compression);
		REQUIRE(values);
		CHECK(samples == gray);
		CHECK(ShortTag(values, 259) == tag);
		CHECK(ImageDecoder::DecodeGray16(View(values)) == gray);
	}
}

TEST_CASE("TIFF.file_extensions_and_gray16")
{
	const Image image{ 3, 2, Color{ 123, 111, 99 } };
	for (const auto name : { U"tiff/color.tif", U"tiff/color.TIFF" })
	{
		const auto path = Test::OutputPath(name);
		REQUIRE(image.save(path));
		const auto info = TIFFDecoder{}.getImageInfo(path);
		REQUIRE(info);
		CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8);
		CHECK(Image{ path } == image);
	}
	const Grid<uint16> gray = { { 0, 1, 0x1234 }, { 0xABCD, 0xFF00, 0xFFFF } };
	const auto path = Test::OutputPath(U"tiff/gray16.tiff");
	REQUIRE(TIFFEncoder{}.save(gray, path));
	CHECK(ImageDecoder::DecodeGray16(path) == gray);
	MemoryWriter writer;
	REQUIRE(TIFFEncoder{}.encode(gray, writer));
	const auto info = ImageDecoder::GetImageInfo(View(writer.getBlob()));
	REQUIRE(info);
	CHECK(info->pixelFormat == ImagePixelFormat::Gray16);
	CHECK(ImageDecoder::DecodeGray16(View(writer.getBlob())) == gray);

	// Exercise the file writer's directory backpatch with multiple strips and an odd row width.
	const Grid<uint16> map{ 257, 257, Arg::generator = [](const int32 x, const int32 y)
	{
		return static_cast<uint16>((x * 19 + y * 227) & 0xFFFF);
	} };
	REQUIRE(TIFFEncoder{}.save(map, path, TIFFCompression::Deflate));
	CHECK(ImageDecoder::DecodeGray16(path) == map);
}

TEST_CASE("TIFF.orientations_and_first_page")
{
	constexpr std::array expected = { "ABCDEF"sv, "CBAFED"sv, "FEDCBA"sv, "DEFABC"sv,
		"ADBECF"sv, "DAEBFC"sv, "FCEBDA"sv, "CFBEAD"sv };
	for (uint32 orientation = 1; orientation <= 8; ++orientation)
	{
		CAPTURE(orientation);
		const Blob bytes = Fixture("ABCDEF", { { 256, 3 }, { 257, 2 }, { 258, 8 }, { 262, 1 },
			{ 273, 8 }, { 274, orientation }, { 279, 6 } }, Layout::Classic,
			{ { 256, 1 }, { 257, 1 }, { 258, 8 }, { 262, 1 }, { 273, 8 }, { 279, 1 } });
		const auto info = ImageDecoder::GetImageInfo(View(bytes));
		REQUIRE(info);
		CHECK_FALSE(info->isAnimated);
		REQUIRE(info->size == ((orientation <= 4) ? Size{ 3, 2 } : Size{ 2, 3 }));
		const Image image{ View(bytes) };
		REQUIRE(image.size() == info->size);
		size_t i = 0;
		for (const Color pixel : image)
		{
			CHECK(pixel == Color{ expected[orientation - 1][i] });
			++i;
		}
	}
}

TEST_CASE("TIFF.big_endian_white_zero_gray16")
{
	const Blob bytes = Fixture("\x00\x00\x12\x34\x80\x00\xFF\xFF"sv,
		{ { 256, 2 }, { 257, 2 }, { 258, 16 }, { 262, 0 }, { 273, 8 }, { 274, 6 }, { 279, 8 } },
		Layout::BigEndian);
	const Grid<uint16> gray = { { 0x7FFF, 0xFFFF }, { 0, 0xEDCB } };
	CHECK(ImageDecoder::DecodeGray16(View(bytes)) == gray);
	const Image image{ View(bytes) };
	REQUIRE(image.size() == Size{ 2, 2 });
	CHECK(image[0][0] == Color{ 127 });
	CHECK(image[0][1] == Color{ 255 });
	CHECK(image[1][0] == Color{ 0 });
	CHECK(image[1][1] == Color{ 237 });
}

TEST_CASE("TIFF.bigtiff_long8_offsets")
{
	const Blob bytes = Fixture("\x01\x00\x02\x01\x11\x22\xFE\xFF"sv, { { 256, 2 }, { 257, 2 },
		{ 258, 16 }, { 262, 1 }, { 273, 16, 1, 16 }, { 279, 8, 1, 16 } }, Layout::BigTIFF);
	const Grid<uint16> expected = { { 1, 0x0102 }, { 0x2211, 0xFFFE } };
	CHECK(ImageDecoder::DecodeGray16(View(bytes)) == expected);
}

TEST_CASE("TIFF.palette_and_bilevel")
{
	// A 1-bit index row followed by a planar 16-bit color map (red, green).
	const Blob palette = Fixture("\x40\x00\xFF\xFF\0\0\0\0\xFF\xFF\0\0\0\0"sv,
		{ { 256, 3 }, { 257, 1 }, { 258, 1 }, { 262, 3 }, { 273, 8 }, { 279, 1 }, { 320, 10, 6 } });
	Image colors{ 3, 1, Color{ 255, 0, 0 } };
	colors[0][1] = Color{ 0, 255, 0 };
	CHECK(Image{ View(palette) } == colors);

	// Two scanlines (0x81, 0x3C) compressed independently of Siv3D.
	const auto fax = [](const uint32 compression, const std::string_view data)
	{
		return Fixture(data, { { 256, 8 }, { 257, 2 }, { 258, 1 }, { 259, compression },
			{ 262, 1 }, { 273, 8 }, { 278, 2 }, { 279, static_cast<uint32>(data.size()) } });
	};
	Image bw{ 8, 2, Palette::Black };
	bw[0][0] = bw[0][7] = Palette::White;
	for (int32 x = 2; x <= 5; ++x)
	{
		bw[1][x] = Palette::White;
	}
	CHECK(Image{ View(fax(3, "\x00\x13\x55\xC8\x00\x5D\xB8"sv)) } == bw);
	CHECK(Image{ View(fax(4, "\x26\xA9\x44\x8E\xD8\x00\x80\x08"sv)) } == bw);
}

TEST_CASE("TIFF.associated_alpha_and_separate_rgba16")
{
	const Blob associated = Fixture("\x55\x00\x11\x55\x08\0\x08\0\x08\0\x08\0"sv,
		{ { 256, 1 }, { 257, 1 }, { 258, 12, 4 }, { 262, 2 }, { 273, 8 }, { 277, 4 }, { 279, 4 }, { 338, 1 } });
	CHECK(Image{ View(associated) } == Image{ 1, 1, Color{ 85, 0, 17, 85 } });
	CHECK(Image{ View(associated), PremultiplyAlpha::No } == Image{ 1, 1, Color{ 255, 0, 51, 85 } });

	// Four planes followed by BitsPerSample, StripOffsets, and StripByteCounts arrays.
	const Blob separate = Fixture("\xFF\xFF\0\0\x81\0\x80\0\x00\x80\xFF\xFF\0\0\x80\x80"
		"\x10\0\x10\0\x10\0\x10\0\x08\0\x0C\0\x10\0\x14\0\x04\0\x04\0\x04\0\x04\0"sv,
		{ { 256, 2 }, { 257, 1 }, { 258, 24, 4 }, { 262, 2 }, { 273, 32, 4 }, { 277, 4 },
			{ 279, 40, 4 }, { 284, 2 }, { 338, 2 } });
	Image expected{ 2, 1 };
	expected[0][0] = Color{ 255, 1, 128, 0 };
	expected[0][1] = Color{ 0, 0, 255, 128 };
	CHECK(Image{ View(separate), PremultiplyAlpha::No } == expected);
}

TEST_CASE("TIFF.gray16_alpha")
{
	const Blob bytes = Fixture("\x00\x80\0\0\xFF\xFF\x80\x80"sv,
		{ { 256, 2 }, { 257, 1 }, { 258, 0x00100010, 2 }, { 262, 1 }, { 273, 8 },
			{ 277, 2 }, { 279, 8 }, { 338, 2 } });
	const auto info = ImageDecoder::GetImageInfo(View(bytes));
	REQUIRE(info);
	CHECK(info->pixelFormat == ImagePixelFormat::Gray16A16);
	CHECK_FALSE(ImageDecoder::DecodeGray16(View(bytes)));
	const Image straight{ View(bytes), PremultiplyAlpha::No };
	REQUIRE(straight.size() == Size{ 2, 1 });
	CHECK(straight[0][0] == Color{ 128, 0 });
	CHECK(straight[0][1] == Color{ 255, 128 });
}

TEST_CASE("TIFF.tiled_partial_edges")
{
	std::string payload(512, 'A');
	payload[16] = 'B';
	payload[256] = 'C';
	payload[272] = 'D';
	payload.append("\x08\0\0\0\x08\x01\0\0"sv); // Tile offsets 8 and 264
	const Blob bytes = Fixture(payload, { { 256, 17 }, { 257, 2 }, { 258, 8 }, { 262, 1 },
		{ 322, 16 }, { 323, 16 }, { 324, 520, 2, 4 }, { 325, 0x01000100, 2 } });
	Image expected{ 17, 2, Color{ 'A' } };
	expected[1][0] = Color{ 'B' };
	expected[0][16] = Color{ 'C' };
	expected[1][16] = Color{ 'D' };
	CHECK(Image{ View(bytes) } == expected);
}

TEST_CASE("TIFF.invalid_inputs_and_short_io")
{
	const TIFFEncoder encoder;
	const Image image{ 1, 1, Palette::Red };
	const Blob bytes = encoder.encode(image);
	REQUIRE(bytes);
	Test::LimitedWriter limited{ bytes.ssize() - 1 };
	CHECK_FALSE(encoder.encode(image, limited));
	CHECK_FALSE(Image{ Test::ChunkedReader{ bytes, 16 } });
	const auto invalid = static_cast<TIFFCompression>(255);
	const auto path = Test::OutputPath(U"tiff/preserve.tif");
	REQUIRE(bytes.save(path));
	MemoryWriter writer;
	CHECK_FALSE(encoder.encode(image, invalid));
	CHECK_FALSE(encoder.encode(image, writer, invalid));
	CHECK_FALSE(encoder.save(image, path, invalid));
	CHECK_FALSE(encoder.save(ImageView{}, path));
	CHECK_FALSE(encoder.encode(Grid<uint16>{}, writer));
	CHECK_FALSE(encoder.save(Grid<uint16>{ Image::MaxWidth + 1, 1 }, path));
	CHECK(writer.size() == 0);
	CHECK(Blob{ path } == bytes);

	for (const uint32 width : { 0u, static_cast<uint32>(Image::MaxWidth + 1) })
	{
		const Blob bad = Fixture("A", { { 256, width }, { 257, 1 }, { 258, 8 }, { 262, 1 }, { 273, 8 }, { 279, 1 } });
		CHECK_FALSE(ImageDecoder::GetImageInfo(View(bad)));
		CHECK_FALSE(Image{ View(bad) });
	}
	const Blob missing = Fixture("AB", { { 256, 1 }, { 257, 1 }, { 258, 16 }, { 262, 1 }, { 273, 999 }, { 279, 2 } });
	CHECK_FALSE(Image{ View(missing) });
	CHECK_FALSE(ImageDecoder::DecodeGray16(View(missing)));

	const Blob jpeg = Fixture("A", { { 256, 1 }, { 257, 1 }, { 258, 8 }, { 259, 7 },
		{ 262, 1 }, { 273, 8 }, { 279, 1 } });
	CHECK_FALSE(ImageDecoder::GetImageInfo(View(jpeg)));
	CHECK_FALSE(Image{ View(jpeg) });
	const Blob signedGray = Fixture("AB", { { 256, 1 }, { 257, 1 }, { 258, 16 }, { 262, 1 },
		{ 273, 8 }, { 279, 2 }, { 339, 2 } });
	CHECK_FALSE(ImageDecoder::GetImageInfo(View(signedGray)));
	CHECK_FALSE(ImageDecoder::DecodeGray16(View(signedGray)));
}
