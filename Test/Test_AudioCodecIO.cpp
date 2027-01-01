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
# include <Siv3D/AudioFormat/MP3/MP3Reader.hpp>
# include <cmath>
# include <limits>

namespace
{
	void CheckOpusStream(const Blob& bytes, const Wave& decoded)
	{
		auto reader = s3d::detail::OpusReader::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()));
		REQUIRE(reader);
		REQUIRE(reader->info().frameCount == decoded.size());
		const size_t loopStart = (decoded.size() / 2);
		reader->setLoopStart(loopStart);
		Wave output{ decoded.size() + 1 };
		for (int32 i = 0; i < 2; ++i)
		{
			REQUIRE(reader->seekFrame(0));
			const auto result = reader->readFrames(output);
			REQUIRE(result.status == s3d::detail::AudioReadStatus::End);
			REQUIRE(result.frames == decoded.size());
			CHECK(std::ranges::equal(output.head_span(result.frames), decoded));
			REQUIRE(reader->seekFrame(loopStart));
			const auto tail = reader->readFrames(output);
			REQUIRE(tail.status == s3d::detail::AudioReadStatus::End);
			REQUIRE(tail.frames == (decoded.size() - loopStart));
			CHECK(std::ranges::equal(output.head_span(tail.frames), decoded.subspan(loopStart)));
		}
	}

	// Recompute the Ogg page checksum so decoding reaches the field under test.
	void UpdateOggChecksum(Byte* const page, const size_t size)
	{
		std::memset((page + 22), 0, 4);
		uint32 crc = 0;
		for (size_t i = 0; i < size; ++i)
		{
			crc ^= (static_cast<uint32>(AsUint8(page[i])) << 24);
			for (int32 bit = 0; bit < 8; ++bit)
			{
				crc = ((crc << 1) ^ ((crc & 0x80000000u) ? 0x04C11DB7u : 0u));
			}
		}

		std::memcpy((page + 22), &crc, sizeof(crc));
	}
}

TEST_CASE("AudioCodecIO.WAV.chunked_round_trip")
{
	Wave wave{ 4098, Arg::sampleRate = 48000 };
	wave.front().set(-0.75f, 0.25f);
	wave[4095].set(0.75f, 0.5f);
	wave[4096].set(-0.5f, -0.25f);
	wave.back().set(0.25f, 0.75f);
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
		const Test::ChunkedReader reader{ encoded, encoded.ssize() };
		const auto info = AudioDecoder::GetAudioInfo(reader);
		REQUIRE(info);
		CHECK(info->audioFormat == AudioFormat::WAV);
		CHECK(info->channels == (mono ? 1u : 2u));
		CHECK(info->sampleRate == wave.sampleRate());
		CHECK(info->frameCount == wave.samples());
		CHECK(reader.getPos() == 0);

		for (const size_t i : { 0u, 4095u, 4096u, 4097u })
		{
			const float average = ((wave[i].left + wave[i].right) * 0.5f);
			CHECK(Abs(decoded[i].left - (mono ? average : wave[i].left)) < 0.01f);
			CHECK(Abs(decoded[i].right - (mono ? average : wave[i].right)) < 0.01f);
		}

		const Wave interrupted = WAVDecoder{}.decode(std::make_unique<Test::ChunkedReader>(encoded, (encoded.ssize() - 1)));
		CHECK(interrupted.isEmpty());
	}
}

TEST_CASE("AudioCodecIO.WAV.signed_pcm_rounding")
{
	Wave wave{ 3 };
	wave[0].set(-1.0f, 1.0f);
	// Both channels are exactly halfway between adjacent PCM values.
	wave[1].set(0.5f, -0x1p-24f);
	// Multiplication in float would round 0.625 * 8388607 to a false tie.
	wave[2].set(0.625f, -0.625f);
	constexpr uint8 pcm24[] = {
		0,0,0x80,       0xFF,0xFF,0x7F,
		0,0,0x40,       0xFF,0xFF,0xFF,
		0xFF,0xFF,0x4F, 0,0,0xB0
	};
	const Blob wav = wave.encodeWAV(WAVSaveFormat::PCM24Stereo);
	REQUIRE(wav.size() == (44 + sizeof(pcm24)));
	CHECK(std::memcmp(wav.data() + 44, pcm24, sizeof(pcm24)) == 0);

	const auto checkRoundTrip = [&](const Blob& bytes)
	{
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded.size() == wave.size());
		CHECK(decoded.encodeWAV(WAVSaveFormat::PCM24Stereo) == wav);
	};
	checkRoundTrip(wav);
	checkRoundTrip(wave.encodeAIFF(AIFFSaveFormat::PCM24Stereo));
	checkRoundTrip(wave.encodeFLAC(FLACSaveFormat::PCM24Stereo));

	// Check the stored integers directly. A float cannot distinguish adjacent 32-bit values here.
	wave[1].set(0.5f, -0x1p-32f);
	constexpr uint8 pcm32[] = {
		0,0,0,0x80,          0xFF,0xFF,0xFF,0x7F,
		0,0,0,0x40,          0xFF,0xFF,0xFF,0xFF,
		0xFF,0xFF,0xFF,0x4F, 0,0,0,0xB0
	};
	const Blob wav32 = wave.encodeWAV(WAVSaveFormat::PCM32Stereo);
	REQUIRE(wav32.size() == (44 + sizeof(pcm32)));
	CHECK(std::memcmp(wav32.data() + 44, pcm32, sizeof(pcm32)) == 0);
}

TEST_CASE("AudioCodecIO.WAV.float32_preserves_headroom")
{
	constexpr float MaxSample = std::numeric_limits<float>::max();
	constexpr float Infinity = std::numeric_limits<float>::infinity();
	Wave wave{ 4098, Arg::sampleRate = 48000 };
	wave.front().set(1.25f, -1.75f);
	wave[1].set(MaxSample, MaxSample);
	wave[2].set(std::numeric_limits<float>::quiet_NaN(), Infinity);
	wave[4095].set(2.0f, 0.5f);
	wave[4096].set(-1.5f, -1.0f);
	wave.back().set(-2.0f, 2.0f);

	for (const auto format : { WAVSaveFormat::Float32Mono, WAVSaveFormat::Float32Stereo })
	{
		CAPTURE(FromEnum(format));
		const Blob encoded = wave.encodeWAV(format);
		REQUIRE(encoded);
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ encoded.data(), encoded.size() });
		REQUIRE(decoded.samples() == wave.samples());
		if (format == WAVSaveFormat::Float32Mono)
		{
			CHECK(decoded.front() == StereoSampleFloat32{ -0.25f });
			CHECK(decoded[1] == StereoSampleFloat32{ MaxSample });
			CHECK(std::isnan(decoded[2].left));
			CHECK(decoded[4095] == StereoSampleFloat32{ 1.25f });
			CHECK(decoded[4096] == StereoSampleFloat32{ -1.25f });
			CHECK(decoded.back() == StereoSampleFloat32::Zero());
		}
		else
		{
			CHECK(std::memcmp(decoded.data(), wave.data(), wave.size_bytes()) == 0);
		}

		Test::LimitedWriter writer{ (encoded.ssize() - 1) };
		CHECK_FALSE(WAVEncoder{}.encode(wave, writer, format));
		CHECK(writer.shortWrites == 1);
	}

	const Blob pcm = wave.encodeWAV(WAVSaveFormat::PCM16Stereo);
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ pcm.data(), pcm.size() });
	REQUIRE(decoded.samples() == wave.samples());
	CHECK(decoded.front() == StereoSampleFloat32{ 1.0f, -1.0f });
	CHECK(decoded[2] == StereoSampleFloat32{ 0.0f, 1.0f });
}

