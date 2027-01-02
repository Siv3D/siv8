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
# include <cstring>

namespace
{
	using DecodeError = AnimatedImageDecodeError;
	using Status = AnimatedImageReadStatus;

	struct ForwardReader final : MemoryViewReader
	{
		using MemoryViewReader::MemoryViewReader;
		using MemoryViewReader::read;
		using MemoryViewReader::lookahead;

		bool supportsLookahead() const noexcept override { return false; }
		int64 setPos(int64) override { return -1; }
		int64 skip(const int64 n) override { return ((n < 0) ? -1 : MemoryViewReader::skip(n)); }
		int64 read(void* dst, const int64 n) override { return MemoryViewReader::read(dst, Min<int64>(1, n)); }
		int64 read(void*, int64, int64) override { return 0; }
		int64 lookahead(void*, int64) const override { return 0; }
		int64 lookahead(void*, int64, int64) const override { return 0; }
	};

	[[nodiscard]]
	auto Forward(const Blob& bytes)
	{
		return std::make_unique<ForwardReader>(bytes.data(), bytes.size());
	}

	// A 5x3 canvas with a nontransparent background hint and three plays.
	[[nodiscard]]
	Blob Header()
	{
		constexpr auto header =
			"RIFF\0\0\0\0WEBPVP8X\x0A\0\0\0\x12\0\0\0\x04\0\0\x02\0\0"
			"ANIM\x06\0\0\0\x10\x20\x30\xFF\x03\0"sv;
		static_assert(header.size() == 44);
		return Blob{ header.data(), header.size() };
	}

	// Use still bitstreams to exercise offsets, blending and disposal independently
	// of our animation encoder, which always overwrites the entire frame rectangle.
	void AddFrame(Blob& bytes, const Blob& still, const Rect rect, const uint8 ms, const uint8 flags)
	{
		REQUIRE(still.size() >= 30);
		const size_t start = (std::memcmp(still.data() + 12, "VP8X", 4) == 0) ? 30 : 12;
		uint8 chunk[24]{ 'A', 'N', 'M', 'F' };
		chunk[8] = static_cast<uint8>(rect.x / 2);
		chunk[11] = static_cast<uint8>(rect.y / 2);
		chunk[14] = static_cast<uint8>(rect.w - 1);
		chunk[17] = static_cast<uint8>(rect.h - 1);
		chunk[20] = ms;
		chunk[23] = flags;
		const size_t pos = bytes.size();
		bytes.append(chunk, sizeof(chunk));
		bytes.append(still.data() + start, (still.size() - start));
		for (size_t i = 0; i < 4; ++i)
		{
			bytes[pos + 4 + i] = static_cast<Byte>((bytes.size() - pos - 8) >> (8 * i));
			bytes[4 + i] = static_cast<Byte>((bytes.size() - 8) >> (8 * i));
		}
	}
}

TEST_CASE("AnimatedWebPDecoder.mixed_frames_blend_and_disposal")
{
	const WebPEncoder encoder;
	Blob bytes = Header();
	Image first{ 3, 3, Color{ 255, 0, 0 } };
	first[1, 1] = Color{ 100, 160, 30, 128 };
	first[2, 2] = Color{ 11, 22, 33, 0 };
	AddFrame(bytes, encoder.encode(first, IsAlphaPremultiplied::No), Rect{ 2, 0, 3, 3 }, 0, 2);
	Image canvas{ 5, 3, Color{ 0, 0 } };
	first.overwrite(canvas, Point{ 2, 0 });
	AnimatedImage expected;
	expected.frames.push_back({ canvas, 0ms });

	Image overlay{ 2, 2, Color{ 70, 80, 90, 0 } };
	overlay[0, 0] = overlay[1, 1] = Color{ 0, 255, 0, 128 };
	AddFrame(bytes, encoder.encode(overlay, IsAlphaPremultiplied::No), Rect{ 2, 0, 2, 2 }, 17, 1); // Blend, then dispose.
	// Reference values for libwebp's straight RGBA integer blend.
	canvas[0, 2] = Color{ 126, 127, 0 };
	canvas[1, 3] = Color{ 33, 223, 9, 192 };
	expected.frames.push_back({ canvas, 17ms });
	canvas(2, 0, 2, 2).fill(Color{ 0, 0 });
	const Image dot{ 1, 1, Color{ 0, 0, 255 } };
	AddFrame(bytes, encoder.encode(dot), Rect{ 0, 2, 1, 1 }, 23, 2);
	canvas[2, 0] = dot[0, 0];
	expected.frames.push_back({ canvas, 23ms });

	// Both ALPH + VP8 and plain VP8 should match the corresponding still decode.
	for (const int32 alpha : { 127, 255 })
	{
		const Image sample{ 5, 3, Color{ 100, 120, 140, alpha } };
		const Blob still = encoder.encodeLossy(sample, WebPEncoder::DefaultQuality, IsAlphaPremultiplied::No);
		AddFrame(bytes, still, Rect{ 5, 3 }, 40, 2);
		expected.frames.push_back({ Image{ MemoryViewReader{ still.data(), still.size() }, PremultiplyAlpha::No }, 40ms });
	}

	const auto info = GetAnimatedImageInfo(Forward(bytes));
	REQUIRE(info);
	CHECK(info->imageSize == canvas.size());
	CHECK(info->playCount == 3);
	CHECK(info->frameCount == expected.size());
	CHECK(info->duration.count() == Test::Approx(0.12));
	CHECK(Image{ MemoryViewReader{ bytes.data(), bytes.size() }, PremultiplyAlpha::No } == expected.frames.front().image);
	const auto decoded = DecodeAnimatedImage(Forward(bytes), { .premultiplyAlpha = PremultiplyAlpha::No });
	REQUIRE(decoded);
	REQUIRE(decoded.image.size() == expected.size());
	CHECK(decoded.image.playCount == 3);
	AnimatedImageReader reader{ Forward(bytes) };
	REQUIRE(reader);
	CHECK(reader.imageSize() == canvas.size());
	CHECK(reader.playCount() == 3);
	AnimatedImageFrame frame{ Image{ canvas.size() }, 0ms };
	const Color* const storage = frame.image.data();
	for (size_t i = 0; i < expected.size(); ++i)
	{
		CAPTURE(i);
		auto& reference = expected.frames[i];
		CHECK(decoded.image.frames[i].image == reference.image);
		CHECK(decoded.image.frames[i].duration == reference.duration);
		REQUIRE(reader.readFrame(frame) == Status::Frame);
		CHECK(frame.image.data() == storage);
		reference.image.premultiplyAlpha();
		CHECK(frame.image == reference.image);
		CHECK(frame.duration == reference.duration);
	}
	CHECK(reader.readFrame(frame) == Status::EndOfStream);
	CHECK(reader);
}

