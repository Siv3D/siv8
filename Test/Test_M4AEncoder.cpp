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
	Wave MakeM4AInput(const uint32 rate)
	{
		Wave wave{ 8193, Arg::sampleRate = rate };
		wave[2048].set(0.75f, 0.0f);
		wave[5120].set(0.0f, -0.5f);
		return wave;
	}

	void RequireAACEncoder()
	{
		if (M4AEncoder{}.availableSampleRates().isEmpty() && AACEncoder{}.availableSampleRates().isEmpty())
		{
			SKIP("The host has no AAC encoder.");
		}
	}

	void CheckM4A(const Blob& bytes, const uint32 rate, const isize impulseDistance = 3072)
	{
		REQUIRE(bytes.size() >= 16);
		CHECK(std::memcmp(bytes.data() + 4, "ftyp", 4) == 0);
		const MemoryViewReader reader{ bytes.data(), bytes.size() };
		CHECK(AudioDecoder::GetAudioFormat(reader) == AudioFormat::AAC);
		const auto info = AudioDecoder::GetAudioInfo(reader);
		REQUIRE(info);
		CHECK(info->audioFormat == AudioFormat::AAC);
		CHECK(info->channels == 2);
		CHECK(info->sampleRate == rate);

		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded);
		CHECK(decoded.sampleRate() == rate);
	# if SIV3D_PLATFORM(MACOS)
		CHECK(decoded.size() == 8193);
	# endif
		if (info->frameCount)
		{
			CHECK(*info->frameCount == decoded.size());
		}

		// The two impulses must stay in their own channels, independent of encoder delay.
		const auto left = std::ranges::max_element(decoded, {}, &StereoSampleFloat32::left);
		const auto right = std::ranges::min_element(decoded, {}, &StereoSampleFloat32::right);
		CHECK(left->left > 0.01f);
		CHECK(right->right < -0.01f);
		CHECK(Abs(left->right) < left->left);
		CHECK(Abs(right->left) < -right->right);
		CHECK(Abs((right - left) - impulseDistance) < 64);
	}
}

TEST_CASE("AudioCodecIO.M4A.rates_and_quality")
{
	const M4AEncoder encoder;
	CHECK(AudioEncoder::IsRegistered(U"M4A"));
	CHECK(encoder.name() == U"M4A");
	CHECK(encoder.audioFormat() == AudioFormat::AAC);
	REQUIRE(encoder.possibleExtensions().size() == 1);
	CHECK(encoder.possibleExtensions().front() == U"m4a");
	RequireAACEncoder();
	const auto rates = encoder.availableSampleRates();
	CHECK_FALSE(rates.contains(44101u));
	for (const uint32 rate : { 44100u, 48000u })
	{
		CAPTURE(rate);
		REQUIRE(rates.contains(rate));
		const Wave wave = MakeM4AInput(rate);
		for (const auto quality : { AACQuality::Low, AACQuality::Medium, AACQuality::High })
		{
			CAPTURE(FromEnum(quality));
			CheckM4A(wave.encodeM4A(quality), rate);
		}
	}
}

TEST_CASE("AudioCodecIO.M4A.packet_boundaries")
{
	RequireAACEncoder();
	for (const size_t frames : { 1, 1023, 1024, 1025 })
	{
		CAPTURE(frames);
		const Wave wave{ frames, Arg::sampleRate = 48000 };
		const Blob bytes = wave.encodeM4A();
		REQUIRE(bytes);
		const auto info = AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(info);
		CHECK(info->audioFormat == AudioFormat::AAC);
		CHECK(info->sampleRate == wave.sampleRate());
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded);
		CHECK(decoded.sampleRate() == wave.sampleRate());
	# if SIV3D_PLATFORM(MACOS)
		CHECK(info->frameCount == frames);
		CHECK(decoded.size() == frames);
	# endif
	}
}

TEST_CASE("AudioCodecIO.M4A.first_and_last_samples")
{
	RequireAACEncoder();
	const auto rates = M4AEncoder{}.availableSampleRates();
	REQUIRE(rates.contains(48000u));
	for (const uint32 rate : { 16000u, 48000u })
	{
		if (not rates.contains(rate))
		{
			continue;
		}

		CAPTURE(rate);
		Wave wave{ 8193, Arg::sampleRate = rate };
		wave.front().left = 0.75f;
		wave.back().right = -0.75f;
		CheckM4A(wave.encodeM4A(), rate, (wave.ssize() - 1));
	}
}

