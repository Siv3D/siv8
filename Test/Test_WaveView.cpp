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

namespace
{
	template <class T>
	concept CanBorrowWave = requires(T&& wave) { std::forward<T>(wave).subview(); };

	template <class T>
	concept CanBorrowByTime = requires(T&& wave) { std::forward<T>(wave).subviewByTime(0s, 1s); };

	static_assert(CanBorrowWave<Wave&> && CanBorrowWave<const Wave&>);
	static_assert(not CanBorrowWave<Wave> && not CanBorrowWave<const Wave>);
	static_assert(CanBorrowByTime<Wave&> && CanBorrowByTime<const Wave&>);
	static_assert(not CanBorrowByTime<Wave> && not CanBorrowByTime<const Wave>);
	static_assert(std::is_convertible_v<const Wave&, WaveView>);
	static_assert(not std::is_constructible_v<WaveView, Wave&&>);
	static_assert(not std::is_constructible_v<WaveView, const Wave&&>);
	static_assert(std::is_same_v<decltype(std::declval<WaveView>()[0]), const StereoSampleFloat32&>);
}

TEST_CASE("WaveView.borrow_and_reuse")
{
	CHECK(WaveView{}.empty());
	CHECK(WaveView{}.sampleRate() == Wave::DefaultSampleRate);

	Wave wave{ 8, Arg::sampleRate = 32'000 };
	const WaveView all = wave;
	for (size_t i = 0; i < wave.size(); ++i)
	{
		wave[i].set(static_cast<float>(i), -static_cast<float>(i));
	}

	const auto part = all.subview(1).subview(2, 4);
	CHECK(part.size() == 4);
	CHECK(part.data() == &wave[3]);
	CHECK(part[3] == wave[6]);
	CHECK(part.sampleRate() == 32'000);
	CHECK(part.sampleIndex(part.duration()) == 4);
	CHECK(part.timeAt(10) == part.duration());
	CHECK(all.subview(7, SIZE_MAX).size() == 1);
	CHECK(all.subview(SIZE_MAX, 1).empty());

	Wave dst{ Arg::reserve = 16 };
	const auto storage = dst.data();
	part.copyTo(dst);
	REQUIRE(dst.size() == part.size());
	CHECK(dst.data() == storage);
	CHECK(dst.sampleRate() == 32'000);
	CHECK(std::ranges::equal(dst, part));
	const auto clone = part.cloned();
	CHECK(clone.data() != part.data());

	// Overlap the source and destination and include the final frame.
	const auto original = wave.data();
	wave.subview(2, 6).copyTo(wave);
	REQUIRE(wave.size() == 6);
	CHECK(wave.data() == original);
	CHECK(wave.front().left == 2.0f);
	CHECK(wave.back().right == -7.0f);
	CHECK(clone[0].left == 3.0f);
	wave.subview().copyTo(wave);
	CHECK(wave.size() == 6);
	wave.subview(wave.size()).copyTo(dst);
	CHECK(dst.empty());
	CHECK(dst.sampleRate() == 32'000);
	CHECK(dst.capacity() >= 16);
}

TEST_CASE("WaveView.time_intervals")
{
	const Wave wave{ 10ms, Arg::sampleRate = 44'100 };
	REQUIRE(wave.size() == 441);
	CHECK(wave.sampleIndex(-1s) == 0);
	CHECK(wave.sampleIndex(5ms) == 221);
	CHECK(wave.sampleIndex(5s) == wave.size());
	CHECK(wave.timeAt(wave.size() + 1) == wave.duration());
	for (size_t i = 0; i <= wave.size(); ++i)
	{
		REQUIRE(wave.sampleIndex(wave.timeAt(i)) == i);
	}

	size_t offset = 0;
	for (int32 i = 0; i < 10; ++i)
	{
		const auto part = wave.subviewByTime(i * 1ms, 1ms);
		CHECK(part.data() == (wave.data() + offset));
		offset += part.size();
	}
	CHECK(offset == wave.size());
	const Wave longer{ 200ms, Arg::sampleRate = 44'100 };
	CHECK(Wave{ 175ms, Arg::sampleRate = 44'100 }.size() == 7718);
	offset = 0;
	for (int32 i = 0; i < 40; ++i)
	{
		const auto part = longer.subviewByTime(i * 5ms, 5ms);
		CHECK(part.data() == (longer.data() + offset));
		offset += part.size();
	}
	CHECK(offset == longer.size());
	CHECK(wave.subviewByTime(-2ms, 4ms).size() == wave.sampleIndex(2ms));
	CHECK(wave.subviewByTime(8ms, 5ms).size() == (wave.size() - wave.sampleIndex(8ms)));
	CHECK(wave.sliceByTime(2ms, -1ms).empty());
	CHECK(wave.sliceByTime(10ms, 1s).sampleRate() == 44'100);
	CHECK(wave.take(5ms).size() == 221);
	CHECK(wave.drop(5ms).size() == 220);
	CHECK(Wave{ wave }.take(5ms).size() == 221);
	CHECK(Wave{ wave }.drop(5ms).size() == 220);

	Wave source{ wave };
	source[44].set(0.25f, 0.75f);
	const auto result = std::move(source).sliceByTime(1ms, 4ms);
	REQUIRE(result.size() == 177);
	CHECK(result.sampleRate() == 44'100);
	CHECK(result.front().left == 0.25f);
}

TEST_CASE("WaveView.assign_and_append")
{
	Wave wave{ Array<StereoSampleFloat32>{ { 1, 2 }, { 3, 4 }, { 5, 6 } }, Arg::sampleRate = 22'050 };
	const Wave original = wave;
	wave.append(wave.subview(1));
	CHECK(wave.size() == 5);
	CHECK(wave.slice(3) == original.drop(1));
	wave.assign(wave.subview(1, 2));
	CHECK(wave == original.drop(1));
	wave.reserve(10);
	const auto storage = wave.data();
	wave.append(wave.subview()).append(original.subview(1, 0));
	CHECK(wave.data() == storage);
	CHECK(wave.take(2) == wave.drop(2));

	Wave other;
	CHECK_THROWS_AS(other.append(wave.subview()), Error);
	CHECK(other.empty());
	other.assign(wave.subview());
	CHECK(other == wave);
	const auto samples = std::move(wave).asArray();
	CHECK(storage == samples.data());
	CHECK(samples == other.asArray());
}
