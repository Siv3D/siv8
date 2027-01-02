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
# include "../Siv3D/src/Siv3D/ImageProcessing/ColorQuantization.hpp"
# include <array>
# include <algorithm>
# include <cstring>

namespace
{
	[[nodiscard]]
	Image DecodeGIF(const Blob& bytes)
	{
		return Image{ MemoryViewReader{ bytes.data(), bytes.size() }, PremultiplyAlpha::No };
	}
}

TEST_CASE("GIF.local_palette_87a")
{
	// No global table. The image has a black/red local table and LZW codes Clear, 1, End.
	constexpr auto red =
		"GIF87a\x01\0\x01\0\0\0\0"
		"\x2C\0\0\0\0\x01\0\x01\0\x80"
		"\0\0\0\xFF\0\0"
		"\x02\x02\x4C\x01\0\x3B"sv;
	static_assert(red.size() == 35);
	CHECK(Image{ Test::ChunkedReader{ red } } == Image{ 1, 1, Color{ 255, 0, 0 } });
	CHECK_FALSE(Image{ Test::ChunkedReader{ red.substr(0, 29) } });
}

TEST_CASE("GIF.registration_and_stream_offsets")
{
	const Image image{ 17, 3, Palette::Orange };
	const Blob bytes = ImageEncoder::Encode(image, ImageFormat::GIF);
	REQUIRE(bytes.size() >= 16);
	CHECK(std::memcmp(bytes.data(), "GIF", 3) == 0);
	CHECK(bytes[bytes.size() - 1] == Byte{ 0x3B });
	CHECK(DecodeGIF(bytes) == image);

	MemoryWriter writer;
	REQUIRE(writer.write("PACK", 4) == 4);
	REQUIRE(ImageEncoder::Encode(image, ImageFormat::GIF, writer));
	const Blob& packet = writer.getBlob();
	CHECK(std::memcmp(packet.data(), "PACK", 4) == 0);
	Test::ChunkedReader reader{ packet, packet.ssize() };
	REQUIRE(reader.setPos(4) == 4);
	const auto info = ImageDecoder::GetImageInfo(reader);
	REQUIRE(info);
	CHECK(info->imageFormat == ImageFormat::GIF);
	CHECK(info->size == image.size());
	CHECK_FALSE(info->isAnimated);
	CHECK(reader.getPos() == 4);
	CHECK(Image{ std::move(reader) } == image);
}

TEST_CASE("GIF.exact_palette_limits")
{
	// Even colors that share their most significant bits must remain distinct.
	Image image{ 16, 16, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ x, y, 0 };
	} };
	const GIFEncoder encoder;
	for (const auto dither : { GIFDither::None_, GIFDither::Ordered, GIFDither::FloydSteinberg })
	{
		CAPTURE(dither);
		CHECK(DecodeGIF(encoder.encode(image, GIFEncodeOptions{ .dither = dither })) == image);
	}

	// Only the last pixel needs transparency. Opaque black is still a separate entry.
	image[15][15] = Color{ 0, 0 };
	CHECK(DecodeGIF(encoder.encode(image)) == image);

	// Exercise multiple LZW code-width changes and dictionary resets.
	Image noise{ 257, 129 };
	DefaultRNG rng{ uint64{ 12345 } };
	for (auto& pixel : noise)
	{
		pixel = Color{ static_cast<uint8>(rng()) };
	}
	CHECK(DecodeGIF(encoder.encode(noise)) == noise);
}

TEST_CASE("GIF.binary_alpha")
{
	const GIFEncoder encoder;
	const Color rgb{ 230, 45, 67 };
	Image image{ 4, 1, rgb };
	image[0][0].a = 0;
	image[0][1].a = 127;
	image[0][2].a = 128;
	Image expected{ 4, 1, rgb };
	CHECK(DecodeGIF(encoder.encode(image, GIFEncodeOptions{ .alphaThreshold = 0, .premultiplied = IsAlphaPremultiplied::No })) == expected);
	expected[0][0] = expected[0][1] = Color{ 0, 0 };
	CHECK(DecodeGIF(encoder.encode(image, IsAlphaPremultiplied::No)) == expected);
	expected[0][2] = Color{ 0, 0 };
	MemoryWriter writer;
	REQUIRE(encoder.encode(image, writer, GIFEncodeOptions{ .alphaThreshold = 255 }));
	CHECK(DecodeGIF(writer.getBlob()) == expected);

	const Image hidden{ 1, 1, rgb.withA(0) };
	CHECK(DecodeGIF(encoder.encode(hidden)) == Image{ 1, 1, Color{ 0, 0 } });

	const Image pma{ 1, 1, Color{ 128, 64, 0, 128 } };
	CHECK(DecodeGIF(encoder.encode(pma)) == Image{ 1, 1, Color{ 255, 128, 0 } });
	CHECK(DecodeGIF(encoder.encode(pma, GIFEncodeOptions{})) == DecodeGIF(encoder.encode(pma)));
}

