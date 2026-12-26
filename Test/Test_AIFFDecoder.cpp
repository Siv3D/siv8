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
	// One stereo frame at 48 kHz. AIFF-C adds FVER, a compression code and an empty Pascal string.
	Blob MakeAIFF(const uint8 bits, const std::initializer_list<uint8> samples, const std::string_view compression = {})
	{
		const bool aifc = (not compression.empty());
		const uint8 form[] = { 'F','O','R','M', 0,0,0,0, 'A','I','F', static_cast<uint8>(aifc ? 'C' : 'F') };
		Blob bytes{ form, sizeof(form) };
		if (aifc)
		{
			constexpr uint8 version[] = { 'F','V','E','R', 0,0,0,4, 0xA2,0x80,0x51,0x40 };
			bytes.append(version, sizeof(version));
		}

		const uint8 common[] = {
			'C','O','M','M', 0,0,0,static_cast<uint8>(aifc ? 24 : 18), 0,2, 0,0,0,1, 0,bits,
			0x40,0x0E,0xBB,0x80,0,0,0,0,0,0
		};
		bytes.append(common, sizeof(common));
		if (aifc)
		{
			bytes.append(compression.data(), compression.size());
			bytes.append("\0", 2);
		}

		const uint8 sound[] = { 'S','S','N','D', 0,0,0,static_cast<uint8>(8 + samples.size()), 0,0,0,0, 0,0,0,0 };
		bytes.append(sound, sizeof(sound));
		bytes.append(samples.begin(), samples.size());
		bytes.data()[7] = static_cast<Byte>(bytes.size() - 8);
		return bytes;
	}
}

TEST_CASE("AudioCodecIO.AIFF.stereo_samples")
{
	const auto check = [](const Blob& bytes, const float left, const float right)
	{
		Test::ChunkedReader reader{ bytes, bytes.ssize() };
		CHECK(AudioDecoder::GetAudioFormat(reader) == AudioFormat::AIFF);
		const Wave wave = AudioDecoder::Decode(std::move(reader));
		REQUIRE(wave.size() == 1);
		CHECK(wave.sampleRate() == 48000);
		CHECK(wave.front().left == left);
		CHECK(wave.front().right == right);
	};

	check(MakeAIFF(8, { 0x80,0x7F }), -1.0f, 1.0f);
	check(MakeAIFF(16, { 0xC0,0, 0,1 }), -0.5f, (1.0f / 32767));
	check(MakeAIFF(24, { 0,0,1, 0xFF,0xFF,0xFF }), (1.0f / 8388607), (-1.0f / 8388608));
	check(MakeAIFF(32, { 0x80,0,0,0, 0,0,0,1 }), -1.0f, (1.0f / 2147483647.0f));
	for (const auto code : { "NONE", "twos" })
	{
		CAPTURE(code);
		check(MakeAIFF(16, { 0x7F,0xFF, 0x80,0 }, code), 1.0f, -1.0f);
	}
	check(MakeAIFF(16, { 0,0xC0, 0xFF,0x7F }, "sowt"), -0.5f, 1.0f);
	for (const auto code : { "fl32", "FL32" })
	{
		CAPTURE(code);
		check(MakeAIFF(32, { 0x3F,0,0,0, 0xBE,0x80,0,0 }, code), 0.5f, -0.25f);
	}
	for (const auto code : { "fl64", "FL64" })
	{
		CAPTURE(code);
		check(MakeAIFF(64, { 0x3F,0xE0,0,0,0,0,0,0, 0xBF,0xD0,0,0,0,0,0,0 }, code), 0.5f, -0.25f);
	}
}

TEST_CASE("AudioCodecIO.AIFF.mono_offset_and_padding")
{
	const auto filter = FileDialogFilter::AIFF();
	CHECK(std::ranges::equal(AIFFDecoder{}.possibleExtensions(), filter.extensions));
	const auto all = FileDialogFilter::AllAudioFiles();
	for (const auto& extension : filter.extensions)
	{
		CHECK(all.extensions.contains(extension));
	}

	// SSND precedes COMM and has two offset bytes, a single signed sample and one pad byte.
	constexpr uint8 file[] = {
		'F','O','R','M', 0,0,0,60, 'A','I','F','F',
		'A','N','N','O', 0,0,0,1, 'x',0,
		'S','S','N','D', 0,0,0,11, 0,0,0,2, 0,0,0,0, 0xBE,0xEF,0xC0,0,
		'C','O','M','M', 0,0,0,18, 0,1, 0,0,0,1, 0,8, 0x40,0x0E,0xAC,0x44,0,0,0,0,0,0
	};
	const auto path = Test::OutputPath(U"audio/mono.aiff");
	const Blob bytes{ file, sizeof(file) };
	REQUIRE(bytes.save(path));
	CHECK(AudioDecoder::GetAudioFormat(path) == AudioFormat::AIFF);
	const auto info = AudioDecoder::GetAudioInfo(path);
	REQUIRE(info);
	CHECK(info->channels == 1);
	CHECK(info->sampleRate == 44100);
	CHECK(info->frameCount == 1);
	const Wave wave{ path };
	REQUIRE(wave.size() == 1);
	CHECK(wave.front().left == -0.5f);
	CHECK(wave.front().right == wave.front().left);
	CHECK(AIFFDecoder{}.decode(path) == wave);
}

TEST_CASE("AudioCodecIO.AIFF.final_sound_padding")
{
	// Core Audio excludes the final pad from FORM. Other writers include it.
	Blob bytes = MakeAIFF(24, { 0x80,0,0, 0,0,0, 0x7F,0xFF,0xFF });
	bytes.data()[21] = Byte{ 1 };
	bytes.data()[25] = Byte{ 3 };
	bytes.append("\0", 1);
	for (const int32 formSize : { 55, 56 })
	{
		bytes.data()[7] = static_cast<Byte>(formSize);
		const Wave wave = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(wave.size() == 3);
		CHECK(wave.front().left == -1.0f);
		CHECK(wave.back().right == 1.0f);
	}
}

