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
# include <cstring>
# include <iostream>

static_assert(WebPEncoder::DefaultQuality == 90);

namespace
{
	[[nodiscard]]
	MemoryViewReader View(const Blob& bytes)
	{
		return MemoryViewReader{ bytes.data(), bytes.size() };
	}

	// Check the actual compression even when a wrong selection could round-trip.
	void CheckHeader(const Blob& encoded, const char (&chunk)[5])
	{
		REQUIRE(encoded.size() >= 16);
		CHECK(std::memcmp(encoded.data(), "RIFF", 4) == 0);
		CHECK(std::memcmp(encoded.data() + 8, "WEBP", 4) == 0);
		CHECK(std::memcmp(encoded.data() + 12, chunk, 4) == 0);
	}
}

TEST_CASE("WebP.lossless_registration_and_stream_offsets")
{
	Image original{ 3, 1, Palette::Red };
	original[0][1] = Color{ 111, 222, 33, 128 };
	original[0][2] = Color{ 150, 50, 30, 0 };
	const Blob bytes = ImageEncoder::Encode(original, ImageFormat::WebP, IsAlphaPremultiplied::No);
	CheckHeader(bytes, "VP8L");
	CHECK(Image{ View(bytes), PremultiplyAlpha::No } == original);

	MemoryWriter writer;
	REQUIRE(writer.write("PACK", 4) == 4);
	REQUIRE(ImageEncoder::Encode(original, ImageFormat::WebP, writer, IsAlphaPremultiplied::No));
	const int64 end = writer.getPos();
	REQUIRE(writer.write("NEXT", 4) == 4);
	const Blob& packet = writer.getBlob();
	CHECK(std::memcmp(packet.data(), "PACK", 4) == 0);
	Test::ChunkedReader reader{ packet, end }; // Only the WebP portion can be read.
	REQUIRE(reader.setPos(4) == 4);
	const auto info = ImageDecoder::GetImageInfo(reader);
	REQUIRE(info);
	CHECK(info->imageFormat == ImageFormat::WebP);
	CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8A8);
	CHECK(info->size == original.size());
	CHECK_FALSE(info->isAnimated);
	CHECK(reader.getPos() == 4);
	original.premultiplyAlpha();
	CHECK(Image{ std::move(reader) } == original);
}

TEST_CASE("WebP.lossy_alpha_and_quality")
{
	const Image image{ 17, 17, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ (x * 10 + 10), (y * 8 + 30), 200, ((y * 17 + x) & 255) }.premultiplied();
	} };
	const WebPEncoder encoder;
	const Blob bytes = encoder.encodeLossy(image);
	CheckHeader(bytes, "VP8X");
	CHECK(bytes == encoder.encodeLossy(image, 90));
	const auto info = ImageDecoder::GetImageInfo(View(bytes));
	REQUIRE(info);
	CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8A8);
	const Image decoded{ View(bytes), PremultiplyAlpha::No };
	REQUIRE(decoded.size() == image.size());
	CHECK(std::ranges::equal(decoded, image, {}, &Color::a, &Color::a));
	const Color center = decoded[8][8];
	CHECK(Abs(center.r - 90) < 16);
	CHECK(Abs(center.g - 94) < 16);
	CHECK(Abs(center.b - 200) < 16);

	const Blob low = encoder.encodeLossy(image, 0);
	const Blob high = encoder.encodeLossy(image, 100);
	REQUIRE(low);
	REQUIRE(high);
	CHECK(low != high);
	CHECK(encoder.encodeLossy(image, -1) == low);
	MemoryWriter writer;
	REQUIRE(encoder.encodeLossy(image, writer, 101));
	CHECK(writer.getBlob() == high);
}