TEST_CASE("AudioCodecIO.WAV.all_pcm8_values_survive_reencoding")
{
	Blob source = Wave{ 256 }.encodeWAV(WAVSaveFormat::PCM8Mono);
	REQUIRE(source.size() == (44 + 256));
	for (size_t i = 0; i < 256; ++i)
	{
		source.data()[44 + i] = static_cast<Byte>(i);
	}

	const Wave wave = AudioDecoder::Decode(MemoryViewReader{ source.data(), source.size() });
	REQUIRE(wave.size() == 256);
	const Blob encoded = wave.encodeWAV(WAVSaveFormat::PCM8Mono);
	REQUIRE(encoded.size() == source.size());
	CHECK(std::memcmp(source.data(), encoded.data(), source.size()) == 0);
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
	const auto info = AudioDecoder::GetAudioInfo(path);
	REQUIRE(info);
	CHECK(info->sampleRate == wave.sampleRate());
	CHECK(info->frameCount == wave.samples());

	// The whole payload is unavailable. A header query can still succeed at a nonzero reader position.
	Blob embedded{ 7 };
	embedded.append(encoded);
	Test::ChunkedReader reader{ embedded, (7 + 48) };
	REQUIRE(reader.setPos(7) == 7);
	const auto embeddedInfo = AudioDecoder::GetAudioInfo(reader);
	REQUIRE(embeddedInfo);
	CHECK(embeddedInfo->frameCount == wave.samples());
	CHECK(reader.getPos() == 7);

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

	bytes.data()[69] = Byte{ 0 }; // Invalid SubFormat GUID.
	CHECK_FALSE(AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() }));
	CHECK_FALSE(AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() }));
}

TEST_CASE("AudioCodecIO.WAV.single_frame_and_padding")
{
	Wave wave{ 1, Arg::sampleRate = 22050 };
	wave.front().set(0.5f);
	for (const auto format : { WAVSaveFormat::PCM8Mono, WAVSaveFormat::PCM16Mono, WAVSaveFormat::PCM24Mono })
	{
		CAPTURE(FromEnum(format));
		const uint8 dataBytes = ((format == WAVSaveFormat::PCM8Mono) ? 1 : ((format == WAVSaveFormat::PCM16Mono) ? 2 : 3));
		const size_t fileBytes = (44 + dataBytes + (dataBytes % 2));
		const Blob encoded = wave.encodeWAV(format);
		REQUIRE(encoded.size() == fileBytes);
		CHECK(encoded.data()[4] == static_cast<Byte>(fileBytes - 8));
		CHECK(encoded.data()[40] == static_cast<Byte>(dataBytes));
		if (dataBytes % 2)
		{
			CHECK(encoded.data()[fileBytes - 1] == Byte{ 0 });
			Test::LimitedWriter writer{ encoded.ssize() - 1 };
			CHECK_FALSE(WAVEncoder{}.encode(wave, writer, format));
			CHECK(writer.shortWrites == 1);
		}

		const Test::ChunkedReader reader{ encoded, encoded.ssize() };
		CHECK(AudioDecoder::GetAudioFormat(reader) == AudioFormat::WAV);
		const auto info = AudioDecoder::GetAudioInfo(reader, U"WAV");
		REQUIRE(info);
		CHECK(info->channels == 1);
		CHECK(info->frameCount == 1);
		const Wave decoded{ std::make_unique<Test::ChunkedReader>(reader) };
		REQUIRE(decoded.samples() == 1);
		CHECK(decoded.sampleRate() == 22050);
		CHECK(decoded.front().left == decoded.front().right);
		CHECK(Abs(decoded.front().left - 0.5f) < 0.01f);
	}
}

TEST_CASE("AudioCodecIO.WAV.invalid_headers")
{
	const Wave wave{ 1, Arg::sampleRate = 48000 };
	const Blob encoded = wave.encodeWAV();
	REQUIRE(encoded.size() == 48);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(MemoryViewReader{ encoded.data(), encoded.size() }, U"MissingAudioDecoder"));
	CHECK_FALSE(AudioDecoder::Decode(MemoryViewReader{ encoded.data(), encoded.size() }, U"MissingAudioDecoder"));

	const auto checkInvalid = [&](const size_t offset, const uint32 value)
	{
		CAPTURE(offset, value);
		Blob bytes = encoded;
		std::memcpy((bytes.data() + offset), &value, sizeof(value));
		Test::ChunkedReader reader{ bytes, bytes.ssize() };
		CHECK_FALSE(AudioDecoder::GetAudioInfo(reader, AudioFormat::WAV));
		CHECK(reader.getPos() == 0);
		CHECK_FALSE(AudioDecoder::Decode(std::move(reader)));
	};

	checkInvalid(4, 39); // RIFF ends inside data.
	checkInvalid(4, 41); // RIFF extends beyond the reader.
	checkInvalid(16, UINT32_MAX);
	checkInvalid(24, 0);
	checkInvalid(24, Wave::MaxSampleRate + 1);
	checkInvalid(28, 1); // Incorrect byte rate.
	checkInvalid(32, (16u << 16) | 2); // Incorrect block alignment.
	checkInvalid(40, UINT32_MAX);

	MemoryWriter writer;
	CHECK_FALSE(WAVEncoder{}.encode(wave, writer, static_cast<WAVSaveFormat>(-1)));
	CHECK(writer.size() == 0);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(MemoryViewReader{}));
}