TEST_CASE("AudioCodecIO.AIFF.extended_sample_rate")
{
	const auto rate = [](const std::array<uint8, 10>& field)
	{
		Blob bytes = MakeAIFF(8, { 0,0 });
		std::memcpy((bytes.data() + 28), field.data(), field.size());
		const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
		return (info ? info->sampleRate : 0u);
	};

	CHECK(rate({ 0x40,0x08,0xFA }) == Wave::MinSampleRate);
	CHECK(rate({ 0x40,0x0E,0xBB,0x80,0x7F,0xFF,0xFF,0xFF,0xFF,0xFF }) == 48000);
	CHECK(rate({ 0x40,0x0E,0xBB,0x80,0x80 }) == 48001);
	CHECK(rate({ 0x40,0x11,0xBB,0x80 }) == Wave::MaxSampleRate);
	CHECK(rate({ 0x40,0x11,0xBB,0x80,0,0,0,0,0,1 }) == 0);
	CHECK(rate({ 0xC0,0x0E,0xBB,0x80 }) == 0);
	CHECK(rate({ 0x40,0x0E,0x40 }) == 0);
}

TEST_CASE("AudioCodecIO.AIFF.compact_aifc")
{
	// A few writers omit FVER and the descriptive compression name.
	const Blob full = MakeAIFF(16, { 0xFF,0x7F, 0,0x80 }, "sowt");
	Blob bytes = full.slice(0, 12);
	bytes.append(full.slice(24, 30));
	bytes.append(full.slice(56));
	bytes.data()[7] = static_cast<Byte>(bytes.size() - 8);
	bytes.data()[19] = Byte{ 22 };
	const Wave wave = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(wave.size() == 1);
	CHECK(wave.front().left == 1.0f);
	CHECK(wave.front().right == -1.0f);
}

TEST_CASE("AudioCodecIO.AIFF.embedded_and_interrupted")
{
	Blob bytes{ 7 };
	bytes.append(MakeAIFF(16, { 0x80,0, 0x7F,0xFF }));
	Test::ChunkedReader reader{ bytes, (7 + 54) }; // Only the header is readable.
	REQUIRE(reader.setPos(7) == 7);
	const auto info = AudioDecoder::GetAudioInfo(reader);
	REQUIRE(info);
	CHECK(info->audioFormat == AudioFormat::AIFF);
	CHECK(info->channels == 2);
	CHECK(info->sampleRate == 48000);
	CHECK(info->frameCount == 1);
	CHECK(reader.getPos() == 7);

	for (const int64 stop : { 7 + 37, 7 + 53, 7 + 57, 7 + 58 })
	{
		CAPTURE(stop);
		Test::ChunkedReader stream{ bytes, stop };
		REQUIRE(stream.setPos(7) == 7);
		const Wave wave = AudioDecoder::Decode(std::move(stream));
		CHECK(wave.size() == ((stop == bytes.ssize()) ? 1u : 0u));
	}
}

TEST_CASE("AudioCodecIO.AIFF.empty_without_sound_data")
{
	Blob bytes = MakeAIFF(16, { 0,0,0,0 });
	bytes.resize(38);
	bytes.data()[7] = Byte{ 30 };
	bytes.data()[25] = Byte{ 0 };
	const MemoryViewReader reader{ bytes.data(), bytes.size() };
	CHECK(AudioDecoder::GetAudioFormat(reader) == AudioFormat::AIFF);
	const auto info = AudioDecoder::GetAudioInfo(reader);
	REQUIRE(info);
	CHECK(info->frameCount == 0);
	CHECK(AudioDecoder::Decode(MemoryReader{ std::move(bytes) }).isEmpty());
}

TEST_CASE("AudioCodecIO.AIFF.invalid_headers")
{
	const auto reject = [](const Blob& bytes)
	{
		Test::ChunkedReader reader{ bytes, bytes.ssize() };
		CHECK_FALSE(AudioDecoder::GetAudioInfo(reader));
		CHECK(reader.getPos() == 0);
		CHECK_FALSE(AudioDecoder::Decode(std::move(reader)));
	};
	const auto corrupt = [&](const size_t offset, const uint8 value)
	{
		CAPTURE(offset, value);
		Blob bytes = MakeAIFF(16, { 0,0,0,0 });
		bytes.data()[offset] = static_cast<Byte>(value);
		reject(bytes);
	};

	corrupt(7, 49); // FORM ends inside SSND.
	corrupt(7, 51); // FORM extends beyond the input.
	corrupt(19, 17); // Truncated COMM.
	corrupt(21, 3); // Unsupported channel count.
	corrupt(25, 2); // Too few bytes for the declared frames.
	corrupt(27, 12); // Unsupported integer width.
	corrupt(28, 0); // Rate below Wave::MinSampleRate.
	corrupt(29, 0x1F); // Rate above Wave::MaxSampleRate.
	corrupt(45, 7); // Missing SSND fields.
	corrupt(49, 5); // Offset beyond SSND.
	reject(MakeAIFF(16, { 0,0,0,0 }, "ulaw"));
	reject(MakeAIFF(16, { 0,0,0,0 }, "fl32"));
	Blob version = MakeAIFF(16, { 0,0,0,0 }, "NONE");
	version.data()[23] = Byte{ 0 };
	reject(version);
	Blob name = MakeAIFF(16, { 0,0,0,0 }, "NONE");
	name.data()[54] = Byte{ 2 }; // Compression name extends past COMM.
	reject(name);
}
