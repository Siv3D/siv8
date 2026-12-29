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
# include <memory_resource>
# include <optional>
# include <tuple>

using namespace s3d::ArrayTest;

namespace
{
	struct ArrayAdlHash
	{
		int32 key;
		String label;

		friend bool operator ==(const ArrayAdlHash& a, const ArrayAdlHash& b) noexcept
		{
			return (a.key == b.key);
		}

		friend size_t hash_value(const ArrayAdlHash& v) noexcept
		{
			return static_cast<size_t>(v.key);
		}
	};

	struct ArrayConstIdRecord
	{
		const int32 id;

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

		int32 x = 1, y = 2;
		Array<std::tuple<int32&>> rows{ std::tie(x), std::tie(y) };
		const auto result = keepSecond(rows);
		CHECK((x) == (1));
		CHECK((y) == (2));
		REQUIRE((result.size()) == (size_t{ 1 }));
		CHECK((std::addressof(std::get<0>(result[0]))) == (std::addressof(y)));

		int32 first = 3, second = 7;
		Array<std::optional<std::tuple<int32&>>> wrapped{ std::tie(first), std::tie(second) };
		const auto selected = keepSecond(wrapped);
		REQUIRE((selected.size()) == (size_t{ 1 }));
		REQUIRE(selected[0].has_value());
		CHECK((std::addressof(std::get<0>(*selected[0]))) == (std::addressof(second)));
		CHECK((first) == (3));
		CHECK((second) == (7));

		std::default_delete<int32> firstDeleter, secondDeleter;
		Array<std::unique_ptr<int32, std::default_delete<int32>&>> owners;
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
		int32 x = 1, y = 2;
		Array<std::pair<int32&, int32>> rows;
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
	CHECK_THROWS_AS((void)(Array<ArrayThrowingEquality>{ { 1 }, { 1 } }.uniqued_consecutive()), std::runtime_error);

	// Equal keys can have different labels. Keep the first record for each key.
	Array<ArrayAdlHash> entries{ { 2, U"A" }, { 2, U"B" }, { 1, U"C" }, { 2, U"D" }, { 3, U"E" }, { 1, U"F" } };
	const Array<String> labels{ U"A", U"C", U"E" };
	CHECK((entries.stable_uniqued().map(&ArrayAdlHash::label)) == (labels));
	CHECK((entries.size()) == (size_t{ 6 }));
	entries.stable_unique();
	CHECK((entries.map(&ArrayAdlHash::key)) == (Array<int32>{ 2, 1, 3 }));
	CHECK((entries.map(&ArrayAdlHash::label)) == (labels));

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
