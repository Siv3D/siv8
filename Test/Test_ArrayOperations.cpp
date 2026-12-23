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
# include <sstream>

namespace
{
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
