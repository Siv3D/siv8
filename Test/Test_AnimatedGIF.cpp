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

namespace
{
	using EncodeError = AnimatedGIFEncodeError;

	[[nodiscard]]
	AnimatedImage MovingSprite()
	{
		AnimatedImage animation;
		animation.frames.push_back({ Image{ 7, 3, Color{ 255, 0, 0 } }, 100ms });
		for (const int32 x : { 0, 5 })
		{
			Image frame{ 7, 3, Color{ 0, 0 } };
			frame(x, 1, 2, 2).fill(Color{ 0, 255, 0 });
			animation.frames.push_back({ std::move(frame), 40ms });
		}
		animation.frames.push_back({ Image{ 7, 3, Color{ 0, 0 } }, 20ms });
		animation.frames.push_back({ Image{ 7, 3, Color{ 0, 0, 255 } }, 50ms });
		return animation;
	}

	void CheckGIF(const Blob& bytes, const AnimatedImage& expected)
	{
		REQUIRE(bytes.size() >= 14);
		CHECK(bytes[bytes.size() - 1] == Byte{ 0x3B });
		const auto reader = [&] { return std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()); };
		const auto info = GetAnimatedImageInfo(reader());
		REQUIRE(info);
		CHECK(info->imageSize == expected.frames[0].image.size());
		CHECK(info->playCount == expected.playCount);
		CHECK(info->frameCount == expected.size());
		const auto decoded = DecodeAnimatedImage(reader());
		REQUIRE(decoded);
		REQUIRE(decoded.image.size() == expected.size());
		CHECK(decoded.image.playCount == expected.playCount);
		Duration duration{ 0 };
		for (size_t i = 0; i < expected.size(); ++i)
		{
			CAPTURE(i);
			const auto& frame = expected.frames[i];
			CHECK(decoded.image.frames[i].image == frame.image);
			CHECK(decoded.image.frames[i].duration.count() == Test::Approx(frame.duration.count()));
			duration += frame.duration;
		}
		CHECK(info->duration.count() == Test::Approx(duration.count()));
	}

	// Decoding composites each image onto the canvas and hides its stored rectangle.
	void CheckGIFRects(const Blob& bytes, const std::span<const Rect> expected, const bool transparent)
	{
		REQUIRE(bytes.size() >= 13);
		const auto byte = [&](const size_t p) { return AsUint8(bytes[p]); };
		const auto word = [&](const size_t p) { return (byte(p) | (byte(p + 1) << 8)); };
		const auto tableSize = [](const uint8 flags) { return ((flags & 0x80) ? (6u << (flags & 7)) : 0u); };
		size_t pos = (13 + tableSize(byte(10)));
		const auto skipBlocks = [&]
		{
			while (true)
			{
				REQUIRE(pos < bytes.size());
				const uint8 length = byte(pos++);
				if (length == 0)
				{
					return;
				}
				pos += length;
			}
		};
		REQUIRE((pos + 2) <= bytes.size());
		if ((byte(pos) == 0x21) && (byte(pos + 1) == 0xFF)) // Loop extension
		{
			pos += 2;
			skipBlocks();
		}
		for (const Rect rect : expected)
		{
			CAPTURE(pos);
			REQUIRE((pos + 19) <= bytes.size());
			REQUIRE(byte(pos) == 0x21);
			REQUIRE(byte(pos + 1) == 0xF9);
			REQUIRE(byte(pos + 2) == 4);
			CHECK((byte(pos + 3) & 0x1D) == (transparent ? 0x09 : 0x04)); // BACKGROUND + transparency or LEAVE
			if (transparent)
			{
				CHECK(byte(pos + 6) == 0);
			}
			pos += 8;
			REQUIRE(byte(pos) == 0x2C);
			const Rect stored{ word(pos + 1), word(pos + 3), word(pos + 5), word(pos + 7) };
			CHECK(stored == rect);
			pos += (11 + tableSize(byte(pos + 9))); // Image descriptor, local table, LZW code size
			skipBlocks();
		}
		REQUIRE((pos + 1) == bytes.size());
		CHECK(byte(pos) == 0x3B);
	}

	void CheckFrameEncoding(const AnimatedImage& source, const std::span<const Rect> rects,
		const Array<Color>& palette, const bool transparent)
	{
		const auto check = [&](const Blob& bytes)
		{
			CheckGIF(bytes, source);
			CheckGIFRects(bytes, rects, transparent);
		};
		const GIFEncoder encoder;
		check(encoder.encode(source));
		check(encoder.encode(source, { .paletteMode = GIFPaletteMode::PerFrame }));
		check(encoder.encode(source, { .palette = palette }));
		AnimatedGIFWriterOptions options;
		options.playCount = source.playCount;
		options.alphaThreshold = (transparent ? 128 : 0);
		for (const bool fixed : { false, true })
		{
			CAPTURE(fixed);
			if (fixed)
			{
				options.palette = palette;
			}
			MemoryWriter output;
			AnimatedGIFWriter writer{ output, source.frames.front().image.size(), options };
			REQUIRE(writer);
			for (const auto& frame : source.frames)
			{
				REQUIRE(writer.writeFrame(frame));
			}
			REQUIRE(writer.close());
			check(output.getBlob());
		}
	}
}

