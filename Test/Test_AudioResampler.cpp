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

# include "Siv3DTest.hpp"
# include <algorithm>
# include <stdexcept>
# include <Siv3D/AudioFormat/OggVorbis/OggVorbisReader.hpp>
# include <Siv3D/AudioFormat/PCMReader.hpp>
# include <Siv3D/WaveProcessing/AudioResampler.hpp>

namespace
{
	using Resampler = s3d::detail::AudioResampler;
	using Status = s3d::detail::AudioReadStatus;
	using ReadResult = s3d::detail::AudioReadResult;
	using Frames = std::span<StereoSampleFloat32>;

	Wave MakeSignal(const size_t frames, const uint32 rate)
	{
		Wave wave{ frames, Arg::sampleRate = rate };
		for (size_t i = 0; i < frames; ++i)
		{
			wave[i].set(static_cast<float>(i % 113) / 128, -static_cast<float>(i % 53) / 64);
		}
		if (frames)
		{
			wave.front().left = 1.0f;
			wave.back().right = -1.0f;
		}
		return wave;
	}

	struct Source
	{
		const Wave& wave;
		bool lateEnd = false;
		size_t pos = 0;
		size_t calls = 0;

		ReadResult operator ()(const Frames dst)
		{
			constexpr size_t Chunks[] = { 1, 37, 257, 11, 4097, 128 };
			const size_t n = Min(dst.size(), (wave.size() - pos), Chunks[calls++ % std::size(Chunks)]);
			std::copy_n(wave.data() + pos, n, dst.data());
			pos += n;
			const bool end = ((pos == wave.size()) && ((not lateEnd) || (n == 0)));
			return{ n, (end ? Status::End : Status::Data) };
		}
	};

	void CheckOutput(Resampler& converter, const Resampler::ReadFunction read, const Wave& expected)
	{
		constexpr size_t Chunks[] = { 1, 127, 64, 2049, 3, 4096 };
		Wave actual{ expected.size() + 1 };
		actual.back().set(3.0f, -3.0f);
		size_t pos = 0;
		size_t calls = 0;
		for (;;)
		{
			const size_t n = Min((actual.size() - pos), Chunks[calls++ % std::size(Chunks)]);
			const auto result = converter.readFrames(actual.subspan(pos, n), read);
			REQUIRE(result.frames <= n);
			pos += result.frames;
			REQUIRE(pos <= expected.size());
			REQUIRE(converter.positionFrames() == pos);
			if (result.status == Status::End)
			{
				CHECK((expected.empty() || (result.frames != 0)));
				break;
			}
			REQUIRE(result.status == Status::Data);
			REQUIRE(result.frames == n);
		}

		REQUIRE(pos == expected.size());
		CHECK(actual.back() == StereoSampleFloat32{ 3.0f, -3.0f });
		const auto end = converter.readFrames(actual, read);
		CHECK(end.frames == 0);
		CHECK(end.status == Status::End);
		CHECK(converter.positionFrames() == pos);

		const auto matches = [](const auto a, const auto b)
		{
			return ((std::abs(a.left - b.left) < 1e-6f) && (std::abs(a.right - b.right) < 1e-6f));
		};
		CHECK(std::equal(expected.begin(), expected.end(), actual.begin(), matches));
	}
}