TEST_CASE("AudioCodecIO.M4A.extension_and_explicit_aac")
{
	RequireAACEncoder();
	const auto checkADTS = [](const Blob& bytes)
	{
		REQUIRE(bytes.size() >= 7);
		CHECK(bytes.data()[0] == Byte{ 0xFF });
		CHECK((AsUint8(bytes.data()[1]) & 0xF6) == 0xF0);
	};

	const Wave wave = MakeM4AInput(44100);
	const auto path = Test::OutputPath(U"audio/export.m4a");
	REQUIRE(Blob{ 65536 }.save(path));
	REQUIRE(wave.save(path));
	CheckM4A(Blob{ path }, 44100);
	REQUIRE(wave.saveM4A(path, AACQuality::Medium));
	CheckM4A(Blob{ path }, 44100);
	REQUIRE(wave.save(path, AudioFormat::AAC));
	checkADTS(Blob{ path });
	REQUIRE(wave.saveAAC(path));
	checkADTS(Blob{ path });
	checkADTS(wave.encode(AudioFormat::AAC));
	const auto aac = Test::OutputPath(U"audio/export.aac");
	REQUIRE(wave.save(aac));
	checkADTS(Blob{ aac });
}

TEST_CASE("AudioCodecIO.M4A.embedded_and_interrupted_writer")
{
	RequireAACEncoder();
	struct ForwardWriter final : MemoryWriter
	{
		bool setPos(int64) override { return false; }
	};

	const Wave wave = MakeM4AInput(48000);
	MemoryWriter writer;
	REQUIRE(writer.write("prefix", 6) == 6);
	REQUIRE(AudioEncoder::Encode(wave, U"M4A", writer));
	CHECK(writer.getPos() == writer.size());
	const Blob bytes = writer.extractBlob();
	REQUIRE(bytes.size() > 6);
	CHECK(std::memcmp(bytes.data(), "prefix", 6) == 0);
	CheckM4A(bytes.slice(6), 48000);

	ForwardWriter forward;
	CHECK_FALSE(M4AEncoder{}.encode(wave, forward));
	CHECK(forward.size() == 0);
	for (const int64 stop : { 3, 37 })
	{
		Test::LimitedWriter limited{ stop };
		CHECK_FALSE(M4AEncoder{}.encode(wave, limited));
		CHECK(limited.shortWrites == 1);
		CHECK(limited.size() == stop);
	}

	struct FailedPatchWriter final : MemoryWriter
	{
		bool setPos(const int64 pos) override
		{
			return ((getPos() <= pos) && MemoryWriter::setPos(pos));
		}
	};
	FailedPatchWriter patch;
	CHECK_FALSE(M4AEncoder{}.encode(wave, patch));
	CHECK(patch.size() > 36);
}

TEST_CASE("AudioCodecIO.M4A.failed_save_preserves_destination")
{
	constexpr auto Invalid = static_cast<AACQuality>(255);
	const Wave wave = MakeM4AInput(44100);
	const Wave unsupported = MakeM4AInput(44101);
	const auto path = Test::OutputPath(U"audio/rejected.m4a");
	const Blob original{ "unchanged", 9 };
	CHECK_FALSE(unsupported.save(path));
	CHECK_FALSE(FileSystem::Exists(path));
	REQUIRE(original.save(path));
	CHECK_FALSE(unsupported.saveM4A(path));
	CHECK_FALSE(Wave{}.saveM4A(path));
	CHECK_FALSE(wave.saveM4A(path, Invalid));
	CHECK(Blob{ path } == original);

	MemoryWriter writer;
	const M4AEncoder encoder;
	CHECK_FALSE(encoder.encode(Wave{}, writer));
	CHECK_FALSE(encoder.encode(unsupported, writer));
	CHECK_FALSE(encoder.encode(wave, writer, Invalid));
	CHECK(writer.size() == 0);
	CHECK_FALSE(wave.encodeM4A(Invalid));
}
