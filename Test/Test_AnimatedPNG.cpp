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
	using EncodeError = AnimatedImageEncodeError;

	// Check the emitted chunk bytes independently of the encoder and decoder.
	[[nodiscard]]
	uint32 ChunkCRC(const std::span<const uint8> bytes)
	{
		uint32 crc = 0xFFFFFFFFu;
		for (const uint8 byte : bytes)
		{
			crc ^= byte;
			for (int32 bit = 0; bit < 8; ++bit)
			{
				crc = ((crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u));
			}
		}
		return ~crc;
	}

	void CheckChunks(const Blob& bytes, const uint32 plays, const std::span<const Rect> rects)
	{
		const auto* data = reinterpret_cast<const uint8*>(bytes.data());
		const auto read32 = [](const uint8* p)
		{
			return ((uint32{ p[0] } << 24) | (uint32{ p[1] } << 16) | (uint32{ p[2] } << 8) | p[3]);
		};
		size_t frame = 0;
		uint32 sequence = 0;
		bool hasControl = false;
		bool hasData = false;
		for (size_t pos = 8; pos < bytes.size();)
		{
			REQUIRE((bytes.size() - pos) >= 12);
			const size_t length = read32(data + pos);
			REQUIRE(length <= (bytes.size() - pos - 12));
			const std::string_view type{ reinterpret_cast<const char*>(data + pos + 4), 4 };
			const uint8* const payload = (data + pos + 8);
			CAPTURE(pos, type, frame);
			CHECK(read32(payload + length) == ChunkCRC({ (data + pos + 4), (length + 4) }));
			pos += (length + 12);
			if (type == "acTL")
			{
				REQUIRE(length == 8);
				CHECK_FALSE(hasControl);
				CHECK(read32(payload) == rects.size());
				CHECK(read32(payload + 4) == plays);
				hasControl = true;
			}
			else if (type == "fcTL")
			{
				REQUIRE(hasControl);
				REQUIRE(length == 26);
				REQUIRE(frame < rects.size());
				CHECK(((frame == 0) || hasData));
				CHECK(read32(payload) == sequence);
				++sequence;
				const Rect stored{ read32(payload + 12), read32(payload + 16), read32(payload + 4), read32(payload + 8) };
				CHECK(stored == rects[frame]);
				CHECK(payload[24] == 0); // NONE
				CHECK(payload[25] == 0); // SOURCE
				++frame;
				hasData = false;
			}
			else if (type == "IDAT")
			{
				CHECK(frame == 1);
				hasData = true;
			}
			else if (type == "fdAT")
			{
				REQUIRE(length >= 4);
				CHECK(frame > 1);
				CHECK(read32(payload) == sequence);
				++sequence;
				hasData = true;
			}
			else if (type == "IEND")
			{
				CHECK(hasData);
				CHECK(frame == rects.size());
				CHECK(length == 0);
				CHECK(pos == bytes.size());
				return;
			}
		}
		FAIL("Missing IEND");
	}

	struct SeekWriter final : MemoryWriter
	{
		bool allowSeek = true;
		bool allowRestore = true;
		bool allowOverwrite = true;
		int32 seeks = 0;

		bool setPos(const int64 pos) override
		{
			++seeks;
			return (allowSeek && (allowRestore || (pos <= getPos())) && MemoryWriter::setPos(pos));
		}

		using MemoryWriter::write;

		int64 write(const void* data, const int64 length) override
		{
			return ((allowOverwrite || (getPos() == size())) ? MemoryWriter::write(data, length) : 0);
		}
	};
}