TEST_CASE("WebP.file_extensions_and_opaque_image")
{
	const Image image{ 1, 1, Color{ 50, 125, 230 } };
	const auto path = Test::OutputPath(U"webp/color.WEBP");
	REQUIRE(image.save(path));
	CheckHeader(Blob{ path }, "VP8L");
	CHECK(Image{ path } == image);

	const auto photo = Test::OutputPath(U"webp/photo.webp");
	REQUIRE(WebPEncoder{}.saveLossy(image, photo, 100));
	CheckHeader(Blob{ photo }, "VP8 ");
	const auto info = WebPDecoder{}.getImageInfo(photo);
	REQUIRE(info);
	CHECK(info->pixelFormat == ImagePixelFormat::R8G8B8);
	const Image decoded{ photo };
	REQUIRE(decoded.size() == image.size());
	CHECK(decoded[0][0].a == 255);
}

TEST_CASE("WebP.encoder_dimension_limits")
{
	const WebPEncoder encoder;
	const Image wide{ 16383, 1, Palette::Orange };
	const Blob bytes = encoder.encode(wide);
	REQUIRE(bytes);
	CHECK(Image{ View(bytes) } == wide);
	const auto path = Test::OutputPath(U"webp/preserve.webp");
	REQUIRE(bytes.save(path));
	MemoryWriter writer;
	for (const Size size : { Size{ 16384, 1 }, Size{ 1, 16384 } })
	{
		CAPTURE(size);
		const Image invalid{ size, Palette::Red };
		REQUIRE(invalid);
		CHECK_FALSE(encoder.encode(invalid, writer));
		CHECK_FALSE(encoder.encodeLossy(invalid));
		CHECK_FALSE(encoder.save(invalid, path));
		CHECK_FALSE(encoder.saveLossy(invalid, path));
	}
	CHECK_FALSE(encoder.encode(ImageView{}));
	CHECK_FALSE(encoder.encodeLossy(ImageView{}, writer));
	CHECK(writer.size() == 0);
	CHECK(Blob{ path } == bytes);
}

TEST_CASE("WebP.large_payload_and_short_io")
{
	// Incompressible pixels span multiple input buffers. Header inspection needs no pixel data.
	Image image{ 257, 129 };
	DefaultRNG rng{ uint64{ 12345 } };
	for (auto& pixel : image)
	{
		pixel = Color::FromRGBA8888(static_cast<uint32>(rng()));
	}
	const WebPEncoder encoder;
	const Blob bytes = encoder.encode(image, IsAlphaPremultiplied::No);
	REQUIRE(bytes.size() > 65536);
	const auto info = ImageDecoder::GetImageInfo(Test::ChunkedReader{ bytes, 30 });
	REQUIRE(info);
	CHECK(info->size == image.size());
	CHECK(Image{ View(bytes), PremultiplyAlpha::No } == image);
	CHECK_FALSE(Image{ Test::ChunkedReader{ bytes, 65536 } });
	const Image small{ 2, 2, Palette::Red };
	Test::LimitedWriter limited{ 1 };
	CHECK_FALSE(encoder.encode(small, limited));
	CHECK(limited.shortWrites > 0);
	Test::LimitedWriter lossy{ 1 };
	CHECK_FALSE(encoder.encodeLossy(small, lossy));
	CHECK(lossy.shortWrites > 0);
}

TEST_CASE("WebP.extended_lossless_canvas")
{
	// VP8X with a VP8L pixel and trailing XMP. The canvas must match the embedded image.
	constexpr auto extended =
		"RIFF\x34\0\0\0WEBPVP8X\x0A\0\0\0\x04\0\0\0\0\0\0\0\0\0"
		"VP8L\x0A\0\0\0/\0\0\0\0\x88\xFE\x47\xFF\x03"
		"XMP \x04\0\0\0<x/>"sv;
	static_assert(extended.size() == 60);
	Blob bytes{ extended.data(), extended.size() };
	CHECK(Image{ View(bytes) } == Image{ 1, 1, Color{ 255, 0, 0 } });
	bytes[24] = Byte{ 1 }; // 2 × 1 canvas
	CHECK_FALSE(Image{ View(bytes) });
	bytes[25] = Byte{ 0x40 }; // Wider than Image::MaxWidth
	CHECK_FALSE(ImageDecoder::GetImageInfo(View(bytes)));
	CHECK_FALSE(Image{ View(bytes) });
}

