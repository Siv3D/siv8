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
# include <Siv3D/AudioFormat/PCMReader.hpp>

namespace
{
	using PCM = s3d::detail::PCMReader;
	using Status = s3d::detail::AudioReadStatus;

	// An incomplete file can advertise its original length. Keep track of the bytes actually requested.
	class PrefixReader final : public MemoryViewReader
	{
	public:

		PrefixReader(const Blob& prefix, const int64 length)
			: MemoryViewReader{ prefix.data(), prefix.size() }
			, m_length{ length } {}

		using MemoryViewReader::read;

		int64 size() const override
		{
			return m_length;
		}

		int64 setPos(const int64 pos) override
		{
			lastSeek = pos;
			return MemoryViewReader::setPos(pos);
		}

		int64 read(void* dst, const int64 bytes) override
		{
			requested += bytes;
			return MemoryViewReader::read(dst, bytes);
		}

		int64 requested = 0;
		int64 lastSeek = 0;

	private:

		int64 m_length;
	};
}

TEST_CASE("PCMReader.partitioned_decode")
{
	Wave source{ 12289, Arg::sampleRate = 44100 };
	for (size_t i = 0; i < source.size(); ++i)
	{
		source[i].set(static_cast<float>(i % 251) / 256, -static_cast<float>(i % 127) / 128);
	}

	const auto check = [&](const Blob& bytes, const AudioFormat format)
	{
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.size() == source.size());

		Blob file{ 7 };
		file.append(bytes);
		auto input = std::make_unique<Test::ChunkedReader>(file, file.ssize());
		REQUIRE(input->setPos(7) == 7);
		auto pcm = ((format == AudioFormat::WAV) ? PCM::OpenWAV(std::move(input)) : PCM::OpenAIFF(std::move(input)));
		REQUIRE(pcm);
		CHECK(pcm->info().audioFormat == format);
		CHECK(pcm->info().sampleRate == 44100);
		CHECK(pcm->info().frameCount == expected.size());

		Wave output{ source.size() };
		size_t pos = 0;
		for (const size_t count : { 1u, 0u, 4097u, 4095u, 4096u })
		{
			CAPTURE(pos, count);
			const auto result = pcm->readFrames(output.subspan(pos, count));
			REQUIRE(result.frames == count);
			pos += count;
			CHECK(pcm->positionFrames() == pos);
			CHECK(result.status == ((pos == output.size()) ? Status::End : Status::Data));
		}
		CHECK(std::ranges::equal(output, expected));

		StereoSampleFloat32 block[4]{};
		const auto end = pcm->readFrames(block);
		CHECK(end.frames == 0);
		CHECK(end.status == Status::End);
		REQUIRE(pcm->seekFrame(4095));
		CHECK_FALSE(pcm->seekFrame(source.size() + 1));
		CHECK(pcm->positionFrames() == 4095);
		REQUIRE(pcm->readFrames(block).frames == 4);
		CHECK(std::ranges::equal(block, expected.subspan(4095, 4)));

		REQUIRE(pcm->seekFrame(source.size()));
		CHECK(pcm->readFrames(block).frames == 0);
		REQUIRE(pcm->seekFrame(source.size() - 2));
		const Wave tail = pcm->readRemaining();
		CHECK(tail.sampleRate() == source.sampleRate());
		CHECK(std::ranges::equal(tail, expected.tail_span(2)));
		CHECK(pcm->positionFrames() == source.size());
	};

	for (const auto format : {
		WAVSaveFormat::PCM8Mono, WAVSaveFormat::PCM8Stereo, WAVSaveFormat::PCM16Mono, WAVSaveFormat::PCM16Stereo,
		WAVSaveFormat::PCM24Mono, WAVSaveFormat::PCM24Stereo, WAVSaveFormat::PCM32Mono, WAVSaveFormat::PCM32Stereo,
		WAVSaveFormat::Float32Mono, WAVSaveFormat::Float32Stereo })
	{
		CAPTURE(format);
		check(source.encodeWAV(format), AudioFormat::WAV);
	}

	for (const auto format : {
		AIFFSaveFormat::PCM8Mono, AIFFSaveFormat::PCM8Stereo, AIFFSaveFormat::PCM16Mono, AIFFSaveFormat::PCM16Stereo,
		AIFFSaveFormat::PCM24Mono, AIFFSaveFormat::PCM24Stereo, AIFFSaveFormat::PCM32Mono, AIFFSaveFormat::PCM32Stereo })
	{
		CAPTURE(format);
		check(source.encodeAIFF(format), AudioFormat::AIFF);
	}
}