TEST_CASE("AnimatedPNG.straight_rgba_rectangles_and_timing")
{
	// Uncompressed data exercises the sequence across larger IDAT and fdAT payloads.
	const Size size{ 129, 65 };
	Image atlas{ 135, 70, Color{ 70, 80, 90, 100 } };
	const auto view = atlas(2, 1, size);
	AnimatedImage source;
	source.playCount = 2'147'483'647;
	MemoryWriter output;
	REQUIRE(output.write("PACK", 4) == 4);
	const AnimatedPNGWriterOptions stream{ .filter = PNGFilter::None_, .compressionLevel = 0,
		.premultiplied = IsAlphaPremultiplied::No, .playCount = source.playCount };
	AnimatedPNGWriter writer{ output, size, stream };
	REQUIRE(writer);
	Duration total{ 0 };
	const auto add = [&](const Duration delay)
	{
		source.frames.push_back({ view.cloned(), delay });
		const int64 before = output.size();
		REQUIRE(writer.writeFrame(view, delay));
		CHECK(output.size() > before);
		total += delay;
		CHECK(writer.duration().count() == Test::Approx(total.count()).epsilon(1e-12));
	};
	add((60_Hz).period());
	atlas[63, 127] = Color{ 11, 22, 33, 0 };
	atlas[65, 130] = Color{ 234, 123, 177, 128 };
	add((24_Hz).period());
	add(0ms);
	atlas[63, 127] = Color{ 99, 22, 33, 0 }; // Only the RGB under zero alpha changes.
	add(25ms);
	atlas.fill(Color{ 123 });
	add(65535s);
	REQUIRE(writer.close());
	CHECK(writer.frameCount() == source.size());
	CHECK(writer.duration().count() == Test::Approx(total.count()).epsilon(1e-12));
	CHECK(output.getPos() == output.size());

	const AnimatedPNGEncodeOptions options{ .filter = PNGFilter::None_, .compressionLevel = 0,
		.premultiplied = IsAlphaPremultiplied::No };
	const Blob bytes = PNGEncoder{}.encode(source, options);
	REQUIRE(bytes);
	Blob expected{ "PACK", 4 };
	expected.append(bytes.data(), bytes.size());
	CHECK(output.getBlob() == expected);
	const Rect rects[]{ Rect{ size }, { 125, 62, 4, 3 }, { 0, 0, 1, 1 }, { 125, 62, 1, 1 }, Rect{ size } };
	CheckChunks(bytes, source.playCount, rects);
	const auto reader = [&] { return std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()); };
	const auto info = GetAnimatedImageInfo(reader());
	REQUIRE(info);
	CHECK(info->frameCount == source.size());
	CHECK(info->playCount == source.playCount);
	CHECK(info->duration.count() == Test::Approx(writer.duration().count()).epsilon(1e-12));
	const auto pngInfo = ImageDecoder::GetImageInfo(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(pngInfo);
	CHECK(pngInfo->isAnimated);
	CHECK(Image{ reader(), PremultiplyAlpha::No } == source.frames.front().image);
	const auto decoded = DecodeAnimatedImage(reader(), { .premultiplyAlpha = PremultiplyAlpha::No });
	REQUIRE(decoded);
	REQUIRE(decoded.image.size() == source.size());
	CHECK(decoded.image.playCount == source.playCount);
	for (size_t i = 0; i < source.size(); ++i)
	{
		CAPTURE(i);
		CHECK(decoded.image.frames[i].image == source.frames[i].image);
		CHECK(decoded.image.frames[i].duration == source.frames[i].duration);
	}
}

TEST_CASE("AnimatedPNG.fractional_delay_and_rounding")
{
	const Image pixel{ 1, 1, Color{ 123 } };
	MemoryWriter output;
	AnimatedPNGWriter writer{ output, pixel.size() };
	REQUIRE(writer);
	// Beyond 32767.5 s only whole seconds fit. Carry the remainder past an explicit zero delay.
	REQUIRE(writer.writeFrame(pixel, Duration{ 32768.25 }));
	CHECK(writer.duration() == 32768s);
	REQUIRE(writer.writeFrame(pixel, 0s));
	CHECK(writer.duration() == 32768s);
	REQUIRE(writer.writeFrame(pixel, Duration{ 32768.75 }));
	CHECK(writer.duration() == 65537s);
	const Duration ntsc{ 1001.0 / 30000 };
	REQUIRE(writer.writeFrame(pixel, ntsc));
	REQUIRE(writer.close());
	const Blob& bytes = output.getBlob();
	const auto decoded = DecodeAnimatedImage(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()));
	REQUIRE(decoded);
	REQUIRE(decoded.image.size() == 4);
	CHECK(decoded.image.frames[0].duration == 32768s);
	CHECK(decoded.image.frames[1].duration == 0s);
	CHECK(decoded.image.frames[2].duration == 32769s);
	CHECK(decoded.image.frames[3].duration == ntsc);
}

