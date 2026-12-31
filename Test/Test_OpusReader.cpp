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
# include <Siv3D/AudioFormat/Opus/OpusReader.hpp>

namespace
{
	using Reader = s3d::detail::OpusReader;
	using Status = s3d::detail::AudioReadStatus;

	Blob MakeOpus(const size_t frames, const uint32 rate = 48'000)
	{
		Wave wave{ frames, Arg::sampleRate = rate };
		uint32 state = 12345;
		const auto sample = [&]
		{
			state = (state * 1664525u + 1013904223u);
			return (static_cast<float>(state >> 16) / 65536.0f - 0.5f);
		};
		for (auto& frame : wave)
		{
			const float left = sample();
			frame.set(left, sample());
		}
		return wave.encodeOpus();
	}

	class ObservedReader final : public MemoryViewReader
	{
	public:

		using MemoryViewReader::MemoryViewReader;
		using MemoryViewReader::read;

		int64 read(void* dst, const int64 count) override
		{
			requested += count;
			return MemoryViewReader::read(dst, count);
		}

		int64 setPos(const int64 pos) override
		{
			return ((pos < allowedFrom) ? -1 : MemoryViewReader::setPos(pos));
		}

		int64 requested = 0;
		int64 allowedFrom = 0;
	};
}

TEST_CASE("OpusReader.partitioned_decode_and_rewind")
{
	for (const auto& [rate, frames] : { std::pair{ 48'000u, 1u }, std::pair{ 48'000u, 960u }, std::pair{ 44'100u, 8'195u } })
	{
		CAPTURE(rate, frames);
		const Blob bytes = MakeOpus(frames, rate);
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.size() == ((frames * 48'000 + rate - 1) / rate));
		Blob file{ 7 };
		file.append(bytes);
		auto input = std::make_unique<Test::ChunkedReader>(file, file.ssize());
		REQUIRE(input->setPos(7) == 7);
		auto opened = Reader::Open(std::move(input));
		REQUIRE(opened);
		CHECK(opened->info().audioFormat == AudioFormat::Opus);
		CHECK(opened->info().channels == 2);
		CHECK(opened->info().sampleRate == 48'000);
		CHECK(opened->info().frameCount == expected.size());
		CHECK(opened->readFrames({}).status == Status::Data);
		CHECK(opened->positionFrames() == 0);

		// パケット途中でムーブし、先頭の pre-skip と最後の余白が二重に除かれないことを確認する。
		Wave output{ expected.size() };
		const auto first = opened->readFrames(output.head_span(1));
		REQUIRE(first.frames == 1);
		CHECK(first.status == ((expected.size() == 1) ? Status::End : Status::Data));
		auto reader = std::move(*opened);
		constexpr size_t Sizes[] = { 127, 519, 1, 2, 959, 961, 4097 };
		size_t pos = 1;
		for (size_t i = 0; pos < expected.size(); ++i)
		{
			const size_t count = Min(Sizes[i % std::size(Sizes)], (expected.size() - pos));
			const auto part = reader.readFrames(output.subspan(pos, count));
			REQUIRE(part.frames == count);
			pos += count;
			CHECK(reader.positionFrames() == pos);
			CHECK(part.status == ((pos == expected.size()) ? Status::End : Status::Data));
		}
		CHECK(std::ranges::equal(output, expected));
		CHECK(reader.readFrames(output).frames == 0);
		CHECK_FALSE(reader.seekFrame(expected.size() + 1));
		REQUIRE(reader.seekFrame(0));
		REQUIRE(reader.readFrames(output).frames == expected.size());
		CHECK(std::ranges::equal(output, expected));
	}
}

TEST_CASE("OpusReader.bounded_seek_and_redirection")
{
	const Blob bytes = MakeOpus(48'013);
	const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(expected.size() == 48'013);
	auto reader = Reader::Open(std::make_unique<MemoryReader>(bytes));
	REQUIRE(reader);
	Wave output{ 193 };
	for (const uint64 budget : { 1u, 2048u, 31u, 2051u })
	{
		const uint64 before = reader->positionFrames();
		REQUIRE(reader->seekTowards(44'079, budget));
		const uint64 next = reader->positionFrames();
		REQUIRE(before < next);
		REQUIRE(next <= (before + budget));
		REQUIRE(reader->readFrames(output).frames == output.size());
		CHECK(std::ranges::equal(output, expected.subspan(next, output.size())));
	}

	// 進行中のシークを手前の位置に差し替え、再び終端まで移動する。
	REQUIRE(reader->seekTowards(44'079, 2048));
	REQUIRE(reader->seekFrame(137));
	REQUIRE(reader->readFrames(output).frames == output.size());
	CHECK(std::ranges::equal(output, expected.subspan(137, output.size())));
	REQUIRE(reader->seekFrame(expected.size()));
	CHECK(reader->readFrames(output).status == Status::End);
	REQUIRE(reader->seekFrame(expected.size() - 3));
	const auto tail = reader->readFrames(output);
	CHECK(tail.frames == 3);
	CHECK(tail.status == Status::End);
	CHECK(std::ranges::equal(output.head_span(3), expected.subspan(expected.size() - 3)));
}

TEST_CASE("OpusReader.bounded_open_and_loop_checkpoint")
{
	constexpr size_t Frames = 576'017;
	constexpr size_t Start = 480'123;
	static const Blob bytes = MakeOpus(Frames);
	REQUIRE(bytes.size() > 128 * 1024);
	SECTION("Only streaming requires the tail probe")
	{
		const auto forwardOnly = [&]
		{
			auto reader = std::make_unique<ObservedReader>(bytes.data(), bytes.size());
			reader->allowedFrom = bytes.ssize();
			return reader;
		};
		CHECK_FALSE(Reader::Open(forwardOnly()));
		CHECK(OpusDecoder{}.decode(forwardOnly()).size() == Frames);
	}
	SECTION("Invalid tail CRC")
	{
		Blob invalid = bytes;
		invalid.data()[invalid.size() - 1] ^= Byte{ 1 };
		CHECK_FALSE(Reader::Open(std::make_unique<MemoryReader>(std::move(invalid))));
	}
	SECTION("A corrupt middle page fails when reached")
	{
		Blob invalid = bytes;
		invalid.data()[invalid.size() / 2] ^= Byte{ 1 };
		auto reader = Reader::Open(std::make_unique<MemoryReader>(std::move(invalid)));
		REQUIRE(reader);
		CHECK(reader->info().frameCount == Frames);
		CHECK_FALSE(reader->seekFrame(Start));
		CHECK(reader->readFrames({}).status == Status::Error);
		CHECK_FALSE(reader->seekFrame(0));
	}
	SECTION("A deep loop restores decoder history without rereading the beginning")
	{
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.size() == Frames);
		auto input = std::make_unique<ObservedReader>(bytes.data(), bytes.size());
		auto* const source = input.get();
		auto reader = Reader::Open(std::move(input));
		REQUIRE(reader);
		CHECK(reader->info().frameCount == Frames);
		CHECK(source->requested <= (2 * 65536));
		reader->setLoopStart(Start);
		REQUIRE(reader->seekFrame(Frames - 1));
		// イントロを読み直せない入力でも、波形まで一致した状態で折り返す。
		source->allowedFrom = (bytes.ssize() / 2);
		Wave output{ Frames - Start };
		for (int32 i = 0; i < 2; ++i)
		{
			REQUIRE(reader->seekFrame(Start));
			REQUIRE(reader->readFrames(output).frames == output.size());
			CHECK(std::ranges::equal(output, expected.subspan(Start)));
		}
		source->allowedFrom = bytes.ssize();
		CHECK_FALSE(reader->seekFrame(Start));
		CHECK(reader->readFrames(output).status == Status::Error);
		CHECK_FALSE(reader->seekFrame(0));
	}
}