TEST_CASE("PCMReader.empty_and_invalid_input")
{
	// A valid empty AIFF can omit SSND entirely.
	constexpr uint8 file[] = {
		'F','O','R','M', 0,0,0,30, 'A','I','F','F',
		'C','O','M','M', 0,0,0,18, 0,1, 0,0,0,0, 0,16, 0x40,0x0E,0xAC,0x44,0,0,0,0,0,0
	};
	auto pcm = PCM::OpenAIFF(std::make_unique<MemoryViewReader>(file, sizeof(file)));
	REQUIRE(pcm);
	CHECK(pcm->info().frameCount == 0);
	CHECK(pcm->seekFrame(0));
	CHECK_FALSE(pcm->seekFrame(1));
	StereoSampleFloat32 dst[1]{ { 0.25f, -0.5f } };
	const auto result = pcm->readFrames(dst);
	CHECK(result.frames == 0);
	CHECK(result.status == Status::End);
	CHECK(dst[0] == StereoSampleFloat32{ 0.25f, -0.5f });
	const Wave empty = pcm->readRemaining();
	CHECK(empty.isEmpty());
	CHECK(empty.sampleRate() == 44100);

	CHECK_FALSE(PCM::OpenAIFF(std::make_unique<MemoryViewReader>(file, sizeof(file) - 1)));
	CHECK_FALSE(PCM::OpenWAV(std::make_unique<MemoryViewReader>(file, sizeof(file))));
}

TEST_CASE("PCMReader.aiff_offset_and_partial_end")
{
	// SSND before COMM, two offset bytes, three signed samples and a spare byte.
	constexpr uint8 file[] = {
		'F','O','R','M', 0,0,0,52, 'A','I','F','F',
		'S','S','N','D', 0,0,0,14, 0,0,0,2, 0,0,0,0, 0xBE,0xEF, 0x80,0,0x7F,0xCC,
		'C','O','M','M', 0,0,0,18, 0,1, 0,0,0,3, 0,8, 0x40,0x0E,0xAC,0x44,0,0,0,0,0,0
	};
	auto pcm = PCM::OpenAIFF(std::make_unique<MemoryViewReader>(file, sizeof(file)));
	REQUIRE(pcm);
	CHECK(pcm->info().channels == 1);
	REQUIRE(pcm->seekFrame(1));
	Wave dst{ 5 };
	dst.fill(StereoSampleFloat32{ 0.5f, -0.5f });
	const auto result = pcm->readFrames(dst.subspan(1, 3));
	REQUIRE(result.frames == 2);
	CHECK(result.status == Status::End);
	CHECK(pcm->positionFrames() == 3);
	CHECK(dst[1] == StereoSampleFloat32{ 0.0f, 0.0f });
	CHECK(dst[2] == StereoSampleFloat32{ 1.0f, 1.0f });
	CHECK(dst[0] == StereoSampleFloat32{ 0.5f, -0.5f });
	CHECK(dst[3] == dst[0]);
	CHECK(dst[4] == dst[0]);
	REQUIRE(pcm->seekFrame(0));
	REQUIRE(pcm->readFrames(dst.head_span(1)).frames == 1);
	CHECK(dst[0] == StereoSampleFloat32{ -1.0f, -1.0f });
}

