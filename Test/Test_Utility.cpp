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
# include <stdexcept>

namespace
{
	struct MyInt
	{
		int32 value = 0;
		constexpr auto operator <=>(const MyInt&) const noexcept = default;
	};

	// Defines only operator <, so it can be used for open intervals but not for closed ones.
	struct TaggedInt
	{
		int32 key = 0;
		int32 tag = 0;

		friend constexpr bool operator <(const TaggedInt& a, const TaggedInt& b) noexcept
		{
			return (a.key < b.key);
		}
	};

	struct ComparisonResult
	{
		bool value;
		bool throwOnConversion;

		constexpr explicit operator bool() const
		{
			if (throwOnConversion)
			{
				throw std::runtime_error{ "comparison failed" };
			}

			return value;
		}

		bool operator !() const = delete;
		bool operator &&(const ComparisonResult&) const = delete;
	};

	struct ThrowingOrder
	{
		int32 value = 0;
		bool throwOnConversion = false;

		friend constexpr ComparisonResult operator <(const ThrowingOrder& a, const ThrowingOrder& b) noexcept
		{
			return { (a.value < b.value), (a.throwOnConversion || b.throwOnConversion) };
		}

		friend constexpr ComparisonResult operator <=(const ThrowingOrder& a, const ThrowingOrder& b) noexcept
		{
			return { (a.value <= b.value), (a.throwOnConversion || b.throwOnConversion) };
		}
	};

	enum class ThrowingEnum { Value };

	bool operator <(ThrowingEnum, ThrowingEnum)
	{
		throw std::runtime_error{ "enum comparison failed" };
	}

	struct ThrowingMove
	{
		ThrowingMove() = default;
		ThrowingMove(const ThrowingMove&) noexcept = default;
		ThrowingMove(ThrowingMove&&) { throw std::runtime_error{ "move failed" }; }
		auto operator <=>(const ThrowingMove&) const noexcept = default;
	};

	struct MoveOnlyOrder
	{
		int32 value = 0;

		constexpr explicit MoveOnlyOrder(int32 v) noexcept : value(v) {}
		MoveOnlyOrder(MoveOnlyOrder&&) = default;
		MoveOnlyOrder(const MoveOnlyOrder&) = delete;
		MoveOnlyOrder& operator =(MoveOnlyOrder&&) = default;
		MoveOnlyOrder& operator =(const MoveOnlyOrder&) = delete;

		constexpr auto operator <=>(const MoveOnlyOrder&) const noexcept = default;
	};

	struct CopyOnlyOrder
	{
		int32 value = 0;

		constexpr explicit CopyOnlyOrder(int32 v) noexcept : value(v) {}
		constexpr explicit CopyOnlyOrder(const CopyOnlyOrder&) noexcept = default;
		CopyOnlyOrder(CopyOnlyOrder&&) = delete;
		CopyOnlyOrder& operator =(const CopyOnlyOrder&) = default;
		CopyOnlyOrder& operator =(CopyOnlyOrder&&) = delete;

		constexpr auto operator <=>(const CopyOnlyOrder&) const noexcept = default;
	};

	struct Unordered
	{
		int32 value = 0;
	};

	enum PlainUnscoped
	{
		PlainZero = 0,
		PlainOne = 1,
	};

	enum UnscopedNumber : int32
	{
		One = 1,
		Two = 2,
		Three = 3,
	};

	enum class ScopedColor : uint8
	{
		Red,
		Green,
		Blue,
	};

	template <class T>
	concept CanMin2 = requires(const T& a, const T& b) { s3d::Min(a, b); };

	template <class T>
	concept CanMin3 = requires(const T& a, const T& b, const T& c) { s3d::Min(a, b, c); };

	template <class T>
	concept CanMax2 = requires(const T& a, const T& b) { s3d::Max(a, b); };

	template <class T>
	concept CanMax3 = requires(const T& a, const T& b, const T& c) { s3d::Max(a, b, c); };

	template <class T>
	concept CanClamp = requires(const T& v, const T& lo, const T& hi) { s3d::Clamp(v, lo, hi); };

	template <class T>
	concept CanInRange = requires(const T& v, const T& lo, const T& hi) { s3d::InRange(v, lo, hi); };

	template <class T>
	concept CanInOpenRange = requires(const T& v, const T& lo, const T& hi) { s3d::InOpenRange(v, lo, hi); };

	template <class A, class B = A>
	concept CanMinMax = requires(A a, B b) { s3d::MinMax(std::forward<A>(a), std::forward<B>(b)); };

