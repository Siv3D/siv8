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

TEST_CASE("AudioCodecIO.AIFF.signed_mono_and_padding")
{
	Wave wave{ 3, Arg::sampleRate = 44100 };
	wave.front().set(-1.5f);
	wave[1].set(-1.0f, 0.0f);
	wave.back().set(1.5f);

	// FORM includes the final pad, SSND excludes it. The rate is an 80-bit extended value.
	constexpr uint8 file[] = {
		'F','O','R','M', 0,0,0,50, 'A','I','F','F',
		'C','O','M','M', 0,0,0,18, 0,1, 0,0,0,3, 0,8, 0x40,0x0E,0xAC,0x44,0,0,0,0,0,0,
		'S','S','N','D', 0,0,0,11, 0,0,0,0, 0,0,0,0, 0x80,0xC0,0x7F,0
	};
	const Blob expected{ file, sizeof(file) };
	CHECK(wave.encodeAIFF(AIFFSaveFormat::PCM8Mono) == expected);
	for (const int64 stop : { 0, 53, 56, 57 })
	{
		CAPTURE(stop);
		Test::LimitedWriter writer{ stop };
		CHECK_FALSE(AIFFEncoder{}.encode(wave, writer, AIFFSaveFormat::PCM8Mono));
		CHECK(writer.shortWrites == 1);
		CHECK(writer.size() == stop);
	}
}

TEST_CASE("AudioCodecIO.AIFF.big_endian_stereo")
{
	Wave wave{ 1, Arg::sampleRate = Wave::MaxSampleRate };
	wave.front().set(-1.0f, 1.0f);
	const auto check = [&](const AIFFSaveFormat format, const std::initializer_list<uint8> samples)
	{
		CAPTURE(FromEnum(format));
		const Blob bytes = wave.encodeAIFF(format);
		REQUIRE(bytes.size() == (54 + samples.size()));
		constexpr uint8 rate[] = { 0x40,0x11,0xBB,0x80,0,0,0,0,0,0 };
		CHECK(std::memcmp(bytes.data() + 28, rate, sizeof(rate)) == 0);
		CHECK(std::memcmp(bytes.data() + 54, samples.begin(), samples.size()) == 0);
	};
	check(AIFFSaveFormat::PCM16Stereo, { 0x80,0, 0x7F,0xFF });
	check(AIFFSaveFormat::PCM24Stereo, { 0x80,0,0, 0x7F,0xFF,0xFF });
	check(AIFFSaveFormat::PCM32Stereo, { 0x80,0,0,0, 0x7F,0xFF,0xFF,0xFF });
}

TEST_CASE("AudioCodecIO.AIFF.integer_round_trip")
{
	struct PCMFormat
	{
		AIFFSaveFormat format;
		uint32 channels;
		uint32 bits;
	};
	constexpr PCMFormat formats[] = {
		{ AIFFSaveFormat::PCM8Mono, 1, 8 }, { AIFFSaveFormat::PCM8Stereo, 2, 8 },
		{ AIFFSaveFormat::PCM16Mono, 1, 16 }, { AIFFSaveFormat::PCM16Stereo, 2, 16 },
		{ AIFFSaveFormat::PCM24Mono, 1, 24 }, { AIFFSaveFormat::PCM24Stereo, 2, 24 },
		{ AIFFSaveFormat::PCM32Mono, 1, 32 }, { AIFFSaveFormat::PCM32Stereo, 2, 32 }
	};
	for (const auto [format, channels, bits] : formats)
	{
		CAPTURE(channels, bits);
		Wave wave{ 4097, Arg::sampleRate = 96001 };
		wave.front().set(-1.0f);
		wave[4095].set(1.0f);
		wave.back().set(-0.5f, 0.0f);
		const Blob bytes = wave.encodeAIFF(format);
		const size_t payload = (wave.size() * channels * (bits / 8));
		REQUIRE(bytes.size() == (54 + payload + (payload % 2)));
		CHECK(AsUint8(bytes.data()[27]) == bits);
		const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(info);
		CHECK(info->audioFormat == AudioFormat::AIFF);
		CHECK(info->channels == channels);
		CHECK(info->sampleRate == wave.sampleRate());
		CHECK(info->frameCount == wave.size());

		if (channels == 1)
		{
			wave.back().set(-0.25f);
		}
		CHECK(AudioDecoder::Decode(Test::ChunkedReader{ bytes, bytes.ssize() }) == wave);
	}
}

TEST_CASE("AudioCodecIO.AIFF.default_and_embedded_writer")
{
	static_assert(AIFFSaveFormat::Default == AIFFSaveFormat::PCM16Stereo);
	Wave wave{ 1, Arg::sampleRate = Wave::MinSampleRate };
	wave.front().set(-1.0f, 1.0f);
	const Blob bytes = wave.encodeAIFF();
	REQUIRE(bytes);
	CHECK(bytes == wave.encodeAIFF(AIFFSaveFormat::PCM16Stereo));
	CHECK(wave.encode(AudioFormat::AIFF) == bytes);
	const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(info);
	CHECK(info->sampleRate == Wave::MinSampleRate);
	MemoryWriter writer;
	REQUIRE(writer.write("pre", 3) == 3);
	REQUIRE(AudioEncoder::Encode(wave, AudioFormat::AIFF, writer));
	CHECK(writer.getPos() == (3 + bytes.ssize()));
	Blob expected{ "pre", 3 };
	expected.append(bytes);
	CHECK(writer.getBlob() == expected);
}

TEST_CASE("AudioCodecIO.AIFF.save_and_preserve_destination")
{
	const Wave wave{ 3 };
	const auto path = Test::OutputPath(U"audio/export.aiff");
	const auto shortPath = Test::OutputPath(U"audio/export.aif");
	REQUIRE(wave.save(path));
	CHECK(Blob{ path } == wave.encodeAIFF());
	REQUIRE(wave.save(shortPath));
	CHECK(Blob{ shortPath } == wave.encodeAIFF());
	CHECK_FALSE(wave.save(Test::OutputPath(U"audio/export.aifc")));

	const Blob original = wave.encodeAIFF(AIFFSaveFormat::PCM24Mono);
	REQUIRE(original);
	REQUIRE(wave.saveAIFF(path, AIFFSaveFormat::PCM24Mono));
	CHECK(Blob{ path } == original);
	constexpr auto Invalid = static_cast<AIFFSaveFormat>(255);
	CHECK_FALSE(Wave{}.saveAIFF(path));
	CHECK_FALSE(wave.saveAIFF(path, Invalid));
	CHECK(Blob{ path } == original);
	MemoryWriter writer;
	CHECK_FALSE(AIFFEncoder{}.encode(Wave{}, writer));
	CHECK_FALSE(AIFFEncoder{}.encode(wave, writer, Invalid));
	CHECK(writer.size() == 0);
	CHECK_FALSE(wave.encodeAIFF(Invalid));
}
