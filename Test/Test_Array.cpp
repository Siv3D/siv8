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
# include <array>

using namespace s3d::ArrayTest;

namespace
{
	struct IntArrayAdapter
	{
		using value_type = int32;

		Array<int32> v = { 1, 2, 3 };

		constexpr const Array<int32>& asArray() const&
		{
			return v;
		}

		constexpr Array<int32>&& asArray() &&
		{
			return std::move(v);
		}
	};

	struct BoolArrayAdapter
	{
		Array<bool> v = { true, false, true };

		constexpr const Array<bool>& asArray() const&
		{
			return v;
		}

		constexpr Array<bool>&& asArray() &&
		{
			return std::move(v);
		}
	};

	struct ArrayUnhashable
	{
		int32 value;

		[[maybe_unused]]
		friend bool operator ==(const ArrayUnhashable&, const ArrayUnhashable&) = default;
	};

	template <class T>
	concept CanDeduceArray = requires(T arg) { Array(3, arg); };

	template <class A>
	concept ArrayCanBorrow = requires(A&& a)
	{
		std::forward<A>(a).data();
		std::forward<A>(a).begin();
		std::forward<A>(a).subspan(0, 0);
		std::forward<A>(a).head_span(0);
		std::forward<A>(a).tail_span(0);
		std::forward<A>(a).get_if(0);
		std::forward<A>(a).find_if([](auto) { return true; });
	};

	template <class A>
	concept ArrayHasParallelOps = requires(A& a, const A& ca)
	{
		ca.parallel_map(Identity);
		ca.parallel_count_if([](const auto&) { return true; });
		a.parallel_each([](auto&) {});
	};

	template <class A>
	concept ArrayHasFlatten = requires(const A& a) { a.flatten(); };

	template <class A>
	concept ArrayHasSumF = requires(const A& a) { a.sumF(); };

	template <class A>
	concept ArrayHasSizeBytes = requires(const A& a) { a.size_bytes(); };

	template <class A>
	concept ArrayHasStableUnique = requires(A& a, const A& ca) { a.stable_unique(); ca.stable_uniqued(); };

	template <class A>
	concept ArrayHasLessSorting = requires(A& a, const A& ca) { a.sort(); a.rsort(); a.stable_sort(); ca.isSorted(); };

	template <class A>
	concept ArrayHasUniqueConsecutive = requires(A& a) { a.unique_consecutive(); };

	template <class A>
	concept ArrayHasSortAndUnique = requires(A& a) { a.sort_and_unique(); };

	template <class A>
	concept ArrayHasJoin = requires(const A& a) { a.join(); };

	template <class A>
	concept ArrayIsOstreamable = requires(std::ostream& os, const A& a) { os << a; };

	template <class A>
	constexpr void CheckArrayCompileTimeContracts()
	{
		using V = typename A::value_type;

		static_assert(ArrayLike<A>);
		static_assert(ArrayLike<typename A::container_type>);
		static_assert(std::same_as<typename A::pointer, V*>);
		static_assert(std::same_as<typename A::const_pointer, const V*>);
		static_assert(std::same_as<typename A::reference, V&>);
		static_assert(std::same_as<typename A::const_reference, const V&>);
		static_assert(std::same_as<typename A::size_type, size_t>);

		static_assert(ArrayCanBorrow<A&>);
		static_assert(ArrayCanBorrow<const A&>);
		static_assert(not ArrayCanBorrow<A>);
		static_assert(not ArrayCanBorrow<const A>);

		static_assert(requires(A& a) { a.partition([](auto) { return true; }); });
		static_assert(requires(A& a) { a.stable_partition([](auto) { return true; }); });
		static_assert(not requires(A&& a) { std::move(a).partition([](auto) { return true; }); });
		static_assert(not requires(const A&& a) { std::move(a).partition([](auto) { return true; }); });
		static_assert(not requires(A&& a) { std::move(a).stable_partition([](auto) { return true; }); });
		static_assert(not requires(const A&& a) { std::move(a).stable_partition([](auto) { return true; }); });

		static_assert(not requires(const A& a) { a.map([](auto) {}); });
		static_assert(not requires(A& a) { a.erase_all_if(123); });
		static_assert(not requires(A& a) { a.erase_all_if_unstable(123); });
		static_assert(not requires(A& a) { a.erase_first_if(123); });
		static_assert(not requires(A& a) { a.erase_first_if_unstable(123); });

		static_assert(std::is_nothrow_constructible_v<A, typename A::container_type&&>);
		static_assert(std::is_nothrow_assignable_v<A&, typename A::container_type&&>);

		static_assert(std::same_as<decltype(std::declval<A&&>().front()), V>);
		static_assert(std::same_as<decltype(std::declval<A&&>().back()), V>);
		static_assert(std::same_as<decltype(std::declval<A&&>()[0]), V>);
		static_assert(std::same_as<decltype(std::declval<A&&>().at(0)), V>);
		static_assert(std::same_as<decltype(std::declval<A&&>().choice()), V>);
		static_assert(std::same_as<decltype(std::declval<A&&>().fill(V{})), A>);
		static_assert(std::same_as<decltype(std::declval<A&&>().append(std::declval<A&&>())), A>);
		static_assert(std::same_as<decltype(std::declval<A&&>() << V{}), A>);
		static_assert(std::same_as<decltype(std::declval<A&>().partition([](auto) { return true; })), typename A::iterator>);
	}

