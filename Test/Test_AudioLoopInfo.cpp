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

# include "AudioTrackTest.hpp"

namespace
{
	void Write32(Blob& bytes, const size_t offset, const uint32 value)
	{
		std::memcpy((bytes.data() + offset), &value, sizeof(value));
	}

	Blob SamplerChunk(const uint32 first, const uint32 last)
	{
		// One forward loop. A nonzero play count does not change the suggested interval.
		const uint32 fields[] = { 60, 0, 0, 0, 60, 0, 0, 0, 1, 0, 12, 0, first, last, 0, 3 };
		Blob sampler{ "smpl", 4 };
		sampler.append(fields, sizeof(fields));
		return sampler;
	}

	Blob MakeWAV(const Blob& sampler, const bool beforeData = false)
	{
		// Odd-sized JUNK and PCM chunks, each followed by a pad byte.
		constexpr uint8 header[] = {
			'R','I','F','F', 0,0,0,0, 'W','A','V','E',
			'J','U','N','K', 1,0,0,0, 42,0,
			'f','m','t',' ', 16,0,0,0, 1,0, 1,0, 0x44,0xAC,0,0, 0x44,0xAC,0,0, 1,0, 8,0
		};
		constexpr uint8 data[] = { 'd','a','t','a', 3,0,0,0, 64,128,192,0 };
		Blob bytes{ header, sizeof(header) };
		if (beforeData)
		{
			bytes.append(sampler);
		}
		bytes.append(data, sizeof(data));
		if (not beforeData)
		{
			bytes.append(sampler);
		}
		Write32(bytes, 4, static_cast<uint32>(bytes.size() - 8));
		return bytes;
	}
}

