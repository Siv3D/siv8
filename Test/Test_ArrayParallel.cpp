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

# include "ArrayTestHelper.hpp"
# include <atomic>

using namespace s3d::ArrayTest;

TEST_CASE("Array.RandomAndParallel")
{
	// choice & shuffle (both int32 and bool)
	DefaultRNG rng1{ uint64{ 12345 } };
	DefaultRNG rng2{ uint64{ 12345 } };

	Array<int32> nums{ 1, 2, 3, 4, 5, 6, 7, 8 };
	int32& picked = nums.choice(rng1);
	CHECK(((&picked >= nums.data()) && (&picked < (nums.data() + nums.size()))));
	CHECK((std::as_const(nums).choice(rng2)) == (picked));
	CHECK((Array<int32>{ 42 }.choice()) == (42));
	CHECK((Array<bool>{ true }.choice(rng1)) == (true));
	CHECK_THROWS_AS((void)Array<int32>{}.choice(rng1), std::out_of_range);
	CHECK_THROWS_AS((void)Array<bool>{}.choice(rng1), std::out_of_range);

	CHECK(nums.choice(0, rng1).empty());
	CHECK((nums.choice(99, rng1)) == (nums));
	const auto sample = nums.choice(4, rng1);
	CHECK((sample.size()) == (size_t{ 4 }));
	CHECK(sample.isSorted());
	CHECK((sample.stable_uniqued().size()) == (size_t{ 4 }));

	DefaultRNG sRng1{ uint64{ 67890 } };
	DefaultRNG sRng2{ uint64{ 67890 } };
	const Array<int32> shuffled1 = nums.shuffled(sRng1);
	Array<int32> shuffled2 = nums;
	shuffled2.shuffle(sRng2);
	CHECK((shuffled1) == (shuffled2));
	CHECK((shuffled1.sorted()) == (nums));
	CHECK((Array<int32>{ nums }.shuffle().sorted()) == (nums));

	Array<bool> boolDeck{ true, false, true, false, true, false };
	CHECK((boolDeck.shuffled(sRng1).count(true)) == (3));
	CHECK((Array<bool>{ boolDeck }.shuffle(sRng2).count(false)) == (3));

	// parallel_count_if / parallel_each / parallel_map
	const auto source = Array<int32>::IndexedGenerate(97, [](size_t i) { return static_cast<int32>(i); });
	CHECK((Array<int32>{}.parallel_count_if(IsEven)) == (0));
	CHECK((source.parallel_count_if(IsEven)) == (source.count_if(IsEven)));
	CHECK(Array<int32>{ 1 }.parallel_count_if([target = std::make_unique<int32>(1)](int32 x) noexcept
	{
		return (x == *target);
	}) == 1);

	Array<int32> doubled = source;
	doubled.parallel_each([factor = std::make_unique<int32>(2)](int32& x) noexcept { x *= *factor; });
	CHECK((doubled) == (source.map([](int32 x) { return (x * 2); })));

	std::atomic<int64> parallelSum{ 0 };
	std::as_const(source).parallel_each([&](const int32 x) { parallelSum.fetch_add(x, std::memory_order_relaxed); });
	CHECK((parallelSum.load()) == (source.sum<int64>()));
	Array<int32> emptyInt;
	emptyInt.parallel_each([](int32& x) { ++x; });
	std::as_const(emptyInt).parallel_each([&](const int32 x) { parallelSum.fetch_add(x); });

	const Array<ArrayTestRecord> parRecords{ { 1, true }, { 2, false }, { 3, true }, { 4, true } };
	CHECK((parRecords.parallel_count_if(&ArrayTestRecord::selected)) == (3));
	CHECK((parRecords.parallel_map(&ArrayTestRecord::doubled)) == (Array<int32>{ 2, 4, 6, 8 }));

	CHECK((source.parallel_map([](int32 x) { return (x * 3); })) == (source.map([](int32 x) { return (x * 3); })));
	CHECK((source.parallel_map([](int32 x) { return ((x % 2) == 0); })) == (source.map([](int32 x) { return ((x % 2) == 0); })));
	const auto constructed = source.parallel_map([](int32 x) { return ArrayConstructOnly{ x }; });
	CHECK((constructed.map(&ArrayConstructOnly::value)) == (source));
	CHECK(Array<int32>{}.parallel_map([](int32 x) { return ArrayConstructOnly{ x }; }).empty());
	CHECK((Array<int32>{ 4 }.parallel_map([](int32 x) { return ArrayConstructOnly{ x }; }).front().value) == (4));

	std::atomic<int32> calls{ 0 };
	const auto moveOnlyMapped = source.parallel_map([counter = std::make_unique<int32>(0), &calls](int32 x)
	{
		++calls;
		return (x + *counter);
	});
	CHECK((moveOnlyMapped) == (source));
	CHECK((static_cast<size_t>(calls.load())) == (source.size()));

	for (const int32 failAt : { 0, 96 })
	{
		std::atomic<int32> active{ 0 };
		CHECK_THROWS_AS((void)source.parallel_map([&](int32 x)
		{
			struct Guard
			{
				std::atomic<int32>& count;
				explicit Guard(std::atomic<int32>& c) : count(c) { ++count; }
				~Guard() { --count; }
			} guard(active);
			if (x == failAt) { throw std::runtime_error("map"); }
			return ArrayConstructOnly{ x };
		}), std::runtime_error);
		CHECK((active.load()) == (0));
	}
}

TEST_CASE("Array.ParallelCallbackExceptions")
{
	struct CallbackError { int32 value; };
	const auto source = Array<int32>::IndexedGenerate(97, [](size_t i) { return static_cast<int32>(i); });

	for (const bool failEverywhere : { false, true })
	{
		CAPTURE(failEverywhere);
		std::atomic<int32> active{ 0 };
		const auto visit = [&](const int32 x)
		{
			++active;
			const ScopeExit leave{ [&] { --active; } };
			if (failEverywhere || (x == source.back()))
			{
				throw CallbackError{ x };
			}
			return true;
		};

		CHECK_THROWS_AS((void)source.parallel_count_if(visit), CallbackError);
		CHECK(active.load() == 0);
		CHECK_THROWS_AS(source.parallel_each(visit), CallbackError);
		CHECK(active.load() == 0);

		auto changed = source;
		CHECK_THROWS_AS(changed.parallel_each([&](int32& x) { visit(std::exchange(x, -1)); }), CallbackError);
		CHECK(active.load() == 0);
		CHECK(changed.contains(-1));
	}

	struct PredicateResult
	{
		int32 value;

		// Implicit conversion is nonthrowing, but contextual conversion uses the explicit operator.
		operator int32() const noexcept { return (value != 0); }
		explicit operator bool() const
		{
			if (value == 1) { throw CallbackError{ value }; }
			return (value != 0);
		}
	};
	const auto predicate = [](const int32 x) noexcept { return PredicateResult{ x }; };
	static_assert(std::is_nothrow_invocable_r_v<bool, decltype(predicate), int32>);
	CHECK_THROWS_AS((void)Array<int32>{ 1 }.parallel_count_if(predicate), CallbackError);
	try
	{
		(void)source.parallel_count_if(predicate);
		FAIL("Expected an exception from the predicate result conversion");
	}
	catch (const CallbackError& error)
	{
		CHECK(error.value == 1);
	}
}
