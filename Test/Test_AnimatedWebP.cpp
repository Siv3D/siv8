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

namespace
{
	struct ExpectedFrame
	{
		Rect rect;
		uint32 milliseconds;
	};

	// Decode each ANMF with the still WebP decoder. Only lossy frames with ALPH
	// need a VP8X header, and these frames always cover the whole canvas.
	void CheckAnimation(const Blob& bytes, const AnimatedImage& straight,
		const std::span<const ExpectedFrame> frames, const bool lossy = false)
	{
		const auto tag = [&](const size_t pos)
		{
			return std::string_view{ reinterpret_cast<const char*>(bytes.data() + pos), 4 };
		};
		const auto read = [&](const size_t pos, const size_t length = 4)
		{
			uint32 value = 0;
			for (size_t i = 0; i < length; ++i)
			{
				value |= (uint32{ AsUint8(bytes[pos + i]) } << (8 * i));
			}
			return value;
		};
		REQUIRE(bytes.size() >= 44);
		REQUIRE(tag(0) == "RIFF");
		CHECK(read(4) == (bytes.size() - 8));
		CHECK(tag(8) == "WEBP");
		REQUIRE(tag(12) == "VP8X");
		REQUIRE(read(16) == 10);
		const Size size = straight.frames.front().image.size();
		CHECK(read(24, 3) == static_cast<uint32>(size.x - 1));
		CHECK(read(27, 3) == static_cast<uint32>(size.y - 1));
		REQUIRE(tag(30) == "ANIM");
		REQUIRE(read(34) == 6);
		CHECK(read(42, 2) == ((straight.size() == 1) ? 1u : straight.playCount));
		REQUIRE(frames.size() == straight.size());

		const auto animation = DecodeAnimatedImage(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()),
			{ .premultiplyAlpha = PremultiplyAlpha::No });
		REQUIRE(animation);
		REQUIRE(animation.image.size() == frames.size());
		CHECK(animation.image.playCount == ((straight.size() == 1) ? 1u : straight.playCount));

		Image canvas{ size, Color{ 0, 0 } };
		bool hasAlpha = false;
		size_t pos = 44;
		for (size_t i = 0; i < frames.size(); ++i)
		{
			CAPTURE(i, pos);
			REQUIRE((bytes.size() - pos) >= 24);
			REQUIRE(tag(pos) == "ANMF");
			const size_t length = read(pos + 4);
			REQUIRE(length >= 16);
			REQUIRE(length <= (bytes.size() - pos - 8));
			const size_t end = (pos + 8 + length);
			const Rect rect{ (read(pos + 8, 3) * 2), (read(pos + 11, 3) * 2),
				(read(pos + 14, 3) + 1), (read(pos + 17, 3) + 1) };
			REQUIRE(rect == frames[i].rect);
			CHECK(read(pos + 20, 3) == frames[i].milliseconds);
			CHECK(bytes[pos + 23] == Byte{ 2 }); // Overwrite, no disposal.
			pos += 24;
			const size_t start = pos;
			const auto checkChunk = [&](const std::string_view name)
			{
				REQUIRE((end - pos) >= 8);
				CHECK(tag(pos) == name);
				const size_t n = read(pos + 4);
				pos += 8;
				REQUIRE(n <= (end - pos));
				pos += n;
				if (n % 2)
				{
					REQUIRE(pos < end);
					CHECK(bytes[pos] == Byte{ 0 });
					++pos;
				}
			};
			const Image& expected = straight.frames[i].image;
			const bool alpha = std::ranges::any_of(expected, [](const Color c) { return (c.a != 255); });
			hasAlpha = (hasAlpha || alpha);
			Blob still{ bytes.data(), ((lossy && alpha) ? 30u : 12u) };
			if (lossy && alpha)
			{
				checkChunk("ALPH");
				still[20] = Byte{ 0x10 };
			}
			checkChunk(lossy ? "VP8 " : "VP8L");
			REQUIRE(pos == end);
			still.append(bytes.data() + start, (end - start));
			for (size_t j = 0; j < 4; ++j)
			{
				still[4 + j] = static_cast<Byte>((still.size() - 8) >> (j * 8));
			}
			const Image decoded{ MemoryViewReader{ still.data(), still.size() }, PremultiplyAlpha::No };
			REQUIRE(decoded.size() == rect.size);
			decoded.overwrite(canvas, rect.pos);
			CHECK(animation.image.frames[i].image == canvas);
			CHECK(animation.image.frames[i].duration == std::chrono::milliseconds{ frames[i].milliseconds });
			if (lossy)
			{
				// The full-frame path should match the same quality in the still encoder.
				CHECK(still == WebPEncoder{}.encodeLossy(expected, WebPEncoder::DefaultQuality, IsAlphaPremultiplied::No));
				CHECK(std::ranges::equal(canvas, expected, {}, &Color::a, &Color::a));
			}
			else
			{
				CHECK(canvas == expected);
			}
		}
		CHECK(pos == bytes.size());
		CHECK(read(20) == (hasAlpha ? 0x12u : 0x02u));
	}
}