	template <class T, class A, class B>
	concept CanExplicitMinMax = requires(A a, B b) { s3d::MinMax<T>(std::forward<A>(a), std::forward<B>(b)); };

	template <class T>
	concept BorrowsBracedTemporary = requires(T& v) {
		{ s3d::MinMax(v, {}) } -> std::same_as<std::pair<const T&, const T&>>;
	} || requires(T& v) {
		{ s3d::MinMax({}, v) } -> std::same_as<std::pair<const T&, const T&>>;
	};

	template <class T>
	concept CanForceBorrowedMinMax = requires { s3d::MinMax<T, const T&, const T&>(T{}, T{}); };

	template <class T>
	concept CanListMin = requires(std::initializer_list<T> list) { s3d::Min(list); };

	template <class T>
	concept CanListMax = requires(std::initializer_list<T> list) { s3d::Max(list); };

	template <class T>
	concept CanListMinMax = requires(std::initializer_list<T> list) { s3d::MinMax(list); };

	template <class T>
	concept CanAbs = requires(T v) { s3d::Abs(v); };

	template <class T>
	concept CanAbsDiff = requires(T a, T b) { s3d::AbsDiff(a, b); };

	template <class T>
	concept CanFromEnum = requires(T v) { s3d::FromEnum(v); };

	template <class T>
	concept CanIsOdd = requires(T v) { s3d::IsOdd(v); };

	template <class T>
	concept CanIsEven = requires(T v) { s3d::IsEven(v); };

	constexpr bool CheckMinMaxClampAndRanges()
	{
		if ((Min(1, 2) != 1) || (Min(2, 1) != 1)) return false;
		if ((Min(3, 1, 2) != 1) || (Min(1, 2, 3) != 1) || (Min(3, 2, 1) != 1)) return false;
		if ((Max(1, 2) != 2) || (Max(2, 1) != 2)) return false;
		if ((Max(1, 3, 2) != 3) || (Max(3, 2, 1) != 3) || (Max(1, 2, 3) != 3)) return false;
		if ((Min(ScopedColor::Blue, ScopedColor::Red) != ScopedColor::Red)) return false;
		if ((Max(ScopedColor::Blue, ScopedColor::Red) != ScopedColor::Blue)) return false;

		// <-only TaggedInt across Min / Max / Clamp / InOpenRange, verifying leftmost reference identity
		const TaggedInt tLo{ 10, 1 }, tEqLo{ 10, 2 }, tMid{ 15, 3 }, tEqHi{ 20, 4 }, tHi{ 20, 5 }, tOutLo{ 5, 6 }, tOutHi{ 25, 7 };
		if (std::addressof(Min(tLo, tEqLo)) != std::addressof(tLo)) return false;
		if (std::addressof(Min(tHi, tLo, tEqLo)) != std::addressof(tLo)) return false;
		if (std::addressof(Max(tEqHi, tHi)) != std::addressof(tEqHi)) return false;
		if (std::addressof(Max(tLo, tEqHi, tHi)) != std::addressof(tEqHi)) return false;

		if (std::addressof(Clamp(tOutLo, tLo, tHi)) != std::addressof(tLo)) return false;
		if (std::addressof(Clamp(tMid, tLo, tHi)) != std::addressof(tMid)) return false;
		if (std::addressof(Clamp(tOutHi, tLo, tHi)) != std::addressof(tHi)) return false;
		if (std::addressof(Clamp(tEqLo, tLo, tHi)) != std::addressof(tEqLo)) return false;
		if (std::addressof(Clamp(tEqHi, tLo, tHi)) != std::addressof(tEqHi)) return false;
		if (std::addressof(Clamp(tEqLo, tLo, tLo)) != std::addressof(tEqLo)) return false;

		if (InOpenRange(tOutLo, tLo, tHi) || InOpenRange(tEqLo, tLo, tHi)) return false;
		if (not InOpenRange(tMid, tLo, tHi)) return false;
		if (InOpenRange(tEqHi, tLo, tHi) || InOpenRange(tOutHi, tLo, tHi) || InOpenRange(tLo, tLo, tLo)) return false;

		// Scalar & MyInt Clamp / InRange / InOpenRange
		if ((Clamp(0, 1, 3) != 1) || (Clamp(2, 1, 3) != 2) || (Clamp(5, 1, 3) != 3) || (Clamp(2.0, 2.0, 2.0) != 2.0)) return false;
		if (InRange(0, 1, 3) || (not InRange(1, 1, 3)) || (not InRange(2, 1, 3)) || (not InRange(3, 1, 3)) || InRange(4, 1, 3)) return false;
		if (not InRange(MyInt{ 1 }, MyInt{ 1 }, MyInt{ 1 })) return false;
		if (InOpenRange(1, 1, 3) || (not InOpenRange(2, 1, 3)) || InOpenRange(3, 1, 3)) return false;

		return true;
	}

