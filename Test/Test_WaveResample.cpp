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

TEST_CASE("WaveProcessing.Resample.sample_rate_limits")
{
	constexpr uint32 Ratio = (Wave::MaxSampleRate / Wave::MinSampleRate);
	Wave src{ 64, Arg::sampleRate = Wave::MinSampleRate };
	src[32].left = 1.0f;
	const Wave up = WaveProcessing::Resample(src, Wave::MaxSampleRate);
	REQUIRE(up.size() == (src.size() * Ratio));
	CHECK(up.sampleRate() == Wave::MaxSampleRate);
	CHECK(up[32 * Ratio].left > 0.9f);

	const Wave down = WaveProcessing::Resample(up, Wave::MinSampleRate);
	REQUIRE(down.size() == src.size());
	CHECK(down.sampleRate() == Wave::MinSampleRate);
	CHECK(down[32].left > 0.9f);
	CHECK(std::ranges::all_of(down, [](const auto frame) { return std::isfinite(frame.left) && (frame.right == 0.0f); }));
}

TEST_CASE("WaveProcessing.Resample.impulses_across_block_boundary")
{
	// 2 倍への変換では、入力 4,096 フレームごとにブロックが切り替わる。
	Wave src{ 8'192, Arg::sampleRate = 24'000 };
	src[4'095].left = 1.0f;
	src[4'096].right = -1.0f;
	const Wave result = WaveProcessing::Resample(src, 48'000);
	REQUIRE(result.size() == 16'384);
	CHECK(result[8'190].left > 0.9f);
	CHECK(std::abs(result[8'190].right) < 0.05f);
	CHECK(result[8'192].right < -0.9f);
	CHECK(std::abs(result[8'192].left) < 0.05f);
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
	// 右の 12 kHz は変換先のナイキスト周波数以上なら抑制される。
	// ちょうどナイキスト周波数でもゼロにならない余弦波を使う。
	const auto checkSignal = [](const uint32 from, const uint32 to, const double leftHz)
	{
		CAPTURE(from, to, leftHz);
		constexpr double Tau = (2.0 * std::numbers::pi);
		constexpr double RightHz = 12'000;
		Wave src{ (from / 2), Arg::sampleRate = from };
		for (size_t i = 0; i < src.size(); ++i)
		{
			const double time = (static_cast<double>(i) / from);
			src[i].set(static_cast<float>(std::sin(Tau * leftHz * time)), static_cast<float>(std::cos(Tau * RightHz * time)));
		}

		const Wave result = WaveProcessing::Resample(src, to);
		REQUIRE(result.size() == (to / 2));
		CHECK(result.duration() == src.duration());

		// 両端の過渡応答を除いて、複数ブロックにまたがる信号を確認する。
		double leftError = 0.0;
		double rightError = 0.0;
		for (size_t i = 1'000; i < (result.size() - 1'000); ++i)
		{
			const double time = (static_cast<double>(i) / to);
			const double right = ((RightHz < (to / 2)) ? std::cos(Tau * RightHz * time) : 0.0);
			leftError = Max(leftError, std::abs(result[i].left - std::sin(Tau * leftHz * time)));
			rightError = Max(rightError, std::abs(result[i].right - right));
		}
		CHECK(leftError < 0.001);
		CHECK(rightError < 0.001);
	};

	checkSignal(48'000, 16'000, 480);
	// 低域の FFT ビンがナイキスト成分で上書きされると、23.4375 Hz の正弦波が崩れる。
	checkSignal(48'000, 24'000, 23.4375);
	checkSignal(44'100, 48'000, 480);
	checkSignal(48'000, 44'100, 480);
}
