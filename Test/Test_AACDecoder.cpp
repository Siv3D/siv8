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
	constexpr FilePathView MonoADTS = U"../../Test/data/audio/mono.aac";
	constexpr FilePathView StereoM4A = U"../../Test/data/audio/stereo.m4a";
	constexpr FilePathView StereoALAC = U"../../Test/data/audio/alac.m4a";

	void CheckSilentAAC(const Wave& wave, const uint32 sampleRate)
	{
		// The fixtures contain 8,193 silent input frames. Native decoders can retain priming and padding.
		CHECK(wave.sampleRate() == sampleRate);
		REQUIRE(wave.size() > 4096);
		CHECK(wave.size() < 16384);
		CHECK(std::ranges::all_of(wave, [](const auto& sample)
		{
			return ((Abs(sample.left) < 0.001f) && (Abs(sample.right) < 0.001f));
		}));
	}
}

TEST_CASE("AudioCodecIO.AAC.files_and_embedded_streams")
{
	CHECK(AudioDecoder::IsRegistered(U"AAC"));
	CHECK(std::ranges::equal(AACDecoder{}.possibleExtensions(), FileDialogFilter::AAC().extensions));
	for (const auto path : { MonoADTS, StereoM4A })
	{
		const bool adts = (path == MonoADTS);
		CAPTURE(adts);
		const uint32 sampleRate = (adts ? 44100 : 48000);
		CHECK(AudioDecoder::GetAudioFormat(path) == AudioFormat::AAC);
		CheckSilentAAC(Wave{ path }, sampleRate);

		Blob bytes{ 7 };
		bytes.append(Blob{ path });
		Test::ChunkedReader reader{ bytes, bytes.ssize() };
		REQUIRE(reader.setPos(7) == 7);
		CHECK(AudioDecoder::GetAudioFormat(reader) == AudioFormat::AAC);
		const auto info = AudioDecoder::GetAudioInfo(reader);
		REQUIRE(info);
		CHECK(info->audioFormat == AudioFormat::AAC);
		CHECK(info->sampleRate == sampleRate);
		CHECK(info->channels == (adts ? 1u : 2u));
		if (adts)
		{
			CHECK_FALSE(info->frameCount);
		}
		else if (info->frameCount)
		{
			CHECK(*info->frameCount > 0);
		}
		CHECK(reader.getPos() == 7);
		const Wave decoded = AudioDecoder::Decode(std::move(reader));
		CheckSilentAAC(decoded, sampleRate);
		if (info->frameCount)
		{
			CHECK(*info->frameCount == decoded.size());
		}
	}

	const auto path = Test::OutputPath(U"audio/extensionless");
	REQUIRE(Blob{ StereoM4A }.save(path));
	CHECK(AudioDecoder::GetAudioFormat(path) == AudioFormat::AAC);
	CheckSilentAAC(AACDecoder{}.decode(path), 48000);
}

TEST_CASE("AudioCodecIO.AAC.adts_round_trip")
{
	const auto rates = AACEncoder{}.availableSampleRates();
	if (rates.isEmpty())
	{
		SKIP("The host has no AAC encoder.");
	}

	const uint32 rate = (rates.contains(48000u) ? 48000u : rates.front());
	Wave input{ 8193, Arg::sampleRate = rate };
	input[2048].set(0.75f, 0.0f);
	input[5120].set(0.0f, -0.75f);
	const Blob bytes = input.encodeAAC();
	REQUIRE(bytes);
	const MemoryViewReader reader{ bytes.data(), bytes.size() };
	const auto info = AudioDecoder::GetAudioInfo(reader, AudioFormat::AAC);
	REQUIRE(info);
	CHECK(info->sampleRate == rate);
	CHECK(info->channels == 2);
	CHECK_FALSE(info->frameCount);
	const Wave decoded = AudioDecoder::Decode(Test::ChunkedReader{ bytes, bytes.ssize() }, U"AAC");
	CHECK(decoded.sampleRate() == rate);
	CHECK(std::ranges::any_of(decoded, [](const auto& s) { return (s.left > 0.01f); }));
	CHECK(std::ranges::any_of(decoded, [](const auto& s) { return (s.right < -0.01f); }));
}