	constexpr bool CheckListCase(const std::initializer_list<TaggedInt> values)
	{
		// Min and Max select the first match. MinMax selects the first minimum and the last maximum.
		auto it = values.begin();
		TaggedInt expMin = *it;
		TaggedInt expMaxLeft = *it;
		TaggedInt expMaxRight = *it;

		for (++it; it != values.end(); ++it)
		{
			if (*it < expMin) expMin = *it;
			if (expMaxLeft < *it) expMaxLeft = *it;
			if (not (*it < expMaxRight)) expMaxRight = *it;
		}

		const TaggedInt gotMin = Min(values);
		const TaggedInt gotMax = Max(values);
		const auto bounds = MinMax(values);

		return (gotMin.key == expMin.key) && (gotMin.tag == expMin.tag)
			&& (gotMax.key == expMaxLeft.key) && (gotMax.tag == expMaxLeft.tag)
			&& (bounds.min.key == expMin.key) && (bounds.min.tag == expMin.tag)
			&& (bounds.max.key == expMaxRight.key) && (bounds.max.tag == expMaxRight.tag);
	}

	constexpr bool CheckMinMaxAndListUtility()
	{
		if ((MinMax(3, 1) != std::pair{ 1, 3 }) || (MinMax(1, 3) != std::pair{ 1, 3 }) || (MinMax(2, 2) != std::pair{ 2, 2 })) return false;

		// Non-scalar rvalue MinMax across (b < a), (a < b), and (a == b) tie-breaking
		const auto desc = MinMax(TaggedInt{ 5, 1 }, TaggedInt{ 2, 2 });
		const auto asc = MinMax(TaggedInt{ 2, 1 }, TaggedInt{ 5, 2 });
		const auto tied = MinMax(TaggedInt{ 4, 1 }, TaggedInt{ 4, 2 });
		if ((desc.first.key != 2) || (desc.first.tag != 2) || (desc.second.key != 5) || (desc.second.tag != 1)) return false;
		if ((asc.first.key != 2) || (asc.first.tag != 1) || (asc.second.key != 5) || (asc.second.tag != 2)) return false;
		if ((tied.first.key != 4) || (tied.first.tag != 1) || (tied.second.key != 4) || (tied.second.tag != 2)) return false;

		// Copy-only type in 2-arg MinMax and ListUtility
		const CopyOnlyOrder cLval{ 4 };
		const auto [co1, co2] = MinMax(CopyOnlyOrder{ 7 }, CopyOnlyOrder{ 2 });
		const auto [co3, co4] = MinMax(cLval, CopyOnlyOrder{ 9 });
		const auto [co5, co6] = MinMax({ CopyOnlyOrder{ 5 }, CopyOnlyOrder{ 1 }, CopyOnlyOrder{ 8 } });
		if ((co1.value != 2) || (co2.value != 7) || (co3.value != 4) || (co4.value != 9)) return false;
		if ((Min({ CopyOnlyOrder{ 3 }, CopyOnlyOrder{ 1 } }).value != 1) || (Max({ CopyOnlyOrder{ 3 }, CopyOnlyOrder{ 1 } }).value != 3)) return false;
		if ((co5.value != 1) || (co6.value != 8)) return false;

		// Check the selected tags across different list lengths, orderings, and ties.
		if (not CheckListCase({ { 42, 1 } })) return false;
		if (not CheckListCase({ { 1, 1 }, { 2, 2 } })) return false;
		if (not CheckListCase({ { 2, 1 }, { 1, 2 } })) return false;
		if (not CheckListCase({ { 2, 1 }, { 2, 2 } })) return false;

		if (not CheckListCase({ { 1, 1 }, { 2, 2 }, { 3, 3 } })) return false;
		if (not CheckListCase({ { 1, 1 }, { 3, 2 }, { 2, 3 } })) return false;
		if (not CheckListCase({ { 2, 1 }, { 1, 2 }, { 3, 3 } })) return false;
		if (not CheckListCase({ { 3, 1 }, { 5, 2 }, { 1, 3 } })) return false;
		if (not CheckListCase({ { 3, 1 }, { 1, 2 }, { 2, 3 } })) return false;
		if (not CheckListCase({ { 3, 1 }, { 2, 2 }, { 1, 3 } })) return false;
		if (not CheckListCase({ { 5, 10 }, { 5, 20 }, { 5, 30 } })) return false;
		if (not CheckListCase({ { 2, 1 }, { 1, 2 }, { 1, 3 } })) return false;
		if (not CheckListCase({ { 1, 1 }, { 2, 2 }, { 2, 3 } })) return false;

		if (not CheckListCase({ { 5, 1 }, { 6, 2 }, { 1, 3 }, { 4, 4 } })) return false;
		if (not CheckListCase({ { 5, 1 }, { 6, 2 }, { 4, 3 }, { 1, 4 } })) return false;
		if (not CheckListCase({ { 3, 1 }, { 4, 2 }, { 9, 3 }, { 2, 4 } })) return false;
		if (not CheckListCase({ { 3, 1 }, { 1, 2 }, { 3, 3 }, { 1, 4 } })) return false;
		if (not CheckListCase({ { 4, 1 }, { 3, 2 }, { 2, 3 }, { 1, 4 } })) return false;

		if (not CheckListCase({ { 4, 1 }, { 2, 2 }, { 5, 3 }, { 1, 4 }, { 3, 5 } })) return false;
		if (not CheckListCase({ { 4, 1 }, { 2, 2 }, { 5, 3 }, { 3, 4 }, { 0, 5 } })) return false;
		if (not CheckListCase({ { 2, 1 }, { 1, 2 }, { 3, 3 }, { 1, 4 }, { 3, 5 } })) return false;

		return true;
	}

