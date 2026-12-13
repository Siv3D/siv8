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

TEST_CASE("AudioCodecIO.WAV.chunked_round_trip")
{
	const Wave wave{ Array<StereoSampleFloat32>{ { -0.75f, 0.25f }, { 0.25f, 0.75f } }, Arg::sampleRate = 48000 };
	for (const auto format : {
		WAVSaveFormat::PCM8Mono, WAVSaveFormat::PCM8Stereo, WAVSaveFormat::PCM16Mono, WAVSaveFormat::PCM16Stereo,
		WAVSaveFormat::PCM24Mono, WAVSaveFormat::PCM24Stereo, WAVSaveFormat::PCM32Mono, WAVSaveFormat::PCM32Stereo,
		WAVSaveFormat::Float32Mono, WAVSaveFormat::Float32Stereo })
	{
		CAPTURE(FromEnum(format));
		const Blob encoded = WAVEncoder{}.encode(wave, format);
		REQUIRE(encoded);
		const Wave decoded = WAVDecoder{}.decode(std::make_unique<Test::ChunkedReader>(encoded, encoded.ssize()));
		REQUIRE(decoded.samples() == wave.samples());
		CHECK(decoded.sampleRate() == wave.sampleRate());

		const bool mono = ((format == WAVSaveFormat::PCM8Mono) || (format == WAVSaveFormat::PCM16Mono)
			|| (format == WAVSaveFormat::PCM24Mono) || (format == WAVSaveFormat::PCM32Mono)
			|| (format == WAVSaveFormat::Float32Mono));
		for (size_t i = 0; i < wave.samples(); ++i)
		{
			const float average = ((wave[i].left + wave[i].right) * 0.5f);
			CHECK(Abs(decoded[i].left - (mono ? average : wave[i].left)) < 0.01f);
			CHECK(Abs(decoded[i].right - (mono ? average : wave[i].right)) < 0.01f);
		}

		const Wave interrupted = WAVDecoder{}.decode(std::make_unique<Test::ChunkedReader>(encoded, (encoded.ssize() - 1)));
		CHECK(interrupted.isEmpty());
	}
}

TEST_CASE("AudioCodecIO.WAV.header_and_final_frame")
{
	Wave wave{ 4097, Arg::sampleRate = 44100 };
	wave.back().set(-1.0f, 1.0f);
	const WAVEncoder encoder;
	const Blob encoded = encoder.encode(wave);
	REQUIRE(encoded.size() == (44 + wave.samples() * 4));

	for (const int64 stop : { int64{ 0 }, int64{ 11 }, int64{ 35 }, int64{ 43 }, static_cast<int64>(encoded.ssize() - 1) })
	{
		CAPTURE(stop);
		Test::LimitedWriter writer{ stop };
		CHECK_FALSE(encoder.encode(wave, writer));
		CHECK(writer.shortWrites == 1);
		CHECK(writer.size() == stop);
		CHECK(WAVDecoder{}.decode(std::make_unique<Test::ChunkedReader>(encoded, stop)).isEmpty());
	}

	Blob incompleteFrame = encoded;
	incompleteFrame.data()[40] = Byte{ 3 }; // The data chunk ends in the middle of a stereo frame.
	CHECK_FALSE(WAVDecoder{}.decode(std::make_unique<MemoryReader>(std::move(incompleteFrame))));

	const auto path = Test::OutputPath(U"audio/roundtrip.wav");
	REQUIRE(encoder.save(wave, path));
	CHECK(Blob{ path } == encoded);
	const Wave decoded = WAVDecoder{}.decode(path);
	REQUIRE(decoded.samples() == wave.samples());
	CHECK(decoded.back() == wave.back());
}

TEST_CASE("AudioCodecIO.WAV.extensible_float64")
{
	// Odd-sized JUNK chunk followed by WAVE_FORMAT_EXTENSIBLE with IEEE float samples.
	constexpr uint8 header[] = {
		'R','I','F','F', 86,0,0,0, 'W','A','V','E',
		'J','U','N','K', 1,0,0,0, 42,0,
		'f','m','t',' ', 40,0,0,0,
		0xFE,0xFF, 2,0, 0x80,0xBB,0,0, 0,0xB8,0x0B,0, 16,0, 64,0,
		22,0, 64,0, 3,0,0,0,
		3,0,0,0, 0,0, 0x10,0, 0x80,0,0,0xAA,0,0x38,0x9B,0x71,
		'd','a','t','a', 16,0,0,0
	};
	constexpr double samples[] = { 0.5, -0.25 };
	Blob bytes{ header, sizeof(header) };
	bytes.append(samples, sizeof(samples));
	const Wave decoded = WAVDecoder{}.decode(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize()));
	REQUIRE(decoded.samples() == 1);
	CHECK(decoded.sampleRate() == 48000);
	CHECK(decoded[0].left == 0.5f);
	CHECK(decoded[0].right == -0.25f);
}
