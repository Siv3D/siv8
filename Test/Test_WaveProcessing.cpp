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

TEST_CASE("WaveProcessing.MeasureLevels")
{
	const Wave src{ Array<StereoSampleFloat32>{ { 1.0f, -1.0f }, { 0.0f, 2.0f }, { 9.0f, 9.0f } } };
	const auto levels = WaveProcessing::MeasureLevels(src.subview(0, 2));
	CHECK(levels.peak == 2.0);
	CHECK(levels.rms == Test::Approx(std::sqrt(1.5)));
	CHECK(levels.meanAbsolute == 1.0);
	CHECK(WaveProcessing::MeasureLevels(WaveView{}) == WaveLevels{});
}

TEST_CASE("WaveProcessing.NormalizePeak")
{
	Wave wave{ Array<StereoSampleFloat32>{ { 0.5f, -0.25f }, { 0.0f, -2.0f } }, Arg::sampleRate = 22'050 };
	CHECK(&WaveProcessing::NormalizePeak(wave, 0.5) == &wave);
	CHECK(wave[0] == StereoSampleFloat32(0.125f, -0.0625f));
	CHECK(wave[1] == StereoSampleFloat32(0.0f, -0.5f));
	WaveProcessing::NormalizePeak(wave);
	CHECK(wave[0].left == 0.25f);
	CHECK(wave[1].right == -1.0f);
	CHECK(wave.sampleRate() == 22'050);

	WaveProcessing::NormalizePeak(wave, -1.0);
	WaveProcessing::NormalizePeak(wave);
	CHECK(WaveProcessing::MeasureLevels(wave) == WaveLevels{});
}

TEST_CASE("WaveProcessing.NonSilentRange_and_Trimmed")
{
	const Wave src{ Array<StereoSampleFloat32>{
		{ 0.0f, 0.0f }, { -0.125f, 0.0f }, { 0.0f, -0.5f }, { 0.0f, 0.0f },
		{ 0.25f, 0.0f }, { 0.0f, 0.125f }, { 0.0f, 0.0f } }, Arg::sampleRate = 1'000 };
	CHECK((WaveProcessing::NonSilentRange(src) == WaveRange{ 1, 6 }));
	CHECK((WaveProcessing::NonSilentRange(src, -0.5) == WaveRange{ 1, 6 }));
	CHECK((WaveProcessing::NonSilentRange(src, 0.125) == WaveRange{ 2, 5 }));
	CHECK((WaveProcessing::NonSilentRange(src, 0.125, 1ms) == WaveRange{ 1, 6 }));
	CHECK((WaveProcessing::NonSilentRange(src, 0.125, 1s) == WaveRange{ 0, 7 }));
	CHECK((WaveProcessing::NonSilentRange(src.subview(1, 3), 0.25) == WaveRange{ 1, 2 }));
	CHECK_FALSE(WaveProcessing::NonSilentRange(src, 0.5, 1s));
	CHECK_FALSE(WaveProcessing::NonSilentRange(WaveView{}));

	const Wave trimmed = WaveProcessing::Trimmed(src, 0.125);
	REQUIRE(trimmed.size() == 3);
	CHECK(trimmed.sampleRate() == src.sampleRate());
	CHECK(trimmed[0] == src[2]);
	CHECK(trimmed[1] == StereoSampleFloat32::Zero());
	CHECK(trimmed[2] == src[4]);

	Wave dst = src;
	const auto storage = dst.data();
	WaveProcessing::Trimmed(dst, dst, 0.125);
	CHECK(dst.data() == storage);
	CHECK(std::ranges::equal(dst, trimmed));
	WaveProcessing::Trimmed(src, dst, 0.5);
	CHECK(dst.empty());
	CHECK(dst.sampleRate() == src.sampleRate());
}

TEST_CASE("WaveProcessing.Mix")
{
	const Wave src{ Array<StereoSampleFloat32>{ { 1.0f, -0.5f }, { -1.0f, 0.75f } }, Arg::sampleRate = 1'000 };
	Wave dst{ 3, Arg::sampleRate = src.sampleRate() };
	CHECK(&WaveProcessing::Mix(src, dst, 1ms, 0.5) == &dst);
	WaveProcessing::Mix(src, dst, 1);
	REQUIRE(dst.size() == 3);
	CHECK(dst[0] == StereoSampleFloat32::Zero());
	CHECK(dst[1] == StereoSampleFloat32(1.5f, -0.75f));
	CHECK(dst[2] == StereoSampleFloat32(-1.5f, 1.125f));

	WaveProcessing::Mix(src, dst, 2, -0.5);
	REQUIRE(dst.size() == 3);
	CHECK(dst[2] == StereoSampleFloat32(-2.0f, 1.375f));
	const Wave before = dst;
	WaveProcessing::Mix(src, dst, 3);
	WaveProcessing::Mix(src, dst, 10s);
	WaveProcessing::Mix(src, dst, std::numeric_limits<size_t>::max());
	const Wave otherRate{ 3 };
	CHECK_THROWS_AS(WaveProcessing::Mix(otherRate, dst), Error);
	CHECK(std::ranges::equal(dst, before));
}

TEST_CASE("WaveProcessing.Mix.overlap")
{
	const Wave src{ Array<StereoSampleFloat32>{
		{ 0.125f, -0.25f }, { -0.25f, 0.5f }, { 0.5f, -1.0f }, { 0.75f, 0.0f } } };
	for (const size_t start : { 0u, 1u })
	{
		for (const size_t offset : { 0u, 1u, 2u })
		{
			CAPTURE(start, offset);
			Wave expected = src;
			Wave wave = src;
			WaveProcessing::Mix(src.subview(start), expected, offset);
			WaveProcessing::Mix(wave.subview(start), wave, offset);
			CHECK(std::ranges::equal(wave, expected));
		}
	}
}

TEST_CASE("WaveProcessing.ComputePeaks")
{
	const Wave src{ Array<StereoSampleFloat32>{
		{ 0.125f, -0.125f }, { 0.5f, -0.5f }, { -0.25f, 0.0f }, { -1.0f, 0.25f }, { 0.0f, 1.0f } } };
	const auto peaks = WaveProcessing::ComputePeaks(src, 2);
	REQUIRE(peaks.size() == 2);
	CHECK(peaks[0].min == StereoSampleFloat32(0.125f, -0.5f));
	CHECK(peaks[0].max == StereoSampleFloat32(0.5f, -0.125f));
	CHECK(peaks[1].min == StereoSampleFloat32(-1.0f, 0.0f));
	CHECK(peaks[1].max == StereoSampleFloat32(0.0f, 1.0f));

	auto dst = WaveProcessing::ComputePeaks(src, 8);
	REQUIRE(dst.size() == src.size());
	for (size_t i = 0; i < src.size(); ++i)
	{
		CHECK(dst[i].min == src[i]);
		CHECK(dst[i].max == src[i]);
	}

	const auto storage = dst.data();
	WaveProcessing::ComputePeaks(src, dst, 2);
	CHECK(dst.data() == storage);
	CHECK(dst == peaks);
	WaveProcessing::ComputePeaks(src, dst, 0);
	CHECK(dst.empty());
	CHECK(WaveProcessing::ComputePeaks(WaveView{}, 100).empty());
}

TEST_CASE("WaveProcessing.ComputeEnvelope")
{
	Wave src{ 11, Arg::sampleRate = 1'000 };
	src[2] = 1.0f;
	src[5] = -0.5f;
	src[10] = 0.25f;

	// 2.5 フレームごとの境界を先頭から丸めると 0, 3, 5, 8, 10, 11。
	const auto envelope = WaveProcessing::ComputeEnvelope(src, 2500us);
	REQUIRE(envelope.size() == 5);
	CHECK(envelope[0].peak == 1.0);
	CHECK(envelope[0].rms == Test::Approx(std::sqrt(1.0 / 3.0)));
	CHECK(envelope[1] == WaveLevels{});
	CHECK(envelope[2].meanAbsolute == Test::Approx(0.5 / 3.0));
	CHECK(envelope[3] == WaveLevels{});
	CHECK(envelope[4].rms == 0.25);

	auto dst = WaveProcessing::ComputeEnvelope(src, 1us);
	REQUIRE(dst.size() == src.size());
	const auto storage = dst.data();
	WaveProcessing::ComputeEnvelope(src, dst, 2500us);
	CHECK(dst == envelope);
	CHECK(dst.data() == storage);
	CHECK_THROWS_AS(WaveProcessing::ComputeEnvelope(src, dst, 0ms), Error);
	CHECK(dst == envelope);
	WaveProcessing::ComputeEnvelope(WaveView{}, dst);
	CHECK(dst.empty());
}

TEST_CASE("Wave.fades_and_gain")
{
	const Wave source = Wave{ 5, Arg::sampleRate = 1'000 }.fill({ 1.0f, -0.5f });
	CHECK(Wave{ source }.fadeIn(0).fadeOut(-1ms) == source);
	CHECK(Wave{}.fadeOut(2s).fadeIn(10).empty());

	Wave wave = source;
	const auto storage = wave.data();
	wave.fadeIn(3ms).fadeOut(3);
	CHECK(wave.data() == storage);
	CHECK(wave.front() == StereoSampleFloat32::Zero());
	CHECK(wave[1] == StereoSampleFloat32{ 0.5f, -0.25f });
	CHECK(wave[2] == source[2]);
	CHECK(wave[3] == wave[1]);
	CHECK(wave.back() == StereoSampleFloat32::Zero());

	const auto overlap = Wave{ source }.fadeIn(20ms).fadeOut(5);
	CHECK(overlap[1].left == 0.1875f);
	CHECK(overlap[2].left == 0.25f);
	CHECK(overlap[3].left == 0.1875f);
	const auto swapped = Wave{ source }.applyGain(2.0f).swapChannels().fadeOut(1ms);
	CHECK(swapped.front() == StereoSampleFloat32{ -1.0f, 2.0f });
	CHECK(swapped.back() == StereoSampleFloat32::Zero());
	CHECK(Wave{ 1 }.fill({ 1, 1 }).fadeIn(1).front() == StereoSampleFloat32::Zero());
}

TEST_CASE("Wave.remove_silence")
{
	Wave voice{ 8, Arg::sampleRate = 22'050 };
	voice[0].right = 0.001f;
	voice[2].left = -0.5f;
	voice[5].right = 0.25f;
	const auto expected = WaveProcessing::Trimmed(voice, 0.01);
	CHECK(Wave{ voice }.removeSilenceFromEnd().size() == 6);
	voice.removeSilenceFromStart(0.01);
	CHECK(voice.size() == 6);
	CHECK(voice.removeSilenceFromEnd(0.01) == expected);
	voice.fillZero().removeSilenceFromStart();
	CHECK(voice.empty());
	CHECK(voice.sampleRate() == 22'050);
	CHECK(Wave{ 10 }.removeSilenceFromEnd().empty());
}