TEST_CASE("GIF.alpha_threshold_strided_view")
{
	Image atlas{ 21, 5, Color{ 0, 0 } };
	const auto view = atlas(1, 1, 17, 3);
	view.fill(Color{ 20, 80, 190 });
	view[0][0] = Color{ 127, 0, 0, 127 };
	view[2][16] = Color{ 0, 64, 128, 128 };
	Image straight = view.cloned();
	straight.unpremultiplyAlpha();

	const GIFEncoder encoder;
	for (const uint8 threshold : std::array<uint8, 4>{ 0, 128, 129, 255 })
	{
		CAPTURE(threshold);
		GIFEncodeOptions options{ .alphaThreshold = threshold };
		const Blob encoded = encoder.encode(view, options);
		REQUIRE(encoded);
		options.premultiplied = IsAlphaPremultiplied::No;
		CHECK(encoded == encoder.encode(straight, options));
	}
}

TEST_CASE("GIF.max_colors")
{
	static_assert(std::same_as<GIFDither, ImageDither>);
	const GIFEncoder encoder;
	const Image gradient{ 32, 8, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ (x * 8), (y * 32), (x + y) };
	} };
	Image masked = gradient;
	masked[3][7] = Color{ 0, 0 };
	for (const auto dither : { ImageDither::None_, ImageDither::Ordered, ImageDither::FloydSteinberg })
	{
		CAPTURE(dither);
		const GIFEncodeOptions options{ .maxColors = 16, .dither = dither };
		const Blob bytes = encoder.encode(gradient, options);
		REQUIRE(bytes.size() >= 13);
		CHECK((AsUint8(bytes[10]) & 0x87) == 0x83); // Global color table with 16 entries.
		CHECK(DecodeGIF(bytes) == ImageProcessing::QuantizeColors(gradient, 16, dither));
		CHECK(DecodeGIF(encoder.encode(masked, options)) == ImageProcessing::QuantizeColors(masked, 15, dither));
	}

	// The threshold leaves one transparent entry and two distinct opaque colors.
	Image image{ 3, 1 };
	image[0][0] = Color{ 250, 199 };
	image[0][1] = Color{ 100, 200 };
	image[0][2] = Color{ 200 };
	GIFEncodeOptions options{ .maxColors = 3, .dither = ImageDither::None_, .alphaThreshold = 200,
		.premultiplied = IsAlphaPremultiplied::No };
	const Blob exact = encoder.encode(image, options);
	REQUIRE(exact.size() >= 13);
	CHECK((AsUint8(exact[10]) & 0x87) == 0x81); // Three entries padded to four.
	Image expected = image;
	expected[0][0] = Color{ 0, 0 };
	expected[0][1].a = 255;
	CHECK(DecodeGIF(exact) == expected);

	options.maxColors = 2;
	const Blob reduced = encoder.encode(image, options);
	REQUIRE(reduced.size() >= 13);
	CHECK((AsUint8(reduced[10]) & 0x87) == 0x80);
	expected[0][1] = expected[0][2] = Color{ 150 };
	CHECK(DecodeGIF(reduced) == expected);
}

TEST_CASE("GIF.gradient_dithering")
{
	// The first transparent row comes after more than 256 distinct opaque colors.
	const Image image{ 64, 65, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ (x * 4), (y * 3), (x + y), (((y % 8) == 7) ? 0 : 255) };
	} };
	const GIFEncoder encoder;
	const auto check = [&](const GIFDither dither)
	{
		CAPTURE(dither);
		const GIFEncodeOptions options{ .dither = dither };
		const Blob bytes = encoder.encode(image, options);
		REQUIRE(bytes);
		CHECK(encoder.encode(image, options) == bytes);
		Image decoded = DecodeGIF(bytes);
		REQUIRE(decoded.size() == image.size());
		CHECK(std::ranges::equal(decoded, image, {}, &Color::a, &Color::a));

		int32 error = 0;
		int32 count = 0;
		for (size_t i = 0; i < image.pixelCount(); ++i)
		{
			const Color src = image.data()[i];
			if (src.a)
			{
				const Color dst = decoded.data()[i];
				error += Abs(src.r - dst.r) + Abs(src.g - dst.g) + Abs(src.b - dst.b);
				++count;
			}
		}
		CHECK(error < (count * 3 * 12)); // Mean absolute error per visible channel.
		return decoded;
	};
	const Image nearest = check(GIFDither::None_);
	const Image ordered = check(GIFDither::Ordered);
	const Image diffused = check(GIFDither::FloydSteinberg);
	CHECK(nearest != ordered);
	CHECK(nearest != diffused);
	CHECK(ordered != diffused);
	CHECK(DecodeGIF(encoder.encode(image)) == diffused);
}