TEST_CASE("AudioCodecIO.AAC.short_adts_and_id3")
{
	// One 13-byte stereo AAC-LC frame at 44.1 kHz is shorter than the usual 48-byte probe.
	constexpr uint8 frame[] = { 0xFF,0xF1,0x50,0x80,0x01,0xBF,0xFC, 0x21,0x10,0x04,0x60,0x8C,0x1C };
	CHECK(AudioDecoder::GetAudioFormat(MemoryViewReader{ frame, sizeof(frame) }) == AudioFormat::AAC);
	const Blob packet{ frame, sizeof(frame) };
	const Test::ChunkedReader prefix{ packet, 7 };
	const auto shortInfo = AACDecoder{}.getAudioInfo(prefix);
	REQUIRE(shortInfo);
	CHECK(shortInfo->sampleRate == 44100);
	CHECK(shortInfo->channels == 2);
	CHECK(prefix.getPos() == 0);

	// ID3v2.3 with a 256-byte body. The first audio frame is outside the probe.
	constexpr uint8 tag[] = {
		'I','D','3', 3,0,0, 0,0,2,0,
		'T','I','T','2', 0,0,0,2, 0,0, 0,'x'
	};
	Blob bytes{ tag, sizeof(tag) };
	bytes.resize(10 + 256);
	bytes.append(Blob{ MonoADTS });
	Test::ChunkedReader reader{ bytes, bytes.ssize() };
	CHECK(AudioDecoder::GetAudioFormat(reader) == AudioFormat::AAC);
	const auto info = AudioDecoder::GetAudioInfo(reader);
	REQUIRE(info);
	CHECK(info->channels == 1);
	CHECK(reader.getPos() == 0);
	CheckSilentAAC(AudioDecoder::Decode(std::move(reader)), 44100);

	bytes.resize(10 + 256);
	constexpr uint8 mp3[96] = { 0xFF,0xFB,0x14,0xC0 };
	bytes.append(mp3, sizeof(mp3));
	CHECK(AudioDecoder::GetAudioFormat(MemoryViewReader{ bytes.data(), bytes.size() }) == AudioFormat::MP3);

	// A malformed size must not let a tag by itself identify either codec.
	bytes.data()[9] = Byte{ 0x80 };
	CHECK(AudioDecoder::GetAudioFormat(MemoryViewReader{ bytes.data(), bytes.size() }) == AudioFormat::Unknown);
}

TEST_CASE("AudioCodecIO.AAC.invalid_and_truncated_adts")
{
	Blob bytes{ MonoADTS };
	REQUIRE(bytes.size() > 7);
	CHECK_FALSE(AudioDecoder::Decode(Test::ChunkedReader{ bytes, (bytes.ssize() - 1) }));
	CHECK_FALSE(AudioDecoder::Decode(MemoryViewReader{ bytes.data(), (bytes.size() - 1) }));

	const auto reject = [](const Blob& data)
	{
		Test::ChunkedReader reader{ data, data.ssize() };
		CHECK_FALSE(AudioDecoder::GetAudioInfo(reader, AudioFormat::AAC));
		CHECK_FALSE(AudioDecoder::Decode(std::move(reader), AudioFormat::AAC));
	};
	Blob invalid = bytes;
	invalid.data()[2] |= Byte{ 0x3C }; // Reserved sampling frequency index.
	reject(invalid);
	invalid = bytes;
	invalid.data()[2] &= Byte{ 0x3F }; // Main profile.
	reject(invalid);
	invalid = bytes;
	invalid.data()[6] |= Byte{ 1 }; // Multiple raw data blocks.
	reject(invalid);
	bytes.data()[3] &= Byte{ 0xFC };
	bytes.data()[4] = Byte{ 0 };
	bytes.data()[5] = Byte{ 0 }; // Frame length smaller than the header.
	reject(bytes);
}

