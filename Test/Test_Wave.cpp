//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------
# include "Siv3DTest.hpp"

TEST_CASE("Wave.array_like_contract")
{
	const Wave source{ Array<StereoSampleFloat32>{ { 0.1f, 0.2f }, { 0.3f, 0.4f }, { 0.5f, 0.6f } }, Arg::sampleRate = 44'100 };
	Wave wave = source;
	CHECK((wave.get_if(1)) == (&wave[1]));
	CHECK((std::as_const(wave).get_if(1)) == (&wave[1]));
	CHECK((wave.get_if(3)) == (nullptr));
	const auto tail = wave.drop(1);
	CHECK((tail.size()) == (size_t{ 2 }));
	CHECK((tail.sampleRate()) == (uint32{ 44'100 }));
	CHECK((tail[0].left) == (0.3f));
	CHECK((tail[0].right) == (0.4f));
	CHECK((wave.take(1).sampleRate()) == (uint32{ 44'100 }));
	CHECK((wave.take(100).size()) == (size_t{ 3 }));
	CHECK((wave.slice(1).size()) == (size_t{ 2 }));
	CHECK((wave.slice(1, 1).size()) == (size_t{ 1 }));
	CHECK((wave.slice(1, 1)[0].right) == (0.4f));
	CHECK((wave.slice(3).sampleRate()) == (uint32{ 44'100 }));
	CHECK((wave.drop(100).sampleRate()) == (uint32{ 44'100 }));
	CHECK(wave.drop(100).isEmpty());
	CHECK_THROWS_AS((void) wave.slice(4), std::out_of_range);
	CHECK_THROWS_AS((void) wave.slice(2, 2), std::out_of_range);
	const auto storage = wave.data();
	auto result = std::move(wave).drop(1).take(1);
	CHECK((result.data()) == (storage));
	CHECK((result.sampleRate()) == (uint32{ 44'100 }));
	CHECK((result.size()) == (size_t{ 1 }));
	CHECK((result[0].left) == (0.3f));
	CHECK((result[0].right) == (0.4f));
}

TEST_CASE("Wave.duration_and_sample_rate")
{
	Wave wave{ 250ms };
	REQUIRE(wave.size() == 12'000);
	CHECK(wave.samples() == wave.size());
	CHECK(wave.ssamples() == wave.ssize());
	CHECK(wave.size_bytes() == (wave.samples() * sizeof(StereoSampleFloat32)));
	CHECK(wave.duration() == 250ms);
	CHECK(std::ranges::all_of(wave, [](auto frame) { return (frame == StereoSampleFloat32::Zero()); }));
	wave[0].set(0.25f, -0.5f);
	const auto storage = wave.data();
	wave.setSampleRate(24'000);
	CHECK(wave.duration() == 500ms);
	CHECK(wave.data() == storage);
	CHECK(wave[0] == StereoSampleFloat32{ 0.25f, -0.5f });
	wave.setSampleRate(0);
	CHECK(wave.sampleRate() == Wave::MinSampleRate);
	wave.setSampleRate(UINT32_MAX);
	CHECK(wave.sampleRate() == Wave::MaxSampleRate);

	CHECK(Wave{ -1ms, Arg::sampleRate = 32'000 }.empty());
	CHECK(Wave{ 0ms, Arg::sampleRate = 32'000 }.sampleRate() == 32'000);
	CHECK(Wave{ 499us, Arg::sampleRate = 0 }.empty());
	CHECK(Wave{ 500us, Arg::sampleRate = 0 }.size() == 1);
	CHECK(Wave{ 1ms, Arg::sampleRate = UINT32_MAX }.size() == 384);
	CHECK(Wave{ 5ms, Arg::sampleRate = 44'100 }.size() == 221);
	CHECK_THROWS_AS((void) Wave{ Duration{ Largest<double> } }, std::length_error);
}

TEST_CASE("Wave.generate")
{
	const auto mono = [](double t) { return (t * 512.0); };
	const auto stereo = [](double t)
	{
		const float x = static_cast<float>(t * 256.0);
		return StereoSampleFloat32{ -x, (2 * x) };
	};
	const Wave a{ 4, Arg::generator = mono, Arg::sampleRate = 1'024 };
	const Wave b{ 4, Arg::generator = stereo, Arg::sampleRate = 1'024 };
	REQUIRE(a.size() == 4);
	REQUIRE(b.size() == 4);
	CHECK(a.sampleRate() == 1'024);
	CHECK(a.front() == StereoSampleFloat32::Zero());
	CHECK(a.back() == StereoSampleFloat32{ 1.5f, 1.5f });
	CHECK(b.back() == StereoSampleFloat32{ -0.75f, 1.5f });
	CHECK(a == Wave::Generate(4, mono, Arg::sampleRate = 1'024));
	CHECK(b == Wave::Generate(4ms, stereo, Arg::sampleRate = 1'024));
	CHECK(a == Wave{ 4ms, Arg::generator = mono, Arg::sampleRate = 1'024 });
	CHECK(b == Wave{ 4ms, Arg::generator = stereo, Arg::sampleRate = 1'024 });

	size_t calls = 0;
	auto generate = [&](double t)
	{
		CHECK(t == (static_cast<double>(calls) / 1'000));
		++calls;
		return 0.25f;
	};
	CHECK(Wave::Generate(-1s, generate, Arg::sampleRate = 0).empty());
	CHECK(calls == 0);
	const Wave c{ 7ms, Arg::generator = generate, Arg::sampleRate = 0 };
	CHECK(calls == 7);
	CHECK(c.sampleRate() == Wave::MinSampleRate);
	CHECK(c.size() == 7);
	CHECK(Wave::Generate(1ms, mono).size() == 48);
	CHECK_THROWS_AS((void) Wave::Generate(Duration{ Largest<double> }, mono), std::length_error);
}

TEST_CASE("Wave.reserve_and_borrow")
{
	static_assert(std::same_as<decltype(std::declval<Wave&>().at(0)), StereoSampleFloat32&>);
	static_assert(std::same_as<decltype(std::declval<const Wave&>().at(0)), const StereoSampleFloat32&>);
	static_assert(std::same_as<decltype(Wave{}.at(0)), StereoSampleFloat32>);
	static_assert(std::same_as<decltype(std::declval<Wave&>().subspan(0)), std::span<StereoSampleFloat32>>);
	static_assert(std::same_as<decltype(std::declval<const Wave&>().subspan(0)), std::span<const StereoSampleFloat32>>);
	Wave wave{ Arg::reserve = 12, Arg::sampleRate = 22'050 };
	CHECK(wave.empty());
	CHECK(wave.capacity() >= 12);
	CHECK(wave.subspan(0).empty());
	CHECK(wave.head_span(1).empty());
	CHECK(wave.tail_span(1).empty());
	CHECK_THROWS_AS((void) wave.at(0), std::out_of_range);

	wave.push_back({ 0.25f, -0.5f });
	const auto storage = wave.data();
	const auto capacity = wave.capacity();
	auto& second = wave.emplace_back(-0.25f);
	CHECK(&second == &wave[1]);
	CHECK(second == StereoSampleFloat32{ -0.25f, -0.25f });
	wave.resize(4);
	CHECK(wave.back() == StereoSampleFloat32::Zero());
	wave.pop_back();
	REQUIRE(wave.size() == 3);
	CHECK(wave.data() == storage);
	CHECK(wave.indexInBounds(2));
	CHECK_FALSE(wave.indexInBounds(3));
	CHECK_FALSE(wave.indexInBounds(SIZE_MAX));
	CHECK(wave.subspan(1).size() == 2);
	CHECK(wave.subspan(3).empty());
	CHECK(wave.head_span(2).data() == storage);
	CHECK(wave.tail_span(2).data() == (storage + 1));
	wave.subspan(1, 1)[0].set(0.5f, -0.75f);
	const Wave& read = wave;
	CHECK(read.at(1) == StereoSampleFloat32{ 0.5f, -0.75f });
	CHECK(read.subspan(1, 1).data() == &read[1]);
	CHECK(read.head_span(100).size() == read.size());
	CHECK(read.tail_span(100).size() == read.size());
	CHECK(read.tail_span(0).empty());
	CHECK_THROWS_AS((void) read.at(3), std::out_of_range);

	const Wave copy{ wave.begin(), wave.end(), Arg::sampleRate = wave.sampleRate() };
	CHECK(copy == wave);
	wave.clear();
	CHECK(wave.capacity() == capacity);
	CHECK(wave.sampleRate() == 22'050);
	wave.resize(1);
	CHECK(wave.data() == storage);
	CHECK(wave.front() == StereoSampleFloat32::Zero());
	wave.shrink_to_fit();
	CHECK(wave.capacity() >= wave.size());
	wave.release();
	CHECK(wave.capacity() == 0);
	CHECK(wave.empty());
	CHECK(wave.sampleRate() == 22'050);
}

TEST_CASE("Wave.append_and_self_append")
{
	Wave wave{ Arg::reserve = 10, Arg::sampleRate = 44'100 };
	wave.emplace_back(0.5f, -1.0f);
	wave.emplace_back(0.25f, -0.25f);
	const Wave original = wave;
	const auto storage = wave.data();
	CHECK(&wave.append(wave) == &wave);
	CHECK(wave.size() == 4);
	CHECK(wave.take(2) == original);
	CHECK(wave.drop(2) == original);
	wave.append(std::move(wave));
	CHECK(wave.size() == 4);
	wave.append(original).append(Wave{ original });
	CHECK(wave.size() == 8);
	CHECK(wave.data() == storage);
	CHECK(wave.slice(6) == original);

	Wave different = original;
	different.setSampleRate(48'000);
	CHECK(different != original);
	const Wave before = wave;
	CHECK_THROWS_AS(wave.append(different), Error);
	CHECK_THROWS_AS(wave.append(std::move(different)), Error);
	CHECK(wave == before);
	CHECK(different.sampleRate() == 48'000);
	CHECK(different.size() == 2);
	CHECK_THROWS_AS(wave.append(Wave{}), Error);

	Wave moved = original;
	const auto transferred = moved.data();
	const Wave result = Wave{ Arg::sampleRate = 44'100 }.append(std::move(moved));
	CHECK(result == original);
	CHECK(result.data() == transferred);
	CHECK(Wave{ original }.append(original) == before.take(4));
}

TEST_CASE("Wave.fill_and_reverse")
{
	static_assert(std::same_as<decltype(Wave{}.fillZero()), Wave>);
	static_assert(std::same_as<decltype(Wave{}.reverse()), Wave>);
	const Wave src{ Array<StereoSampleFloat32>{ { 1, 2 }, { 3, 4 }, { 5, 6 } }, Arg::sampleRate = 44'100 };
	Wave wave = src.reversed();
	CHECK(wave.front() == src.back());
	CHECK(wave[1] == src[1]);
	CHECK(wave.back() == src.front());
	CHECK(wave.sampleRate() == 44'100);
	CHECK(&wave.reverse() == &wave);
	CHECK(wave == src);
	const auto storage = wave.data();
	Wave reversed = std::move(wave).reversed();
	CHECK(reversed.data() == storage);
	CHECK(reversed == src.reversed());
	CHECK(&reversed.fillZero() == &reversed);
	CHECK(reversed == Wave{ 3, Arg::sampleRate = 44'100 });
	Wave filled = std::move(reversed).fill({ 0.125f, -0.75f }).reverse();
	CHECK(filled.data() == storage);
	CHECK(filled.front() == StereoSampleFloat32{ 0.125f, -0.75f });
	CHECK(filled.back() == filled.front());
	CHECK(std::move(filled).fillZero() == Wave{ 3, Arg::sampleRate = 44'100 });
	CHECK(Wave{}.reversed().empty());
}