TEST_CASE("AnimatedGIF.opaque_rectangles")
{
	AnimatedImage source;
	source.playCount = 0;
	Image frame{ 9, 5, Color{ 80 } };
	frame[0, 0] = Color{ 10 };
	source.frames.push_back({ frame, 30ms });
	// The unchanged background moves from local index 1 to 0.
	frame[0, 0] = Color{ 80 };
	source.frames.push_back({ frame, 40ms });
	// The patch keeps local index 1 while its color changes.
	frame(7, 3, 2, 2).fill(Color{ 10 });
	source.frames.push_back({ frame, 50ms });
	frame(7, 3, 2, 2).fill(Color{ 140 });
	source.frames.push_back({ frame, 60ms });
	source.frames.push_back({ frame, 70ms });
	frame[4, 8] = Color{ 80 };
	source.frames.push_back({ frame, 80ms });
	frame(0, 1, 9, 2).fill(Color{ 10 });
	source.frames.push_back({ frame, 90ms });
	const Rect rects[]{
		{ 0, 0, 9, 5 }, { 0, 0, 1, 1 }, { 7, 3, 2, 2 }, { 7, 3, 2, 2 },
		{ 0, 0, 1, 1 }, { 8, 4, 1, 1 }, { 0, 1, 9, 2 }
	};
	CheckFrameEncoding(source, rects, { Color{ 140 }, Color{ 80 }, Color{ 10 } }, false);
}

TEST_CASE("AnimatedGIF.transparent_rectangles")
{
	AnimatedImage source;
	source.playCount = 3;
	Image frame{ 9, 5, Color{ 0, 0 } };
	frame[0, 0] = Color{ 80 };
	source.frames.push_back({ frame, 30ms });
	frame[0, 0] = Color{ 0, 0 };
	frame[2, 6] = Color{ 140 };
	frame[3, 5] = Color{ 80 };
	frame[3, 8] = Color{ 140 };
	frame[4, 6] = Color{ 80 };
	source.frames.push_back({ frame, 40ms });
	// BACKGROUND clears the previous image even when the next one is identical.
	source.frames.push_back({ frame, 50ms });
	source.frames.push_back({ Image{ frame.size(), Color{ 0, 0 } }, 60ms });
	source.frames.push_back({ frame, 70ms });
	const Rect rects[]{
		{ 0, 0, 9, 5 }, { 5, 2, 4, 3 }, { 5, 2, 4, 3 }, { 0, 0, 1, 1 }, { 5, 2, 4, 3 }
	};
	CheckFrameEncoding(source, rects, { Color{ 80 }, Color{ 140 } }, true);
}