TEST_CASE("AudioCodecIO.AAC.adts_across_blocks")
{
	// The 11-byte frames straddle the boundary of the validation buffer.
	const Blob source{ MonoADTS };
	REQUIRE(source.size() == 121);
	Blob bytes;
	for (size_t i = 0; i < 136; ++i)
	{
		bytes.append(source);
	}

	const Test::ChunkedReader headerOnly{ bytes, 48 };
	const auto info = AudioDecoder::GetAudioInfo(headerOnly);
	REQUIRE(info);
	CHECK_FALSE(info->frameCount);
	CHECK(headerOnly.getPos() == 0);
	const Wave wave = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	CHECK(wave.size() > 1'500'000);
	CHECK(wave.sampleRate() == 44100);

	// Keep the first header valid and change the final frame's sampling rate.
	bytes.data()[bytes.size() - 11 + 2] = Byte{ 0x4C };
	CHECK_FALSE(AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() }));
}

TEST_CASE("AudioCodecIO.AAC.alternate_m4a_brands")
{
	Blob bytes{ StereoM4A };
	REQUIRE(bytes.size() >= 28);
	REQUIRE(std::memcmp(bytes.data() + 4, "ftypM4A ", 8) == 0);
	REQUIRE(std::memcmp(bytes.data() + 16, "M4A mp42isom", 12) == 0);

	SECTION("iso2 with M4A compatibility")
	{
		std::memcpy(bytes.data() + 8, "iso2", 4);
	}

	SECTION("M4B with mp42 and isom compatibility")
	{
		std::memcpy(bytes.data() + 8, "M4B ", 4);
		std::memcpy(bytes.data() + 16, "M4B ", 4);
	}

	Test::ChunkedReader reader{ bytes, bytes.ssize() };
	CHECK(AudioDecoder::GetAudioFormat(reader) == AudioFormat::AAC);
	const auto info = AudioDecoder::GetAudioInfo(reader);
	REQUIRE(info);
	CHECK(info->sampleRate == 48000);
	CHECK(info->channels == 2);
	CHECK(AudioDecoder::GetAudioInfo(reader, AudioFormat::AAC));
	CHECK(reader.getPos() == 0);
	CheckSilentAAC(AudioDecoder::Decode(std::move(reader)), 48000);
}

TEST_CASE("AudioCodecIO.AAC.incomplete_m4a")
{
	const Blob bytes{ StereoM4A };
	REQUIRE(bytes.size() > 48);
	CHECK_FALSE(AudioDecoder::Decode(Test::ChunkedReader{ bytes, (bytes.ssize() - 1) }));
	const MemoryViewReader truncated{ bytes.data(), bytes.size() - 1 };
	CHECK(AudioDecoder::GetAudioFormat(truncated) == AudioFormat::Unknown);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(truncated));
	CHECK_FALSE(AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() - 1 }, AudioFormat::AAC));
}

TEST_CASE("AudioCodecIO.AAC.reject_alac_in_m4a")
{
	const Blob bytes{ StereoALAC };
	REQUIRE(bytes);
	CHECK(AudioDecoder::GetAudioFormat(StereoALAC) == AudioFormat::Unknown);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(StereoALAC));
	CHECK_FALSE(Wave{ StereoALAC });
	Test::ChunkedReader reader{ bytes, bytes.ssize() };
	CHECK(AudioDecoder::GetAudioFormat(reader) == AudioFormat::Unknown);
	CHECK_FALSE(AudioDecoder::GetAudioInfo(reader, AudioFormat::AAC));
	CHECK_FALSE(AudioDecoder::Decode(std::move(reader), AudioFormat::AAC));

	// A failed track check must not fall back to the filename extension.
	const auto path = Test::OutputPath(U"audio/alac.wav");
	REQUIRE(bytes.save(path));
	CHECK(AudioDecoder::GetAudioFormat(path) == AudioFormat::Unknown);
}
