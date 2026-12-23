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
# include <numbers>

TEST_CASE("WaveProcessing.Resample.empty_and_invalid_rate")
{
	const Wave empty;
	Wave dst{ 4, Arg::sampleRate = 8'000 };
	for (const uint32 rate : { 0u, (Wave::MinSampleRate - 1), (Wave::MaxSampleRate + 1) })
	{
		CHECK_THROWS_AS(WaveProcessing::Resample(empty, dst, rate), Error);
		CHECK_THROWS_AS((void) WaveProcessing::Resample(dst, rate), Error);
		CHECK(dst.size() == 4);
		CHECK(dst.sampleRate() == 8'000);
	}

	WaveProcessing::Resample(empty, dst, Wave::MinSampleRate);
	CHECK(dst.empty());
	CHECK(dst.sampleRate() == Wave::MinSampleRate);
	const Wave result = WaveProcessing::Resample(Wave{}, Wave::MaxSampleRate);
	CHECK(result.empty());
	CHECK(result.sampleRate() == Wave::MaxSampleRate);
}

TEST_CASE("WaveProcessing.Resample.identity_and_storage")
{
	const Wave src{ Array<StereoSampleFloat32>{ { 0.25f, 0.5f }, { -0.75f, -1.25f } }, Arg::sampleRate = 22'050 };
	Wave copy = WaveProcessing::Resample(src, src.sampleRate());
	CHECK(copy.data() != src.data());
	CHECK(std::ranges::equal(src, copy));
	const auto storage = copy.data();
	Wave moved = WaveProcessing::Resample(std::move(copy), src.sampleRate());
	CHECK(moved.data() == storage);
	CHECK(std::ranges::equal(src, moved));

	WaveProcessing::Resample(moved.subview(1), moved, src.sampleRate());
	REQUIRE(moved.size() == 1);
	CHECK(moved[0] == src[1]);
	CHECK(moved.data() == storage);
}

TEST_CASE("WaveProcessing.Resample.short_and_fractional_lengths")
{
	Wave impulse{ 1, Arg::sampleRate = 48'000 };
	impulse[0].left = 1.0f;
	const Wave shortSound = WaveProcessing::Resample(impulse, 8'000);
	REQUIRE(shortSound.size() == 1);
	CHECK(shortSound[0].left > 0.1f);
	CHECK(shortSound[0].right == 0.0f);
	CHECK(WaveProcessing::Resample(Wave{ 5, Arg::sampleRate = 48'000 }, 24'000).size() == 3);
	CHECK(WaveProcessing::Resample(Wave{ 1'000, Arg::sampleRate = 44'100 }, 48'000).size() == 1'088);
	CHECK(WaveProcessing::Resample(Wave{ 1'000, Arg::sampleRate = 48'000 }, 44'100).size() == 919);
}

TEST_CASE("WaveProcessing.Resample.tail_and_aliasing")
{
	Wave src{ 8'194, Arg::sampleRate = 24'000 };
	src[0].left = 1.0f;
	src.back().right = -0.75f;

	Wave dst{ 17'000 };
	const auto storage = dst.data();
	WaveProcessing::Resample(src.subview(1), dst, 48'000);
	REQUIRE(dst.size() == 16'386);
	CHECK(dst.sampleRate() == 48'000);
	CHECK(dst.data() == storage);
	CHECK(dst[dst.size() - 2].right < -0.6f);
	CHECK(std::ranges::all_of(dst, [](const auto frame) { return (frame.left == 0.0f); }));

	WaveProcessing::Resample(src.subview(1), src, 48'000);
	CHECK(src.sampleRate() == dst.sampleRate());
	CHECK(std::ranges::equal(src, dst));
}

TEST_CASE("WaveProcessing.Resample.passband_and_alias_rejection")
{
	// 480 Hz は残り、12 kHz は変換先のナイキスト周波数を超える。
	constexpr double Tau = (2.0 * std::numbers::pi);
	Wave src{ 24'000, Arg::sampleRate = 48'000 };
	for (size_t i = 0; i < src.size(); ++i)
	{
		const double time = (static_cast<double>(i) / src.sampleRate());
		src[i].set(static_cast<float>(std::sin(Tau * 480 * time)), static_cast<float>(std::sin(Tau * 12'000 * time)));
	}

	const Wave result = WaveProcessing::Resample(src, 16'000);
	REQUIRE(result.size() == 8'000);
	CHECK(result.duration() == src.duration());

	// 両端の過渡応答を除いて、複数ブロックにまたがる信号を確認する。
	double maxError = 0.0;
	float rightPeak = 0.0f;
	for (size_t i = 1'000; i < 7'000; ++i)
	{
		const double expected = std::sin(Tau * 480 * static_cast<double>(i) / result.sampleRate());
		maxError = Max(maxError, std::abs(result[i].left - expected));
		rightPeak = Max(rightPeak, std::abs(result[i].right));
	}
	CHECK(maxError < 0.001);
	CHECK(rightPeak < 0.001f);
}