	constexpr bool CheckConstexprIntArray()
	{
		Array<int32> a{ 3, 1, 2, 1, 3 };
		a.push_back(4);
		a.push_front(0);
		if (a != Array<int32>{ 0, 3, 1, 2, 1, 3, 4 }) { return false; }
		if ((*a.get_if(2) != 1) || (a.get_if(99) != nullptr)) { return false; }
		if ((a.find_if(IsEven) != &a[0]) || (a.indexOf(3) != Optional<size_t>{ 1 }) || (a.indexOf_if(IsOdd) != Optional<size_t>{ 1 })) { return false; }
		if ((a.count(1) != 2) || (a.count_if(IsEven) != 3) || (a.sum() != 14) || (a.fold_left(1, std::plus<>{}) != 15)) { return false; }
		if ((a.take(3) != Array<int32>{ 0, 3, 1 }) || (a.drop(5) != Array<int32>{ 3, 4 }) || (a.tail(2) != Array<int32>{ 3, 4 })) { return false; }
		if ((a.slice(2, 3) != Array<int32>{ 1, 2, 1 }) || (a.filter(IsEven) != Array<int32>{ 0, 2, 4 })) { return false; }
		if ((a.without(1) != Array<int32>{ 0, 3, 2, 3, 4 }) || (a.without_at(0) != Array<int32>{ 3, 1, 2, 1, 3, 4 })) { return false; }
		if ((a.replaced(1, 9).count(9) != 2) || (a.sorted_and_uniqued() != Array<int32>{ 0, 1, 2, 3, 4 })) { return false; }
		if (Array<int32>{ 1, 1, 2, 2, 1 }.uniqued_consecutive() != Array<int32>{ 1, 2, 1 }) { return false; }
		return ((Array<int32>{ 1, 2 } <=> Array<int32>{ 1, 3 }) < 0);
	}

	constexpr bool CheckConstexprBoolArray()
	{
		// Exercises BoolCharTraits constexpr paths (assign, copy, move, compare, find).
		Array<bool> b(4, true);
		b.insert(b.begin() + 1, false);
		b.push_front(false);
		b.push_back(true);
		if (b != Array<bool>{ false, true, false, true, true, true, true }) { return false; }
		if (b.any() != true || b.all() != false || b.none() != false) { return false; }
		if ((b.count(true) != 5) || (b.sum() != 5) || (b.sum<int32>() != 5)) { return false; }
		if ((b.indexOf(true) != Optional<size_t>{ 1 }) || (b.indexOf(false) != Optional<size_t>{ 0 })) { return false; }
		if ((b.take(3) != Array<bool>{ false, true, false }) || (b.tail(2) != Array<bool>{ true, true })) { return false; }
		if ((std::move(Array<bool>{ b }).slice(1, 3) != Array<bool>{ true, false, true })) { return false; }
		if ((std::move(Array<bool>{ b }).without(false) != Array<bool>(5, true))) { return false; }
		if ((std::move(Array<bool>{ b }).without_at(0) != Array<bool>{ true, false, true, true, true, true })) { return false; }
		if ((b.stable_uniqued() != Array<bool>{ false, true }) || (b.sorted_and_uniqued() != Array<bool>{ false, true })) { return false; }
		if (Array<bool>{ true, true, false, false, true }.uniqued_consecutive() != Array<bool>{ true, false, true }) { return false; }
		Array<bool> c = b;
		c.reverse();
		c.sort();
		if (not c.isSorted() || (c.take(2) != Array<bool>{ false, false })) { return false; }
		return ((Array<bool>{ false, true } <=> Array<bool>{ true, false }) < 0);
	}