TEST_CASE("AudioResampler.frame_count")
{
	using s3d::detail::ResampledFrameCount;
	CHECK(ResampledFrameCount(0, 44'100, 48'000) == 0);
	CHECK(ResampledFrameCount(1, 48'000, 8'000) == 1);
	CHECK(ResampledFrameCount(5, 48'000, 24'000) == 3);
	CHECK(ResampledFrameCount(1'000, 44'100, 48'000, 1'088) == 1'088);
	CHECK_THROWS_AS((void) ResampledFrameCount(1'000, 44'100, 48'000, 1'087), std::length_error);
	CHECK_THROWS_AS((void) ResampledFrameCount(1, 48'000, 8'000, 0), std::length_error);

	// 入力長 × 出力レートは 64 ビットを超えるが、変換後の長さは収まる。
	constexpr uint64 Seconds = (uint64{ 1 } << 36);
	CHECK(ResampledFrameCount((Seconds * 44'100 + 1'000), 44'100, 48'000) == (Seconds * 48'000 + 1'088));
	CHECK_THROWS_AS((void) ResampledFrameCount(std::numeric_limits<uint64>::max(), 44'100, 48'000), std::length_error);
}

TEST_CASE("AudioResampler.partitioned_input_and_output")
{
	const auto check = [](const size_t frames, const uint32 from, const uint32 to, const bool lateEnd)
	{
		CAPTURE(frames, from, to, lateEnd);
		const Wave wave = MakeSignal(frames, from);
		Source source{ wave, lateEnd };
		Resampler converter{ from, to };
		const auto empty = converter.readFrames({}, source);
		CHECK(empty.frames == 0);
		CHECK(empty.status == Status::Data);
		CHECK(source.calls == 0);
		CheckOutput(converter, source, WaveProcessing::Resample(wave, to));
		CHECK(source.pos == frames);
	};

	check(0, 44'100, 48'000, false);
	check(1, 48'000, 8'000, true);
	check(5, 48'000, 24'000, false);
	check(18'793, 44'100, 48'000, false);
	check(17'300, 48'000, 44'100, true);
	check(12'289, 96'000, 48'000, false);
	check(64, Wave::MinSampleRate, Wave::MaxSampleRate, true);
	check(24'576, Wave::MaxSampleRate, Wave::MinSampleRate, false);
}

TEST_CASE("AudioResampler.identity_and_rate_limits")
{
	CHECK_THROWS_AS((Resampler{ 0, 0 }), Error);
	CHECK_THROWS_AS((Resampler{ Wave::MinSampleRate - 1, 48'000 }), Error);
	CHECK_THROWS_AS((Resampler{ 48'000, Wave::MaxSampleRate + 1 }), Error);

	const Wave wave = MakeSignal(44, 48'000);
	Source source{ wave };
	Resampler converter{ 48'000, 48'000 };
	Wave output{ wave.size() };
	const auto result = converter.readFrames(output, [&](const Frames dst)
	{
		CHECK(dst.data() == (output.data() + source.pos));
		return source(dst);
	});
	CHECK(result.frames == wave.size());
	CHECK(result.status == Status::End);
	CHECK(std::ranges::equal(wave, output));
	CHECK(converter.positionFrames() == wave.size());
}

TEST_CASE("AudioResampler.reset_discards_buffered_audio")
{
	const Wave signal = MakeSignal(44'100, 44'100);
	Source source{ signal };
	Resampler converter{ 44'100, 48'000 };
	Wave output{ 1 };
	const auto first = converter.readFrames(output, source);
	REQUIRE(first.frames == 1);
	REQUIRE(first.status == Status::Data);
	CHECK(source.pos < signal.size());
	CHECK(converter.positionFrames() == 1);

	// 未出力分も、左右のフィルタに残っている信号も引き継がない。
	converter.reset();
	CHECK(converter.positionFrames() == 0);
	const Wave silence{ 4'410, Arg::sampleRate = 44'100 };
	Source next{ silence };
	CheckOutput(converter, next, Wave{ 4'800, Arg::sampleRate = 48'000 });

	converter.reset();
	Source again{ signal };
	CheckOutput(converter, again, WaveProcessing::Resample(signal, 48'000));
}

TEST_CASE("AudioResampler.error_discards_the_entire_read")
{
	const Wave wave = MakeSignal(16'384, 44'100);
	for (const uint32 rate : { 44'100u, 48'000u })
	{
		CAPTURE(rate);
		Resampler converter{ wave.sampleRate(), rate };
		Wave output{ 32'768 };
		Source source{ wave };
		REQUIRE(converter.readFrames(output.head_span(17), source).frames == 17);

		size_t calls = 0;
		const auto fail = [&](const Frames dst)
		{
			++calls;
			if (source.pos >= 8'192)
			{
				return ReadResult{ 0, Status::Error };
			}
			return source(dst);
		};
		const auto failed = converter.readFrames(output, fail);
		CHECK(failed.frames == 0);
		CHECK(failed.status == Status::Error);
		CHECK(converter.positionFrames() == 17);
		const size_t previous = calls;
		CHECK(converter.readFrames(output, fail).status == Status::Error);
		CHECK(calls == previous);

		converter.reset();
		Source fresh{ wave };
		CheckOutput(converter, fresh, WaveProcessing::Resample(wave, rate));

		for (const size_t count : { size_t{ 0 }, (output.size() + 1) })
		{
			converter.reset();
			size_t attempts = 0;
			const auto result = converter.readFrames(output, [&](Frames)
			{
				++attempts;
				return ReadResult{ count, ((attempts == 1) ? Status::Data : Status::Error) };
			});
			CHECK(result.status == Status::Error);
			CHECK(result.frames == 0);
			CHECK(attempts == 1);
			CHECK(converter.positionFrames() == 0);
		}
	}
}

TEST_CASE("AudioResampler.pcm_loop_accumulates_fractional_frames")
{
	using PCM = s3d::detail::PCMReader;
	const Wave wave = MakeSignal(1'000, 44'100);
	auto reader = PCM::OpenWAV(std::make_unique<MemoryReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo)));
	REQUIRE(reader);

	// 1 周ごとに 1,088 フレームに丸めると、147 周で 64 フレーム短くなる。
	constexpr size_t Loops = 147;
	Wave combined{ 0, Arg::sampleRate = wave.sampleRate() };
	for (size_t i = 0; i < Loops; ++i)
	{
		combined.append(wave);
	}

	size_t loops = 0;
	const auto read = [&](const Frames dst)
	{
		auto result = reader->readFrames(dst);
		if ((result.status == Status::End) && (++loops < Loops))
		{
			REQUIRE(reader->seekFrame(0));
			result.status = Status::Data;
		}
		return result;
	};

	const Wave expected = WaveProcessing::Resample(combined, 48'000);
	REQUIRE(expected.size() == 160'000);
	Resampler converter{ reader->info().sampleRate, 48'000 };
	CheckOutput(converter, read, expected);
	CHECK(loops == Loops);
}

TEST_CASE("AudioResampler.aiff_and_unknown_length_vorbis")
{
	using PCM = s3d::detail::PCMReader;
	using Vorbis = s3d::detail::OggVorbisReader;
	const Wave wave = MakeSignal(8'193, 44'100);

	const Blob aiff = wave.encodeAIFF();
	auto pcm = PCM::OpenAIFF(std::make_unique<MemoryViewReader>(aiff.data(), aiff.size()));
	REQUIRE(pcm);
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ aiff.data(), aiff.size() });
	REQUIRE(decoded.size() == wave.size());
	Resampler converter{ pcm->info().sampleRate, 48'000 };
	CheckOutput(converter, [&](const Frames dst) { return pcm->readFrames(dst); }, WaveProcessing::Resample(decoded, 48'000));

	const Blob ogg = wave.encodeOggVorbis();
	auto vorbis = Vorbis::Open(std::make_unique<MemoryViewReader>(ogg.data(), ogg.size()));
	REQUIRE(vorbis);
	REQUIRE_FALSE(vorbis->info().frameCount);
	Wave twice = AudioDecoder::Decode(MemoryViewReader{ ogg.data(), ogg.size() });
	REQUIRE(twice.size() == wave.size());
	twice.append(twice);
	converter.reset();
	bool repeated = false;
	CheckOutput(converter, [&](const Frames dst)
	{
		auto result = vorbis->readFrames(dst);
		if ((result.status == Status::End) && (not repeated))
		{
			REQUIRE(vorbis->rewind());
			repeated = true;
			if (result.frames == 0)
			{
				return vorbis->readFrames(dst);
			}
			result.status = Status::Data;
		}
		return result;
	}, WaveProcessing::Resample(twice, 48'000));
	CHECK(repeated);
}
