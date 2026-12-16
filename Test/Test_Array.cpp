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
# include <array>
# include <memory_resource>
# include <optional>
# include <sstream>
# include <tuple>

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

	struct ArrayTestRecord
	{
		int32 value;
		bool selected;

		constexpr int32 doubled() const noexcept
		{
			return (value * 2);
		}

		constexpr void bump() noexcept
		{
			value += 10;
		}

		friend constexpr bool operator ==(const ArrayTestRecord&, const ArrayTestRecord&) = default;
	};

	struct ArrayLessOnly
	{
		int32 value;

		friend constexpr bool operator <(const ArrayLessOnly& a, const ArrayLessOnly& b) noexcept
		{
			return (a.value < b.value);
		}
	};

	struct ArrayConstructOnly
	{
		int32 value;

		ArrayConstructOnly() = delete;
		explicit ArrayConstructOnly(int32 v) noexcept : value(v) {}
		ArrayConstructOnly(ArrayConstructOnly&&) = default;
		ArrayConstructOnly(const ArrayConstructOnly&) = delete;
		ArrayConstructOnly& operator =(ArrayConstructOnly&&) = delete;
	};

	struct ArrayThrowingEquality
	{
		int32 value;

		friend bool operator ==(const ArrayThrowingEquality&, const ArrayThrowingEquality&)
		{
			throw std::runtime_error("comparison");
		}
	};

	struct ArrayUnhashable
	{
		int32 value;

		[[maybe_unused]]
		friend bool operator ==(const ArrayUnhashable&, const ArrayUnhashable&) = default;
	};

	struct ArrayAdlHash
	{
		int32 value;

		friend bool operator ==(const ArrayAdlHash&, const ArrayAdlHash&) = default;

		friend size_t hash_value(const ArrayAdlHash& v) noexcept
		{
			return static_cast<size_t>(v.value);
		}
	};

	struct ArrayConstIdRecord
	{
		const int id;

		friend bool operator ==(const ArrayConstIdRecord&, const ArrayConstIdRecord&) = default;

		friend size_t hash_value(const ArrayConstIdRecord& v) noexcept
		{
			return static_cast<size_t>(v.id);
		}
	};

	struct ArrayVoidAssignmentKey
	{
		int32 id;

		explicit ArrayVoidAssignmentKey(const int32 value) noexcept : id(value) {}
		ArrayVoidAssignmentKey(const ArrayVoidAssignmentKey&) = default;

		void operator =(const ArrayVoidAssignmentKey& other) noexcept
		{
			id = other.id;
		}

		friend bool operator ==(const ArrayVoidAssignmentKey&, const ArrayVoidAssignmentKey&) = default;

		friend size_t hash_value(const ArrayVoidAssignmentKey& key) noexcept
		{
			return static_cast<size_t>(key.id);
		}
	};

	struct ArrayCopyOnly
	{
		int32 value;

		explicit ArrayCopyOnly(const int32 v) noexcept : value(v) {}
		ArrayCopyOnly(const ArrayCopyOnly&) = default;
		ArrayCopyOnly(ArrayCopyOnly&&) = delete;
		ArrayCopyOnly& operator =(const ArrayCopyOnly&) = default;
		ArrayCopyOnly& operator =(ArrayCopyOnly&&) = delete;
	};

	struct BoolAccumulator
	{
		int32 count = 0;

		constexpr BoolAccumulator& operator +=(const bool v) noexcept
		{
			count += (v ? 10 : 1);
			return *this;
		}
	};

	struct BoolOrderAccumulator
	{
		String pattern;

		BoolOrderAccumulator& operator +=(const bool v)
		{
			pattern.push_back(v ? U'T' : U'F');
			return *this;
		}
	};

	struct ArrayAllocationState
	{
		size_t allocations = 0;
		size_t deallocations = 0;
		size_t intConstructions = 0;
	};

	template <class T, bool Propagate = false, bool AlwaysEqual = false>
	struct ArrayTestAllocator
	{
		using value_type = T;
		using propagate_on_container_move_assignment = std::bool_constant<Propagate>;
		using propagate_on_container_swap = std::bool_constant<Propagate>;
		using is_always_equal = std::bool_constant<AlwaysEqual>;
		template <class U>
		struct rebind { using other = ArrayTestAllocator<U, Propagate, AlwaysEqual>; };

		ArrayAllocationState* state = nullptr;

		ArrayTestAllocator() = default;
		explicit ArrayTestAllocator(ArrayAllocationState* s) noexcept : state(s) {}

		template <class U>
		ArrayTestAllocator(const ArrayTestAllocator<U, Propagate, AlwaysEqual>& a) noexcept : state(a.state) {}

		T* allocate(const size_t n)
		{
			if (state)
			{
				++state->allocations;
			}
			return std::allocator<T>{}.allocate(n);
		}

		void deallocate(T* const ptr, const size_t n) noexcept
		{
			if (state)
			{
				++state->deallocations;
			}
			std::allocator<T>{}.deallocate(ptr, n);
		}

		template <class... Args>
		void construct(int32* ptr, Args&&... args)
		{
			std::construct_at(ptr, std::forward<Args>(args)...);
			if (state)
			{
				++state->intConstructions;
			}
		}

		// Ordinary copy construction intentionally resets state to verify select_on_container_copy_construction.
		ArrayTestAllocator select_on_container_copy_construction() const noexcept
		{
			return {};
		}

		template <class U>
		bool operator ==(const ArrayTestAllocator<U, Propagate, AlwaysEqual>& a) const noexcept
		{
			return (AlwaysEqual || (state == a.state));
		}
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

	template <class T>
	void CheckAccessIteratorsAndCapacity()
	{
		using A = Array<T>;
		const T v0 = static_cast<T>(0);
		const T v1 = static_cast<T>(1);

		A a{ v0, v1, v0, v1 };
		CHECK_FALSE(a.empty());
		CHECK_FALSE(a.isEmpty());
		CHECK(static_cast<bool>(a));
		CHECK_FALSE(static_cast<bool>(A{}));
		CHECK((a.size()) == (size_t{ 4 }));
		CHECK((a.ssize()) == (isize{ 4 }));
		CHECK((a.size_bytes()) == (sizeof(T) * 4));
		CHECK((a.max_size()) > (size_t{ 1000 }));

		CHECK((a.front()) == (v0));
		CHECK((a.back()) == (v1));
		CHECK((std::as_const(a).front()) == (v0));
		CHECK((std::as_const(a).back()) == (v1));
		CHECK((A{ v1, v0 }.front()) == (v1));
		CHECK((A{ v1, v0 }.back()) == (v0));

		a[0] = v1;
		CHECK((a[0]) == (v1));
		CHECK((std::as_const(a)[1]) == (v1));
		CHECK((A{ v0, v1 }[1]) == (v1));

		a.at(0) = v0;
		CHECK((std::as_const(a).at(0)) == (v0));
		CHECK((A{ v0, v1 }.at(1)) == (v1));
		CHECK_THROWS_AS((void)a.at(4), std::out_of_range);
		CHECK_THROWS_AS((void)std::as_const(a).at(4), std::out_of_range);
		CHECK_THROWS_AS((void)A{ v0 }.at(1), std::out_of_range);

		REQUIRE((a.get_if(2)) == (a.data() + 2));
		*a.get_if(2) = v1;
		CHECK((std::as_const(a).get_if(2)) == (a.data() + 2));
		CHECK((a.get_if(4)) == (nullptr));
		CHECK((std::as_const(a).get_if(std::numeric_limits<size_t>::max())) == (nullptr));
		a[2] = v0;

		CHECK((a.fetch(1, v0)) == (v1));
		CHECK((a.fetch(99, v1)) == (v1));
		CHECK(a.indexInBounds(3));
		CHECK_FALSE(a.indexInBounds(4));

		CHECK((a.values_at({ 3, 0, 1 })) == (A{ v1, v0, v1 }));
		CHECK(a.values_at({}).empty());
		CHECK_THROWS_AS((void)a.values_at({ 4 }), std::out_of_range);

		// Iterators (forward, const, reverse)
		CHECK((std::distance(a.begin(), a.end())) == (4));
		CHECK((std::distance(a.cbegin(), a.cend())) == (4));
		CHECK((*a.rbegin()) == (v1));
		CHECK((*(a.rend() - 1)) == (v0));
		CHECK((*a.crbegin()) == (v1));
		CHECK((*(a.crend() - 1)) == (v0));

		// Spans and views
		auto sub = a.subspan(1, 2);
		CHECK((sub.size()) == (size_t{ 2 }));
		CHECK((sub[0]) == (v1));
		CHECK((std::as_const(a).subspan(1, 2)[1]) == (v0));

		CHECK((a.head_span(2).size()) == (size_t{ 2 }));
		CHECK((std::as_const(a).head_span(99).size()) == (size_t{ 4 }));
		CHECK((a.tail_span(2)[0]) == (v0));
		CHECK((std::as_const(a).tail_span(99).size()) == (size_t{ 4 }));

		CHECK((ToArray(a.head_view(2))) == (A{ v0, v1 }));
		CHECK((ToArray(std::as_const(a).head_view(2))) == (A{ v0, v1 }));
		CHECK((ToArray(A{ a }.head_view(2))) == (A{ v0, v1 }));
		CHECK((ToArray(a.tail_view(2))) == (A{ v0, v1 }));
		CHECK((ToArray(std::as_const(a).tail_view(99))) == (a));
		CHECK((ToArray(A{ a }.tail_view(2))) == (A{ v0, v1 }));
		CHECK((ToArray(a.reverse_view())) == (A{ v1, v0, v1, v0 }));
		CHECK((ToArray(std::as_const(a).reverse_view())) == (A{ v1, v0, v1, v0 }));
		CHECK((ToArray(A{ a }.reverse_view())) == (A{ v1, v0, v1, v0 }));

		// Capacity, fill, swap, clear, release
		a.reserve(128);
		const size_t cap = a.capacity();
		CHECK((cap) >= (size_t{ 128 }));
		a.fill(v1);
		CHECK((a) == (A(4, v1)));
		CHECK((A(2, v0).fill(v1)) == (A(2, v1)));

		A other{ v0 };
		a.swap(other);
		CHECK((a) == (A{ v0 }));
		CHECK((other) == (A(4, v1)));
		swap(a, other);
		CHECK((a) == (A(4, v1)));

		a.shrink_to_fit();
		CHECK((a.size()) == (size_t{ 4 }));
		const size_t capAfterShrink = a.capacity();
		a.clear();
		CHECK(a.empty());
		CHECK((a.capacity()) == (capAfterShrink));
		a.reserve(128);
		a.release();
		CHECK(a.empty());
	}

	template <class T>
	void CheckModifiersAndErase()
	{
		using A = Array<T>;
		const T v0 = static_cast<T>(0);
		const T v1 = static_cast<T>(1);

		A a;
		a.push_back(v1);
		T movable = v0;
		a.push_back(std::move(movable));
		CHECK((a.emplace_back(v1)) == (v1));
		a.push_front(v1);
		movable = v0;
		a.push_front(std::move(movable));
		CHECK((a.emplace_front(v0)) == (v0));
		// a == { v0, v0, v1, v1, v0, v1 }
		CHECK((a) == (A{ v0, v0, v1, v1, v0, v1 }));

		a.pop_back();
		a.pop_front();
		CHECK((a) == (A{ v0, v1, v1, v0 }));
		a.pop_front_N(2);
		CHECK((a) == (A{ v1, v0 }));
		a.pop_back_N(1);
		CHECK((a) == (A{ v1 }));
		a.pop_back_N(100);
		CHECK(a.empty());
		a.append({ v0, v1 });
		a.pop_front_N(100);
		CHECK(a.empty());

		a << v0 << v1;
		CHECK((a) == (A{ v0, v1 }));
		CHECK(((A{ v1 } << v0 << v1)) == (A{ v1, v0, v1 }));

		// insert / insert_range / emplace / append / append_range / resize
		auto it = a.insert(a.begin() + 1, v1);
		CHECK((*it) == (v1));
		it = a.insert(a.begin(), 2, v0);
		CHECK((it) == (a.begin()));
		const std::array<T, 2> pair{ v1, v0 };
		a.insert(a.end(), pair.begin(), pair.end());
		a.insert(a.begin(), { v1 });
		it = a.insert_range(a.begin() + 1, pair);
		CHECK((*it) == (v1));
		it = a.emplace(a.end(), v0);
		CHECK((*it) == (v0));

		a.clear();
		a.append(A{ v0, v1 });
		const A tail{ v1, v0 };
		a.append(tail);
		a.append(pair.begin(), pair.end());
		a.append({ v0 });
		a.append(2, v1);
		a.append_range(pair);
		CHECK((a.size()) == (size_t{ 11 }));

		A self{ v0, v1 };
		self.append(self);
		CHECK((self) == (A{ v0, v1, v0, v1 }));
		self.append(std::move(self));
		CHECK((self) == (A{ v0, v1, v0, v1 }));

		self.resize(2);
		CHECK((self) == (A{ v0, v1 }));
		self.resize(4, v1);
		CHECK((self) == (A{ v0, v1, v1, v1 }));
		self.resize(5);
		CHECK((self) == (A{ v0, v1, v1, v1, v0 }));

		// erase / erase_at / erase_at_unstable
		it = self.erase(self.begin() + 1);
		CHECK((it) == (self.begin() + 1));
		it = self.erase(self.begin() + 1, self.begin() + 3);
		CHECK((self) == (A{ v0, v0 }));

		A ea{ v0, v1, v0 };
		ea.erase_at(1);
		CHECK((ea) == (A{ v0, v0 }));
		CHECK((A{ v0, v1, v0 }.erase_at(0)) == (A{ v1, v0 }));
		CHECK_THROWS_AS(ea.erase_at(2), std::out_of_range);

		A eu{ v0, v1, v0, v1 };
		eu.erase_at_unstable(0);
		CHECK((eu) == (A{ v1, v1, v0 }));
		eu.erase_at_unstable(2);
		CHECK((eu) == (A{ v1, v1 }));
		CHECK((A{ v0, v1, v0 }.erase_at_unstable(0)) == (A{ v0, v1 }));
		CHECK_THROWS_AS(eu.erase_at_unstable(2), std::out_of_range);

		// All 8 value/predicate erase variants
		{
			A x{ v0, v1, v0, v1, v0 };
			CHECK((x.erase_all(v0)) == (size_t{ 3 }));
			CHECK((x) == (A{ v1, v1 }));
			CHECK((x.erase_all(v0)) == (size_t{ 0 }));
		}
		{
			A x{ v0, v1, v0, v1, v0 };
			CHECK((x.erase_all_unstable(v0)) == (size_t{ 3 }));
			CHECK((x) == (A{ v1, v1 }));
			CHECK((x.erase_all_unstable(v0)) == (size_t{ 0 }));
		}
		{
			A x{ v0, v1, v0, v1 };
			CHECK(x.erase_first(v1));
			CHECK((x) == (A{ v0, v0, v1 }));
			CHECK(x.erase_first(v1));
			CHECK((x) == (A{ v0, v0 }));
			CHECK_FALSE(x.erase_first(v1));
		}
		{
			A x{ v0, v1, v0, v1 };
			CHECK(x.erase_first_unstable(v0));
			CHECK((x) == (A{ v1, v1, v0 }));
			CHECK(x.erase_first_unstable(v0));
			CHECK((x) == (A{ v1, v1 }));
			CHECK_FALSE(x.erase_first_unstable(v0));
		}
		const auto isV1 = [](const T v) { return (v == static_cast<T>(1)); };
		{
			A x{ v1, v0, v1, v0, v1 };
			CHECK((x.erase_all_if(isV1)) == (size_t{ 3 }));
			CHECK((x) == (A{ v0, v0 }));
			CHECK((x.erase_all_if(isV1)) == (size_t{ 0 }));
		}
		{
			A x{ v1, v0, v1, v0, v1 };
			CHECK((x.erase_all_if_unstable(isV1)) == (size_t{ 3 }));
			CHECK((x) == (A{ v0, v0 }));
			CHECK((x.erase_all_if_unstable(isV1)) == (size_t{ 0 }));
		}
		{
			A x{ v0, v1, v0, v1 };
			CHECK(x.erase_first_if(isV1));
			CHECK((x) == (A{ v0, v0, v1 }));
			CHECK(x.erase_first_if(isV1));
			CHECK_FALSE(x.erase_first_if(isV1));
		}
		{
			A x{ v1, v0, v0, v1 };
			CHECK(x.erase_first_if_unstable(isV1));
			CHECK((x) == (A{ v1, v0, v0 }));
			CHECK(x.erase_first_if_unstable(isV1));
			CHECK((x) == (A{ v0, v0 }));
			CHECK_FALSE(x.erase_first_if_unstable(isV1));
		}
	}

	template <class T>
	void CheckQueriesIterationAndFormatting()
	{
		using A = Array<T>;
		const T v0 = static_cast<T>(0);
		const T v1 = static_cast<T>(1);
		const auto isV1 = [](const T v) { return (v == static_cast<T>(1)); };

		const A empty;
		CHECK(empty.all(isV1));
		CHECK_FALSE(empty.any(isV1));
		CHECK(empty.none(isV1));

		const A mixed{ v0, v1, v1 };
		CHECK_FALSE(mixed.all(isV1));
		CHECK(mixed.any(isV1));
		CHECK_FALSE(mixed.none(isV1));
		CHECK(A{ v1, v1 }.all(isV1));
		CHECK(A{ v0, v0 }.none(isV1));

		CHECK(mixed.contains(v1));
		CHECK_FALSE(empty.contains(v1));
		CHECK(mixed.contains_if(isV1));
		CHECK_FALSE(A{ v0 }.contains_if(isV1));

		CHECK((mixed.count(v1)) == (2));
		CHECK((mixed.count_if(isV1)) == (2));
		CHECK((mixed.indexOf(v1)) == (Optional<size_t>{ 1 }));
		CHECK((empty.indexOf(v1)) == (none));
		CHECK((mixed.indexOf_if(isV1)) == (Optional<size_t>{ 1 }));
		CHECK((A{ v0 }.indexOf_if(isV1)) == (none));

		A mutableArr{ v0, v1, v0 };
		REQUIRE((mutableArr.find_if(isV1)) == (&mutableArr[1]));
		*mutableArr.find_if(isV1) = v0;
		CHECK((std::as_const(mutableArr).find_if(isV1)) == (nullptr));

		// each / each_index / each_sindex / reverse_each / operator >>
		A visited{ v0, v1, v0 };
		size_t indexSum = 0;
		visited.each([&](T& x) { x = static_cast<T>(not static_cast<bool>(x)); });
		CHECK((visited) == (A{ v1, v0, v1 }));
		std::as_const(visited).each([&](const T x) { indexSum += static_cast<size_t>(x); });
		CHECK((indexSum) == (size_t{ 2 }));

		Array<size_t> uIndices;
		visited.each_index([&](const size_t i, T& x) { uIndices.push_back(i); x = v0; });
		CHECK((uIndices) == (Array<size_t>{ 0, 1, 2 }));
		uIndices.clear();
		std::as_const(visited).each_index([&](const size_t i, const T) { uIndices.push_back(i); });
		CHECK((uIndices) == (Array<size_t>{ 0, 1, 2 }));

		Array<isize> sIndices;
		visited.each_sindex([&](const isize i, T& x) { sIndices.push_back(i); x = static_cast<T>(i % 2); });
		CHECK((sIndices) == (Array<isize>{ 0, 1, 2 }));
		sIndices.clear();
		std::as_const(visited).each_sindex([&](const isize i, const T) { sIndices.push_back(i); });
		CHECK((sIndices) == (Array<isize>{ 0, 1, 2 }));

		Array<int32> revOrder;
		A revTarget{ v0, v1, v1 };
		std::as_const(revTarget).reverse_each([&](const T x) { revOrder.push_back(static_cast<int32>(x)); });
		CHECK((revOrder) == (Array<int32>{ 1, 1, 0 }));
		revOrder.clear();
		revTarget.reverse_each([&](T& x) { revOrder.push_back(static_cast<int32>(x)); x = v0; });
		CHECK((revOrder) == (Array<int32>{ 1, 1, 0 }));
		CHECK((revTarget) == (A{ v0, v0, v0 }));

		int32 pipeAcc = 0;
		mixed >> [&](const T x) { pipeAcc += (static_cast<int32>(x) + 1); };
		CHECK((pipeAcc) == (5));
		const Array<int32> mapped = (mixed >> [](const T x) { return (static_cast<int32>(x) + 10); });
		CHECK((mapped) == (Array<int32>{ 10, 11, 11 }));

		CHECK((mixed.fold_left(int32{ 10 }, [](const int32 acc, const T x) { return (acc + static_cast<int32>(x)); })) == (12));
		CHECK((mixed.sum()) == (static_cast<decltype(mixed.sum())>(2)));
		CHECK((mixed.template sum<double>()) == (2.0));

		// join / Format / ostream << / comparisons
		CHECK((empty.join(U"-", U"[", U"]")) == (U"[]"));
		const String expectedElem0 = Format(v0);
		const String expectedElem1 = Format(v1);
		CHECK((A{ v1 }.join(U"-", U"[", U"]")) == (U"[" + expectedElem1 + U"]"));
		CHECK((A{ v0, v1 }.join()) == (expectedElem0 + U", " + expectedElem1));
		CHECK((A{ v0, v1 }.join(U"/", U"(", U")")) == (U"(" + expectedElem0 + U"/" + expectedElem1 + U")"));

		std::ostringstream oss;
		oss << A{ v0, v1 };
		CHECK((Unicode::FromUTF8(oss.str())) == (Format(A{ v0, v1 })));

		std::wostringstream wss;
		wss << A{ v0, v1 };
		CHECK((Unicode::FromWstring(wss.str())) == (Format(A{ v0, v1 })));

		std::basic_ostringstream<char32> u32ss;
		u32ss << A{ v0, v1 };
		CHECK((String{ u32ss.str() }) == (Format(A{ v0, v1 })));

		CHECK((A{ v0, v1 }) == (A{ v0, v1 }));
		CHECK((A{ v0, v1 }) != (A{ v0, v0 }));
		CHECK(((A{ v0, v0 } <=> A{ v0, v1 }) < 0));
		CHECK(((A{ v0 } <=> A{ v0, v0 }) < 0));
		CHECK(((A{ v1, v0 } <=> A{ v0, v1 }) > 0));
	}

	template <class T>
	void CheckSlicingFilteringAndStorageReuse()
	{
		using A = Array<T>;
		const T v0 = static_cast<T>(0);
		const T v1 = static_cast<T>(1);
		const auto isV0 = [](const T v) { return (v == static_cast<T>(0)); };
		const auto isV1 = [](const T v) { return (v == static_cast<T>(1)); };

		// Use 128 elements so Array<bool>'s basic_string storage is guaranteed heap-allocated (above SSO).
		A base(128, v0);
		for (size_t i = 0; i < base.size(); ++i)
		{
			base[i] = static_cast<T>((i % 3) != 0);
		}

		// Verify lvalue vs rvalue equivalence and exact buffer pointer reuse on rvalues.
		const auto checkReuse = [&](auto op)
		{
			A copyForRvalue = base;
			const T* const originalPtr = copyForRvalue.data();
			const A fromLvalue = op(std::as_const(base));
			const A fromRvalue = op(std::move(copyForRvalue));
			CHECK((fromRvalue) == (fromLvalue));
			CHECK((fromRvalue.data()) == (originalPtr));
		};

		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).take(65); });
		checkReuse([&](auto&& arr) { return std::forward<decltype(arr)>(arr).take_while(isV0); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).drop(17); });
		checkReuse([&](auto&& arr) { return std::forward<decltype(arr)>(arr).drop_while(isV0); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).tail(50); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).slice(10); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).slice(10, 60); });
		checkReuse([&](auto&& arr) { return std::forward<decltype(arr)>(arr).filter(isV1); });
		checkReuse([&](auto&& arr) { return std::forward<decltype(arr)>(arr).without(v0); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).without_at(5); });
		checkReuse([&](auto&& arr) { return std::forward<decltype(arr)>(arr).without_if(isV0); });
		checkReuse([&](auto&& arr) { return std::forward<decltype(arr)>(arr).replaced(v0, v1); });
		checkReuse([&](auto&& arr) { return std::forward<decltype(arr)>(arr).replaced_if(isV0, v1); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).reversed(); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).rotated(19); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).sorted(); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).rsorted(); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).stable_sorted(); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).sorted_and_uniqued(); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).stable_uniqued(); });
		checkReuse([](auto&& arr) { return std::forward<decltype(arr)>(arr).uniqued_consecutive(); });

		// In-place & rvalue replace / replace_if (including move-only predicate)
		A rep{ v0, v1, v0 };
		CHECK((&rep.replace(v0, v1)) == (&rep));
		CHECK((rep) == (A{ v1, v1, v1 }));
		CHECK((A{ v0, v1 }.replace(v1, v1)) == (A{ v0, v1 }));

		A repIf{ v0, v1, v0 };
		CHECK((&repIf.replace_if([guard = std::make_unique<T>(v0)](const T x) { return (x == *guard); }, v1)) == (&repIf));
		CHECK((repIf) == (A{ v1, v1, v1 }));
		CHECK((A{ v0, v1, v0 }.replace_if([guard = std::make_unique<T>(v1)](const T x) { return (x == *guard); }, v0)) == (A{ v0, v0, v0 }));
		CHECK((A{ v0, v1, v0 }.replaced_if([guard = std::make_unique<T>(v0)](const T x) { return (x == *guard); }, v1)) == (A{ v1, v1, v1 }));

		// Boundary & exception checks for slice / without_at / rotate
		const A small{ v0, v1, v0 };
		CHECK(small.slice(3).empty());
		CHECK(A{ small }.slice(3).empty());
		CHECK(small.slice(3, 0).empty());
		CHECK_THROWS_AS((void)small.slice(4), std::out_of_range);
		CHECK_THROWS_AS((void)A{ small }.slice(4), std::out_of_range);
		CHECK_THROWS_AS((void)small.slice(2, 2), std::out_of_range);
		CHECK_THROWS_AS((void)A{ small }.slice(2, 2), std::out_of_range);
		CHECK_THROWS_AS((void)small.slice(1, std::numeric_limits<size_t>::max()), std::out_of_range);
		CHECK_THROWS_AS((void)small.without_at(3), std::out_of_range);
		CHECK_THROWS_AS((void)A{ small }.without_at(3), std::out_of_range);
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