	template <class T>
	void CheckConstructAndAssign()
	{
		using A = Array<T>;
		using C = typename A::container_type;
		const T v0 = static_cast<T>(0);
		const T v1 = static_cast<T>(1);

		const A sample{ v0, v1, v0 };
		const C raw{ v0, v1, v0 };

		CHECK(A{}.isEmpty());
		CHECK((A{ std::allocator<T>{} }.get_allocator()) == (std::allocator<T>{}));
		CHECK((A(sample)) == (sample));
		CHECK((A(A{ sample })) == (sample));
		CHECK((A(raw)) == (sample));
		CHECK((A(C{ raw })) == (sample));
		CHECK((A(3, v1)) == (A{ v1, v1, v1 }));
		CHECK((A(3)) == (A{ v0, v0, v0 }));
		CHECK((A(sample.begin(), sample.end())) == (sample));
		CHECK((A(sample, sample.get_allocator())) == (sample));
		CHECK((A(A{ sample }, sample.get_allocator())) == (sample));
		CHECK((A(raw, raw.get_allocator())) == (sample));
		CHECK((A(C{ raw }, raw.get_allocator())) == (sample));
		CHECK((A({ v0, v1, v0 }, sample.get_allocator())) == (sample));

		const std::array<T, 3> rangeInput{ v1, v0, v1 };
		CHECK((A(std::from_range, rangeInput)) == (A{ v1, v0, v1 }));

		size_t step = 0;
		const A fromGen0(3, Arg::generator = [&]() -> T { return static_cast<T>((step++) % 2); });
		CHECK((fromGen0) == (sample));
		const A fromGenIdx(3, Arg::generator = [](size_t i) -> T { return static_cast<T>(i % 2); });
		CHECK((fromGenIdx) == (sample));

		step = 0;
		CHECK((A::Generate(3, [&]() -> T { return static_cast<T>((step++) % 2); })) == (sample));
		CHECK((A::IndexedGenerate(3, [](size_t i) -> T { return static_cast<T>(i % 2); })) == (sample));

		const A reserved(Arg::reserve = 64);
		CHECK(reserved.empty());
		CHECK((reserved.capacity()) >= (size_t{ 64 }));

		A target;
		target = sample;
		CHECK((target) == (sample));
		target = A{ v1 };
		CHECK((target) == (A{ v1 }));
		target = raw;
		CHECK((target) == (sample));
		target = C{ v1, v0 };
		CHECK((target) == (A{ v1, v0 }));
		target = { v0, v1 };
		CHECK((target) == (A{ v0, v1 }));

		target.assign(2, v1);
		CHECK((target) == (A{ v1, v1 }));
		target.assign(sample.begin(), sample.end());
		CHECK((target) == (sample));
		target.assign({ v1, v0 });
		CHECK((target) == (A{ v1, v0 }));
		target.assign_range(rangeInput);
		CHECK((target) == (A{ v1, v0, v1 }));

		CHECK((target.getContainer().size()) == (size_t{ 3 }));
		const C movedContainer = std::move(target).getContainer();
		CHECK((movedContainer.size()) == (size_t{ 3 }));

		const Array<int32> converted = sample.template asArray<int32>();
		CHECK((converted) == (Array<int32>{ 0, 1, 0 }));
	}
}