TEST_CASE("PCMReader.wav_bounded_read_and_failed_seek")
{
	// Only the first two frames of a 3 GiB mono WAV are accessible.
	constexpr uint8 file[] = {
		'R','I','F','F', 36,0,0,0xC0, 'W','A','V','E',
		'f','m','t',' ', 16,0,0,0, 1,0, 1,0, 0x80,0xBB,0,0, 0x80,0xBB,0,0, 1,0, 8,0,
		'd','a','t','a', 0,0,0,0xC0, 0,192
	};
	const Blob prefix{ file, sizeof(file) };
	constexpr int64 Frames = 0xC0000000LL;
	auto input = std::make_unique<PrefixReader>(prefix, (44 + Frames));
	const auto* const reader = input.get();
	auto pcm = PCM::OpenWAV(std::move(input));
	REQUIRE(pcm);
	CHECK(pcm->info().frameCount == uint64{ Frames });
	CHECK(reader->requested == 44);
	StereoSampleFloat32 dst[2]{};
	REQUIRE(pcm->readFrames(dst).frames == 2);
	CHECK(reader->requested == 46);
	CHECK(dst[0] == StereoSampleFloat32{ -1.0f, -1.0f });
	CHECK(dst[1] == StereoSampleFloat32{ 0.5f, 0.5f });

	// MemoryViewReader clamps the physical position to the end of the available prefix.
	CHECK_FALSE(pcm->seekFrame(Frames - 1));
	CHECK(reader->lastSeek == (44 + Frames - 1));
	CHECK_FALSE(pcm->seekFrame(0));
	CHECK(pcm->readFrames(dst).status == Status::Error);
	CHECK(reader->requested == 46);
}

TEST_CASE("PCMReader.truncated_after_first_block")
{
	const Wave source{ 4098 };
	for (const auto format : { WAVSaveFormat::PCM24Stereo, WAVSaveFormat::Float32Stereo })
	{
		CAPTURE(format);
		const Blob bytes = source.encodeWAV(format);
		auto pcm = PCM::OpenWAV(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1));
		REQUIRE(pcm);
		Wave dst{ 4097 };
		REQUIRE(pcm->readFrames(dst.head_span(1)).frames == 1);
		const auto result = pcm->readFrames(dst);
		CHECK(result.status == Status::Error);
		CHECK(result.frames == 0);
		CHECK(pcm->positionFrames() == 1);
		CHECK_FALSE(pcm->seekFrame(1));
		CHECK(pcm->readFrames(dst).status == Status::Error);
		CHECK(pcm->readRemaining().isEmpty());
	}
}

TEST_CASE("PCMReader.exception_after_cursor_moved")
{
	class ThrowingReader final : public MemoryReader
	{
	public:

		using MemoryReader::MemoryReader;
		using MemoryReader::read;

		int64 read(void* dst, const int64 bytes) override
		{
			const int64 count = MemoryReader::read(dst, bytes);
			if (armed)
			{
				throw Error{ U"Injected read failure" };
			}
			return count;
		}

		int64 setPos(const int64 pos) override
		{
			const int64 result = MemoryReader::setPos(pos);
			if (armed)
			{
				throw Error{ U"Injected seek failure" };
			}
			return result;
		}

		bool armed = false;
	};

	for (const bool seek : { false, true })
	{
		CAPTURE(seek);
		auto input = std::make_unique<ThrowingReader>(Wave{ 4 }.encodeWAV(WAVSaveFormat::Float32Stereo));
		auto* const reader = input.get();
		auto pcm = PCM::OpenWAV(std::move(input));
		REQUIRE(pcm);
		StereoSampleFloat32 dst[1]{};
		REQUIRE(pcm->readFrames(dst).frames == 1);
		const int64 before = reader->getPos();
		reader->armed = true;
		CHECK(pcm->readFrames({}).status == Status::Data);
		REQUIRE(pcm->seekFrame(1));
		CHECK(reader->getPos() == before);
		if (seek)
		{
			CHECK_THROWS_AS((void) pcm->seekFrame(3), Error);
		}
		else
		{
			CHECK_THROWS_AS((void) pcm->readFrames(dst), Error);
		}
		reader->armed = false;
		CHECK(reader->getPos() > before);
		CHECK(pcm->positionFrames() == 1);
		CHECK_FALSE(pcm->seekFrame(1));
		CHECK(pcm->readFrames(dst).status == Status::Error);
	}
}