	constexpr bool CheckNumericAndFunctionObjects()
	{
		if ((Abs(std::numeric_limits<int8>::min()) != 128) || (Abs(std::numeric_limits<int16>::min()) != 32768)) return false;
		if (Abs(std::numeric_limits<int32>::min() + 1) != std::numeric_limits<int32>::max()) return false;
		if (Abs(std::numeric_limits<int64>::min() + 1) != std::numeric_limits<int64>::max()) return false;
		if (Abs(-std::numeric_limits<double>::max()) != std::numeric_limits<double>::max()) return false;

		if (AbsDiff(std::numeric_limits<int8>::min(), std::numeric_limits<int8>::max()) != std::numeric_limits<uint8>::max()) return false;
		if (AbsDiff(std::numeric_limits<int16>::max(), std::numeric_limits<int16>::min()) != std::numeric_limits<uint16>::max()) return false;
		if (AbsDiff(std::numeric_limits<int32>::max(), std::numeric_limits<int32>::min()) != std::numeric_limits<uint32>::max()) return false;
		if (AbsDiff(std::numeric_limits<int64>::min(), std::numeric_limits<int64>::max()) != std::numeric_limits<uint64>::max()) return false;
		if ((AbsDiff(uint8{ 5 }, uint8{ 200 }) != uint8{ 195 }) || (AbsDiff(1.5, -2.5) != 4.0)) return false;

		if ((FromEnum(PlainOne) != 1) || (ToEnum<PlainUnscoped>(1) != PlainOne)) return false;
		if ((FromEnum(Two) != 2) || (ToEnum<UnscopedNumber>(3) != Three)) return false;
		if ((FromEnum(ScopedColor::Blue) != 2) || (ToEnum<ScopedColor>(1) != ScopedColor::Green)) return false;

		if (IsOdd(std::numeric_limits<int32>::min()) || (not IsEven(std::numeric_limits<int32>::min()))) return false;
		if ((not IsOdd(-1)) || IsEven(-1) || IsOdd(0) || (not IsEven(0)) || (not IsOdd(1)) || IsEven(1)) return false;
		if ((not IsOdd(std::numeric_limits<uint64>::max())) || IsEven(std::numeric_limits<uint64>::max())) return false;

		return true;
	}
}