TEST_CASE("Array.ConceptsAndCompileTime")
{
	CheckArrayCompileTimeContracts<Array<int32>>();
	CheckArrayCompileTimeContracts<Array<bool>>();

	static_assert(HasAsArray<IntArrayAdapter>);
	static_assert(HasAsArray<BoolArrayAdapter>);
	static_assert(not std::is_constructible_v<Array<String>, IntArrayAdapter>);
	static_assert(not std::is_assignable_v<Array<String>&, IntArrayAdapter>);

	// Array<bool> intentionally omits parallel ops, flatten, and sumF.
	static_assert(ArrayHasParallelOps<Array<int32>>);
	static_assert(not ArrayHasParallelOps<Array<bool>>);
	static_assert(ArrayHasFlatten<Array<Array<int32>>>);
	static_assert(not ArrayHasFlatten<Array<bool>>);
	static_assert(ArrayHasSumF<Array<double>>);
	static_assert(not ArrayHasSumF<Array<int32>>);
	static_assert(not ArrayHasSumF<Array<bool>>);

	// Element concept constraints
	static_assert(ArrayHasSizeBytes<Array<int32>>);
	static_assert(ArrayHasSizeBytes<Array<bool>>);
	static_assert(not ArrayHasSizeBytes<Array<String>>);
	static_assert(ArrayHasStableUnique<Array<int32>>);
	static_assert(ArrayHasStableUnique<Array<bool>>);
	static_assert(not ArrayHasStableUnique<Array<ArrayUnhashable>>);
	static_assert(ArrayHasLessSorting<Array<ArrayLessOnly>>);
	static_assert(not ArrayHasUniqueConsecutive<Array<ArrayLessOnly>>);
	static_assert(not ArrayHasSortAndUnique<Array<ArrayLessOnly>>);
	static_assert(ArrayHasJoin<Array<int32>>);
	static_assert(ArrayIsOstreamable<Array<int32>>);
	static_assert(not ArrayHasJoin<Array<ArrayTestRecord>>);
	static_assert(not ArrayIsOstreamable<Array<ArrayTestRecord>>);
	static_assert(not noexcept(std::declval<Array<ArrayThrowingEquality>&&>().uniqued_consecutive()));

	// Allocator-dependent swap/move-assign noexcept
	using NonPropInt = Array<int32, ArrayTestAllocator<int32, false, false>>;
	using PropInt = Array<int32, ArrayTestAllocator<int32, true, false>>;
	using NonPropBool = Array<bool, ArrayTestAllocator<bool, false, false>>;
	using PropBool = Array<bool, ArrayTestAllocator<bool, true, false>>;
	static_assert(not noexcept(std::declval<NonPropInt&>().swap(std::declval<NonPropInt&>())));
	static_assert(noexcept(std::declval<PropInt&>().swap(std::declval<PropInt&>())));
	static_assert(not noexcept(std::declval<NonPropBool&>().swap(std::declval<NonPropBool&>())));
	static_assert(noexcept(std::declval<PropBool&>().swap(std::declval<PropBool&>())));

	static_assert(CheckConstexprIntArray());
	static_assert(CheckConstexprBoolArray());
	CHECK(CheckConstexprIntArray());
	CHECK(CheckConstexprBoolArray());
}