TEST_CASE("GIF.file_and_write_failures")
{
	const GIFEncoder encoder;
	const Image image{ 1, 1, Color{ 64, 32, 150, 127 } };
	const auto path = Test::OutputPath(U"gif/preserve.GIF");
	REQUIRE(image.save(path));
	CHECK(Image{ path } == Image{ 1, 1, Color{ 0, 0 } });
	REQUIRE(encoder.save(image, path, GIFEncodeOptions{ .alphaThreshold = 127, .premultiplied = IsAlphaPremultiplied::No }));
	CHECK(Image{ path } == Image{ 1, 1, Color{ 64, 32, 150 } });
	const Blob original{ path };
	REQUIRE(original.size() >= 16);
	MemoryWriter writer;
	CHECK_FALSE(encoder.encode(ImageView{}));
	CHECK_FALSE(encoder.encode(ImageView{}, writer));
	CHECK_FALSE(encoder.save(ImageView{}, path));
	for (const auto invalid : { GIFEncodeOptions{ .maxColors = 1 }, GIFEncodeOptions{ .maxColors = 257 },
		GIFEncodeOptions{ .dither = static_cast<ImageDither>(255) } })
	{
		CAPTURE(invalid.maxColors, invalid.dither);
		CHECK_FALSE(encoder.encode(image, invalid));
		CHECK_FALSE(encoder.encode(image, writer, invalid));
		CHECK_FALSE(encoder.save(image, path, invalid));
	}
	CHECK(writer.size() == 0);
	CHECK(Blob{ path } == original);

	for (const int64 limit : { isize{ 1 }, (original.ssize() - 1) })
	{
		CAPTURE(limit);
		Test::LimitedWriter limited{ limit };
		CHECK_FALSE(encoder.encode(image, limited, GIFEncodeOptions{ .alphaThreshold = 127, .premultiplied = IsAlphaPremultiplied::No }));
		CHECK(limited.shortWrites > 0);
	}
}

TEST_CASE("GIF.shared_palette")
{
	using namespace s3d::detail::ImageProcessing;
	// Subviews have a gap between rows. Together they exceed the sparse histogram capacity.
	const Image atlas{ 263, 65, Arg::generator = [](const int32 x, const int32 y)
	{
		return Color{ (x % 256), y, (x / 256), ((x == 262) ? 0 : 255) };
	} };
	const std::array<ImageView, 2> frames = { atlas(0, 0, 130, 65), atlas(133, 0, 130, 65) };
	const auto palette = BuildPalette(frames, 16, 128);
	REQUIRE(palette.size() == 16);
	ColorMapper mapper{ palette };
	std::vector<uint8> indices(frames[0].pixelCount());

	// Compare the lookup table with an exhaustive nearest-color search on a strided source.
	REQUIRE(mapper.map(frames[1], indices, 128, ImageDither::None_));
	const auto matches = [&]
	{
		size_t i = 0;
		for (int32 y = 0; y < frames[1].height(); ++y)
		{
			for (const Color c : frames[1].row(y))
			{
				const uint8 index = indices[i++];
				if ((palette.size() <= index) || (palette[index].a != c.a))
				{
					return false;
				}
				const auto distance = [c](const Color p)
				{
					const int32 r = (c.r - p.r), g = (c.g - p.g), b = (c.b - p.b);
					return (r * r + g * g + b * b);
				};
				for (const Color p : palette)
				{
					if (c.a && p.a && (distance(p) < distance(palette[index])))
					{
						return false;
					}
				}
			}
		}
		return true;
	};
	CHECK(matches());

	for (const auto method : { ImageDither::Ordered, ImageDither::FloydSteinberg })
	{
		REQUIRE(mapper.map(frames[0], indices, 128, method));
		const auto first = indices;
		REQUIRE(mapper.map(frames[1], indices, 128, method));
		REQUIRE(mapper.map(frames[0], indices, 128, method));
		CHECK(indices == first);
	}
}