TEST_CASE("AnimatedWebPDecoder.riff_boundary_and_single_frame")
{
	Blob bytes = Header();
	const Image patch{ 1, 1, Color{ 255, 128, 33, 77 } };
	AddFrame(bytes, WebPEncoder{}.encode(patch, IsAlphaPremultiplied::No), Rect{ 4, 2, 1, 1 }, 50, 2);
	Blob packet{ "PACK", 4 };
	packet.append(bytes.data(), bytes.size());
	const int64 end = packet.ssize();
	packet.append(bytes.data() + 44, (bytes.size() - 44)); // Another ANMF outside the RIFF.
	Test::ChunkedReader view{ packet, end };
	REQUIRE(view.setPos(4) == 4);
	const auto info = ImageDecoder::GetImageInfo(view);
	REQUIRE(info);
	CHECK(view.getPos() == 4);
	CHECK_FALSE(info->isAnimated);
	CHECK(info->size == Size{ 5, 3 });
	Image expected{ 5, 3, Color{ 0, 0 } };
	expected[2, 4] = patch[0, 0];
	CHECK(Image{ std::move(view), PremultiplyAlpha::No } == expected);
	const auto input = [&]
	{
		auto reader = std::make_unique<Test::ChunkedReader>(packet, end);
		REQUIRE(reader->setPos(4) == 4);
		return reader;
	};
	const auto animation = GetAnimatedImageInfo(input());
	REQUIRE(animation);
	CHECK(animation->frameCount == 1);
	CHECK(animation->playCount == 1);
	CHECK(animation->duration == 50ms);
	const auto decoded = DecodeAnimatedImage(input(), { .premultiplyAlpha = PremultiplyAlpha::No });
	REQUIRE(decoded);
	REQUIRE(decoded.image.size() == 1);
	CHECK(decoded.image.playCount == 1);
	CHECK(decoded.image.frames.front().image == expected);
}

TEST_CASE("AnimatedWebPDecoder.limits")
{
	AnimatedImage source;
	source.frames.push_back({ Image{ 2, 1, Color{ 255 } }, 20ms });
	source.frames.push_back({ Image{ 2, 1, Color{ 0 } }, 40ms });
	const Blob bytes = WebPEncoder{}.encode(source);
	REQUIRE(bytes);
	AnimatedImageReader reader{ Forward(bytes), { .maxDecodedBytes = 8, .maxFrames = 2 } };
	REQUIRE(reader);
	REQUIRE(reader.readFrame());
	REQUIRE(reader.readFrame());
	CHECK(reader.readFrame().status == Status::EndOfStream);
	const auto limited = DecodeAnimatedImage(Forward(bytes), { .maxDecodedBytes = 8 });
	CHECK(limited.error == DecodeError::DecodedBytesLimitExceeded);
	CHECK(limited.image.isEmpty());
	CHECK_FALSE(reader.open(Forward(bytes), { .maxDecodedBytes = 7 }));
	CHECK(reader.error() == DecodeError::DecodedBytesLimitExceeded);
	CHECK_FALSE(reader.open(Forward(bytes), { .maxWorkingMemoryBytes = 1 }));
	CHECK(reader.error() == DecodeError::WorkingMemoryLimitExceeded);
	REQUIRE(reader.open(Forward(bytes), { .maxFrames = 1 }));
	AnimatedImageFrame frame;
	REQUIRE(reader.readFrame(frame) == Status::Frame);
	CHECK(reader.readFrame(frame) == Status::Error);
	CHECK(reader.error() == DecodeError::TooManyFrames);
	CHECK_FALSE(reader);
	CHECK(frame.image == source.frames.front().image);
}