TEST_CASE("Array.ConstructAssignAndFactory")
{
	CheckConstructAndAssign<int32>();
	CheckConstructAndAssign<bool>();

	// CTAD deduction guides & ToArray
	const std::array<int32, 3> arr{ 4, 5, 6 };
	auto dCount = Array(size_t{ 2 }, 7);
	static_assert(std::same_as<decltype(dCount), Array<int32>>);
	CHECK((dCount) == (Array<int32>{ 7, 7 }));

	auto dList = Array{ 1, 2, 3 };
	static_assert(std::same_as<decltype(dList), Array<int32>>);
	CHECK((dList.size()) == (size_t{ 3 }));

	auto dIter = Array(arr.begin(), arr.end());
	static_assert(std::same_as<decltype(dIter), Array<int32>>);
	CHECK((dIter) == (Array<int32>{ 4, 5, 6 }));

	auto dRange = Array(std::from_range, std::views::iota(1, 4));
	static_assert(std::same_as<decltype(dRange), Array<int32>>);
	CHECK((dRange) == (Array<int32>{ 1, 2, 3 }));

	auto dAsArray = Array(IntArrayAdapter{});
	static_assert(std::same_as<decltype(dAsArray), Array<int32>>);
	CHECK((dAsArray) == (Array<int32>{ 1, 2, 3 }));

	auto dBoolAsArray = Array(BoolArrayAdapter{});
	static_assert(std::same_as<decltype(dBoolAsArray), Array<bool>>);
	CHECK((dBoolAsArray) == (Array<bool>{ true, false, true }));

	CHECK((ToArray(std::views::iota(0, 4) | std::views::filter(IsEven))) == (Array<int32>{ 0, 2 }));
	CHECK((ToArray<std::ranges::iota_view<int32, int32>, double>(std::views::iota(1, 3))) == (Array<double>{ 1.0, 2.0 }));

	// HasAsArray lvalue/const/rvalue & move-only adapter assignment
	IntArrayAdapter intSource;
	Array<int32> assignedInt;
	assignedInt = intSource;
	CHECK((assignedInt) == (Array<int32>{ 1, 2, 3 }));
	assignedInt = std::as_const(intSource);
	CHECK((assignedInt) == (Array<int32>{ 1, 2, 3 }));
	assignedInt = IntArrayAdapter{};
	CHECK((assignedInt) == (Array<int32>{ 1, 2, 3 }));

	BoolArrayAdapter boolSource;
	Array<bool> assignedBool;
	assignedBool = boolSource;
	CHECK((assignedBool) == (Array<bool>{ true, false, true }));
	assignedBool = std::as_const(boolSource);
	CHECK((assignedBool) == (Array<bool>{ true, false, true }));
	assignedBool = BoolArrayAdapter{};
	CHECK((assignedBool) == (Array<bool>{ true, false, true }));

	struct MoveOnlyAdapter
	{
		Array<std::unique_ptr<int32>> values;
		Array<std::unique_ptr<int32>> asArray() && { return std::move(values); }
	};
	MoveOnlyAdapter movable;
	movable.values.push_back(std::make_unique<int32>(42));
	Array<std::unique_ptr<int32>> owned;
	owned = std::move(movable);
	REQUIRE((owned.size()) == (size_t{ 1 }));
	CHECK((*owned[0]) == (42));
}

TEST_CASE("Array.generator CTAD")
{
	static_assert(not CanDeduceArray<decltype(Arg::generator = 42)>);
	static_assert(not CanDeduceArray<decltype(Arg::generator([] {}))>);
	static_assert(not CanDeduceArray<decltype(Arg::generator([](int32, int32) { return 1; }))>);

	int32 calls = 0;
	const auto generated = Array(3, Arg::generator = [&calls] { return ++calls; });
	static_assert(std::same_as<decltype(generated), const Array<int32>>);
	CHECK(calls == 3);
	CHECK(generated == Array<int32>{ 1, 2, 3 });

	const auto sequence = Array(3, Arg::generator([n = 3]() mutable { return n--; }));
	static_assert(std::same_as<decltype(sequence), const Array<int32>>);
	CHECK(sequence == Array<int32>{ 3, 2, 1 });

	const auto flags = Array(3, Arg::generator = [](size_t i) { return (i == 1); });
	static_assert(std::same_as<decltype(flags), const Array<bool>>);
	CHECK(flags == Array<bool>{ false, true, false });

	ArrayAllocationState state;
	const ArrayTestAllocator<int32> alloc{ &state };
	const std::array<int32, 3> values{ 7, 8, 9 };
	const auto indexed = Array(3, Arg::generator([&values](size_t i) -> const int32& { return values[i]; }), alloc);
	static_assert(std::same_as<decltype(indexed), const Array<int32, ArrayTestAllocator<int32>>>);
	CHECK(indexed.get_allocator().state == &state);
	CHECK(std::ranges::equal(indexed, values));
}