TEST_CASE("AudioCodecIO.WAV.empty_data")
{
	Blob bytes = Wave{ 1 }.encodeWAV();
	REQUIRE(bytes.size() == 48);
	bytes.resize(44);
	bytes.data()[4] = Byte{ 36 };
	bytes.data()[40] = Byte{ 0 };
	const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(info);
	CHECK(info->frameCount == 0);
	CHECK(AudioDecoder::Decode(MemoryReader{ std::move(bytes) }).isEmpty());
}

TEST_CASE("AudioCodecIO.MP3.chunked_and_embedded")
{
	for (const bool known : { false, true })
	{
		CAPTURE(known);
		Blob bytes{ 7 };
		bytes.append(Test::MakeSilentMP3(5, known));
		Test::ChunkedReader reader{ bytes, bytes.ssize() };
		REQUIRE(reader.setPos(7) == 7);
		const auto info = AudioDecoder::GetAudioInfo(reader);
		REQUIRE(info);
		CHECK(info->audioFormat == AudioFormat::MP3);
		CHECK(info->channels == 1);
		CHECK(info->sampleRate == 48000);
		CHECK(info->frameCount == (known ? Optional<uint64>{ 5 * 1152 } : none));
		CHECK(reader.getPos() == 7);

		const Wave wave = AudioDecoder::Decode(std::move(reader));
		REQUIRE(wave.samples() == 5 * 1152);
		CHECK(wave.sampleRate() == info->sampleRate);
		CHECK(std::ranges::all_of(wave, [](const auto& frame) { return (frame == StereoSampleFloat32::Zero()); }));

		Test::ChunkedReader interrupted{ bytes, (bytes.ssize() - 1) };
		REQUIRE(interrupted.setPos(7) == 7);
		CHECK_FALSE(AudioDecoder::Decode(std::move(interrupted)));
	}
}

TEST_CASE("AudioCodecIO.MP3.reader_exceptions_during_initialization")
{
	struct ThrowingReader final : MemoryViewReader
	{
		using MemoryViewReader::lookahead;
		using MemoryViewReader::read;

		bool& interrupted;
		bool failSeek = false;

		ThrowingReader(const Blob& bytes, bool& failed)
			: MemoryViewReader{ bytes.data(), bytes.size() }
			, interrupted{ failed } {}

		void checkRead(const int64 count) const
		{
			// 通常のタグ確認は通し、dr_mp3 が作業領域を確保した後の読み取りで失敗させる。
			if ((not failSeek) && (256 < count))
			{
				interrupted = true;
				throw Error{ U"Injected MP3 read failure" };
			}
		}

		int64 lookahead(void* dst, const int64 pos, const int64 count) const override
		{
			checkRead(count);
			return MemoryViewReader::lookahead(dst, pos, count);
		}

		int64 read(void* dst, const int64 count) override
		{
			checkRead(count);
			return MemoryViewReader::read(dst, count);
		}

		int64 setPos(const int64 pos) override
		{
			if (failSeek && (not interrupted) && (pos == size()))
			{
				interrupted = true;
				throw Error{ U"Injected MP3 seek failure" };
			}
			return MemoryViewReader::setPos(pos);
		}
	};

	const Blob bytes = Test::MakeSilentMP3(5, true);
	bool interrupted = false;
	auto reader = std::make_unique<ThrowingReader>(bytes, interrupted);
	SECTION("Inspect via lookahead")
	{
		CHECK_FALSE(MP3Decoder{}.getAudioInfo(*reader));
		CHECK(reader->getPos() == 0);
	}
	SECTION("Open a stream")
	{
		CHECK_FALSE(s3d::detail::MP3Reader::Open(std::move(reader)));
	}
	SECTION("An optional tag seek must not hide a reader exception")
	{
		reader->failSeek = true;
		CHECK_FALSE(MP3Decoder{}.decode(std::move(reader)));
	}
	CHECK(interrupted);
}

TEST_CASE("AudioCodecIO.MP3.detect_mpeg_2_5")
{
	// MPEG-2.5 Layer III, 16 kbit/s at 12 kHz also uses 96-byte packets.
	Blob bytes = Test::MakeSilentMP3(5, false);
	for (size_t i = 0; i < bytes.size(); i += 96)
	{
		bytes.data()[i + 1] = Byte{ 0xE3 };
		bytes.data()[i + 2] = Byte{ 0x24 };
	}

	const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(info);
	CHECK(info->sampleRate == 12000);
	const Wave wave = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	CHECK(wave.size() == (5 * 576));
	CHECK(wave.sampleRate() == 12000);

	bytes.data()[1] = Byte{ 0xEB }; // Reserved MPEG version.
	CHECK(AudioDecoder::GetAudioFormat(MemoryViewReader{ bytes.data(), bytes.size() }) == AudioFormat::Unknown);
}

TEST_CASE("AudioCodecIO.MP3.frame_count_over_32_bits")
{
	Blob bytes = Test::MakeSilentMP3(5, true);
	constexpr uint8 count[] = { 0, 0x40, 0, 0 }; // 2^22 packets, only the Info tag is needed.
	std::memcpy((bytes.data() + 29), count, sizeof(count));
	const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(info);
	CHECK(info->frameCount == ((1ULL << 22) * 1152));
	CHECK_FALSE(AudioTrack::Stream(bytes)); // A complete stream cannot fit this count in five packets.
}

TEST_CASE("AudioCodecIO.MP3.info_does_not_scan_for_length")
{
	struct CountingReader final : MemoryViewReader
	{
		using MemoryViewReader::MemoryViewReader;
		using MemoryViewReader::lookahead;

		int64 lookahead(void* dst, const int64 pos, const int64 bytes) const override
		{
			const int64 count = MemoryViewReader::lookahead(dst, pos, bytes);
			bytesRead += count;
			return count;
		}

		mutable int64 bytesRead = 0;
	};

	const Blob bytes = Test::MakeSilentMP3(4096, false);
	const CountingReader reader{ bytes.data(), bytes.size() };
	const auto info = AudioDecoder::GetAudioInfo(reader);
	REQUIRE(info);
	CHECK_FALSE(info->frameCount);
	CHECK(reader.bytesRead < bytes.ssize());
	CHECK(reader.getPos() == 0);
}