TEST_CASE("AnimatedWebPDecoder.still_and_malformed_input")
{
	const WebPEncoder encoder;
	const Image pixel{ 1, 1, Color{ 128 } };
	const Image translucent{ 1, 1, Color{ 0, 128 } };
	for (const Blob& still : { encoder.encode(pixel), encoder.encodeLossy(pixel), encoder.encodeLossy(translucent) })
	{
		CHECK_FALSE(GetAnimatedImageInfo(Forward(still)));
		CHECK(DecodeAnimatedImage(Forward(still)).error == DecodeError::NotAnimated);
	}
	Blob bytes = Header();
	AddFrame(bytes, encoder.encode(pixel), Rect{ 0, 0, 1, 1 }, 30, 2);
	const size_t second = bytes.size();
	AddFrame(bytes, encoder.encode(pixel), Rect{ 2, 0, 1, 1 }, 40, 2);
	const auto shortRead = DecodeAnimatedImage(std::make_unique<Test::ChunkedReader>(bytes, static_cast<int64>(second + 24)));
	CHECK(shortRead.error == DecodeError::ReadError);
	CHECK(shortRead.image.isEmpty());
	Blob truncated{ bytes.data(), (bytes.size() - 1) };
	CHECK_FALSE(DecodeAnimatedImage(Forward(truncated)));
	Blob mismatch = bytes;
	mismatch[second + 14] = Byte{ 1 }; // 2x1 ANMF containing a 1x1 bitstream.
	CHECK_FALSE(DecodeAnimatedImage(Forward(mismatch)));
	bytes[second + 8] = Byte{ 3 }; // x = 6 is outside the 5-pixel canvas.
	CHECK_FALSE(GetAnimatedImageInfo(Forward(bytes)));
	const auto bad = DecodeAnimatedImage(Forward(bytes));
	CHECK(bad.error == DecodeError::InvalidData);
	CHECK(bad.image.isEmpty());
	AnimatedImageReader reader{ Forward(bytes) };
	REQUIRE(reader);
	REQUIRE(reader.readFrame());
	CHECK(reader.readFrame().status == Status::Error);
	CHECK(reader.error() == DecodeError::InvalidData);
}

TEST_CASE("AnimatedWebPDecoder.disposal_excludes_right_and_bottom_edges")
{
	const WebPEncoder encoder;
	Blob bytes = Header();
	const Image red{ 5, 3, Color{ 255, 0, 0 } };
	AddFrame(bytes, encoder.encode(red), Rect{ 5, 3 }, 10, 2);
	const Image white{ 2, 2, Color{ 255 } };
	AddFrame(bytes, encoder.encode(white), Rect{ 2, 2 }, 20, 3);
	const size_t start = bytes.size();
	const Color green{ 0, 255, 0, 128 };
	const Image overlay{ 5, 3, green };
	AddFrame(bytes, encoder.encode(overlay, IsAlphaPremultiplied::No), Rect{ 5, 3 }, 30, 0);
	// Two canvases, a full overlay and the compressed ANMF payload.
	const uint64 budget = (3 * 5 * 3 * sizeof(Color) + bytes.size() - start - 24);
	const auto decoded = DecodeAnimatedImage(Forward(bytes),
		{ .maxWorkingMemoryBytes = budget, .premultiplyAlpha = PremultiplyAlpha::No });
	REQUIRE(decoded);
	REQUIRE(decoded.image.size() == 3);
	const Image& last = decoded.image.frames.back().image;
	CHECK(last[1, 1] == green);
	CHECK(last[1, 2] == Color{ 126, 127, 0 });
	CHECK(last[2, 1] == Color{ 126, 127, 0 });
	const auto limited = DecodeAnimatedImage(Forward(bytes), { .maxWorkingMemoryBytes = (budget - 1) });
	CHECK(limited.error == DecodeError::WorkingMemoryLimitExceeded);
	CHECK(limited.image.isEmpty());
}

TEST_CASE("AnimatedWebPDecoder.duration_exceeds_signed_timestamp")
{
	const Image pixel{ 1, 1, Color{ 255 } };
	const Blob still = WebPEncoder{}.encode(pixel);
	Blob bytes = Header();
	for (int32 i = 0; i < 132; ++i)
	{
		const size_t start = bytes.size();
		AddFrame(bytes, still, Rect{ 1, 1 }, 255, 2);
		bytes[start + 21] = bytes[start + 22] = Byte{ 255 };
	}
	const auto info = GetAnimatedImageInfo(Forward(bytes));
	REQUIRE(info);
	CHECK(info->frameCount == 132);
	CHECK(info->duration == 2'214'592'380ms);
}
