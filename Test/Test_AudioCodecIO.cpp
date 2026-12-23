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
	// MPEG-1 Layer III, 32 kbit/s at 48 kHz. Empty granules produce 1,152 silent PCM frames per packet.
	Blob MakeSilentMP3(const size_t packets, const bool withFrameCount)
	{
		constexpr size_t PacketBytes = 96;
		Blob bytes{ (packets + withFrameCount) * PacketBytes };
		for (size_t i = 0; i < bytes.size(); i += PacketBytes)
		{
			constexpr uint8 header[] = { 0xFF, 0xFB, 0x14, 0xC0 };
			std::memcpy((bytes.data() + i), header, sizeof(header));
		}

		if (withFrameCount)
		{
			// A mono MPEG-1 frame has 17 bytes of side information after the 4-byte header.
			const uint8 tag[] = { 'I', 'n', 'f', 'o', 0, 0, 0, 1, 0, 0, 0, static_cast<uint8>(packets) };
			std::memcpy((bytes.data() + 21), tag, sizeof(tag));
		}

		return bytes;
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
		bytes.append(MakeSilentMP3(5, known));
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

TEST_CASE("AudioCodecIO.MP3.detect_mpeg_2_5")
{
	// MPEG-2.5 Layer III, 16 kbit/s at 12 kHz also uses 96-byte packets.
	Blob bytes = MakeSilentMP3(5, false);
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
	Blob bytes = MakeSilentMP3(5, true);
	constexpr uint8 count[] = { 0, 0x40, 0, 0 }; // 2^22 packets, only the Info tag is needed.
	std::memcpy((bytes.data() + 29), count, sizeof(count));
	const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(info);
	CHECK(info->frameCount == ((1ULL << 22) * 1152));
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

	const Blob bytes = MakeSilentMP3(4096, false);
	const CountingReader reader{ bytes.data(), bytes.size() };
	const auto info = AudioDecoder::GetAudioInfo(reader);
	REQUIRE(info);
	CHECK_FALSE(info->frameCount);
	CHECK(reader.bytesRead < bytes.ssize());
	CHECK(reader.getPos() == 0);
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
	CHECK(reader.getPos() == 0);
	CHECK(AudioDecoder::Decode(std::move(reader), U"TestDecodeOnly").samples() == 1);
}