TEST_CASE("AudioCodecIO.AAC_and_MP3.failed_save_preserves_destination")
{
	const Blob original{ "unchanged", 9 };
	const Wave unsupported{ 4097, Arg::sampleRate = 44101 };
	const auto check = [&](const auto& encoder, const auto invalidQuality, const FilePathView file)
	{
		const auto format = encoder.audioFormat();
		CAPTURE(FromEnum(format));
		const auto rates = encoder.availableSampleRates();
		const Wave wave{ 4097, Arg::sampleRate = (rates.isEmpty() ? 44100u : rates.front()) };
		const auto path = Test::OutputPath(file);
		for (const bool existing : { false, true })
		{
			CAPTURE(existing);
			if (existing)
			{
				REQUIRE(original.save(path));
			}

			CHECK_FALSE(encoder.save(Wave{}, path));
			CHECK_FALSE(unsupported.save(path, format));
			if (format == AudioFormat::AAC)
			{
				CHECK_FALSE(unsupported.saveAAC(path));
			}
		# if SIV3D_PLATFORM(WINDOWS)
			else
			{
				CHECK_FALSE(unsupported.saveMP3(path));
			}
		# endif
			CHECK_FALSE(encoder.save(wave, path, invalidQuality));
			if (rates.isEmpty())
			{
				// macOS exposes MP3Encoder but does not register an MP3 encoder for Wave::save().
				CHECK_FALSE(encoder.save(wave, path));
				CHECK_FALSE(wave.save(path));
			}

			if (existing)
			{
				CHECK(Blob{ path } == original);
			}
			else
			{
				CHECK_FALSE(FileSystem::Exists(path));
			}
		}

		MemoryWriter writer;
		CHECK_FALSE(encoder.encode(wave, writer, invalidQuality));
		CHECK_FALSE(encoder.encode(wave, invalidQuality));
		CHECK_FALSE(encoder.encode(unsupported, writer));
		CHECK(writer.size() == 0);
	};

	check(AACEncoder{}, static_cast<AACQuality>(-1), U"audio/rejected.aac");
	check(MP3Encoder{}, static_cast<MP3Quality>(-1), U"audio/rejected.mp3");
}

TEST_CASE("AudioCodecIO.AAC_and_MP3.file_and_stream")
{
	for (const auto format : { AudioFormat::AAC, AudioFormat::MP3 })
	{
		CAPTURE(FromEnum(format));
		const bool aac = (format == AudioFormat::AAC);
		const auto rates = (aac ? AACEncoder{}.availableSampleRates() : MP3Encoder{}.availableSampleRates());
		if (rates.isEmpty())
		{
			continue;
		}

		const uint32 sampleRate = (rates.contains(44100u) ? 44100u : rates.front());
		Wave wave{ 8193, Arg::sampleRate = sampleRate };
		wave[4096].set(0.5f, -0.25f);
		const auto check = [&](const Blob& bytes)
		{
			REQUIRE(bytes);
			if (aac)
			{
				// Check the ADTS sync word, layer and frame lengths through the final packet.
				for (size_t pos = 0; pos < bytes.size();)
				{
					REQUIRE((bytes.size() - pos) >= 7);
					const auto* header = (bytes.data() + pos);
					REQUIRE(header[0] == Byte{ 0xFF });
					REQUIRE((AsUint8(header[1]) & 0xF6) == 0xF0);
					const size_t length = (((AsUint8(header[3]) & 3u) << 11)
						| (AsUint8(header[4]) << 3) | (AsUint8(header[5]) >> 5));
					REQUIRE(length > 7);
					REQUIRE(length <= (bytes.size() - pos));
					pos += length;
				}
			}
			else
			{
				const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
				REQUIRE(decoded);
				CHECK(decoded.sampleRate() == sampleRate);
				auto reader = s3d::detail::MP3Reader::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()));
				REQUIRE(reader);
				REQUIRE(reader->info().frameCount == decoded.size());
				Wave output{ decoded.size() };
				const auto result = reader->readFrames(output);
				REQUIRE(result.status == s3d::detail::AudioReadStatus::End);
				REQUIRE(result.frames == decoded.size());
				CHECK(std::ranges::equal(output, decoded));
			}
		};

		const auto path = Test::OutputPath(aac ? U"audio/encoded.aac" : U"audio/encoded.mp3");
		REQUIRE(Blob{ 65536 }.save(path));
		REQUIRE(wave.save(path));
		check(Blob{ path });
		check(wave.encode(format));

		MemoryWriter writer;
		REQUIRE(AudioEncoder::Encode(wave, format, writer));
		check(writer.getBlob());
		Test::LimitedWriter limited{ 3 };
		CHECK_FALSE(AudioEncoder::Encode(wave, format, limited));
		CHECK(limited.shortWrites == 1);
		CHECK(limited.size() == 3);
	}
}

TEST_CASE("AudioCodecIO.FLAC.integer_round_trip")
{
	static_assert(FLACSaveFormat::Default == FLACSaveFormat::PCM24Stereo);
	for (const auto format : { FLACSaveFormat::PCM16Mono, FLACSaveFormat::PCM16Stereo,
		FLACSaveFormat::PCM24Mono, FLACSaveFormat::PCM24Stereo })
	{
		CAPTURE(FromEnum(format));
		const bool mono = ((format == FLACSaveFormat::PCM16Mono) || (format == FLACSaveFormat::PCM24Mono));
		const bool pcm16 = ((format == FLACSaveFormat::PCM16Mono) || (format == FLACSaveFormat::PCM16Stereo));
		const float step = (pcm16 ? (1.0f / 32767) : (1.0f / 8388607));
		Wave wave{ 8195, Arg::sampleRate = 96001 };
		wave.front().set(-1.0f);
		wave[4095].set(1.0f);
		wave[4096].set(step);
		wave[4097].set(-0.5f);
		wave.back().set(1.0f, -1.0f);
		const Blob encoded = wave.encodeFLAC(format);
		REQUIRE(encoded.size() > 42);
		CHECK(std::memcmp(encoded.data(), "fLaC", 4) == 0);
		const uint32 bits = ((((AsUint8(encoded.data()[20]) & 1u) << 4) | (AsUint8(encoded.data()[21]) >> 4)) + 1);
		CHECK(bits == (pcm16 ? 16u : 24u));

		// Just the marker, metadata header and STREAMINFO are enough for inspection.
		MemoryViewReader header{ encoded.data(), 42 };
		const auto info = AudioDecoder::GetAudioInfo(header);
		REQUIRE(info);
		CHECK(info->channels == (mono ? 1u : 2u));
		CHECK(info->sampleRate == wave.sampleRate());
		CHECK(info->frameCount == wave.size());
		CHECK(header.getPos() == 0);

		const Wave decoded = AudioDecoder::Decode(Test::ChunkedReader{ encoded, encoded.ssize() });
		if (mono)
		{
			wave.back().setZero();
		}
		CHECK(decoded == wave);
	}
}