TEST_CASE("AudioLoopInfo.WAV.embedded_and_padded")
{
	for (const bool beforeData : { false, true })
	{
		CAPTURE(beforeData);
		Blob bytes{ 7 };
		bytes.append(MakeWAV(SamplerChunk(1, 2), beforeData));
		bytes.append(SamplerChunk(0, 0)); // Outside the declared RIFF.
		Test::ChunkedReader reader{ bytes, bytes.ssize() };
		REQUIRE(reader.setPos(7) == 7);
		CHECK(AudioDecoder::GetLoopInfo(reader) == AudioLoopInfo{ 1, 3 });
		CHECK(AudioDecoder::GetLoopInfo(reader, U"WAV") == AudioLoopInfo{ 1, 3 });
		CHECK(reader.getPos() == 7);
		const Wave wave = AudioDecoder::Decode(std::move(reader));
		REQUIRE(wave.size() == 3);
		CHECK(wave.sampleRate() == 44'100);
		CHECK(wave.front().left == -0.5f);
		CHECK(wave.back().left == 0.5f);
	}
}

TEST_CASE("AudioLoopInfo.WAV.single_frame_and_file")
{
	const auto path = Test::OutputPath(U"audio/loop.wav");
	REQUIRE(MakeWAV(SamplerChunk(0, 0)).save(path));
	CHECK(AudioDecoder::GetLoopInfo(path) == AudioLoopInfo{ 0, 1 });
	CHECK(AudioDecoder::GetLoopInfo(path, U"WAV") == AudioLoopInfo{ 0, 1 });
	CHECK_FALSE(AudioDecoder::GetLoopInfo(path, U"MissingAudioDecoder"));
}

TEST_CASE("AudioLoopInfo.WAV.playback_uses_the_selected_interval")
{
	using namespace s3d::Test::AudioTrackTest;
	Wave wave{ 6 };
	for (size_t i = 0; i < wave.size(); ++i)
	{
		const auto value = static_cast<float>(i + 1) / 8;
		wave[i].set(value, -value);
	}
	const auto checkLoop = [&](const uint32 first, const uint32 last, const std::initializer_list<size_t> expected)
	{
		CAPTURE(first, last);
		Blob bytes = wave.encodeWAV(WAVSaveFormat::Float32Stereo);
		REQUIRE(bytes);
		bytes.append(SamplerChunk(first, last));
		Write32(bytes, 4, static_cast<uint32>(bytes.size() - 8));
		const auto loop = AudioDecoder::GetLoopInfo(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(loop == AudioLoopInfo{ first, last + 1 });
		for (const bool streaming : { false, true })
		{
			CAPTURE(streaming);
			Output audio;
			const auto track = (streaming
				? audio.system.makeTrack(Stream::Open(std::make_unique<MemoryReader>(bytes), AudioFormat::WAV))
				: audio.system.makeTrack(std::make_shared<const Wave>(AudioDecoder::Decode(MemoryReader{ bytes }))));
			REQUIRE(track);
			CHECK_FALSE(track.getLoopFrames());
			REQUIRE(track.setLoopFrames(loop->begin, loop->end, 1));
			REQUIRE(track.prepare());
			REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
			REQUIRE(track.play());
			for (const size_t i : expected)
			{
				audio.frame(wave[i].left, wave[i].right);
			}
			audio.frame(0, 0);
			CHECK(track.state() == State::Ended);
		}
	};
	checkLoop(0, 0, { 0, 0, 1, 2, 3, 4, 5 });
	checkLoop(2, 4, { 0, 1, 2, 3, 4, 2, 3, 4, 5 });
	checkLoop(4, 5, { 0, 1, 2, 3, 4, 5, 4, 5 });
	checkLoop(5, 5, { 0, 1, 2, 3, 4, 5, 5 });
}

TEST_CASE("AudioLoopInfo.WAV.explicit_scan_skips_pcm")
{
	class MetadataReader final : public MemoryViewReader
	{
	public:
		using MemoryViewReader::MemoryViewReader;
		using MemoryViewReader::lookahead;
		mutable bool touchedPCM = false, touchedSampler = false;

		int64 lookahead(void* dst, const int64 pos, const int64 bytes) const override
		{
			touchedPCM |= ((pos < 57) && (54 < pos + bytes));
			touchedSampler |= (58 < pos + bytes);
			return MemoryViewReader::lookahead(dst, pos, bytes);
		}
	};

	const Blob bytes = MakeWAV(SamplerChunk(2, 2));
	const MetadataReader reader{ bytes.data(), bytes.size() };
	REQUIRE(AudioDecoder::GetAudioInfo(reader));
	CHECK_FALSE(reader.touchedSampler);
	CHECK(AudioDecoder::GetLoopInfo(reader) == AudioLoopInfo{ 2, 3 });
	CHECK(reader.touchedSampler);
	CHECK_FALSE(reader.touchedPCM);
}

TEST_CASE("AudioLoopInfo.WAV.invalid_or_ambiguous_sampler")
{
	Blob sampler = SamplerChunk(1, 2);
	SECTION("No sampler") { sampler.clear(); }
	SECTION("No loops") { Write32(sampler, 36, 0); }
	SECTION("Multiple loops")
	{
		Write32(sampler, 4, 84);
		Write32(sampler, 36, 2);
		sampler.append(Blob{ 24 });
	}
	SECTION("Duplicate sampler") { sampler.append(SamplerChunk(1, 2)); }
	SECTION("Alternating") { Write32(sampler, 48, 1); }
	SECTION("Backward") { Write32(sampler, 48, 2); }
	SECTION("Fractional") { Write32(sampler, 60, 1); }
	SECTION("Reversed interval") { sampler = SamplerChunk(2, 1); }
	SECTION("Past last frame") { sampler = SamplerChunk(0, 3); }
	SECTION("End must not wrap") { sampler = SamplerChunk(0, UINT32_MAX); }
	SECTION("Oversized sampler data") { Write32(sampler, 40, UINT32_MAX); }
	SECTION("Missing loop record") { sampler.resize(44); Write32(sampler, 4, 36); }
	SECTION("Beyond RIFF") { Write32(sampler, 4, UINT32_MAX); }
	SECTION("Trailing partial header") { sampler.append("bad", 3); }

	const Blob bytes = MakeWAV(sampler);
	Test::ChunkedReader reader{ bytes, bytes.ssize() };
	CHECK_FALSE(AudioDecoder::GetLoopInfo(reader, AudioFormat::WAV));
	CHECK(reader.getPos() == 0);
	CHECK(AudioDecoder::Decode(std::move(reader)).size() == 3);
}