TEST_CASE("Utility.CompileTimeAndSFINAE")
{
	static_assert(Concept::NothrowLessThanTestable<int32> && Concept::NothrowLessEqualTestable<int32>);
	static_assert(Concept::LessThanTestable<TaggedInt> && not Concept::LessEqualTestable<TaggedInt>);
	static_assert(not Concept::LessThanTestable<Unordered> && not Concept::LessEqualTestable<Unordered>);

	// A comparison can be used in an if condition even when its conversion to bool is explicit and may throw.
	static_assert(Concept::LessThanTestable<ThrowingOrder> && Concept::LessEqualTestable<ThrowingOrder>);
	static_assert(not Concept::LessThanComparable<ThrowingOrder>);
	static_assert(not Concept::NothrowLessThanTestable<ThrowingOrder> && not Concept::NothrowLessEqualTestable<ThrowingOrder>);
	static_assert(Concept::LessThanComparable<ThrowingEnum> && not Concept::NothrowLessThanTestable<ThrowingEnum>);

	// Non-comparable types, nullptr_t, and member pointers must SFINAE cleanly without hard errors.
	using MemberPtr = int32 Unordered::*;

	static_assert(CanMin2<int32> && CanMin2<MyInt> && CanMin2<TaggedInt>);
	static_assert(CanMin3<TaggedInt> && CanMax2<TaggedInt> && CanMax3<TaggedInt> && CanClamp<TaggedInt> && CanInOpenRange<TaggedInt>);
	static_assert(not CanInRange<TaggedInt>); // InRange requires <=
	static_assert(not CanMin2<Unordered> && not CanMin2<Vec2> && not CanMin2<std::nullptr_t> && not CanMin2<MemberPtr>);
	static_assert(not CanMin3<Unordered> && not CanMin3<std::nullptr_t>);
	static_assert(not CanMax2<Unordered> && not CanMax2<std::nullptr_t> && not CanMax2<MemberPtr>);
	static_assert(not CanMax3<Unordered> && not CanMax3<std::nullptr_t>);
	static_assert(not CanClamp<Unordered> && not CanClamp<std::nullptr_t> && not CanClamp<MemberPtr>);
	static_assert(not CanInRange<Unordered> && not CanInRange<std::nullptr_t> && not CanInRange<MemberPtr>);
	static_assert(not CanInOpenRange<Unordered> && not CanInOpenRange<std::nullptr_t> && not CanInOpenRange<MemberPtr>);
	static_assert(not CanMinMax<const Unordered&> && not CanMinMax<std::nullptr_t> && not CanMinMax<MemberPtr>);
	static_assert(not CanListMin<Unordered> && not CanListMax<Unordered> && not CanListMinMax<Unordered>);
	static_assert(not CanListMin<MoveOnlyOrder> && not CanListMax<MoveOnlyOrder> && not CanListMinMax<MoveOnlyOrder>);
	static_assert(CanListMin<CopyOnlyOrder> && CanListMax<CopyOnlyOrder> && CanListMinMax<CopyOnlyOrder>);

	// Full 16 value-category matrix (T&, const T&, T&&, const T&&)^2 for normal, copy-only, and move-only types:
	static_assert(std::same_as<decltype(MinMax(std::declval<MyInt&>(), std::declval<MyInt&>())), std::pair<const MyInt&, const MyInt&>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<MyInt&>(), std::declval<const MyInt&>())), std::pair<const MyInt&, const MyInt&>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<const MyInt&>(), std::declval<MyInt&>())), std::pair<const MyInt&, const MyInt&>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<const MyInt&>(), std::declval<const MyInt&>())), std::pair<const MyInt&, const MyInt&>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<MyInt&>(), std::declval<MyInt&&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<MyInt&>(), std::declval<const MyInt&&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<const MyInt&>(), std::declval<MyInt&&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<const MyInt&>(), std::declval<const MyInt&&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<MyInt&&>(), std::declval<MyInt&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<MyInt&&>(), std::declval<const MyInt&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<const MyInt&&>(), std::declval<MyInt&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<const MyInt&&>(), std::declval<const MyInt&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<MyInt&&>(), std::declval<MyInt&&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<MyInt&&>(), std::declval<const MyInt&&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<const MyInt&&>(), std::declval<MyInt&&>())), std::pair<MyInt, MyInt>>);
	static_assert(std::same_as<decltype(MinMax(std::declval<const MyInt&&>(), std::declval<const MyInt&&>())), std::pair<MyInt, MyInt>>);

	static_assert(CanMinMax<MoveOnlyOrder&, MoveOnlyOrder&> && CanMinMax<const MoveOnlyOrder&, const MoveOnlyOrder&>);
	static_assert(CanMinMax<MoveOnlyOrder&&, MoveOnlyOrder&&>);
	static_assert(not CanMinMax<MoveOnlyOrder&, MoveOnlyOrder&&> && not CanMinMax<MoveOnlyOrder&&, MoveOnlyOrder&>);
	static_assert(not CanMinMax<const MoveOnlyOrder&, MoveOnlyOrder&&> && not CanMinMax<MoveOnlyOrder&&, const MoveOnlyOrder&>);
	static_assert(not CanMinMax<MoveOnlyOrder&&, const MoveOnlyOrder&&> && not CanMinMax<const MoveOnlyOrder&&, MoveOnlyOrder&&>);
	static_assert(not CanMinMax<const MoveOnlyOrder&&, const MoveOnlyOrder&&>);
	static_assert(not CanExplicitMinMax<MoveOnlyOrder, MoveOnlyOrder&, MoveOnlyOrder&&>);
	static_assert(not CanExplicitMinMax<const String&, String, String>);
	static_assert(not BorrowsBracedTemporary<String>);
	static_assert(not CanForceBorrowedMinMax<String>);

	static_assert(CanMinMax<CopyOnlyOrder&&, CopyOnlyOrder&&> && CanMinMax<CopyOnlyOrder&, CopyOnlyOrder&&> && CanMinMax<CopyOnlyOrder&&, CopyOnlyOrder&>);

	// Abs, AbsDiff, FromEnum, IsOdd, IsEven type constraints
	static_assert(CanAbs<int8> && CanAbs<int32> && CanAbs<double>);
	static_assert(not CanAbs<uint32> && not CanAbs<bool>);
	static_assert(CanAbsDiff<int8> && CanAbsDiff<uint8> && CanAbsDiff<int32> && CanAbsDiff<double>);
	static_assert(not CanAbsDiff<bool>);
	static_assert(CanFromEnum<PlainUnscoped> && CanFromEnum<UnscopedNumber> && CanFromEnum<ScopedColor>);
	static_assert(not CanFromEnum<int32> && not CanFromEnum<Unordered>);
	static_assert(CanIsOdd<int32> && CanIsOdd<uint64> && CanIsEven<int32>);
	static_assert(not CanIsOdd<double> && not CanIsEven<double> && not CanIsOdd<ScopedColor>);

	// noexcept propagation
	static_assert(noexcept(Min(MyInt{ 1 }, MyInt{ 2 })) && not noexcept(Min(ThrowingOrder{ 1 }, ThrowingOrder{ 2 })));
	static_assert(noexcept(Max(MyInt{ 1 }, MyInt{ 2 }, MyInt{ 3 })) && not noexcept(Max(ThrowingOrder{ 1 }, ThrowingOrder{ 2 }, ThrowingOrder{ 3 })));
	static_assert(noexcept(Clamp(MyInt{ 1 }, MyInt{ 0 }, MyInt{ 2 })) && not noexcept(Clamp(ThrowingOrder{ 1 }, ThrowingOrder{ 0 }, ThrowingOrder{ 2 })));
	static_assert(noexcept(InRange(MyInt{ 1 }, MyInt{ 0 }, MyInt{ 2 })) && not noexcept(InRange(ThrowingOrder{ 1 }, ThrowingOrder{ 0 }, ThrowingOrder{ 2 })));
	static_assert(noexcept(InOpenRange(MyInt{ 1 }, MyInt{ 0 }, MyInt{ 2 })) && not noexcept(InOpenRange(ThrowingOrder{ 1 }, ThrowingOrder{ 0 }, ThrowingOrder{ 2 })));
	static_assert(noexcept(MinMax(MyInt{ 1 }, MyInt{ 2 })) && not noexcept(MinMax(ThrowingOrder{ 1 }, ThrowingOrder{ 2 })));
	static_assert(noexcept(Min({ MyInt{ 1 }, MyInt{ 2 } })) && not noexcept(Min({ ThrowingOrder{ 1 }, ThrowingOrder{ 2 } })));

	CHECK((Min(ThrowingOrder{ 2 }, ThrowingOrder{ 1 }).value) == (1));
	CHECK(InRange(ThrowingOrder{ 1 }, ThrowingOrder{ 0 }, ThrowingOrder{ 2 }));
}