TEST_CASE("AudioCodecIO.FLAC.unknown_length_and_corruption")
{
	Wave wave{ 4097 };
	wave.back().set(-1.0f, 1.0f);
	Blob encoded = wave.encode(AudioFormat::FLAC);
	REQUIRE(encoded.size() > 42);
	const auto inspect = [&] { return AudioDecoder::GetAudioInfo(MemoryViewReader{ encoded.data(), encoded.size() }); };
	const auto decode = [&] { return AudioDecoder::Decode(MemoryViewReader{ encoded.data(), encoded.size() }); };

	encoded.data()[21] |= Byte{ 1 }; // More than 2^32 frames declared in a small file.
	const auto info = inspect();
	REQUIRE(info);
	CHECK(info->frameCount == ((uint64{ 1 } << 32) + wave.size()));
	CHECK_FALSE(decode());
	encoded.data()[21] &= Byte{ 0xF0 };
	std::memset(encoded.data() + 22, 0, 4);
	const auto unknown = inspect();
	REQUIRE(unknown);
	CHECK_FALSE(unknown->frameCount);
	CHECK(decode() == wave);

	encoded.data()[26] ^= Byte{ 1 }; // Incorrect STREAMINFO MD5.
	CHECK_FALSE(decode());
	encoded.data()[26] ^= Byte{ 1 };
	encoded.data()[encoded.size() - 1] ^= Byte{ 1 }; // Incorrect final frame CRC, still no length.
	CHECK_FALSE(decode());
	encoded.data()[7] = Byte{ 33 }; // STREAMINFO must contain 34 bytes.
	CHECK_FALSE(inspect());
	CHECK_FALSE(decode());
}

TEST_CASE("AudioCodecIO.FLAC.forward_only_writer")
{
	struct ForwardWriter final : MemoryWriter
	{
		bool setPos(int64) override { return false; }
	};

	ForwardWriter writer;
	Wave wave{ 1, Arg::sampleRate = Wave::MaxSampleRate };
	wave.front().set(-1.5f, 2.0f);
	REQUIRE(FLACEncoder{}.encode(wave, writer));
	Blob bytes = writer.extractBlob();
	const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(info);
	CHECK(info->frameCount == 1);
	const Wave decoded = AudioDecoder::Decode(MemoryReader{ std::move(bytes) });
	REQUIRE(decoded.size() == 1);
	CHECK(decoded.sampleRate() == Wave::MaxSampleRate);
	CHECK(decoded.front() == StereoSampleFloat32(-1.0f, 1.0f));

	MemoryWriter invalid;
	CHECK_FALSE(FLACEncoder{}.encode(wave, invalid, static_cast<FLACSaveFormat>(255)));
	CHECK(invalid.size() == 0);
}

TEST_CASE("AudioCodecIO.FLAC.metadata_rewrite")
{
	struct FailingSeekWriter final : MemoryWriter
	{
		bool setPos(const int64 pos) override
		{
			return ((getPos() <= pos) && MemoryWriter::setPos(pos));
		}
	};

	const Wave wave{ 1 };
	FailingSeekWriter writer;
	CHECK_FALSE(FLACEncoder{}.encode(wave, writer));
	CHECK(writer.size() > 42);

	// A caller may overwrite a region inside a larger buffer. The next write belongs
	// just after the new stream, independent of the size of the entire destination.
	const Blob expected = wave.encodeFLAC();
	REQUIRE(expected);
	MemoryWriter embedded;
	const Blob storage{ expected.size() + 64 };
	REQUIRE(embedded.write(storage.data(), storage.ssize()) == storage.ssize());
	REQUIRE(embedded.setPos(7));
	REQUIRE(FLACEncoder{}.encode(wave, embedded));
	CHECK(embedded.getPos() == (7 + expected.ssize()));
	const Blob result = embedded.extractBlob();
	CHECK(std::memcmp(result.data() + 7, expected.data(), expected.size()) == 0);
}

TEST_CASE("AudioCodecIO.OggVorbis.quality_and_sample_rate")
{
	Wave wave{ 8195, Arg::sampleRate = 44100 };
	for (size_t i = 0; i < wave.size(); ++i)
	{
		const float x = (static_cast<float>(i) / 8192 - 0.5f);
		wave[i].set(x, -0.5f * x);
	}

	for (const auto quality : { OggVorbisQuality::Low, OggVorbisQuality::Medium, OggVorbisQuality::High })
	{
		CAPTURE(FromEnum(quality));
		const Blob bytes = wave.encodeOggVorbis(quality);
		REQUIRE(bytes.size() > 58);
		CHECK(std::memcmp(bytes.data(), "OggS", 4) == 0);
		CHECK(std::memcmp(bytes.data() + 28, "\x01vorbis", 7) == 0);
		const Wave decoded = AudioDecoder::Decode(Test::ChunkedReader{ bytes, bytes.ssize() });
		REQUIRE(decoded.size() == wave.size());
		CHECK(decoded.sampleRate() == wave.sampleRate());

		double error = 0;
		for (size_t i = 0; i < wave.size(); ++i)
		{
			error += (Abs(decoded[i].left - wave[i].left) + Abs(decoded[i].right - wave[i].right));
		}
		CHECK((error / wave.size()) < 0.04);
	}

	for (const uint32 rate : { Wave::MinSampleRate, 48000u, 200000u })
	{
		CAPTURE(rate);
		const Blob bytes = Wave{ 1, Arg::sampleRate = rate }.encodeOggVorbis();
		REQUIRE(bytes);
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded.size() == 1);
		CHECK(decoded.sampleRate() == rate);
	}

	const auto path = Test::OutputPath(U"audio/quality.ogg");
	REQUIRE(wave.saveOggVorbis(path, OggVorbisQuality::Medium));
	const Blob original{ path };
	REQUIRE(original);
	wave.setSampleRate(200001);
	CHECK_FALSE(wave.saveOggVorbis(path));
	CHECK(Blob{ path } == original);
	MemoryWriter writer;
	CHECK_FALSE(OggVorbisEncoder{}.encode(Wave{ 1 }, writer, static_cast<OggVorbisQuality>(255)));
	CHECK(writer.size() == 0);
}