TEST_CASE("Array.AllocatorAndExceptionContracts")
{
	ArrayAllocationState state;
	using A = Array<int32, ArrayTestAllocator<int32>>;
	const A a({ 3, 1, 2, 1 }, ArrayTestAllocator<int32>{ &state });
	const auto verify = [&state](const A& result) { CHECK((result.get_allocator().state) == (&state)); };

	verify(a.take(2));
	verify(a.drop(1));
	verify(a.tail(2));
	verify(a.take_while([](int32 x) { return (x > 1); }));
	verify(a.drop_while([](int32 x) { return (x > 1); }));
	verify(a.slice(1));
	verify(a.slice(1, 2));
	verify(a.filter(IsOdd));
	verify(a.sorted());
	verify(a.rsorted());
	verify(a.stable_sorted());
	verify(a.sorted_and_uniqued());
	verify(a.reversed());
	verify(a.rotated(1));
	verify(a.without(1));
	verify(a.without_at(0));
	verify(a.without_if(IsEven));
	verify(a.replaced(1, 5));
	verify(a.replaced_if(IsEven, 5));
	verify(a.values_at({ 3, 0 }));
	verify(a.stable_uniqued());
	verify(a.uniqued_consecutive());
	verify(a.choice(2));
	verify(a.shuffled());

	const auto chunks = a.chunk(3);
	static_assert(std::same_as<std::remove_cvref_t<decltype(chunks)>, Array<A>>);
	REQUIRE((chunks.size()) == (size_t{ 2 }));
	verify(chunks[0]);
	verify(chunks[1]);
	CHECK((chunks.flatten()) == (Array<int32>{ 3, 1, 2, 1 }));

	const auto groups = a.in_groups(2);
	REQUIRE((groups.size()) == (size_t{ 2 }));
	verify(groups[0]);
	verify(groups[1]);

	// Ordinary copy construction uses select_on_container_copy_construction.
	const A copied = a;
	CHECK((copied.get_allocator().state) == (nullptr));
	verify(A(Arg::reserve = 16, ArrayTestAllocator<int32>{ &state }));
	verify(A(3, Arg::generator = []() { return 1; }, ArrayTestAllocator<int32>{ &state }));
	verify(A(3, Arg::generator = [](size_t i) { return static_cast<int32>(i); }, ArrayTestAllocator<int32>{ &state }));
	verify(A::Generate(3, []() { return 1; }, ArrayTestAllocator<int32>{ &state }));
	verify(A::IndexedGenerate(3, [](size_t i) { return static_cast<int32>(i); }, ArrayTestAllocator<int32>{ &state }));

	using B = Array<bool, ArrayTestAllocator<bool>>;
	const B flags({ false, true, false, true }, ArrayTestAllocator<bool>{ &state });
	const auto verifyB = [&state](const B& result) { CHECK((result.get_allocator().state) == (&state)); };
	verifyB(flags.take(2));
	verifyB(flags.drop(1));
	verifyB(flags.tail(2));
	verifyB(flags.slice(1, 2));
	verifyB(flags.filter(Identity));
	verifyB(flags.without(false));
	verifyB(flags.without_at(0));
	verifyB(flags.without_if(Identity));
	verifyB(flags.replaced(false, true));
	verifyB(flags.replaced_if(Identity, false));
	verifyB(flags.sorted());
	verifyB(flags.rsorted());
	verifyB(flags.sorted_and_uniqued());
	verifyB(flags.stable_uniqued());
	verifyB(flags.uniqued_consecutive());
	verifyB(flags.chunk(2)[0]);
	verifyB(flags.in_groups(2)[0]);
	verifyB(B(Arg::reserve = 64, ArrayTestAllocator<bool>{ &state }));
	verifyB(B(3, Arg::generator = []() { return true; }, ArrayTestAllocator<bool>{ &state }));
	verifyB(B::IndexedGenerate(3, [](size_t i) { return ((i % 2) == 0); }, ArrayTestAllocator<bool>{ &state }));

	// Exception from const filter preserves input and leaks nothing.
	ArrayAllocationState leakState;
	{
		const A allocated({ 1, 2, 3, 4 }, ArrayTestAllocator<int32>{ &leakState });
		CHECK_THROWS_AS((void)allocated.filter([](int32 x)
		{
			if (x == 3) { throw std::runtime_error("predicate"); }
			return true;
		}), std::runtime_error);
		CHECK((allocated) == (A({ 1, 2, 3, 4 }, ArrayTestAllocator<int32>{ &leakState })));
	}
	CHECK((leakState.allocations) == (leakState.deallocations));
}