TEST_CASE("AnimatedPNG.premultiplied_and_forward_only_output")
{
	AnimatedImage source;
	source.playCount = 0;
	Image frame{ 4, 2, Color{ 0, 0 } };
	frame[0, 1] = Color{ 0, 128, 0, 128 };
	source.frames.push_back({ frame, 40ms });
	frame[0, 1] = Color{ 0, 0 };
	frame[1, 3] = Color{ 64, 0, 0, 64 };
	source.frames.push_back({ frame, 50ms });
	SeekWriter output;
	output.allowSeek = false;
	REQUIRE(PNGEncoder{}.encode(source, output));
	CHECK(output.seeks == 0);
	const Blob& bytes = output.getBlob();
	AnimatedImageReader reader{ MemoryViewReader{ bytes.data(), bytes.size() } };
	REQUIRE(reader);
	CHECK(reader.playCount() == 0);
	AnimatedImageFrame decoded;
	for (const auto& expected : source.frames)
	{
		REQUIRE(reader.readFrame(decoded) == AnimatedImageReadStatus::Frame);
		CHECK(decoded.image == expected.image);
		CHECK(decoded.duration == expected.duration);
	}
	CHECK(reader.readFrame(decoded) == AnimatedImageReadStatus::EndOfStream);
	AnimatedPNGWriter writer;
	CHECK_FALSE(writer.open(output, frame.size()));
	CHECK(writer.error() == EncodeError::SeekFailed);
}

TEST_CASE("AnimatedPNG.output_failures")
{
	const Image pixel{ 1, 1, Color{ 123 } };
	AnimatedPNGWriter writer;
	for (const bool restore : { false, true })
	{
		CAPTURE(restore);
		SeekWriter output;
		REQUIRE(writer.open(output, pixel.size()));
		REQUIRE(writer.writeFrame(pixel, 20ms));
		// Fail seeking to acTL or returning to the end after updating its CRC.
		output.allowSeek = restore;
		output.allowRestore = false;
		CHECK_FALSE(writer.close());
		CHECK(writer.error() == EncodeError::SeekFailed);
	}
	SeekWriter patch;
	patch.allowOverwrite = false;
	REQUIRE(writer.open(patch, pixel.size()));
	REQUIRE(writer.writeFrame(pixel, 20ms));
	CHECK_FALSE(writer.close());
	CHECK(writer.error() == EncodeError::WriteFailed);

	AnimatedImage source;
	source.frames.push_back({ pixel, 20ms });
	Test::LimitedWriter limited{ 1 };
	CHECK_FALSE(PNGEncoder{}.encode(source, limited));
	CHECK(limited.shortWrites > 0);
	Test::LimitedWriter partial{ 100 }; // Stop within the first IDAT payload.
	REQUIRE(writer.open(partial, pixel.size()));
	CHECK_FALSE(writer.writeFrame(source.frames.front()));
	CHECK_FALSE(writer.close());
	CHECK(writer.error() == EncodeError::WriteFailed);
	CHECK(partial.shortWrites > 0);
}