TEST_CASE("AudioCodecIO.OggVorbis.identification_and_integrity")
{
	Blob bytes = Wave{ 4097 }.encode(AudioFormat::OggVorbis);
	REQUIRE(bytes.size() > 58);
	const auto reader = [&] { return MemoryViewReader{ bytes.data(), bytes.size() }; };
	CHECK(AudioDecoder::GetAudioFormat(reader()) == AudioFormat::OggVorbis);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(reader(), AudioFormat::FLAC));
	CHECK_FALSE(AudioDecoder::Decode(reader(), AudioFormat::FLAC));

	bytes.data()[bytes.size() - 1] ^= Byte{ 1 }; // Corrupt the last page.
	CHECK_FALSE(AudioDecoder::Decode(reader()));
	bytes.data()[bytes.size() - 1] ^= Byte{ 1 };
	Blob chained = bytes;
	chained.append(bytes);
	CHECK_FALSE(AudioDecoder::Decode(MemoryReader{ std::move(chained) }));

	// The container signature and extension alone are not proof of Vorbis audio.
	std::memcpy(bytes.data() + 28, "OpusHead", 8);
	CHECK(AudioDecoder::GetAudioFormat(reader()) == AudioFormat::Unknown);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(reader()));
	CHECK_FALSE(AudioDecoder::Decode(reader(), AudioFormat::OggVorbis));
	const auto path = Test::OutputPath(U"audio/non-vorbis.ogg");
	REQUIRE(bytes.save(path));
	CHECK(AudioDecoder::GetAudioFormat(path) == AudioFormat::Unknown);
}

TEST_CASE("AudioCodecIO.Opus.mono_and_trimming")
{
	// A single 20 ms mono silence packet. The original 44.1 kHz is informational.
	// Of 960 decoded frames, keep frames [312, 449) at 48 kHz.
	constexpr uint8 stream[] = {
		'O','g','g','S', 0,2, 0,0,0,0,0,0,0,0, 1,0,0,0, 0,0,0,0, 0x3C,0xDD,0xA8,0xAE, 1,19,
		'O','p','u','s','H','e','a','d', 1,1, 0x38,1, 0x44,0xAC,0,0, 0,0, 0,
		'O','g','g','S', 0,0, 0,0,0,0,0,0,0,0, 1,0,0,0, 1,0,0,0, 0x87,0x58,0x60,0x1A, 1,16,
		'O','p','u','s','T','a','g','s', 0,0,0,0, 0,0,0,0,
		'O','g','g','S', 0,4, 0xC1,1,0,0,0,0,0,0, 1,0,0,0, 2,0,0,0, 0xF8,0xFC,0x63,0xBD, 1,3,
		0xF8,0xFF,0xFE
	};
	const MemoryViewReader header{ stream, 47 };
	CHECK(AudioDecoder::GetAudioFormat(header) == AudioFormat::Opus);
	const auto info = AudioDecoder::GetAudioInfo(header);
	REQUIRE(info);
	CHECK(info->audioFormat == AudioFormat::Opus);
	CHECK(info->channels == 1);
	CHECK(info->sampleRate == 48000);
	CHECK_FALSE(info->frameCount);
	CHECK(header.getPos() == 0);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(MemoryViewReader{ stream, 46 }));
	CHECK_FALSE(AudioDecoder::Decode(MemoryViewReader{ stream, 47 }));

	const auto checkMono = [](const Blob& bytes, const size_t frames)
	{
		CAPTURE(frames, bytes.size());
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded.size() == frames);
		CHECK(decoded.sampleRate() == 48000);
		CHECK(std::ranges::all_of(decoded, [](const auto& frame)
		{
			return ((frame.left == frame.right) && (Abs(frame.left) < 0.0001f));
		}));
		const auto track = AudioTrack::Stream(bytes);
		REQUIRE(track);
		CHECK(track.isStreaming());
		CHECK(track.sampleRate() == 48000);
		CHECK(track.frameCount() == frames);
		CheckOpusStream(bytes, decoded);
	};
	checkMono(Blob{ stream, sizeof(stream) }, 137);

	for (const size_t offset : { 37u, 46u })
	{
		CAPTURE(offset);
		Blob invalid{ stream, sizeof(stream) };
		invalid.data()[offset] = ((offset == 37) ? Byte{ 3 } : Byte{ 1 }); // Invalid channel count or mapping.
		UpdateOggChecksum(invalid.data(), 47);
		CHECK_FALSE(AudioDecoder::GetAudioInfo(MemoryViewReader{ invalid.data(), invalid.size() }, AudioFormat::Opus));
		CHECK_FALSE(AudioTrack::Stream(invalid, AudioFormat::Opus));
		CHECK_FALSE(AudioDecoder::Decode(MemoryReader{ std::move(invalid) }, AudioFormat::Opus));
	}

	for (const size_t offset : { 0u, 8u, 12u }) // OpusTags signature, vendor length and comment count.
	{
		CAPTURE(offset);
		Blob badTags{ stream, sizeof(stream) };
		badTags.data()[47 + 28 + offset] = Byte{ 1 };
		UpdateOggChecksum((badTags.data() + 47), 44);
		CHECK_FALSE(AudioTrack::Stream(badTags));
		CHECK_FALSE(AudioDecoder::Decode(MemoryReader{ std::move(badTags) }));
	}

	constexpr size_t audioOffset = (47 + 44);
	constexpr size_t pageBytes = (sizeof(stream) - audioOffset);
	Blob invalidEnd{ stream, sizeof(stream) };
	invalidEnd.data()[audioOffset + 7] = Byte{ 0 }; // End position 193 precedes the pre-skip.
	UpdateOggChecksum((invalidEnd.data() + audioOffset), pageBytes);
	CHECK_FALSE(AudioTrack::Stream(invalidEnd));
	CHECK_FALSE(AudioDecoder::Decode(MemoryReader{ std::move(invalidEnd) }));

	// A clipped stream can start at a nonzero granule position even on a single audio page.
	Blob shifted{ stream, sizeof(stream) };
	constexpr uint64 firstEnd = (1000 + 960);
	std::memcpy((shifted.data() + audioOffset + 6), &firstEnd, sizeof(firstEnd));
	UpdateOggChecksum((shifted.data() + audioOffset), pageBytes);
	checkMono(shifted, (960 - 312));

	// A second packet contributes only 449 frames.
	shifted.append((stream + audioOffset), pageBytes);
	Byte* const first = (shifted.data() + audioOffset);
	Byte* const last = (first + pageBytes);
	constexpr uint64 lastEnd = (firstEnd + 449);
	first[5] = Byte{ 0 }; // Clear EOS on the first audio page.
	UpdateOggChecksum(first, pageBytes);
	last[18] = Byte{ 3 }; // Next page sequence number.
	constexpr uint64 backwards = (firstEnd - 1);
	std::memcpy((last + 6), &backwards, sizeof(backwards));
	UpdateOggChecksum(last, pageBytes);
	CHECK_FALSE(AudioTrack::Stream(shifted));
	CHECK_FALSE(AudioDecoder::Decode(MemoryViewReader{ shifted.data(), shifted.size() }));

	// A valid CRC cannot establish whether the interval between the two pages is decodable.
	constexpr uint64 tooLong = (firstEnd + 961);
	std::memcpy((last + 6), &tooLong, sizeof(tooLong));
	UpdateOggChecksum(last, pageBytes);
	auto mismatch = s3d::detail::OpusReader::Open(std::make_unique<MemoryReader>(shifted));
	REQUIRE(mismatch);
	REQUIRE(mismatch->info().frameCount == (960 + 961 - 312));
	CHECK_FALSE(mismatch->seekFrame(960 + 961 - 312));
	CHECK(mismatch->readFrames({}).status == s3d::detail::AudioReadStatus::Error);

	std::memcpy((last + 6), &lastEnd, sizeof(lastEnd));
	UpdateOggChecksum(last, pageBytes);
	checkMono(shifted, (960 + 449 - 312));
	CHECK_FALSE(AudioTrack::Stream(Blob{ shifted.data(), (audioOffset + pageBytes) })); // No EOS page.

	// A pre-skip longer than the first audio page consumes part of the next packet.
	shifted.data()[38] = Byte{ 0xE8 };
	shifted.data()[39] = Byte{ 0x03 };
	UpdateOggChecksum(shifted.data(), 47);
	checkMono(shifted, (960 + 449 - 1000));

	// Two 960-frame packets on the last page. Trimming 1,471 frames also removes
	// the tail of its first packet. Pre-skip consumes the first 40 frames of that packet.
	constexpr size_t lastOffset = (audioOffset + pageBytes);
	Blob multi{ shifted.data(), (lastOffset + 26) };
	constexpr uint8 packets[] = { 2, 3, 3, 0xF8,0xFF,0xFE, 0xF8,0xFF,0xFE };
	multi.append(packets, sizeof(packets));
	UpdateOggChecksum((multi.data() + lastOffset), (multi.size() - lastOffset));
	checkMono(multi, (449 - 40));

	// The discarded packet still has to decode. Code 3 with a zero frame count is invalid.
	multi.data()[multi.size() - 3] = Byte{ 0xFB };
	multi.data()[multi.size() - 2] = Byte{ 0 };
	UpdateOggChecksum((multi.data() + lastOffset), (multi.size() - lastOffset));
	auto damaged = s3d::detail::OpusReader::Open(std::make_unique<MemoryReader>(std::move(multi)));
	REQUIRE(damaged);
	Wave output{ 409 };
	const auto result = damaged->readFrames(output);
	CHECK(result.frames == 0);
	CHECK(result.status == s3d::detail::AudioReadStatus::Error);
	CHECK_FALSE(damaged->seekFrame(0));

	// Split a padded 256-byte packet over two pages. The loop checkpoint belongs to
	// the next packet, so restoring the second page must skip the continuation.
	Blob split{ stream, (audioOffset + 28) };
	constexpr uint8 padded[255] = { 0xFB, 0x41, 251, 0xFF, 0xFE };
	split.append(padded, sizeof(padded));
	Byte* const page = (split.data() + audioOffset);
	page[5] = Byte{ 0 };
	std::memset((page + 6), 0xFF, 8); // No packet completes on this page.
	page[27] = Byte{ 255 };
	UpdateOggChecksum(page, (split.size() - audioOffset));

	const size_t second = split.size();
	split.append((stream + audioOffset), 26);
	constexpr uint8 continued[] = { 2, 1, 3, 0, 0xF8, 0xFF, 0xFE };
	split.append(continued, sizeof(continued));
	Byte* const finalPage = (split.data() + second);
	finalPage[5] = Byte{ 5 }; // Continued and EOS.
	finalPage[18] = Byte{ 3 };
	constexpr uint64 end = 1'901;
	std::memcpy((finalPage + 6), &end, sizeof(end));
	UpdateOggChecksum(finalPage, (split.size() - second));
	checkMono(split, (end - 312));
}