TEST_CASE("AnimatedGIF.disposal_and_play_count")
{
	const GIFEncoder encoder;
	auto animation = MovingSprite();
	for (const uint32 count : { 0u, 1u, 3u, 65'536u })
	{
		animation.playCount = count;
		for (const auto mode : { GIFPaletteMode::Global, GIFPaletteMode::PerFrame })
		{
			CAPTURE(count, mode);
			const AnimatedGIFEncodeOptions options{ .maxColors = 4, .paletteMode = mode };
			const Blob bytes = encoder.encode(animation, options);
			CheckGIF(bytes, animation);
			CHECK(Image{ MemoryViewReader{ bytes.data(), bytes.size() } } == animation.frames[0].image);
			MemoryWriter packet;
			REQUIRE(packet.write("PACK", 4) == 4);
			REQUIRE(encoder.encode(animation, packet, options));
			Blob expected{ "PACK", 4 };
			expected.append(bytes.data(), bytes.size());
			CHECK(packet.getBlob() == expected);
		}
	}
	AnimatedImage single;
	single.playCount = 0;
	single.frames.push_back(animation.frames[3]);
	const Blob bytes = encoder.encode(single);
	single.playCount = 1;
	CheckGIF(bytes, single);
}

TEST_CASE("AnimatedGIF.palette_budget")
{
	AnimatedImage source;
	for (const int32 gray : { 0, 200 })
	{
		Image frame{ 2, 1, Color{ gray } };
		frame[0, 1] = Color{ gray + 40 };
		source.frames.push_back({ std::move(frame), 30ms });
	}
	const GIFEncoder encoder;
	AnimatedGIFEncodeOptions options{ .maxColors = 2, .dither = ImageDither::None_ };
	AnimatedImage reduced = source;
	reduced.frames[0].image.fill(Color{ 20 });
	reduced.frames[1].image.fill(Color{ 220 });
	CheckGIF(encoder.encode(source, options), reduced);
	options.paletteMode = GIFPaletteMode::PerFrame;
	CheckGIF(encoder.encode(source, options), source);

	// A fixed palette can fill the whole budget when no pixel needs transparency.
	options.paletteMode = GIFPaletteMode::Global;
	options.palette = Array<Color>{ Color{ 0, 0 }, Color{ 255, 42 } };
	reduced.frames[0].image.fill(Color{ 0 });
	reduced.frames[1].image.fill(Color{ 255 });
	CheckGIF(encoder.encode(source, options), reduced);
	// An explicit palette takes precedence over automatic palette selection.
	options.paletteMode = GIFPaletteMode::PerFrame;
	CheckGIF(encoder.encode(source, options), reduced);
	source.frames[1].image[0, 1].a = 0;
	CHECK_FALSE(encoder.encode(source, options));
	options.alphaThreshold = 0;
	options.premultiplied = IsAlphaPremultiplied::No;
	CheckGIF(encoder.encode(source, options), reduced);
	options.alphaThreshold = 128;
	options.palette = Array<Color>{ Color{ 0 } };
	reduced.frames[1].image.fill(Color{ 0 });
	reduced.frames[1].image[0, 1] = Color{ 0, 0 };
	CheckGIF(encoder.encode(source, options), reduced);
}

TEST_CASE("AnimatedGIF.local_transparent_slot")
{
	// Some decoders restore an opaque background unless the preceding frame
	// itself declares a transparent index, even when all its pixels are opaque.
	AnimatedImage source;
	Image pair{ 2, 1, Color{ 0 } };
	pair[0, 1] = Color{ 200 };
	source.frames.push_back({ pair, 40ms });
	source.frames.push_back({ Image{ 2, 1, Color{ 0, 0 } }, 50ms });
	const auto checkLocal = [&](const Blob& gif)
	{
		const Rect rects[]{ { 0, 0, 2, 1 }, { 0, 0, 1, 1 } };
		CheckGIFRects(gif, rects, true);
		CHECK((AsUint8(gif[10]) & 0x80) == 0);
	};

	const auto batch = GIFEncoder{}.encode(source, { .maxColors = 3, .paletteMode = GIFPaletteMode::PerFrame });
	checkLocal(batch);
	CheckGIF(batch, source);

	MemoryWriter output;
	AnimatedGIFWriter writer{ output, pair.size(), { .maxColors = 2, .playCount = 1 } };
	for (const auto& frame : source.frames)
	{
		REQUIRE(writer.writeFrame(frame));
	}
	REQUIRE(writer.close());
	checkLocal(output.getBlob());
	source.frames.front().image.fill(Color{ 100 });
	CheckGIF(output.getBlob(), source);
}

TEST_CASE("AnimatedGIF.shared_palette_stability")
{
	AnimatedImage source;
	Image ramp{ 256, 8, Arg::generator = [](const int32 x, int32) { return Color{ x }; } };
	source.frames.push_back({ ramp, 40ms });
	ramp(25, 1, 16, 6).fill(Color{ 255, 0, 0 });
	source.frames.push_back({ ramp, 60ms });
	const Array<ImageView> views{ source.frames[0].image, source.frames[1].image };
	const auto palette = ImageProcessing::BuildPalette(views, 8);
	AnimatedImage expected = source;
	for (auto& frame : expected.frames)
	{
		frame.image = ImageProcessing::ApplyPalette(frame.image, palette, ImageDither::Ordered);
	}
	const auto bytes = GIFEncoder{}.encode(source, { .maxColors = 8 });
	CheckGIF(bytes, expected);
	CHECK((AsUint8(bytes[10]) & 0x87) == 0x82);

	// Local palettes may change pixels outside the edited patch.
	expected = source;
	for (auto& frame : expected.frames)
	{
		frame.image = ImageProcessing::QuantizeColors(frame.image, 8, ImageDither::FloydSteinberg);
	}
	const AnimatedGIFEncodeOptions local{ .maxColors = 8, .dither = ImageDither::FloydSteinberg, .paletteMode = GIFPaletteMode::PerFrame };
	CheckGIF(GIFEncoder{}.encode(source, local), expected);

	// With this fixed palette the extra change in the corner still maps to white.
	source.frames[1].image[7, 255] = Color{ 254 };
	const Array<Color> colors{ Color{ 0 }, Color{ 255 }, Color{ 255, 0, 0 } };
	expected = source;
	for (auto& frame : expected.frames)
	{
		frame.image = ImageProcessing::ApplyPalette(frame.image, colors, ImageDither::None_);
	}
	const auto fixed = GIFEncoder{}.encode(source, { .dither = ImageDither::None_, .palette = colors });
	CheckGIF(fixed, expected);
	const Rect rects[]{ { 0, 0, 256, 8 }, { 25, 1, 16, 6 } };
	CheckGIFRects(fixed, rects, false);
}

TEST_CASE("AnimatedGIF.fixed_palette_dithering")
{
	const Array<Color> colors{ Color{ 0, 0 }, Color{ 255, 64 } };
	Image ramp{ 64, 8, Arg::generator = [](const int32 x, int32) { return Color{ (x * 4) }; } };
	ramp[3, 9] = Color{ 0, 0 };
	AnimatedImage source;
	source.frames.push_back({ ramp, 60ms });
	source.frames.push_back({ Image{ ramp.size(), Color{ 105 } }, 20ms });
	source.frames.push_back({ ramp, 30ms });
	for (const auto dither : { ImageDither::None_, ImageDither::Ordered, ImageDither::FloydSteinberg })
	{
		CAPTURE(dither);
		AnimatedImage expected = source;
		for (auto& frame : expected.frames)
		{
			frame.image = ImageProcessing::ApplyPalette(frame.image, colors, dither);
		}
		const AnimatedGIFEncodeOptions options{ .maxColors = 3, .dither = dither, .palette = colors };
		CheckGIF(GIFEncoder{}.encode(source, options), expected);
		MemoryWriter output;
		AnimatedGIFWriterOptions stream{ .maxColors = 3, .dither = dither, .playCount = 1, .palette = colors };
		AnimatedGIFWriter writer{ output, ramp.size(), stream };
		REQUIRE(writer);
		stream.palette->clear();
		for (const auto& frame : source.frames)
		{
			REQUIRE(writer.writeFrame(frame));
		}
		REQUIRE(writer.close());
		CheckGIF(output.getBlob(), expected);
	}
}

TEST_CASE("AnimatedGIF.alpha_and_strided_input")
{
	const Size size{ 3, 2 };
	Image atlas{ 7, 4, Color{ 0, 0, 255 } };
	atlas[1, 2] = Color{ 127, 0, 0, 127 };
	atlas[1, 3] = Color{ 0, 128, 0, 128 };
	const auto view = atlas(2, 1, size);
	AnimatedImage source;
	source.playCount = 0;
	source.frames.push_back({ view.cloned(), 40ms });
	source.frames.push_back({ Image{ size, Color{ 0, 0 } }, 50ms });
	AnimatedImage expected = source;
	expected.frames[0].image[0, 0] = Color{ 0, 0 };
	expected.frames[0].image[0, 1] = Color{ 0, 255, 0 };
	CheckGIF(GIFEncoder{}.encode(source), expected);
	MemoryWriter output;
	AnimatedGIFWriter writer{ output, size };
	REQUIRE(writer.writeFrame(view, 40ms));
	atlas.fill(Color{ 255 });
	AnimatedGIFWriter moved{ std::move(writer) };
	REQUIRE(moved.writeFrame(Image{ size, Color{ 0, 0 } }, 50ms));
	writer = std::move(moved);
	REQUIRE(writer.close());
	CheckGIF(output.getBlob(), expected);

	expected.frames[0].image[0, 0] = Color{ 127, 0, 0 };
	expected.frames[0].image[0, 1] = Color{ 0, 128, 0 };
	const AnimatedGIFEncodeOptions options{ .alphaThreshold = 127, .premultiplied = IsAlphaPremultiplied::No };
	CheckGIF(GIFEncoder{}.encode(source, options), expected);
	MemoryWriter straight;
	REQUIRE(writer.open(straight, size, AnimatedGIFWriterOptions{ .alphaThreshold = 127, .premultiplied = IsAlphaPremultiplied::No }));
	for (const auto& frame : source.frames)
	{
		REQUIRE(writer.writeFrame(frame));
	}
	REQUIRE(writer.close());
	CheckGIF(straight.getBlob(), expected);
}

TEST_CASE("AnimatedGIF.cumulative_timing")
{
	MemoryWriter output;
	AnimatedGIFWriter writer;
	const Size size{ 1, 1 };
	REQUIRE(writer.open(output, size));
	CHECK(writer.isOpen());
	CHECK(writer.imageSize() == size);
	CHECK(writer.frameCount() == 0);
	CHECK(writer.error() == EncodeError::None_);
	AnimatedImage source;
	source.playCount = 0;
	AnimatedImage expected = source;
	int32 previous = 0;
	for (int32 i = 1; i <= 30; ++i)
	{
		// Identical frames must keep their individual, cumulatively rounded delays.
		const Image frame{ size, Color{ 123 } };
		source.frames.push_back({ frame, Duration{ 1.0 / 30 } });
		REQUIRE(writer.writeFrame(source.frames.back()));
		const int32 ticks = ((i * 100 + 15) / 30);
		expected.frames.push_back({ frame, Milliseconds{ (ticks - previous) * 10 } });
		CHECK(writer.duration().count() == Test::Approx(ticks / 100.0));
		previous = ticks;
	}
	for (const auto delay : { 0ms, 655350ms })
	{
		source.frames.push_back({ Image{ size, Color{ 0 } }, delay });
		expected.frames.push_back(source.frames.back());
		REQUIRE(writer.writeFrame(source.frames.back()));
	}
	REQUIRE(writer.close());
	CHECK_FALSE(writer.isOpen());
	CHECK(writer.frameCount() == expected.size());
	CHECK(writer.imageSize() == size);
	CHECK(writer.duration().count() == Test::Approx(656.35));
	CheckGIF(output.getBlob(), expected);
	CheckGIF(GIFEncoder{}.encode(source), expected);
}

TEST_CASE("AnimatedGIF.fractional_frame_boundaries")
{
	// At 24 Hz the third frame ends at 125 ms, halfway between two GIF ticks.
	// Quantizing each duration before adding can move this boundary one tick back.
	const Image pixel{ 1, 1, Color{ 72 } };
	MemoryWriter output;
	AnimatedGIFWriter writer{ output, pixel.size() };
	for (int32 i = 1; i <= 24; ++i)
	{
		REQUIRE(writer.writeFrame(pixel, (24_Hz).period()));
		const int32 ticks = ((100 * i + 12) / 24);
		CHECK(writer.duration().count() == Test::Approx(ticks / 100.0));
	}
	REQUIRE(writer.close());
	const auto& bytes = output.getBlob();
	const auto result = DecodeAnimatedImage(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()));
	REQUIRE(result);
	REQUIRE(result.image.size() == 24);
	CHECK(result.image.frames[2].duration == 50ms);
	CHECK(result.image.frames[3].duration == 40ms);
	CHECK(writer.duration() == 1s);
}

TEST_CASE("AnimatedGIF.invalid_input")
{
	const GIFEncoder encoder;
	const auto source = MovingSprite();
	const Size size = source.frames[0].image.size();
	MemoryWriter output;
	CHECK_FALSE(encoder.encode(AnimatedImage{}, output));
	for (const auto& options : { AnimatedGIFEncodeOptions{ .maxColors = 1 }, AnimatedGIFEncodeOptions{ .maxColors = 257 },
		AnimatedGIFEncodeOptions{ .dither = static_cast<ImageDither>(255) },
		AnimatedGIFEncodeOptions{ .paletteMode = static_cast<GIFPaletteMode>(255) },
		AnimatedGIFEncodeOptions{ .palette = Array<Color>{} },
		AnimatedGIFEncodeOptions{ .paletteMode = static_cast<GIFPaletteMode>(255), .palette = Array<Color>{ Color{ 0 } } } })
	{
		CHECK_FALSE(encoder.encode(source, options));
		CHECK_FALSE(encoder.encode(source, output, options));
	}
	auto invalid = source;
	invalid.playCount = 65'537;
	CHECK_FALSE(encoder.encode(invalid, output));
	invalid = source;
	invalid.frames.back().image = Image{ 1, 1, Color{ 0 } };
	CHECK_FALSE(encoder.encode(invalid, output));
	CHECK(output.size() == 0);

	AnimatedGIFWriter writer;
	CHECK_FALSE(writer.writeFrame(source.frames[0]));
	CHECK(writer.error() == EncodeError::NotOpen);
	BinaryFileWriter closed;
	CHECK_FALSE(writer.open(closed, size));
	CHECK(writer.error() == EncodeError::OpenFailed);
	for (const Size bad : { Size{ 0, 1 }, Size{ 1, -1 }, Size{ Image::MaxWidth + 1, 1 } })
	{
		CHECK_FALSE(writer.open(output, bad));
		CHECK(writer.error() == EncodeError::InvalidSize);
	}
	const Array<Color> colors{ Color{ 0 }, Color{ 255 } };
	for (const auto& options : { AnimatedGIFWriterOptions{ .maxColors = 1 }, AnimatedGIFWriterOptions{ .maxColors = 257 },
		AnimatedGIFWriterOptions{ .dither = static_cast<ImageDither>(255) }, AnimatedGIFWriterOptions{ .playCount = 65'537 },
		AnimatedGIFWriterOptions{ .palette = Array<Color>{} }, AnimatedGIFWriterOptions{ .maxColors = 2, .palette = colors } })
	{
		CHECK_FALSE(writer.open(output, size, options));
		CHECK(writer.error() == EncodeError::InvalidOptions);
	}
	CHECK(output.size() == 0);
	REQUIRE(writer.open(output, size, AnimatedGIFWriterOptions{ .maxColors = 2, .alphaThreshold = 0, .palette = colors }));
	REQUIRE(writer.writeFrame(source.frames[0]));
	REQUIRE(writer.close());
	REQUIRE(writer.open(output, size));
	CHECK_FALSE(writer.close());
	CHECK(writer.error() == EncodeError::NoFrames);
	REQUIRE(writer.open(output, size));
	CHECK_FALSE(writer.writeFrame(Image{ 1, 1, Color{ 0 } }, 40ms));
	CHECK(writer.error() == EncodeError::InvalidFrame);
	for (const double seconds : { -0.001, 655.351, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN() })
	{
		CAPTURE(seconds);
		invalid = source;
		invalid.frames.back().duration = Duration{ seconds };
		CHECK_FALSE(encoder.encode(invalid));
		REQUIRE(writer.open(output, size));
		CHECK_FALSE(writer.writeFrame(invalid.frames.back()));
		CHECK_FALSE(writer.isOpen());
		CHECK_FALSE(writer.close());
		CHECK(writer.error() == EncodeError::InvalidDuration);
	}
}

TEST_CASE("AnimatedGIF.short_writes")
{
	const auto source = MovingSprite();
	const Size size = source.frames[0].image.size();
	const GIFEncoder encoder;
	const Blob batch = encoder.encode(source);
	REQUIRE(batch.size() >= 14);
	MemoryWriter output;
	AnimatedGIFWriter writer{ output, size };
	for (const auto& frame : source.frames)
	{
		REQUIRE(writer.writeFrame(frame));
	}
	REQUIRE(writer.close());
	for (const int64 limit : { isize{ 1 }, (batch.ssize() / 2), (batch.ssize() - 1) })
	{
		Test::LimitedWriter limited{ limit };
		CHECK_FALSE(encoder.encode(source, limited));
		CHECK(limited.shortWrites > 0);
	}
	for (const int64 limit : { int64{ 1 }, (output.size() / 2), (output.size() - 1) })
	{
		CAPTURE(limit);
		Test::LimitedWriter limited{ limit };
		if (writer.open(limited, size))
		{
			for (const auto& frame : source.frames)
			{
				if (not writer.writeFrame(frame))
				{
					break;
				}
			}
		}
		CHECK_FALSE(writer.close());
		CHECK(writer.error() == EncodeError::WriteFailed);
		CHECK(limited.shortWrites > 0);
	}

	struct ThrowingWriter final : MemoryWriter
	{
		using MemoryWriter::write;
		int32 calls = 0;

		int64 write(const void*, int64) override
		{
			++calls;
			throw std::bad_alloc{};
		}
	} throwing;
	CHECK_FALSE(writer.open(throwing, size));
	CHECK(writer.error() == EncodeError::WriteFailed);
	CHECK(throwing.calls == 1);
}

TEST_CASE("AnimatedGIF.borrowed_output_cancellation")
{
	const Image pixel{ 1, 1, Color{ 127 } };
	MemoryWriter output;
	MemoryWriter other;
	int64 end = 0;
	{
		AnimatedGIFWriter writer{ output, pixel.size() };
		REQUIRE(writer.writeFrame(pixel, 20ms));
		end = output.size();
		writer.cancel();
		CHECK(output.size() == end);
		REQUIRE(writer.open(output, pixel.size()));
		REQUIRE(writer.writeFrame(pixel, 20ms));
		end = output.size();
		REQUIRE(writer.open(other, pixel.size()));
		CHECK(output.size() == end);
		REQUIRE(writer.writeFrame(pixel, 30ms));
		end = other.size();
	}
	// cgif normally emits the trailer when freeing the stream. Cancellation must not.
	CHECK(other.size() == end);
	CHECK(other.write("END", 3) == 3);
	CHECK(other.size() == (end + 3));
}

TEST_CASE("AnimatedGIF.file_commit_and_cancel")
{
	const auto root = Test::OutputPath(U"gif/animated/");
	const auto path = (root + U"sprite.gif");
	const GIFEncoder encoder;
	const auto source = MovingSprite();
	const auto& first = source.frames[0];
	const Size size = first.image.size();
	REQUIRE(encoder.save(source, path));
	const Blob original{ path };
	CheckGIF(original, source);
	auto invalid = source;
	invalid.frames.back().image = Image{};
	CHECK_FALSE(encoder.save(invalid, (root + U"invalid/out.gif")));
	CHECK_FALSE(FileSystem::Exists(root + U"invalid/"));
	CHECK_FALSE(encoder.save(invalid, path));
	CHECK(Blob{ path } == original);
	{
		AnimatedGIFWriter unfinished{ path, size };
		REQUIRE(unfinished.writeFrame(first));
	}
	CHECK(Blob{ path } == original);
	AnimatedGIFWriter writer{ path, size };
	REQUIRE(writer.writeFrame(first));
	REQUIRE(writer.open(path, size));
	CHECK(writer.frameCount() == 0);
	REQUIRE(writer.writeFrame(first));
	writer.cancel();
	CHECK_FALSE(writer.isOpen());
	CHECK(writer.frameCount() == 0);
	CHECK(Blob{ path } == original);

	REQUIRE(writer.open(path, size));
	REQUIRE(writer.writeFrame(first));
	CHECK_FALSE(writer.writeFrame(ImageView{}, 40ms));
	CHECK_FALSE(writer.close());
	CHECK(writer.error() == EncodeError::InvalidFrame);
	CHECK(Blob{ path } == original);
	CHECK(FileSystem::DirectoryContents(root).size() == 1);

	REQUIRE(writer.open(path, size, AnimatedGIFWriterOptions{ .playCount = 1 }));
	REQUIRE(writer.writeFrame(source.frames[1]));
	REQUIRE(writer.writeFrame(source.frames[2]));
	CHECK(Blob{ path } == original);
	REQUIRE(writer.close());
	AnimatedImage expected;
	expected.frames = { source.frames[1], source.frames[2] };
	CheckGIF(Blob{ path }, expected);
	CHECK(FileSystem::DirectoryContents(root).size() == 1);
}