TEST_CASE("AnimatedPNG.invalid_input")
{
	const Image image{ 2, 2, Color{ 10 } };
	AnimatedImage source;
	source.frames.push_back({ image, 100ms });
	const PNGEncoder encoder;
	AnimatedPNGWriter writer;
	MemoryWriter output;
	CHECK_FALSE(encoder.encode(AnimatedImage{}, output));
	for (const int32 level : { -1, 10 })
	{
		CHECK_FALSE(encoder.encode(source, output, { .compressionLevel = level }));
		CHECK_FALSE(writer.open(output, image.size(), { .compressionLevel = level }));
		CHECK(writer.error() == EncodeError::InvalidOptions);
	}
	for (const auto filter : { static_cast<PNGFilter>(0), static_cast<PNGFilter>(0x108) })
	{
		CHECK_FALSE(encoder.encode(source, output, { .filter = filter }));
		CHECK_FALSE(writer.open(output, image.size(), { .filter = filter }));
		CHECK(writer.error() == EncodeError::InvalidOptions);
	}
	source.playCount = 0x80000000u;
	CHECK_FALSE(encoder.encode(source, output));
	CHECK_FALSE(writer.open(output, image.size(), { .playCount = source.playCount }));
	CHECK(writer.error() == EncodeError::InvalidOptions);
	source.playCount = 1;
	source.frames.push_back({ Image{ 1, 1, Color{ 0 } }, 40ms });
	CHECK_FALSE(encoder.encode(source, output));
	CHECK(output.size() == 0);
	REQUIRE(writer.open(output, image.size()));
	CHECK_FALSE(writer.close());
	CHECK(writer.error() == EncodeError::NoFrames);
	REQUIRE(writer.open(output, image.size()));
	CHECK_FALSE(writer.writeFrame(source.frames.back()));
	CHECK(writer.error() == EncodeError::InvalidFrame);
	source.frames.pop_back();
	for (const double seconds : { -0.01, 65535.001, std::numeric_limits<double>::quiet_NaN() })
	{
		source.frames.front().duration = Duration{ seconds };
		CHECK_FALSE(encoder.encode(source));
		REQUIRE(writer.open(output, image.size()));
		CHECK_FALSE(writer.writeFrame(source.frames.front()));
		CHECK(writer.error() == EncodeError::InvalidDuration);
	}
}

TEST_CASE("AnimatedPNG.file_commit_and_cancel")
{
	const auto path = Test::OutputPath(U"png/animated.png");
	const Image image{ 2, 2, Color{ 10 } };
	AnimatedImage source;
	source.playCount = 0;
	source.frames.push_back({ image, 100ms });
	const PNGEncoder encoder;
	REQUIRE(encoder.save(source, path, { .filter = PNGFilter::All, .compressionLevel = 9 }));
	const Blob original{ path };
	const Rect rects[]{ Rect{ image.size() } };
	CheckChunks(original, 1, rects);
	MemoryWriter memory;
	AnimatedPNGWriter single{ memory, image.size(), { .filter = PNGFilter::All, .compressionLevel = 9 } };
	REQUIRE(single.writeFrame(source.frames.front()));
	REQUIRE(single.close());
	CHECK(memory.getBlob() == original);
	const auto info = GetAnimatedImageInfo(path);
	REQUIRE(info);
	CHECK(info->frameCount == 1);
	CHECK(info->duration == 100ms);
	source.frames.push_back({ Image{}, 100ms });
	CHECK_FALSE(encoder.save(source, path));
	CHECK(Blob{ path } == original);
	AnimatedPNGWriter writer{ path, image.size() };
	REQUIRE(writer.writeFrame(source.frames.front()));
	writer.cancel();
	CHECK(Blob{ path } == original);
	REQUIRE(writer.open(path, image.size()));
	REQUIRE(writer.writeFrame(source.frames.front()));
	CHECK_FALSE(writer.writeFrame(source.frames.back()));
	CHECK(Blob{ path } == original);
	REQUIRE(writer.open(path, image.size()));
	REQUIRE(writer.writeFrame(image, 30ms));
	REQUIRE(writer.writeFrame(image, 70ms));
	CHECK(Blob{ path } == original);
	REQUIRE(writer.close());
	const auto saved = DecodeAnimatedImage(path);
	REQUIRE(saved);
	REQUIRE(saved.image.size() == 2);
	CHECK(saved.image.playCount == 0);
	CHECK(saved.image.frames[1].duration == 70ms);
}
