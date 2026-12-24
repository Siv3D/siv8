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
		// One play, no global table or loop extension. GCE follows the 13-byte header.
		REQUIRE(gif.size() > 21);
		CHECK((AsUint8(gif[10]) & 0x80) == 0);
		CHECK(AsUint8(gif[13]) == 0x21);
		CHECK(AsUint8(gif[14]) == 0xF9);
		CHECK((AsUint8(gif[16]) & 0x1D) == 0x09);
		CHECK(AsUint8(gif[19]) == 0);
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