TEST_CASE("AudioCodecIO.Opus.quality_and_gain")
{
	Wave wave{ 8195, Arg::sampleRate = 48000 };
	for (size_t i = 0; i < wave.size(); ++i)
	{
		const float x = (Abs(static_cast<float>(i % 128) / 64 - 1) - 0.5f);
		const float y = (Abs(static_cast<float>(i % 64) / 32 - 1) - 0.5f);
		wave[i].set(x, y);
	}

	for (const auto quality : { OpusQuality::Low, OpusQuality::Medium, OpusQuality::High })
	{
		CAPTURE(FromEnum(quality));
		Blob bytes = wave.encodeOpus(quality);
		REQUIRE(bytes.size() > 47);
		CHECK(std::memcmp(bytes.data(), "OggS", 4) == 0);
		CHECK(std::memcmp(bytes.data() + 28, "OpusHead", 8) == 0);
		const Wave decoded = AudioDecoder::Decode(Test::ChunkedReader{ bytes, bytes.ssize() });
		REQUIRE(decoded.size() == wave.size());
		CHECK(decoded.sampleRate() == 48000);
		double error = 0;
		for (size_t i = 0; i < wave.size(); ++i)
		{
			error += (Abs(decoded[i].left - wave[i].left) + Abs(decoded[i].right - wave[i].right));
		}
		CHECK((error / wave.size()) < 0.1);

		// Apply -6 dB of signed Q8 output gain to the same packets.
		bytes.data()[45] = Byte{ 0xFA };
		UpdateOggChecksum(bytes.data(), 47);
		const Wave quieter = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() }, U"Opus");
		REQUIRE(quieter.size() == wave.size());
		CheckOpusStream(bytes, quieter);
		double gainError = 0;
		for (size_t i = 0; i < wave.size(); ++i)
		{
			gainError += Abs(quieter[i].left - 0.501187f * decoded[i].left);
			gainError += Abs(quieter[i].right - 0.501187f * decoded[i].right);
		}
		CHECK((gainError / wave.size()) < 0.001);
	}

	MemoryWriter writer;
	CHECK_FALSE(OpusEncoder{}.encode(wave, writer, static_cast<OpusQuality>(255)));
	CHECK(writer.size() == 0);
}