TEST_CASE("Utility.MinMaxClampAndRanges")
{
	static_assert(not std::is_reference_v<decltype(Min(1, 2))> && not std::is_reference_v<decltype(Min(1, 2, 3))>);
	static_assert(not std::is_reference_v<decltype(Max(1.0, 2.0))> && not std::is_reference_v<decltype(Max(1.0, 2.0, 3.0))>);
	static_assert(CheckMinMaxClampAndRanges());
	CHECK(CheckMinMaxClampAndRanges());

	const int32 arr[3] = { 10, 20, 30 };
	CHECK((Min(&arr[2], &arr[0])) == (&arr[0]));
	CHECK((Max(&arr[0], &arr[2], &arr[1])) == (&arr[2]));
}

TEST_CASE("Utility.ComparisonExceptions")
{
	const ThrowingOrder low{ 1 }, high{ 3 }, invalid{ 4, true };
	static_assert(not noexcept(MinMax(low, high)));
	static_assert(not noexcept(MinMax(ThrowingEnum::Value, ThrowingEnum::Value)));
	CHECK_THROWS_AS(Min(ThrowingEnum::Value, ThrowingEnum::Value), std::runtime_error);
	CHECK_THROWS_AS(MinMax(ThrowingEnum::Value, ThrowingEnum::Value), std::runtime_error);
	CHECK_THROWS_AS(MinMax(low, invalid), std::runtime_error);
	CHECK_THROWS_AS(MinMax(ThrowingOrder{ 1 }, invalid), std::runtime_error);
	CHECK_THROWS_AS(Min({ low, invalid }), std::runtime_error);
	CHECK_THROWS_AS(Max({ low, invalid }), std::runtime_error);
	CHECK_THROWS_AS(MinMax({ low, high, invalid }), std::runtime_error);
	CHECK_THROWS_AS(Clamp(invalid, low, high), std::runtime_error);
	CHECK_THROWS_AS(InRange(low, low, invalid), std::runtime_error);
	CHECK_THROWS_AS(InOpenRange(ThrowingOrder{ 2 }, low, invalid), std::runtime_error);
	CHECK_FALSE(InRange(low, high, invalid));
	CHECK_FALSE(InOpenRange(low, high, invalid));
}