TEST_CASE("AnimatedWebP.lossless_rectangles_and_timing")
{
	const Size size{ 9, 7 };
	Image atlas{ 14, 10, Color{ 80 } };
	const auto view = atlas(2, 1, size);
	AnimatedImage source;
	source.playCount = 65'535;
	MemoryWriter output;
	REQUIRE(output.write("PACK", 4) == 4);
	AnimatedWebPWriter writer{ output, size, { .premultiplied = IsAlphaPremultiplied::No, .playCount = source.playCount } };
	REQUIRE(writer);
	const auto add = [&](const Duration delay)
	{
		source.frames.push_back({ view.cloned(), delay });
		const int64 before = output.size();
		REQUIRE(writer.writeFrame(view, delay));
		CHECK(output.size() > before);
	};
	add((60_Hz).period());
	view[3, 5] = Color{ 11, 22, 33, 0 };
	view[6, 8] = Color{ 210, 77, 100, 128 };
	add((60_Hz).period());
	add((60_Hz).period());
	view[3, 5].r = 99; // Change only the RGB under zero alpha.
	add(0ms);
	view[6, 8] = Color{ 255 };
	add(16'777'215ms);
	REQUIRE(writer.close());
	CHECK(writer.frameCount() == source.size());
	CHECK(writer.duration().count() == Test::Approx(16'777.265).epsilon(1e-12));
	CHECK(output.getPos() == output.size());

	const Blob bytes = WebPEncoder{}.encode(source, { .premultiplied = IsAlphaPremultiplied::No });
	REQUIRE(bytes);
	Blob expected{ "PACK", 4 };
	expected.append(bytes.data(), bytes.size());
	CHECK(output.getBlob() == expected);
	// Only the origin must be even. The right and bottom edges can remain odd.
	const ExpectedFrame frames[]{
		{ Rect{ size }, 17 }, { { 4, 2, 5, 5 }, 16 }, { { 0, 0, 1, 1 }, 17 },
		{ { 4, 2, 2, 2 }, 0 }, { { 8, 6, 1, 1 }, 16'777'215 }
	};
	CheckAnimation(bytes, source, frames);
}

TEST_CASE("AnimatedWebP.lossy_full_frames_and_alpha")
{
	const WebPEncoder encoder;
	const Size size{ 17, 13 };
	Image image{ size, Arg::generator = [](const int32 x, const int32 y) { return Color{ x * 12, y * 18, 90 }; } };
	AnimatedImage source;
	source.playCount = 0;
	source.frames.push_back({ image, 50ms });
	image[3, 5] = Color{ 0, 128, 0, 128 };
	image[4, 7] = Color{ 0, 0 };
	source.frames.push_back({ image, 20ms });
	source.frames.push_back({ image, 30ms });
	const Blob bytes = encoder.encodeLossy(source);
	REQUIRE(bytes);
	const ExpectedFrame frames[]{ { Rect{ size }, 50 }, { Rect{ size }, 20 }, { Rect{ size }, 30 } };
	auto straight = source;
	for (auto& frame : straight.frames)
	{
		frame.image.unpremultiplyAlpha();
	}
	CHECK(encoder.encodeLossy(straight, 90, { .premultiplied = IsAlphaPremultiplied::No }) == bytes);
	CheckAnimation(bytes, straight, frames, true);
	const auto path = Test::OutputPath(U"webp/animated.webp");
	AnimatedWebPWriter writer{ path, size, { .lossyQuality = 90 } };
	for (const auto& frame : source.frames)
	{
		REQUIRE(writer.writeFrame(frame));
	}
	REQUIRE(writer.close());
	CHECK(Blob{ path } == bytes);
	const Blob low = encoder.encodeLossy(source, 0);
	const Blob high = encoder.encodeLossy(source, 100);
	CHECK(low != high);
	REQUIRE(encoder.saveLossy(source, path, -1));
	CHECK(Blob{ path } == low);
	MemoryWriter output;
	REQUIRE(encoder.encodeLossy(source, output, 101));
	CHECK(output.getBlob() == high);
}

TEST_CASE("AnimatedWebP.single_frame_and_seeking")
{
	struct Output final : MemoryWriter
	{
		bool seekable = false;

		bool setPos(const int64 pos) override
		{
			return (seekable && MemoryWriter::setPos(pos));
		}
	} output;
	AnimatedImage source;
	source.playCount = 0;
	source.frames.push_back({ Image{ 16'383, 1, Color{ 123 } }, 100ms });
	const auto& frame = source.frames.front();
	const Size size = frame.image.size();
	REQUIRE(WebPEncoder{}.encode(source, output));
	const ExpectedFrame frames[]{ { Rect{ size }, 100 } };
	CheckAnimation(output.getBlob(), source, frames);
	AnimatedWebPWriter writer;
	CHECK_FALSE(writer.open(output, size));
	CHECK(writer.error() == AnimatedImageEncodeError::SeekFailed);
	MemoryWriter single;
	REQUIRE(writer.open(single, size));
	REQUIRE(writer.writeFrame(frame));
	REQUIRE(writer.close());
	CHECK(single.getBlob() == output.getBlob());
	output.seekable = true;
	REQUIRE(writer.open(output, size));
	REQUIRE(writer.writeFrame(frame));
	output.seekable = false;
	CHECK_FALSE(writer.close());
	CHECK(writer.error() == AnimatedImageEncodeError::SeekFailed);
}

TEST_CASE("AnimatedWebP.limits_and_short_writes")
{
	const WebPEncoder encoder;
	AnimatedWebPWriter writer;
	MemoryWriter output;
	AnimatedImage source;
	source.frames.push_back({ Image{ 1, 1, Color{ 128, 0, 0, 128 } }, 100ms });
	const auto path = Test::OutputPath(U"webp/animated-preserve.webp");
	REQUIRE(encoder.save(source, path));
	const Blob original{ path };
	source.frames.front().image.unpremultiplyAlpha();
	const ExpectedFrame frames[]{ { Rect{ 1, 1 }, 100 } };
	CheckAnimation(original, source, frames);
	for (const Size size : { Size{ 16'384, 1 }, Size{ 1, 16'384 } })
	{
		CHECK_FALSE(writer.open(output, size));
		CHECK(writer.error() == AnimatedImageEncodeError::InvalidSize);
	}
	const Size size{ 1, 1 };
	source.playCount = 65'536;
	CHECK_FALSE(encoder.encode(source, output));
	CHECK_FALSE(writer.open(output, size, { .playCount = source.playCount }));
	CHECK(writer.error() == AnimatedImageEncodeError::InvalidOptions);
	CHECK(output.size() == 0);
	source.playCount = 1;
	source.frames.front().duration = 16'777'216ms;
	CHECK_FALSE(encoder.save(source, path));
	CHECK(Blob{ path } == original);
	REQUIRE(writer.open(output, size));
	CHECK_FALSE(writer.writeFrame(source.frames.front()));
	CHECK(writer.error() == AnimatedImageEncodeError::InvalidDuration);
	source.frames.front().duration = 50ms;
	Test::LimitedWriter partial{ 50 };
	CHECK_FALSE(encoder.encode(source, partial));
	CHECK(partial.shortWrites > 0);
	Test::LimitedWriter partialFrame{ 70 };
	REQUIRE(writer.open(partialFrame, size));
	CHECK_FALSE(writer.writeFrame(source.frames.front()));
	CHECK_FALSE(writer.close());
	CHECK(writer.error() == AnimatedImageEncodeError::WriteFailed);
}