TEST_CASE("AudioCodecIO.Opus.sample_rate_and_integrity")
{
	constexpr std::pair<uint32, size_t> inputs[] = {
		{ Wave::MinSampleRate, 1 }, { Wave::MinSampleRate, 4097 },
		{ 44100, 1 }, { 44100, 1000 }, { 44100, 4097 },
		{ 48000, 1 }, { 48000, 959 }, { 48000, 960 }, { 48000, 961 },
		{ Wave::MaxSampleRate, 1 }, { Wave::MaxSampleRate, 4097 },
	};
	for (const auto& [rate, frames] : inputs)
	{
		CAPTURE(rate, frames);
		const Blob bytes = Wave{ frames, Arg::sampleRate = rate }.encodeOpus();
		REQUIRE(bytes);
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		CHECK(decoded.size() == ((frames * 48000 + rate - 1) / rate));
		CHECK(decoded.sampleRate() == 48000);
	}

	Blob bytes = Wave{ 48001, Arg::sampleRate = 48000 }.encode(AudioFormat::Opus);
	REQUIRE(bytes.size() > 47);
	const auto reader = [&] { return MemoryViewReader{ bytes.data(), bytes.size() }; };
	CHECK(AudioDecoder::Decode(reader()).size() == 48001);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(reader(), AudioFormat::OggVorbis));
	CHECK_FALSE(AudioDecoder::Decode(reader(), AudioFormat::OggVorbis));
	Blob chained = bytes;
	chained.append(bytes);
	CHECK_FALSE(AudioDecoder::Decode(MemoryReader{ std::move(chained) }));
	bytes.data()[bytes.size() - 1] ^= Byte{ 1 };
	CHECK_FALSE(AudioDecoder::Decode(reader()));
	bytes.data()[22] ^= Byte{ 1 }; // Bad checksum on the identification page.
	CHECK_FALSE(AudioDecoder::GetAudioInfo(reader()));
}

TEST_CASE("AudioCodecIO.FLAC_OggVorbis_and_Opus.file_and_stream")
{
	Wave wave{ 4097, Arg::sampleRate = 48000 };
	wave[4095].set(1.0f / 8388607, -0.5f);
	wave.back().set(-1.0f, 1.0f);
	struct StreamCase
	{
		AudioFormat format;
		FilePathView file;
		int64 inspectionBytes;
	};
	constexpr StreamCase cases[] = {
		{ AudioFormat::FLAC, U"audio/roundtrip.flac", 48 },
		{ AudioFormat::OggVorbis, U"audio/roundtrip.ogg", 58 },
		{ AudioFormat::Opus, U"audio/roundtrip.opus", 48 },
	};
	for (const auto& [format, file, inspectionBytes] : cases)
	{
		CAPTURE(FromEnum(format));
		const bool flac = (format == AudioFormat::FLAC);
		const auto path = Test::OutputPath(file);
		REQUIRE(wave.save(path));
		CHECK(AudioDecoder::GetAudioFormat(path) == format);
		const Wave fromPath{ path };
		REQUIRE(fromPath.size() == wave.size());
		CHECK(fromPath.sampleRate() == wave.sampleRate());

		MemoryWriter writer;
		REQUIRE(writer.write("prefix!", 7) == 7);
		REQUIRE(AudioEncoder::Encode(wave, format, writer));
		CHECK(writer.getPos() == writer.size());
		const Blob bytes = writer.extractBlob();
		REQUIRE(bytes.size() > (7 + 58));
		CHECK(std::memcmp(bytes.data(), "prefix!", 7) == 0);

		Test::ChunkedReader limited{ bytes, (7 + inspectionBytes) };
		REQUIRE(limited.setPos(7) == 7);
		const auto info = AudioDecoder::GetAudioInfo(limited);
		REQUIRE(info);
		CHECK(info->audioFormat == format);
		CHECK(info->sampleRate == wave.sampleRate());
		CHECK(info->channels == 2);
		CHECK(info->frameCount == (flac ? Optional<uint64>{ wave.size() } : none));
		CHECK(limited.getPos() == 7);

		Test::ChunkedReader reader{ bytes, bytes.ssize() };
		REQUIRE(reader.setPos(7) == 7);
		const Wave decoded = AudioDecoder::Decode(std::move(reader));
		CHECK(decoded == fromPath);
		if (flac)
		{
			CHECK(decoded == wave);
			REQUIRE(wave.saveFLAC(path, FLACSaveFormat::PCM16Mono));
			const auto mono = AudioDecoder::GetAudioInfo(path);
			REQUIRE(mono);
			CHECK(mono->channels == 1);
		}
		else if (format == AudioFormat::Opus)
		{
			const auto ogg = Test::OutputPath(U"audio/opus.ogg");
			REQUIRE(wave.saveOpus(ogg, OpusQuality::Medium));
			CHECK(AudioDecoder::GetAudioFormat(ogg) == AudioFormat::Opus);
			CHECK(AudioTrack::Stream(ogg).frameCount() == wave.size());
			CHECK(Wave{ ogg }.size() == wave.size());
			const Blob original{ ogg };
			CHECK_FALSE(Wave{}.saveOpus(ogg));
			CHECK(Blob{ ogg } == original);
		}

		Test::ChunkedReader interrupted{ bytes, (bytes.ssize() - 1) };
		REQUIRE(interrupted.setPos(7) == 7);
		CHECK_FALSE(AudioDecoder::Decode(std::move(interrupted)));
		CHECK_FALSE(AudioDecoder::Decode(MemoryViewReader{ bytes.data() + 7, (bytes.size() - 8) }));
		for (const int64 stop : { int64{ 0 }, int64{ 41 }, static_cast<int64>(bytes.ssize() - 8) })
		{
			Test::LimitedWriter output{ stop };
			CHECK_FALSE(AudioEncoder::Encode(wave, format, output));
			CHECK(output.shortWrites == 1);
		}
		CHECK_FALSE(Wave{}.encode(format));
	}
}

TEST_CASE("AudioCodecIO.info_optional_for_custom_decoders")
{
	struct DecodeOnly final : IAudioDecoder
	{
		using IAudioDecoder::decode;

		StringView name() const noexcept override { return U"TestDecodeOnly"; }
		AudioFormat audioFormat() const noexcept override { return AudioFormat::Unknown; }
		bool isHeader(const uint8(&)[RequiredHeaderBytes]) const noexcept override { return false; }
		std::span<const StringView> possibleExtensions() const noexcept override { return{}; }
		Wave decode(std::unique_ptr<IReader>, FilePathView) const override { return Wave{ 1 }; }
	};

	REQUIRE(AudioDecoder::Add<DecodeOnly>());
	const ScopeExit restore{ [] { AudioDecoder::Remove(U"TestDecodeOnly"); } };
	const Blob bytes = Wave{ 2 }.encodeWAV();
	MemoryViewReader reader{ bytes.data(), bytes.size() };
	CHECK_FALSE(AudioDecoder::GetAudioInfo(reader, U"TestDecodeOnly"));
	CHECK_FALSE(AudioDecoder::GetLoopInfo(reader, U"TestDecodeOnly"));
	CHECK(reader.getPos() == 0);
	CHECK(AudioDecoder::Decode(std::move(reader), U"TestDecodeOnly").samples() == 1);
}