TEST_CASE("Utility.MinMaxMoveExceptions")
{
	const ThrowingMove a, b;
	static_assert(noexcept(MinMax(a, std::move(b))));
	static_assert(noexcept(MinMax(std::move(b), a)));
	CHECK_NOTHROW(MinMax(a, std::move(b)));
	CHECK_NOTHROW(MinMax(std::move(b), a));

	static_assert(not noexcept(MinMax(a, ThrowingMove{})));
	CHECK_THROWS_AS(MinMax(a, ThrowingMove{}), std::runtime_error);
}

TEST_CASE("Utility.MinMaxPairAndListUtility")
{
	static_assert(std::same_as<decltype(MinMax(3, 1)), std::pair<int32, int32>>);
	static_assert(std::same_as<decltype(MinMax({ 4, 1, 3 })), std::ranges::minmax_result<int32>>);
	static_assert(CheckMinMaxAndListUtility());
	CHECK(CheckMinMaxAndListUtility());

	// Non-scalar lvalue pair<const T&, const T&> reference identity & tie stability
	TaggedInt ma{ 5, 1 }, mb{ 2, 2 };
	const TaggedInt ca{ 7, 1 }, cb{ 7, 2 };
	const auto refOrdered = MinMax(ma, mb);
	CHECK((std::addressof(refOrdered.first)) == (std::addressof(mb)));
	CHECK((std::addressof(refOrdered.second)) == (std::addressof(ma)));

	const auto refTied = MinMax(ca, cb);
	CHECK((std::addressof(refTied.first)) == (std::addressof(ca)));
	CHECK((std::addressof(refTied.second)) == (std::addressof(cb)));

	// Explicit <Type> arguments (must return value pair whenever temporaries or conversions are involved)
	String s1 = U"beta", s2 = U"alpha";
	static_assert(std::same_as<decltype(MinMax<int32>(3, 1)), std::pair<int32, int32>>);
	static_assert(std::same_as<decltype(MinMax<String>(s1, s2)), std::pair<const String&, const String&>>);
	static_assert(std::same_as<decltype(MinMax<String>(U"beta", U"alpha")), std::pair<String, String>>);
	static_assert(std::same_as<decltype(MinMax<String>(s1, U"alpha")), std::pair<String, String>>);
	static_assert(std::same_as<decltype(MinMax<String>(U"alpha", std::as_const(s1))), std::pair<String, String>>);
	static_assert(std::same_as<decltype(MinMax<String>({}, {})), std::pair<String, String>>);
	static_assert(std::same_as<decltype(MinMax<String>(s1, {})), std::pair<String, String>>);

	const auto [empty, beta] = MinMax<String>({}, s1);
	CHECK(empty.isEmpty());
	CHECK(beta == U"beta");

	const auto [expMin1, expMax1] = MinMax<String>(U"beta", U"alpha");
	CHECK((expMin1) == (U"alpha"));
	CHECK((expMax1) == (U"beta"));

	const auto [expMin2, expMax2] = MinMax<String>(s1, U"alpha");
	CHECK((expMin2) == (U"alpha"));
	CHECK((expMax2) == (U"beta"));

	// Structured bindings with temporaries, move-only values, and self-aliased mixed lvalue/rvalue
	const auto [minDur, maxDur] = MinMax(SecondsF{ 2.5 }, SecondsF{ 0.5 });
	CHECK((minDur) == (SecondsF{ 0.5 }));
	CHECK((maxDur) == (SecondsF{ 2.5 }));

	const auto [moveMin, moveMax] = MinMax(MoveOnlyOrder{ 9 }, MoveOnlyOrder{ 3 });
	CHECK((moveMin.value) == (3));
	CHECK((moveMax.value) == (9));

	String selfA = U"self-alias-check-long-enough-to-avoid-sso";
	const auto [sa1, sa2] = MinMax(selfA, std::move(selfA));
	CHECK((sa1) == (U"self-alias-check-long-enough-to-avoid-sso"));
	CHECK((sa2) == (U"self-alias-check-long-enough-to-avoid-sso"));

	String selfB = U"self-alias-check-long-enough-to-avoid-sso";
	const auto [sb1, sb2] = MinMax(std::move(selfB), selfB);
	CHECK((sb1) == (U"self-alias-check-long-enough-to-avoid-sso"));
	CHECK((sb2) == (U"self-alias-check-long-enough-to-avoid-sso"));
}

