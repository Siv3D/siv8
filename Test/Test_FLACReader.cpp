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
# include <Siv3D/AudioFormat/FLAC/FLACReader.hpp>

namespace
{
	using Reader = s3d::detail::FLACReader;
	using Status = s3d::detail::AudioReadStatus;

	Blob MakeFLAC(const size_t frames, const FLACSaveFormat format = FLACSaveFormat::Default)
	{
		Wave wave{ frames, Arg::sampleRate = 44'100 };
		for (size_t i = 0; i < frames; ++i)
		{
			wave[i].set(static_cast<float>((i * 7919) % 16381) / 16384, -static_cast<float>((i * 2237) % 8167) / 8192);
		}
		return wave.encodeFLAC(format);
	}
}

TEST_CASE("FLACReader.partitioned_decode_and_exact_seek")
{
	for (const auto format : { FLACSaveFormat::PCM16Mono, FLACSaveFormat::PCM24Stereo })
	{
		CAPTURE(FromEnum(format));
		const Blob bytes = MakeFLAC(12'293, format);
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.size() == 12'293);
		Blob file{ 7 };
		file.append(bytes);
		auto input = std::make_unique<Test::ChunkedReader>(file, file.ssize());
		REQUIRE(input->setPos(7) == 7);
		auto opened = Reader::Open(std::move(input));
		REQUIRE(opened);
		CHECK(opened->info().audioFormat == AudioFormat::FLAC);
		CHECK(opened->info().channels == ((format == FLACSaveFormat::PCM16Mono) ? 1u : 2u));
		CHECK(opened->info().sampleRate == 44'100);
		CHECK(opened->info().frameCount == expected.size());
		CHECK(opened->positionFrames() == 0);

		// ブロックの一部を読み出した状態で所有権を移しても、残りの PCM は途切れない。
		Wave output{ expected.size() };
		REQUIRE(opened->readFrames(output.head_span(1)).frames == 1);
		auto reader = std::move(*opened);
		size_t pos = 1;
		for (const size_t count : { 0u, 17u, 4077u, 2u, 4097u, 4099u })
		{
			CAPTURE(pos, count);
			const auto result = reader.readFrames(output.subspan(pos, count));
			REQUIRE(result.frames == count);
			pos += count;
			CHECK(reader.positionFrames() == pos);
			CHECK(result.status == ((pos == expected.size()) ? Status::End : Status::Data));
		}
		CHECK(std::ranges::equal(output, expected));

		// 部分ブロックからの再開、ブロック境界、論理終端、先頭への戻りを比較する。
		Wave dst{ 129 };
		for (const size_t start : { 4137u, 4137u, 4095u, 8192u, 12'293u, 12'291u, 11u, 0u })
		{
			CAPTURE(start);
			REQUIRE(reader.seekFrame(start));
			CHECK_FALSE(reader.seekFrame(expected.size() + 1));
			CHECK(reader.positionFrames() == start);
			const auto result = reader.readFrames(dst);
			const size_t count = Min(dst.size(), (expected.size() - start));
			REQUIRE(result.frames == count);
			CHECK(result.status == ((start + count == expected.size()) ? Status::End : Status::Data));
			CHECK(std::ranges::equal(dst.head_span(count), expected.subspan(start, count)));
			CHECK(reader.positionFrames() == (start + count));
		}
	}
}

TEST_CASE("FLACReader.bounded_startup_and_failed_seek")
{
	struct Input final : MemoryViewReader
	{
		using MemoryViewReader::MemoryViewReader;
		using MemoryViewReader::read;

		int64 read(void* dst, const int64 bytes) override
		{
			requested += bytes;
			return MemoryViewReader::read(dst, bytes);
		}

		int64 setPos(const int64 pos) override
		{
			return (failSeek ? -1 : MemoryViewReader::setPos(pos));
		}

		int64 requested = 0;
		bool failSeek = false;
	};

	const Blob bytes = MakeFLAC(96'017);
	auto input = std::make_unique<Input>(bytes.data(), bytes.size());
	auto* const source = input.get();
	auto reader = Reader::Open(std::move(input));
	REQUIRE(reader);
	CHECK(reader->info().frameCount == 96'017);
	CHECK(source->requested == 42);
	StereoSampleFloat32 dst[1]{};
	REQUIRE(reader->readFrames(dst).frames == 1);
	CHECK(source->requested < (bytes.ssize() / 2));
	source->failSeek = true;
	CHECK_FALSE(reader->seekFrame(95'000));
	CHECK_FALSE(reader->seekFrame(0));
	CHECK(reader->readFrames(dst).status == Status::Error);
}

TEST_CASE("FLACReader.requires_known_length")
{
	CHECK_FALSE(Reader::Open(nullptr));
	Blob bytes = MakeFLAC(17);
	REQUIRE(bytes.size() > 42);
	bytes.data()[25] = Byte{ 0 };
	CHECK_FALSE(Reader::Open(std::make_unique<MemoryReader>(bytes)));
	CHECK(AudioDecoder::Decode(MemoryReader{ std::move(bytes) }).size() == 17);
}

TEST_CASE("FLACReader.invalid_tail")
{
	Blob bytes = MakeFLAC(8195); // STREAMINFO の総フレーム数は 0x2003
	REQUIRE(bytes.size() > 42);
	SECTION("Last frame truncated") { bytes.resize(bytes.size() - 1); }
	SECTION("Last frame CRC") { bytes.data()[bytes.size() - 1] ^= Byte{ 1 }; }
	SECTION("Extra audio after the declared end") { bytes.data()[25] = Byte{ 0 }; }
	SECTION("Short declared length") { bytes.data()[25] = Byte{ 2 }; }
	SECTION("Long declared length") { bytes.data()[25] = Byte{ 4 }; }

	auto reader = Reader::Open(std::make_unique<MemoryReader>(std::move(bytes)));
	REQUIRE(reader);
	Wave output{ 8196 };
	REQUIRE(reader->readFrames(output.head_span(1)).frames == 1);
	const auto result = reader->readFrames(output);
	CHECK(result.status == Status::Error);
	CHECK(result.frames == 0);
	CHECK(reader->positionFrames() == 1);
	CHECK_FALSE(reader->seekFrame(0));
	CHECK(reader->readFrames(output).status == Status::Error);
}