TEST_CASE("WebP.invalid_and_animated")
{
	// Independent VP8L stream with single-symbol Huffman codes for a single red pixel.
	constexpr auto red = "RIFF\x16\0\0\0WEBPVP8L\x0A\0\0\0/\0\0\0\0\x88\xFE\x47\xFF\x03"sv;
	CHECK(Image{ Test::ChunkedReader{ red } } == Image{ 1, 1, Color{ 255, 0, 0 } });
	const auto reject = [](const Blob& bytes)
	{
		CHECK_FALSE(ImageDecoder::GetImageInfo(View(bytes), ImageFormat::WebP));
		CHECK_FALSE(Image{ View(bytes), PremultiplyAlpha::No, ImageFormat::WebP });
	};
	for (const size_t index : { 0u, 4u, 8u, 12u, 20u })
	{
		CAPTURE(index);
		Blob bad{ red.data(), red.size() };
		bad[index] = Byte{ 0 };
		reject(bad);
	}
	reject(Blob{ red.data(), red.size() - 1 });
	Blob corrupt{ red.data(), red.size() };
	std::fill(corrupt.begin() + 25, corrupt.end(), Byte{ 0xFF });
	CHECK(ImageDecoder::GetImageInfo(View(corrupt))); // The header is intact.
	CHECK_FALSE(Image{ View(corrupt) });

	// Two 100 ms frames (red, blue) on a 1x1 canvas.
	constexpr auto animation =
		"RIFF\x78\0\0\0WEBPVP8X\x0A\0\0\0\x02\0\0\0\0\0\0\0\0\0"
		"ANIM\x06\0\0\0\0\0\0\0\0\0"
		"ANMF\x22\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\x64\0\0\x02"
		"VP8L\x0A\0\0\0/\0\0\0\0\x88\xFE\x47\xFF\x03"
		"ANMF\x22\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\x64\0\0\x02"
		"VP8L\x0A\0\0\0/\0\0\0\0\x88\xE8\x7F\xFF\x03"sv;
	static_assert(animation.size() == 128);
	const Blob bytes{ animation.data(), animation.size() };
	const auto info = ImageDecoder::GetImageInfo(View(bytes), ImageFormat::WebP);
	REQUIRE(info);
	CHECK(info->isAnimated);
	const Image first{ View(bytes), PremultiplyAlpha::No, ImageFormat::WebP };
	CHECK(first == Image{ 1, 1, Color{ 255, 0, 0 } });
	const auto decoded = DecodeAnimatedImage(std::make_unique<MemoryViewReader>(animation.data(), animation.size()));
	REQUIRE(decoded);
	REQUIRE(decoded.image.size() == 2);
	CHECK(decoded.image.frames[0].image == first);
	CHECK(decoded.image.frames[1].image == Image{ 1, 1, Color{ 0, 0, 255 } });
}

TEST_CASE("WebPBenchmark.photo", "[.benchmark]")
{
	const Image photo{ U"example/bay.jpg", PremultiplyAlpha::No };
	REQUIRE(photo);
	const auto measure = [](const char* name, auto encode)
	{
		using Clock = std::chrono::steady_clock;
		std::array<double, 3> timings;
		size_t size = 0;
		for (double& ms : timings)
		{
			const auto start = Clock::now();
			const Blob bytes = encode();
			ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
			REQUIRE(bytes);
			size = bytes.size();
		}
		std::ranges::sort(timings);
		std::cout << name << " bytes=" << size << " encode_ms=" << timings[1] << '\n';
	};

	measure("PNG", [&] { return PNGEncoder{}.encode(photo); });
	measure("WebP lossless", [&] { return WebPEncoder{}.encode(photo); });
	measure("JPEG 90", [&] { return JPEGEncoder{}.encode(photo, 90); });
	measure("WebP 90", [&] { return WebPEncoder{}.encodeLossy(photo, 90); });
}