TEST_CASE("Utility.NumericAndFunctionObjects")
{
	static_assert(std::same_as<decltype(Abs(int8{ -5 })), int> && std::same_as<decltype(Abs(int16{ -5 })), int>);
	static_assert(std::same_as<decltype(Abs(int32{ -5 })), int32> && std::same_as<decltype(Abs(int64{ -5 })), int64>);
	static_assert(std::same_as<decltype(Abs(-5.0f)), float> && std::same_as<decltype(Abs(-5.0)), double>);

	static_assert(std::same_as<decltype(AbsDiff(int8{ -10 }, int8{ 20 })), uint8>);
	static_assert(std::same_as<decltype(AbsDiff(uint8{ 10 }, uint8{ 20 })), uint8>);
	static_assert(std::same_as<decltype(AbsDiff(int16{ -10 }, int16{ 20 })), uint16>);
	static_assert(std::same_as<decltype(AbsDiff(uint16{ 10 }, uint16{ 20 })), uint16>);
	static_assert(std::same_as<decltype(AbsDiff(int32{ -10 }, int32{ 20 })), uint32>);
	static_assert(std::same_as<decltype(AbsDiff(uint32{ 10 }, uint32{ 20 })), uint32>);
	static_assert(std::same_as<decltype(AbsDiff(int64{ -10 }, int64{ 20 })), uint64>);
	static_assert(std::same_as<decltype(AbsDiff(uint64{ 10 }, uint64{ 20 })), uint64>);
	static_assert(std::same_as<decltype(AbsDiff<const int32>(-10, 20)), uint32>);
	static_assert(std::same_as<decltype(AbsDiff(1.0f, 3.0f)), float> && std::same_as<decltype(AbsDiff(1.0, 3.0)), double>);

	static_assert(std::same_as<decltype(FromEnum(PlainOne)), std::underlying_type_t<PlainUnscoped>>);
	static_assert(std::same_as<decltype(FromEnum(One)), int32> && std::same_as<decltype(FromEnum(ScopedColor::Blue)), uint8>);
	static_assert(std::same_as<decltype(ToEnum<PlainUnscoped>(1)), PlainUnscoped>);
	static_assert(std::same_as<decltype(ToEnum<UnscopedNumber>(3)), UnscopedNumber>);
	static_assert(std::same_as<decltype(ToEnum<ScopedColor>(1)), ScopedColor>);

	static_assert(CheckNumericAndFunctionObjects());
	CHECK(CheckNumericAndFunctionObjects());

	CHECK((Array<int32>{ -3, 0, 4 }.map(Abs)) == (Array<int32>{ 3, 0, 4 }));
	CHECK((Array<int32>{ 1, 2, 3, 4 }.filter(IsOdd)) == (Array<int32>{ 1, 3 }));
	CHECK((Array<int32>{ 1, 2, 3, 4 }.filter(IsEven)) == (Array<int32>{ 2, 4 }));

	int32 lval = 7;
	const int32 clval = 9;
	static_assert(std::same_as<decltype(Identity(lval)), int32&>);
	static_assert(std::same_as<decltype(Identity(clval)), const int32&>);
	static_assert(std::same_as<decltype(Identity(123)), int&&>);
	CHECK((std::addressof(Identity(lval))) == (std::addressof(lval)));
	CHECK((std::addressof(Identity(clval))) == (std::addressof(clval)));
}