TEST_CASE("Array.AccessIteratorsAndCapacity")
{
	CheckAccessIteratorsAndCapacity<int32>();
	CheckAccessIteratorsAndCapacity<bool>();
}

TEST_CASE("Array.ModifiersAndErase")
{
	CheckModifiersAndErase<int32>();
	CheckModifiersAndErase<bool>();
}

TEST_CASE("Array.QueriesIterationAndFormatting")
{
	CheckQueriesIterationAndFormatting<int32>();
	CheckQueriesIterationAndFormatting<bool>();

	// Array<bool>-specific default Identity queries & custom sum<ResultType>
	CHECK(Array<bool>{}.all());
	CHECK_FALSE(Array<bool>{}.any());
	CHECK(Array<bool>{}.none());
	CHECK(Array<bool>{ true, true }.all());
	CHECK_FALSE(Array<bool>{ true, false }.all());
	CHECK(Array<bool>{ false, true }.any());
	CHECK(Array<bool>{ false, false }.none());

	const Array<bool> flags{ true, false, true, true };
	static_assert(std::same_as<decltype(flags.sum()), isize>);
	CHECK((flags.sum()) == (isize{ 3 }));
	CHECK((flags.sum<size_t>()) == (size_t{ 3 }));
	CHECK((flags.sum<double>()) == (3.0));
	CHECK((flags.sum<BoolAccumulator>().count) == (31));
	CHECK((flags.sum<BoolOrderAccumulator>().pattern) == (U"TFTT"));
	CHECK((Array<bool>{ false, true, false }.sum<BoolOrderAccumulator>().pattern) == (U"FTF"));
	CHECK(Array<bool>{}.sum<BoolOrderAccumulator>().pattern.empty());

	// Array<T>::sum<ResultType> & sumF Kahan summation precision
	const Array<int32> bigInts{ 2'000'000'000, 2'000'000'000 };
	CHECK((bigInts.sum<int64>()) == (4'000'000'000LL));

	Array<double> cancel{ 1.0e16 };
	cancel.append(1000, 1.0);
	cancel.push_back(-1.0e16);
	CHECK((cancel.sumF()) == (1000.0));
}

TEST_CASE("Array.SlicingFilteringAndStorageReuse")
{
	CheckSlicingFilteringAndStorageReuse<int32>();
	CheckSlicingFilteringAndStorageReuse<bool>();

	// Move-only storage reuse and non-move-assignable slice/tail fallback
	Array<std::unique_ptr<int32>> ptrs;
	ptrs.reserve(16);
	for (int32 i = 0; i < 6; ++i)
	{
		ptrs.push_back(std::make_unique<int32>(i));
	}
	const auto* const storage = ptrs.data();
	ptrs = std::move(ptrs).filter([](const auto& p) { return ((*p % 2) == 0); }); // {0, 2, 4}
	CHECK((ptrs.data()) == (storage));
	const auto* const lastPointee = ptrs.back().get();
	ptrs = std::move(ptrs).slice(1, 2); // {2, 4}
	CHECK((ptrs.data()) == (storage));
	CHECK((*ptrs[0]) == (2));
	ptrs = std::move(ptrs).tail(1); // {4}
	CHECK((ptrs.data()) == (storage));
	CHECK((ptrs[0].get()) == (lastPointee));
	CHECK((*ptrs[0]) == (4));

	Array<ArrayConstructOnly> constructOnly;
	constructOnly.emplace_back(10);
	constructOnly.emplace_back(20);
	constructOnly.emplace_back(30);
	CHECK((std::move(constructOnly).slice(1, 2).front().value) == (20));

	Array<ArrayConstructOnly> constructOnly2;
	constructOnly2.emplace_back(10);
	constructOnly2.emplace_back(20);
	CHECK((std::move(constructOnly2).tail(1).front().value) == (20));

	for (const bool useTail : { false, true })
	{
		CAPTURE(useTail);
		const auto keepSecond = [useTail](auto& rows)
		{
			return (useTail ? std::move(rows).tail(1) : std::move(rows).slice(1, 1));
		};

		int x = 1, y = 2;
		Array<std::tuple<int&>> rows{ std::tie(x), std::tie(y) };
		const auto result = keepSecond(rows);
		CHECK((x) == (1));
		CHECK((y) == (2));
		REQUIRE((result.size()) == (size_t{ 1 }));
		CHECK((std::addressof(std::get<0>(result[0]))) == (std::addressof(y)));

		int first = 3, second = 7;
		Array<std::optional<std::tuple<int&>>> wrapped{ std::tie(first), std::tie(second) };
		const auto selected = keepSecond(wrapped);
		REQUIRE((selected.size()) == (size_t{ 1 }));
		REQUIRE(selected[0].has_value());
		CHECK((std::addressof(std::get<0>(*selected[0]))) == (std::addressof(second)));
		CHECK((first) == (3));
		CHECK((second) == (7));

		std::default_delete<int> firstDeleter, secondDeleter;
		Array<std::unique_ptr<int, std::default_delete<int>&>> owners;
		owners.emplace_back(nullptr, firstDeleter);
		owners.emplace_back(nullptr, secondDeleter);
		const auto keptOwner = keepSecond(owners);
		REQUIRE((keptOwner.size()) == (size_t{ 1 }));
		CHECK((std::addressof(keptOwner[0].get_deleter())) == (&secondDeleter));

		std::pmr::monotonic_buffer_resource firstResource, secondResource;
		Array<std::pmr::string> strings;
		strings.emplace_back("a", &firstResource);
		strings.emplace_back(256, 'b', &secondResource);
		const auto keptString = keepSecond(strings);
		REQUIRE((keptString.size()) == (size_t{ 1 }));
		CHECK((keptString[0].get_allocator().resource()) == (&secondResource));
		CHECK((keptString[0]) == (std::pmr::string(256, 'b')));

		Array<std::array<float, 4096>> frames(2);
		frames[1].back() = 7.0f;
		const auto keptFrame = keepSecond(frames);
		REQUIRE((keptFrame.size()) == (size_t{ 1 }));
		CHECK((keptFrame[0].back()) == (7.0f));

		ArrayAllocationState state;
		using TrackedInts = Array<int32, ArrayTestAllocator<int32>>;
		TrackedInts tracked({ 10, 20 }, ArrayTestAllocator<int32>{ &state });
		state.intConstructions = 0;
		const auto kept = keepSecond(tracked);
		CHECK((kept) == (TrackedInts{ 20 }));
		CHECK((state.intConstructions) == (size_t{ 1 }));
	}
	{
		int x = 1, y = 2;
		Array<std::pair<int&, int>> rows;
		rows.emplace_back(x, 10);
		rows.emplace_back(y, 20);
		const auto result = std::move(rows).slice(1, 1);
		CHECK((x) == (1));
		CHECK((y) == (2));
		REQUIRE((result.size()) == (size_t{ 1 }));
		CHECK((std::addressof(result[0].first)) == (std::addressof(y)));
		CHECK((result[0].second) == (20));
	}

	const auto checkMoveOnlyPredicate = []<class T>(Array<T> values, const T target, const Array<T>& expected)
	{
		const auto matching = [target]()
		{
			return [owned = std::make_unique<T>(target)](const T v) { return (v == *owned); };
		};
		const auto removed = (values.size() - expected.size());
		CHECK((Array{ values }.without_if(matching())) == (expected));
		CHECK((values.erase_all_if(matching())) == (removed));
		CHECK((values) == (expected));
	};
	checkMoveOnlyPredicate(Array<bool>{ true, false, true }, true, Array<bool>{ false });
	checkMoveOnlyPredicate(Array<int32>{ 1, 2, 3, 2 }, 2, Array<int32>{ 1, 3 });
}

TEST_CASE("Array.OrderUniqueGroupingAndMemberPointers")
{
	// reverse / rotate / partition / stable_partition
	Array<int32> a{ 1, 2, 3, 4, 5 };
	CHECK((a.rotated(2)) == (Array<int32>{ 3, 4, 5, 1, 2 }));
	CHECK((Array<int32>{ a }.rotate(0)) == (a));
	CHECK((Array<int32>{ a }.rotate(5)) == (a));
	CHECK_THROWS_AS((void)a.rotated(6), std::out_of_range);
	CHECK_THROWS_AS(((void)Array<bool>{ true, false }.rotated(3)), std::out_of_range);

	const auto partIt = a.stable_partition(IsEven);
	CHECK((partIt - a.begin()) == (2));
	CHECK((a) == (Array<int32>{ 2, 4, 1, 3, 5 }));
	CHECK((a.partition([](int32) { return true; })) == (a.end()));
	CHECK((a.partition([](int32) { return false; })) == (a.begin()));

	Array<bool> bp{ false, true, false, true };
	CHECK((bp.stable_partition(Identity) - bp.begin()) == (2));
	CHECK((bp) == (Array<bool>{ true, true, false, false }));

	// sort / rsort / stable_sort / sort_by / stable_sort_by
	Array<int32> s{ 3, 1, 4, 1, 2 };
	CHECK_FALSE(s.isSorted());
	s.rsort();
	CHECK((s) == (Array<int32>{ 4, 3, 2, 1, 1 }));
	s.stable_sort();
	CHECK(s.isSorted());
	CHECK((s) == (Array<int32>{ 1, 1, 2, 3, 4 }));

	Array<ArrayLessOnly> lessOnly{ { 3 }, { 1 }, { 2 }, { 1 } };
	CHECK_FALSE(lessOnly.isSorted());
	lessOnly.sort();
	CHECK(lessOnly.isSorted());
	CHECK((lessOnly.rsorted().map(&ArrayLessOnly::value)) == (Array<int32>{ 3, 2, 1, 1 }));

	Array<ArrayTestRecord> records{ { 2, false }, { 1, true }, { 2, true }, { 1, false } };
	records.stable_sort_by([](const auto& x, const auto& y) { return (x.value < y.value); });
	CHECK((records) == (Array<ArrayTestRecord>{ { 1, true }, { 1, false }, { 2, false }, { 2, true } }));
	CHECK((records.sorted_by([](const auto& x, const auto& y) { return (x.value > y.value); }).front().value) == (2));

	Array<bool> bs{ true, false, true, false };
	bs.rsort();
	CHECK((bs) == (Array<bool>{ true, true, false, false }));
	bs.stable_sort();
	CHECK((bs) == (Array<bool>{ false, false, true, true }));
	CHECK((Array<bool>{ true, false, true }.stable_sorted_by([](bool, bool) { return false; })) == (Array<bool>{ true, false, true }));
	CHECK((Array<bool>{ false, true, false }.sort_by(std::greater<>{})) == (Array<bool>{ true, false, false }));

	// sort_and_unique / stable_unique / unique_consecutive
	CHECK((Array<int32>{ 3, 1, 3, 2, 1 }.sort_and_unique()) == (Array<int32>{ 1, 2, 3 }));
	CHECK((Array<int32>{ 3, 1, 3, 2, 1 }.stable_unique()) == (Array<int32>{ 3, 1, 2 }));
	CHECK((Array<int32>{ 3, 1, 3, 2, 1 }.stable_uniqued()) == (Array<int32>{ 3, 1, 2 }));
	Array<int32> uc{ 1, 1, 2, 2, 1, 1 };
	uc.unique_consecutive();
	CHECK((uc) == (Array<int32>{ 1, 2, 1 }));
	CHECK((Array<ArrayAdlHash>{ { 2 }, { 1 }, { 2 } }.stable_unique().map(&ArrayAdlHash::value)) == (Array<int32>{ 2, 1 }));
	CHECK_THROWS_AS((void)(Array<ArrayThrowingEquality>{ { 1 }, { 1 } }.uniqued_consecutive()), std::runtime_error);

	Array<ArrayVoidAssignmentKey> keys;
	for (const int32 id : { 2, 1, 2 }) { keys.emplace_back(id); }
	CHECK((std::move(keys).stable_uniqued().map(&ArrayVoidAssignmentKey::id)) == (Array<int32>{ 2, 1 }));

	{
		std::pmr::monotonic_buffer_resource resource;
		Array<std::pmr::string> words;
		for (const auto word : { "x", "x", "y" }) { words.emplace_back(word, &resource); }
		const auto expected = words.stable_uniqued();
		const auto actual = std::move(words).stable_uniqued();
		REQUIRE((actual) == (expected));
		REQUIRE((actual.size()) == (size_t{ 2 }));
		CHECK((actual[1].get_allocator()) == (expected[1].get_allocator()));
	}

	// Non-assignable element type on rvalue stable_uniqued() preserves order and allocator.
	{
		Array<ArrayConstIdRecord> constIdRecords{ { 2 }, { 1 }, { 2 } };
		const auto uniqueRecords = std::move(constIdRecords).stable_uniqued();
		REQUIRE((uniqueRecords.size()) == (size_t{ 2 }));
		CHECK((uniqueRecords[0].id) == (2));
		CHECK((uniqueRecords[1].id) == (1));

		ArrayAllocationState allocState;
		using ConstIdAllocArray = Array<ArrayConstIdRecord, ArrayTestAllocator<ArrayConstIdRecord>>;
		ConstIdAllocArray allocRecords({ { 2 }, { 1 }, { 2 } }, ArrayTestAllocator<ArrayConstIdRecord>{ &allocState });
		const auto uniqueAllocRecords = std::move(allocRecords).stable_uniqued();
		CHECK((uniqueAllocRecords.get_allocator().state) == (&allocState));
		REQUIRE((uniqueAllocRecords.size()) == (size_t{ 2 }));
		CHECK((uniqueAllocRecords[0].id) == (2));
		CHECK((uniqueAllocRecords[1].id) == (1));
	}

	// All 5 Array<bool> unique patterns
	CHECK(Array<bool>{}.sort_and_unique().empty());
	CHECK(Array<bool>{}.stable_uniqued().empty());
	CHECK((Array<bool>{ true, true }.sorted_and_uniqued()) == (Array<bool>{ true }));
	CHECK((Array<bool>{ true, true }.stable_uniqued()) == (Array<bool>{ true }));
	CHECK((Array<bool>{ false, false }.sorted_and_uniqued()) == (Array<bool>{ false }));
	CHECK((Array<bool>{ false, false }.stable_uniqued()) == (Array<bool>{ false }));
	CHECK((Array<bool>{ true, false, true }.sorted_and_uniqued()) == (Array<bool>{ false, true }));
	CHECK((Array<bool>{ true, false, true }.stable_uniqued()) == (Array<bool>{ true, false }));
	CHECK((Array<bool>{ false, true, false }.stable_uniqued()) == (Array<bool>{ false, true }));
	Array<bool> buc{ true, true, false, false, true };
	buc.unique_consecutive();
	CHECK((buc) == (Array<bool>{ true, false, true }));

	// chunk / in_groups / flatten
	const Array<int32> seq{ 1, 2, 3, 4, 5 };
	CHECK(seq.chunk(0).empty());
	CHECK((seq.chunk(2)) == (Array<Array<int32>>{ { 1, 2 }, { 3, 4 }, { 5 } }));
	CHECK((seq.chunk(2).flatten()) == (seq));
	CHECK(seq.in_groups(0).empty());
	CHECK((seq.in_groups(3)) == (Array<Array<int32>>{ { 1, 2 }, { 3, 4 }, { 5 } }));
	CHECK((seq.in_groups(10).size()) == (size_t{ 5 }));

	Array<Array<std::unique_ptr<int32>>> nested;
	Array<std::unique_ptr<int32>> inner;
	inner.push_back(std::make_unique<int32>(99));
	nested.push_back(std::move(inner));
	CHECK((*std::move(nested).flatten().front()) == (99));

	// Move-only chunk / in_groups -> flatten round-trip
	Array<std::unique_ptr<int32>> moveChunkSrc;
	for (int32 i = 0; i < 5; ++i) { moveChunkSrc.push_back(std::make_unique<int32>(i + 10)); }
	auto moveChunks = std::move(moveChunkSrc).chunk(2);
	REQUIRE((moveChunks.size()) == (size_t{ 3 }));
	auto moveGroups = std::move(moveChunks).flatten().in_groups(2);
	REQUIRE((moveGroups.size()) == (size_t{ 2 }));
	const auto roundTripped = std::move(moveGroups).flatten();
	REQUIRE((roundTripped.size()) == (size_t{ 5 }));
	CHECK((*roundTripped[4]) == (14));

	// Copy-only (move constructor deleted) chunk() && and in_groups() && with allocator propagation
	{
		ArrayAllocationState state;
		const ArrayTestAllocator<ArrayCopyOnly> alloc{ &state };
		using Items = Array<ArrayCopyOnly, ArrayTestAllocator<ArrayCopyOnly>>;
		const Items source({ ArrayCopyOnly{ 1 }, ArrayCopyOnly{ 2 }, ArrayCopyOnly{ 3 }, ArrayCopyOnly{ 4 }, ArrayCopyOnly{ 5 } }, alloc);
		const auto usesSourceAllocator = [&](const Items& group) { return (group.get_allocator() == alloc); };
		const auto chunks = Items(source, alloc).chunk(2);
		REQUIRE((chunks.size()) == (size_t{ 3 }));
		CHECK(chunks.all(usesSourceAllocator));
		CHECK((chunks[0].map(&ArrayCopyOnly::value)) == (Array<int32>{ 1, 2 }));
		CHECK((chunks[1].map(&ArrayCopyOnly::value)) == (Array<int32>{ 3, 4 }));
		CHECK((chunks[2].map(&ArrayCopyOnly::value)) == (Array<int32>{ 5 }));

		const auto groups = Items(source, alloc).in_groups(2);
		REQUIRE((groups.size()) == (size_t{ 2 }));
		CHECK(groups.all(usesSourceAllocator));
		CHECK((groups[0].map(&ArrayCopyOnly::value)) == (Array<int32>{ 1, 2, 3 }));
		CHECK((groups[1].map(&ArrayCopyOnly::value)) == (Array<int32>{ 4, 5 }));
	}

	// Member data pointers & member function pointers across callables
	Array<ArrayTestRecord> recs{ { 1, true }, { 2, false }, { 3, true } };
	CHECK(not recs.all(&ArrayTestRecord::selected));
	CHECK(recs.any(&ArrayTestRecord::selected));
	CHECK_FALSE(recs.none(&ArrayTestRecord::selected));
	CHECK(recs.contains_if(&ArrayTestRecord::selected));
	CHECK((recs.count_if(&ArrayTestRecord::selected)) == (2));
	CHECK((recs.find_if(&ArrayTestRecord::selected)) == (&recs[0]));
	CHECK((recs.indexOf_if(&ArrayTestRecord::selected)) == (Optional<size_t>{ 0 }));
	CHECK((recs.map(&ArrayTestRecord::value)) == (Array<int32>{ 1, 2, 3 }));
	CHECK((recs.map(&ArrayTestRecord::doubled)) == (Array<int32>{ 2, 4, 6 }));
	CHECK(((recs >> &ArrayTestRecord::doubled)) == (Array<int32>{ 2, 4, 6 }));
	CHECK((recs.filter(&ArrayTestRecord::selected).map(&ArrayTestRecord::value)) == (Array<int32>{ 1, 3 }));
	CHECK((recs.without_if(&ArrayTestRecord::selected).map(&ArrayTestRecord::value)) == (Array<int32>{ 2 }));
	CHECK((recs.take_while(&ArrayTestRecord::selected).size()) == (size_t{ 1 }));
	CHECK((recs.drop_while(&ArrayTestRecord::selected).size()) == (size_t{ 2 }));
	CHECK((recs.replaced_if(&ArrayTestRecord::selected, ArrayTestRecord{ 9, false }).map(&ArrayTestRecord::value)) == (Array<int32>{ 9, 2, 9 }));
	recs.each(&ArrayTestRecord::bump);
	CHECK((recs.map(&ArrayTestRecord::value)) == (Array<int32>{ 11, 12, 13 }));
	recs.reverse_each(&ArrayTestRecord::bump);
	CHECK((recs.map(&ArrayTestRecord::value)) == (Array<int32>{ 21, 22, 23 }));
	CHECK(recs.erase_first_if(&ArrayTestRecord::selected));
	CHECK((recs.erase_all_if(&ArrayTestRecord::selected)) == (size_t{ 1 }));
	CHECK((recs.size()) == (size_t{ 1 }));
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
