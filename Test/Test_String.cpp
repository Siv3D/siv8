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

# include <sstream>
# include "Siv3DTest.hpp"
# include "ThirdParty/nanobench/nanobench.h"

namespace
{
	struct SivViewAdapter
	{
		StringView sv;
		constexpr operator StringView() const noexcept { return sv; }
	};

	template <class T>
	constexpr void CheckStringBorrowing()
	{
		static_assert(not requires(const T&& v) { std::move(v).str(); });
		static_assert(not requires(const T&& v) { std::move(v).toUTF32(); });
		static_assert(not requires(T&& v) { std::move(v).c_str(); });
		static_assert(not requires(const T&& v) { std::move(v).c_str(); });
		static_assert(not requires(T&& v) { std::move(v).subview(); });
		static_assert(not requires(const T&& v) { std::move(v).subview(); });
		static_assert(not requires(const T&& v) { std::move(v).subspan(0, 0); });
		static_assert(not requires(T&& v) { std::move(v).splitView(U','); });
		static_assert(not requires(const T&& v) { std::move(v).splitView(U','); });
		static_assert(not requires(T&& v) { std::move(v).splitLines(); });
		static_assert(not requires(const T&& v) { std::move(v).splitLines(); });
		static_assert(not requires(T&& v) { std::move(v).trimmedView(); });
		static_assert(not requires(const T&& v) { std::move(v).trimmedView(); });
		static_assert(not requires(T&& v) { std::move(v).trimmedView(U" "); });
		static_assert(not requires(const T&& v) { std::move(v).trimmedView(U" "); });
		static_assert(not requires(T&& v) { std::move(v).leftTrimmedView(); });
		static_assert(not requires(const T&& v) { std::move(v).leftTrimmedView(); });
		static_assert(not requires(T&& v) { std::move(v).leftTrimmedView(U" "); });
		static_assert(not requires(const T&& v) { std::move(v).leftTrimmedView(U" "); });
		static_assert(not requires(T&& v) { std::move(v).rightTrimmedView(); });
		static_assert(not requires(const T&& v) { std::move(v).rightTrimmedView(); });
		static_assert(not requires(T&& v) { std::move(v).rightTrimmedView(U" "); });
		static_assert(not requires(const T&& v) { std::move(v).rightTrimmedView(U" "); });
		static_assert(not requires(const T& v) { v.map([](char32) {}); });
	}

	static_assert(not std::is_convertible_v<StringView, String>);
	static_assert(not std::is_convertible_v<std::u32string_view, String>);
	static_assert(not std::is_convertible_v<SivViewAdapter, String>);
	static_assert(std::is_convertible_v<const std::u32string&, String>);
	static_assert(not std::is_constructible_v<String, std::nullptr_t>);
	static_assert(not std::is_assignable_v<String&, std::nullptr_t>);
	static_assert(std::same_as<decltype(String{}.str()), std::u32string>);
	static_assert(std::same_as<decltype(std::declval<const String&>().toUTF32()), const std::u32string&>);
	static_assert(std::same_as<decltype(String{}.toUTF32()), std::u32string>);
	static_assert(std::same_as<decltype(String{}.append(U'a')), String>);
	static_assert(std::same_as<decltype(String{} += U'a'), String>);
	static_assert(std::same_as<decltype(String{} << U'a'), String>);
	static_assert(std::same_as<decltype(String{}.splitAt(0)), String::SplitResult>);
	static_assert(not std::is_convertible_v<String::SplitResult, std::pair<String, String>>);
	static_assert(noexcept(std::declval<const String&>().subview()));
	static_assert(noexcept(std::declval<String&>().pop_front()));
	static_assert(noexcept(std::declval<String&>().pop_front_N(1)));
	static_assert(noexcept(std::declval<String&>().pop_back()));
	static_assert(noexcept(std::declval<String&>().pop_back_N(1)));
}

TEST_CASE("String.contracts_and_storage_transfer")
{
	CheckStringBorrowing<String>();

	// Owning storage transfer via str(), toUTF32(), and release()
	String s(64, U'x');
	const auto storage = s.data();
	auto underlying = std::move(s).str();
	CHECK((underlying.data()) == (storage));
	CHECK((underlying.size()) == (size_t{ 64 }));

	s.assign(128, U'y');
	const auto utf32Storage = s.data();
	auto movedUTF32 = std::move(s).toUTF32();
	CHECK((movedUTF32.data()) == (utf32Storage));
	CHECK((movedUTF32.size()) == (size_t{ 128 }));

	s.assign(128, U'z');
	s.release();
	CHECK(s.isEmpty());
	CHECK((s.capacity()) == (String{}.capacity()));

	// Rvalue fluent chaining reuses allocated storage
	String chain = U"a\U0001F600bc";
	chain.reserve(128);
	const auto chainStorage = chain.data();
	auto result = std::move(chain).drop(1).filter([](char32 ch) { return ch <= U'z'; }).append(U'd');
	CHECK((result) == (U"bcd"));
	CHECK((result.data()) == (chainStorage));
}

TEST_CASE("String.construction_and_overload_unification")
{
	const String str = U"abcdef";
	std::u32string u32 = U"abcdef";
	const std::u32string cu32 = U"abcdef";
	const std::u32string_view stdsv = U"abcdef";
	const StringView sv = U"abcdef";
	const SivViewAdapter adapter{ U"abcdef" };

	// Constructors (implicit/explicit/range/literal/substring)
	String implicitFromU32 = cu32;
	CHECK((implicitFromU32) == (U"abcdef"));
	{
		std::u32string movedU32(64, U'z');
		const auto movedPtr = movedU32.data();
		String fromMovedU32{ std::move(movedU32) };
		CHECK((fromMovedU32.data()) == (movedPtr));
	}
	CHECK((String(3, U'k')) == (U"kkk"));
	CHECK((String{ U'a', U'b', U'c' }) == (U"abc"));
	CHECK((String{ str.begin() + 1, str.begin() + 4 }) == (U"bcd"));
	CHECK((String{ std::from_range, Array<char32>{ U'x', U'y', U'z' } }) == (U"xyz"));
	CHECK((U"ab\0cd"_s.size()) == (size_t{ 5 }));
	CHECK((String{ sv }) == (U"abcdef"));
	CHECK((String{ stdsv }) == (U"abcdef"));
	CHECK((String{ adapter }) == (U"abcdef"));
	CHECK((String{ U"abcdef", 2 }) == (U"ab"));
	CHECK((String{ U"abcdef", 2, 3 }) == (U"cde"));
	CHECK_THROWS_AS((void) String(sv, 7), std::out_of_range);

	const auto checkUnified = [&](const auto& src)
	{
		CHECK((String{ src, 2 }) == (U"cdef"));
		CHECK((String{ src, 2, 3 }) == (U"cde"));

		String t;
		t = src;
		CHECK((t) == (U"abcdef"));

		t.assign(src);
		CHECK((t) == (U"abcdef"));
		t.assign(src, 2);
		CHECK((t) == (U"cdef"));
		t.assign(src, 1, 3);
		CHECK((t) == (U"bcd"));
		CHECK((String{}.assign(src)) == (U"abcdef"));
		CHECK((String{}.assign(src, 1, 2)) == (U"bc"));

		t = U"[]";
		t.insert(1, src);
		CHECK((t) == (U"[abcdef]"));
		t = U"[]";
		t.insert(1, src, 2, 2);
		CHECK((t) == (U"[cd]"));
		CHECK((String{ U"[]" }.insert(1, src)) == (U"[abcdef]"));
		CHECK((String{ U"[]" }.insert(1, src, 4)) == (U"[ef]"));

		t = U"0";
		t.append(src).append(src, 4).append(src, 1, 2);
		CHECK((t) == (U"0abcdefefbc"));
		CHECK((String{ U"0" }.append(src).append(src, 1, 2)) == (U"0abcdefbc"));

		t = U"0";
		t += src;
		CHECK((t) == (U"0abcdef"));
		CHECK((String{ U"0" } += src) == (U"0abcdef"));

		t = U"0123";
		t.replace(1, 2, src);
		CHECK((t) == (U"0abcdef3"));
		t.replace(t.begin() + 1, t.begin() + 7, src);
		CHECK((t) == (U"0abcdef3"));
		CHECK((String{ U"0123" }.replace(1, 2, src)) == (U"0abcdef3"));
		{
			String r = U"0123";
			CHECK((std::move(r).replace(r.begin() + 1, r.begin() + 3, src)) == (U"0abcdef3"));
		}

		const String hay = U"__abcdef__abcdef__";
		CHECK((hay.find(src)) == (size_t{ 2 }));
		CHECK((hay.rfind(src)) == (size_t{ 10 }));
		CHECK((hay.find_first_of(src)) == (size_t{ 2 }));
		CHECK((hay.find_first_not_of(src)) == (size_t{ 0 }));
		CHECK((hay.find_last_of(src)) == (size_t{ 15 }));
		CHECK((hay.find_last_not_of(src)) == (size_t{ 17 }));
		CHECK((str.compare(src)) == (0));
	};

	checkUnified(str);
	checkUnified(u32);
	checkUnified(cu32);
	checkUnified(stdsv);
	checkUnified(sv);
	checkUnified(adapter);

	// C-string (ptr, count) vs (StringView, pos, count), move assign, self-aliasing
	String s;
	s = U"xy";
	CHECK((s) == (U"xy"));
	s = { U'p', U'q' };
	CHECK((s) == (U"pq"));
	{
		std::u32string movedU32(64, U'm');
		const auto movedPtr = movedU32.data();
		s = std::move(movedU32);
		CHECK((s.data()) == (movedPtr));
	}
	{
		String movedStr(64, U'r');
		const auto movedPtr = movedStr.data();
		s.assign(std::move(movedStr));
		CHECK((s.data()) == (movedPtr));
	}
	{
		std::u32string movedU32(64, U'u');
		const auto movedPtr = movedU32.data();
		s.assign(std::move(movedU32));
		CHECK((s.data()) == (movedPtr));
	}

	s.assign(U"abcdef", 2);
	CHECK((s) == (U"ab"));
	s.append(U"abcdef", 2).append(U"abcdef", 2, 2);
	CHECK((s) == (U"ababcd"));
	s.insert(2, U"XYZZ", 2);
	CHECK((s) == (U"abXYabcd"));
	s.assign(s);
	CHECK((s) == (U"abXYabcd"));
	s.assign(s.subview(2, 4));
	CHECK((s) == (U"XYab"));
	s.append(s);
	CHECK((s) == (U"XYabXYab"));
	s += s;
	CHECK((s) == (U"XYabXYabXYabXYab"));
	s.insert(1, s.subview(0, 2));
	CHECK((s.starts_with(U"XXYYab")));
	s.replace(0, 2, s.subview(2, 2));
	CHECK((s.starts_with(U"YYYYab")));
	s += U'!';
	s += { U'1', U'2' };
	CHECK((s.ends_with(U"!12")));
	CHECK((str.compare(U"abcdef")) == (0));
	CHECK((str.compare(SivViewAdapter{ U"abcdeg" })) < (0));
}

TEST_CASE("String.access_capacity_and_storage")
{
	String s = U"abcd";
	CHECK((s.get_allocator()) == (std::allocator<char32>{}));
	CHECK_FALSE(s.empty());
	CHECK_FALSE(s.isEmpty());
	CHECK(static_cast<bool>(s));
	CHECK((s.size()) == (size_t{ 4 }));
	CHECK((s.ssize()) == (int64{ 4 }));
	CHECK((s.size_bytes()) == (4 * sizeof(char32)));
	CHECK((s.length()) == (size_t{ 4 }));
	CHECK(s.max_size() > size_t{ 0 });
	CHECK(s.indexInBounds(3));
	CHECK_FALSE(s.indexInBounds(4));
	CHECK((s[1]) == (U'b'));
	CHECK((s.at(2)) == (U'c'));
	CHECK_THROWS_AS((void) s.at(4), std::out_of_range);
	CHECK((s.front()) == (U'a'));
	CHECK((s.back()) == (U'd'));
	CHECK((s.c_str()[4]) == (U'\0'));
	CHECK((s.str()) == (std::u32string{ U"abcd" }));
	CHECK((static_cast<StringView>(s)) == (U"abcd"));

	// Iterators
	CHECK((String{ s.begin(), s.end() }) == (U"abcd"));
	CHECK((String{ s.cbegin(), s.cend() }) == (U"abcd"));
	CHECK((String{ s.rbegin(), s.rend() }) == (U"dcba"));
	CHECK((String{ s.crbegin(), s.crend() }) == (U"dcba"));

	// substr, subview, subspan
	CHECK((s.substr(1, 2)) == (U"bc"));
	CHECK_THROWS_AS((void) s.substr(5), std::out_of_range);
	const StringView sv = s.subview(1, 2);
	CHECK((sv) == (U"bc"));
	CHECK((sv.data()) == (s.data() + 1));
	CHECK((s.subview(1, 99)) == (U"bcd"));
	CHECK(s.subview(5).isEmpty());

	auto sp = s.subspan(1, 2);
	CHECK((sp.data()) == (s.data() + 1));
	sp[0] = U'B';
	CHECK((s) == (U"aBcd"));
	const auto csp = std::as_const(s).subspan(2, 2);
	CHECK((csp[0]) == (U'c'));

	// reserve, capacity, shrink_to_fit, resize, resize_and_overwrite, swap, clear
	s.reserve(256);
	CHECK(s.capacity() >= size_t{ 256 });
	s.resize(6, U'!');
	CHECK((s) == (U"aBcd!!"));
	s.resize(8);
	CHECK((s[6]) == (U'\0'));
	CHECK((s[7]) == (U'\0'));
	s.resize(2);
	CHECK((s) == (U"aB"));
	s.resize_and_overwrite(5, [](char32* buf, size_t n) noexcept
	{
		for (size_t i = 0; i < n; ++i)
		{
			buf[i] = static_cast<char32>(U'0' + i);
		}
		return size_t{ 4 };
	});
	CHECK((s) == (U"0123"));

	String other = U"xy";
	s.swap(other);
	CHECK((s) == (U"xy"));
	CHECK((other) == (U"0123"));
	swap(s, other);
	CHECK((s) == (U"0123"));
	s.clear();
	CHECK(s.isEmpty());
	s.shrink_to_fit();
	CHECK(s.isEmpty());
}

TEST_CASE("String.modifiers_and_ranges")
{
	const Array<char32> range = { U'a', U'b', U'c' };
	String s;
	s.assign_range(range);
	CHECK((s) == (U"abc"));
	s.append_range(Array<char32>{ U'd', U'e' });
	CHECK((s) == (U"abcde"));
	s.insert_range(s.begin() + 2, Array<char32>{ U'X', U'Y' });
	CHECK((s) == (U"abXYcde"));
	CHECK((String{}.assign_range(range).append_range(Array<char32>{ U'!' })) == (U"abc!"));

	// push / pop / operator <<
	s = U"bc";
	s.push_front(U'a');
	s.push_back(U'd');
	s << U'e';
	CHECK((s) == (U"abcde"));
	s.pop_front();
	s.pop_back();
	CHECK((s) == (U"bcd"));
	s.pop_front_N(2);
	CHECK((s) == (U"d"));
	s.pop_front_N(99);
	CHECK(s.isEmpty());
	s = U"abcd";
	s.pop_back_N(2);
	CHECK((s) == (U"ab"));
	s.pop_back_N(99);
	CHECK(s.isEmpty());
	CHECK((String{ U"a" } << U'b') == (U"ab"));

	// erase / erase_at / erase_all / erase_first / *_if / keep_if / fill
	s = U"abcdef";
	s.erase(1, 2);
	CHECK((s) == (U"adef"));
	s.erase(s.begin() + 1);
	CHECK((s) == (U"aef"));
	s.erase(s.begin() + 1, s.end());
	CHECK((s) == (U"a"));
	CHECK((String{ U"abc" }.insert(1, U"XY").erase(0, 1)) == (U"XYbc"));

	String erased = U"abcd";
	CHECK((&(erased.erase_at(1))) == (&erased));
	CHECK((erased) == (U"acd"));
	CHECK_THROWS_AS(erased.erase_at(3), std::out_of_range);
	CHECK_THROWS_AS((void) String{ U"xy" }.erase_at(2), std::out_of_range);
	CHECK((String{ U"xyz" }.erase_at(0)) == (U"yz"));

	String ea = U"ab_cd_ab_ef";
	ea.reserve(128);
	const auto eaStorage = ea.data();
	ea.erase_all(U'_');
	CHECK((ea) == (U"abcdabef"));
	ea.erase_all(U"ab");
	CHECK((ea) == (U"cdef"));
	CHECK((ea.data()) == (eaStorage));
	ea.erase_all(U"");
	CHECK((ea) == (U"cdef"));
	String eaAlias = U"ababcc";
	eaAlias.erase_all(eaAlias.subview(0, 2));
	CHECK((eaAlias) == (U"cc"));
	ea.erase_all_if([](char32 ch) { return ch == U'd' || ch == U'f'; });
	CHECK((ea) == (U"ce"));
	CHECK((String{ U"a1b2" }.erase_all(U'1').erase_all(U"2")) == (U"ab"));
	CHECK_THROWS_AS((void) ea.erase_all_if([](char32) -> bool { throw std::runtime_error("pred"); }), std::runtime_error);

	String ef = U"ab_cd_ab_cd";
	CHECK(ef.erase_first(U'_'));
	CHECK((ef) == (U"abcd_ab_cd"));
	CHECK_FALSE(ef.erase_first(U'?'));
	CHECK_FALSE(ef.erase_first(U""));
	CHECK(ef.erase_first(U"ab"));
	CHECK((ef) == (U"cd_ab_cd"));
	CHECK_FALSE(ef.erase_first(U"xyz"));
	CHECK(ef.erase_first_if([](char32 ch) { return ch == U'_'; }));
	CHECK((ef) == (U"cdab_cd"));
	CHECK_FALSE(ef.erase_first_if([](char32 ch) { return ch == U'!'; }));

	CHECK((String{ U"a1b2" }.keep_if([](char32 ch) { return ch >= U'a'; })) == (U"ab"));

	String filled(5, U'a');
	CHECK((&(filled.fill(U'b'))) == (&filled));
	CHECK((filled) == (U"bbbbb"));
	filled.reserve(64);
	const auto filledStorage = filled.data();
	auto movedFilled = std::move(filled).fill(U'c').append(U'!');
	CHECK((movedFilled) == (U"ccccc!"));
	CHECK((movedFilled.data()) == (filledStorage));
}

TEST_CASE("String.search_compare_and_equality")
{
	const String s = U"ab_cd_ab_ef";
	CHECK(s.starts_with(U'a'));
	CHECK(s.starts_with(U"ab_"));
	CHECK(s.starts_with(StringView{ U"ab" }));
	CHECK(s.ends_with(U'f'));
	CHECK(s.ends_with(U"_ef"));
	CHECK(s.ends_with(StringView{ U"ef" }));
	CHECK(s.contains(U'd'));
	CHECK(s.contains(U"cd_"));
	CHECK(s.contains(StringView{ U"ab" }));
	CHECK_FALSE(s.contains(U"zz"));

	CHECK((String{ U"Siv3D" }.case_insensitive_compare(U"siv3d")) == (0));
	CHECK((String{ U"abc" }.case_insensitive_compare(U"ABD")) < (0));
	CHECK(String{ U"Hello" }.case_insensitive_equals(U"hElLo"));
	CHECK_FALSE(String{ U"Hello" }.case_insensitive_equals(U"World"));

	// Deterministic equality & <=> across SIMD lane boundaries
	for (const size_t len : { size_t{ 0 }, size_t{ 1 }, size_t{ 3 }, size_t{ 4 }, size_t{ 7 }, size_t{ 8 },
		size_t{ 15 }, size_t{ 16 }, size_t{ 31 }, size_t{ 32 }, size_t{ 33 }, size_t{ 64 }, size_t{ 257 }, size_t{ 1025 } })
	{
		String a(len, U'a');
		for (size_t i = 0; i < len; ++i)
		{
			a[i] = static_cast<char32>(U'a' + (i % 26));
		}
		String b = a;
		CHECK((a) == (a));
		CHECK((a) == (b));
		CHECK((a) == (b.c_str()));
		CHECK((a <=> b) == (std::strong_ordering::equal));
		CHECK((a <=> b.c_str()) == (std::strong_ordering::equal));
		CHECK((a) != (a + U'z'));

		if (0 < len)
		{
			for (const size_t diffPos : { size_t{ 0 }, (len / 2), (len - 1) })
			{
				String c = a;
				++c[diffPos];
				CHECK((a) != (c));
				CHECK((a) != (c.c_str()));
				CHECK((a < c));
				CHECK(((a <=> c.c_str()) < 0));
			}
		}
	}
}

TEST_CASE("String.slicing_split_and_trim")
{
	const String u = U"a\U0001F600bc";
	CHECK((u.take(2)) == (U"a\U0001F600"));
	CHECK((u.take(99)) == (u));
	CHECK((u.tail(2)) == (U"bc"));
	CHECK((u.tail(99)) == (u));
	CHECK((u.drop(1)) == (U"\U0001F600bc"));
	CHECK(u.drop(100).isEmpty());
	CHECK((u.take_while([](char32 ch) { return ch != U'b'; })) == (U"a\U0001F600"));
	CHECK((u.drop_while([](char32 ch) { return ch != U'b'; })) == (U"bc"));
	CHECK((u.drop_while([](char32) { return false; })) == (u));
	CHECK(u.drop_while([](char32) { return true; }).isEmpty());
	CHECK_THROWS_AS((void) String{ U"abc" }.take_while([](char32) -> bool { throw std::runtime_error("pred"); }), std::runtime_error);

	// split / splitView / splitAt / splitLines
	const String csv = U"alpha,beta,";
	CHECK((csv.split(U',')) == (Array<String>{ U"alpha", U"beta", U"" }));
	const auto parts = csv.splitView(U',');
	REQUIRE((parts.size()) == (size_t{ 3 }));
	CHECK((parts[0].data()) == (csv.data()));
	CHECK((parts[1].data()) == (csv.data() + 6));
	CHECK((csv.splitAt(5)) == (String::SplitResult{ .prefix = U"alpha", .suffix = U",beta," }));
	CHECK((csv.splitAt(0)) == (String::SplitResult{ U"", csv }));
	CHECK((csv.splitAt(csv.size())) == (String::SplitResult{ csv, U"" }));
	CHECK((csv.splitAt(String::npos)) == (String::SplitResult{ csv, U"" }));
	CHECK(String{}.splitAt(0) == String::SplitResult{});

	const auto [prefix, suffix] = String{ u }.splitAt(2);
	CHECK(prefix == U"a\U0001F600");
	CHECK(suffix == U"bc");

	const String ml = U"alpha\r\nbeta\rgamma\n";
	const auto lines = ml.splitLines();
	CHECK((lines) == (Array<StringView>{ U"alpha", U"beta", U"gamma", U"" }));
	CHECK((lines[0].data()) == (ml.data()));

	// trim / trimmed / trimmedView (default + custom char set)
	const String padded = U" \t\u3000hello\u3000\r\n ";
	const StringView tv = padded.trimmedView();
	const StringView ltv = padded.leftTrimmedView();
	const StringView rtv = padded.rightTrimmedView();
	CHECK((tv) == (U"\u3000hello\u3000"));
	CHECK((tv.data()) == (padded.data() + 2));
	CHECK((ltv) == (U"\u3000hello\u3000\r\n "));
	CHECK((ltv.data()) == (padded.data() + 2));
	CHECK((rtv) == (U" \t\u3000hello\u3000"));
	CHECK((rtv.data()) == (padded.data()));
	CHECK((padded.trimmed()) == (tv));
	CHECK((padded.leftTrimmed()) == (ltv));
	CHECK((padded.rightTrimmed()) == (rtv));
	CHECK((String{ padded }.trim()) == (tv));
	CHECK((String{ padded }.leftTrim()) == (ltv));
	CHECK((String{ padded }.rightTrim()) == (rtv));

	const String custom = U"--==Siv3D==--";
	CHECK((custom.trimmedView(U"-=")) == (U"Siv3D"));
	CHECK((custom.trimmedView(U"-=").data()) == (custom.data() + 4));
	CHECK((custom.leftTrimmedView(U"-=")) == (U"Siv3D==--"));
	CHECK((custom.rightTrimmedView(U"-=")) == (U"--==Siv3D"));
	CHECK((String{ custom }.trim(U"-=")) == (U"Siv3D"));
	CHECK((String{ custom }.leftTrim(U"-=")) == (U"Siv3D==--"));
	CHECK((String{ custom }.rightTrim(U"-=")) == (U"--==Siv3D"));
}

TEST_CASE("String.text_transforms_and_distance")
{
	// Case & padding transforms (in-place &, rvalue &&, non-mutating const&)
	CHECK((String{ U"123hello" }.capitalize()) == (U"123Hello"));
	CHECK((String{ U"123hello" }.capitalized()) == (U"123Hello"));
	CHECK((String{ U"AbCあ" }.lowercase()) == (U"abcあ"));
	CHECK((String{ U"AbCあ" }.lowercased()) == (U"abcあ"));
	CHECK((String{ U"AbCあ" }.uppercase()) == (U"ABCあ"));
	CHECK((String{ U"AbCあ" }.uppercased()) == (U"ABCあ"));
	CHECK((String{ U"AbCあ" }.swapcase()) == (U"aBcあ"));
	CHECK((String{ U"AbCあ" }.swapcased()) == (U"aBcあ"));

	CHECK((String{ U"a\tb" }.expandTabs(2)) == (U"a  b"));
	CHECK((String{ U"ab\r\ncde" }.layout(2)) == (U"ab\ncd\ne"));
	CHECK((String{ U"42" }.leftPad(4, U'0')) == (U"0042"));
	CHECK((String{ U"42" }.leftPadded(4, U'0')) == (U"0042"));
	CHECK((String{ U"42" }.rightPad(4, U'.')) == (U"42.."));
	CHECK((String{ U"42" }.rightPadded(4, U'.')) == (U"42.."));
	CHECK((String{ U"ab" }.repeat(3)) == (U"ababab"));
	CHECK_THROWS_AS((void) String{ U"ab" }.repeat(String{}.max_size()), std::length_error);
	CHECK((String{ U"<a&b>" }.xml_escape()) == (U"&lt;a&amp;b&gt;"));
	CHECK((String{ U"<a&b>" }.xml_escaped()) == (U"&lt;a&amp;b&gt;"));

	// In-place replace preserves storage when unmatched or newStr.size() <= oldStr.size()
	String s = U"abc--abc--abc";
	s.reserve(128);
	const auto storage = s.data();
	s.replace(U"ZZZ", U"Y");
	CHECK((s) == (U"abc--abc--abc"));
	CHECK((s.data()) == (storage));
	s.replace(U"abc", U"XYZ");
	CHECK((s) == (U"XYZ--XYZ--XYZ"));
	CHECK((s.data()) == (storage));
	s.replace(U"XYZ", U"k");
	CHECK((s) == (U"k--k--k"));
	CHECK((s.data()) == (storage));
	s.replace(U"--", U"");
	CHECK((s) == (U"kkk"));
	CHECK((s.data()) == (storage));
	s.replace(U'k', U'm');
	CHECK((s) == (U"mmm"));
	CHECK((s.replaced(U'm', U'n')) == (U"nnn"));
	CHECK((s.replaced(U"mm", U"XY")) == (U"XYm"));

	// Self-aliasing and rvalue replace
	String aliased = U"ababcc";
	aliased.replace(aliased.subview(0, 2), aliased.subview(4, 2));
	CHECK((aliased) == (U"cccccc"));
	String aliasedShrink = U"abcabc";
	aliasedShrink.replace(U"abc", aliasedShrink.subview(0, 1));
	CHECK((aliasedShrink) == (U"aa"));
	String rv = U"foo_bar_foo";
	rv.reserve(128);
	const auto rvStorage = rv.data();
	auto rvResult = std::move(rv).replace(U"foo", U"x");
	CHECK((rvResult) == (U"x_bar_x"));
	CHECK((rvResult.data()) == (rvStorage));

	// replace_if / replaceFirst / replaceAll / replacedAll
	String rif = U"a1b2";
	rif.replace_if([](char32 ch) { return (U'0' <= ch) && (ch <= U'9'); }, U'#');
	CHECK((rif) == (U"a#b#"));
	CHECK((String{ U"a1b2" }.replaced_if([](char32 ch) { return ch == U'1'; }, U'!')) == (U"a!b2"));
	CHECK_THROWS_AS((void) rif.replace_if([](char32) -> bool { throw std::runtime_error("pred"); }, U'x'), std::runtime_error);

	CHECK((String{ U"a1b22c" }.replaceFirst(U"\\d+"_re, U"#")) == (U"a#b22c"));
	CHECK((String{ U"a1b22c" }.replacedFirst(U"\\d+"_re, U"#")) == (U"a#b22c"));
	CHECK((String{ U"a1b22c" }.replaceAll(U"\\d+"_re, U"#")) == (U"a#b#c"));
	{
		const String html = UR"(<Div class="Test">Hello <SPAN>World</SPAN></Div>)";
		const String result = html.replacedAll(U"<(/?)([A-Za-z][A-Za-z0-9]*)([^>]*)>"_re,
			[](const MatchResults& m) { return U"<{}{}{}>"_fmt(m[1], m[2].lowercased(), m[3]); });
		CHECK((result) == (UR"(<div class="Test">Hello <span>World</span></div>)"));
	}
	{
		String text = U"I have 8 apples, 9 oranges, and 10 bananas.";
		text.replaceAll(U"\\d+"_re, [](const MatchResults& m) { return Format(Parse<int32>(m[0]) + 1); });
		CHECK((text) == (U"I have 9 apples, 10 oranges, and 11 bananas."));
	}

	CHECK((String{ U"kitten" }.levenshteinDistanceFrom(U"sitting")) == (size_t{ 3 }));
	CHECK((String{ U"kitten" }.levenshteinDistanceTo(U"sitting")) == (size_t{ 3 }));
}

TEST_CASE("String.algorithms_and_random")
{
	String s = U"a\U0001F600bc";
	CHECK(s.all([](char32 ch) { return ch != U'\0'; }));
	CHECK(s.any([](char32 ch) { return ch == U'b'; }));
	CHECK(s.none([](char32 ch) { return ch == U'z'; }));
	CHECK(s.contains_if([](char32 ch) { return ch == U'c'; }));
	CHECK((String{ U"ababa" }.count(U'a')) == (int64{ 3 }));
	CHECK((String{ U"aaa" }.count(U"aa")) == (int64{ 2 }));
	CHECK((s.count_if([](char32 ch) { return ch <= U'z'; })) == (int64{ 3 }));
	CHECK((s.fetch(2, U'?')) == (U'b'));
	CHECK((s.fetch(9, U'?')) == (U'?'));
	CHECK((s.get_if(1)) == (&s[1]));
	CHECK((std::as_const(s).get_if(1)) == (&s[1]));
	CHECK((s.get_if(4)) == (nullptr));
	CHECK((s.find_if([](char32 ch) { return ch == U'b'; })) == (&s[2]));
	CHECK((s.find_if([](char32 ch) { return ch == U'z'; })) == (nullptr));
	CHECK((s.indexOf_if([](char32 ch) { return ch == U'b'; })) == (Optional<size_t>{ 2 }));
	CHECK((s.indexOf_if([](char32 ch) { return ch == U'z'; })) == (none));

	// Iteration, filter, map, values_at, without*
	String collected;
	size_t idxSum = 0;
	int64 sidxSum = 0;
	String{ U"xyz" }.each([&](char32 ch) { collected.push_back(ch); });
	String{ U"xyz" }.each_index([&](size_t i, char32) { idxSum += i; });
	String{ U"xyz" }.each_sindex([&](ptrdiff_t i, char32) { sidxSum += i; });
	CHECK((collected) == (U"xyz"));
	CHECK((idxSum) == (size_t{ 3 }));
	CHECK((sidxSum) == (int64{ 3 }));

	String rev;
	String{ U"xyz" }.reverse_each([&](char32 ch) { rev.push_back(ch); });
	CHECK((rev) == (U"zyx"));
	String revView;
	for (const char32 ch : String{ U"xyz" }.reverse_view())
	{
		revView.push_back(ch);
	}
	CHECK((revView) == (U"zyx"));

	CHECK((s.filter([](char32 ch) { return ch <= U'z'; })) == (U"abc"));
	CHECK_THROWS_AS((void) s.filter([](char32) -> bool { throw std::runtime_error("pred"); }), std::runtime_error);
	CHECK((String{ U"abc" }.map([](char32 ch) { return static_cast<int32>(ch); })) == (Array<int32>{ 97, 98, 99 }));
	CHECK((String{ U"abcde" }.values_at({ 4, 0, 2 })) == (U"eac"));
	CHECK_THROWS_AS((void) String{ U"abc" }.values_at({ 3 }), std::out_of_range);
	CHECK((String{ U"abac" }.without(U'a')) == (U"bc"));
	CHECK((String{ U"ab_cd_ab" }.without(U"ab")) == (U"_cd_"));
	CHECK((String{ U"abcd" }.without_at(1)) == (U"acd"));
	CHECK_THROWS_AS((void) String{ U"ab" }.without_at(2), std::out_of_range);
	CHECK((String{ U"a1b2" }.without_if([](char32 ch) { return ch < U'a'; })) == (U"ab"));

	// Reordering & deduplication
	CHECK((String{ U"abcd" }.reverse()) == (U"dcba"));
	CHECK((String{ U"abcd" }.reversed()) == (U"dcba"));
	CHECK((String{ U"abcdef" }.rotate(2)) == (U"cdefab"));
	CHECK((String{ U"abcdef" }.rotated(2)) == (U"cdefab"));
	CHECK(String{ U"abccde" }.isSorted());
	CHECK_FALSE(String{ U"acb" }.isSorted());
	CHECK((String{ U"dcab" }.sort()) == (U"abcd"));
	CHECK((String{ U"dcab" }.sorted()) == (U"abcd"));
	CHECK((String{ U"dcab" }.rsort()) == (U"dcba"));
	CHECK((String{ U"dcab" }.rsorted()) == (U"dcba"));
	CHECK((String{ U"acbd" }.sort_by([](char32 a, char32 b) { return a > b; })) == (U"dcba"));
	CHECK((String{ U"acbd" }.sorted_by([](char32 a, char32 b) { return a > b; })) == (U"dcba"));
	CHECK_THROWS_AS((void) String{ U"ba" }.sort_by([](char32, char32) -> bool { throw std::runtime_error("cmp"); }), std::runtime_error);

	String dup = U"abracadabra_abracadabra";
	dup.reserve(128);
	const auto dupStorage = dup.data();
	dup.stable_unique();
	CHECK((dup) == (U"abrcd_"));
	CHECK((dup.data()) == (dupStorage));
	CHECK((String{ U"abracadabra" }.stable_uniqued()) == (U"abrcd"));
	CHECK((String{ U"abracadabra" }.sort_and_unique()) == (U"abcdr"));
	CHECK((String{ U"abracadabra" }.sorted_and_uniqued()) == (U"abcdr"));
	CHECK((String{ U"aaabbbccaa" }.unique_consecutive()) == (U"abca"));
	CHECK((String{ U"aaabbbccaa" }.uniqued_consecutive()) == (U"abca"));

	// Deterministic random (choice & / const& / &&, shuffle / shuffled)
	DefaultRNG rng1{ uint64{ 54321 } };
	DefaultRNG rng2{ uint64{ 54321 } };
	String alpha = U"abcdefgh";
	char32& chosenRef = alpha.choice(rng1);
	const char32 chosenVal = std::as_const(alpha).choice(rng2);
	CHECK((chosenRef) == (chosenVal));
	chosenRef = U'Z';
	CHECK(alpha.contains(U'Z'));
	CHECK((String{ U"x" }.choice(rng1)) == (U'x'));
	CHECK_THROWS_AS((void) String{}.choice(rng1), std::out_of_range);

	String base = U"abcdefgh";
	DefaultRNG rng3{ uint64{ 777 } };
	DefaultRNG rng4{ uint64{ 777 } };
	const String shufCopy = base.shuffled(rng3);
	String shufMut = base;
	shufMut.shuffle(rng4);
	CHECK((shufCopy) == (shufMut));
	CHECK((shufMut.sorted()) == (base));
	CHECK((String{ base }.shuffle().sorted()) == (base));
}

TEST_CASE("String.encoding_format_and_operators")
{
	const String unicode = U"Aあ\U0001F600";
	CHECK((Unicode::FromUTF8(unicode.toUTF8())) == (unicode));
	CHECK((Unicode::FromUTF16(unicode.toUTF16())) == (unicode));
	CHECK((Unicode::FromWstring(unicode.toWstr())) == (unicode));
	CHECK((unicode.toUTF32()) == (std::u32string{ U"Aあ\U0001F600" }));
	CHECK((std::hash<String>{}(unicode)) == (unicode.hash()));

	// operator + (all lvalue/rvalue combinations + rvalue buffer reuse)
	const String a = U"foo";
	const String b = U"bar";
	const StringView sv = U"baz";
	CHECK((a + b) == (U"foobar"));
	CHECK((a + U"baz") == (U"foobaz"));
	CHECK((a + U'!') == (U"foo!"));
	CHECK((U"pre_" + b) == (U"pre_bar"));
	CHECK((U'[' + b) == (U"[bar"));
	CHECK((a + sv) == (U"foobaz"));
	CHECK((sv + b) == (U"bazbar"));
	CHECK((String{ a } + String{ b }) == (U"foobar"));
	CHECK((String{ a } + b) == (U"foobar"));
	CHECK((String{ a } + U"baz") == (U"foobaz"));
	CHECK((String{ a } + U'!') == (U"foo!"));
	CHECK((a + String{ b }) == (U"foobar"));
	CHECK((U"pre_" + String{ b }) == (U"pre_bar"));
	CHECK((U'[' + String{ b }) == (U"[bar"));
	CHECK((String{ a } + sv) == (U"foobaz"));
	CHECK((sv + String{ b }) == (U"bazbar"));
	{
		String lhs = U"foo";
		lhs.reserve(128);
		const auto ptr = lhs.data();
		String cat = std::move(lhs) + sv;
		CHECK((cat) == (U"foobaz"));
		CHECK((cat.data()) == (ptr));
	}

	// Stream I/O & Formatter
	std::ostringstream oss;
	oss << String{ U"Siv3D" };
	CHECK((oss.str()) == ("Siv3D"));
	std::wostringstream woss;
	woss << String{ U"Siv3D" };
	CHECK((woss.str()) == (L"Siv3D"));
	std::basic_ostringstream<char32> u32oss;
	u32oss << unicode;
	CHECK((u32oss.str()) == (std::u32string{ U"Aあ\U0001F600" }));

	String readStr;
	std::istringstream iss("hello world");
	iss >> readStr;
	CHECK((readStr) == (U"hello"));
	std::wistringstream wiss(L"Siv3D v8");
	wiss >> readStr;
	CHECK((readStr) == (U"Siv3D"));

	CHECK((Format(String{ U"fmt" })) == (U"fmt"));
	CHECK((U"[{}]"_fmt(String{ U"abc" })) == (U"[abc]"));
}

[[nodiscard]]
static std::u32string RandomString(const size_t length, DefaultRNG& rng)
{
	std::u32string s;
	s.reserve(length);
	for (size_t i = 0; i < length; ++i)
	{
		s.push_back(static_cast<char32>(Random(0x10000, 0x10FFFF, rng)));
	}
	return s;
}

TEST_CASE("String.levenshteinDistanceFrom.Benchmark", "[.benchmark]")
{
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;

	DefaultRNG rng{ uint64{ 42 } };
	Bench bench;
	bench.title("String::levenshteinDistanceFrom");

	for (const size_t len : { size_t{ 0 }, size_t{ 10 }, size_t{ 100 }, size_t{ 1000 }, size_t{ 4000 } })
	{
		const String a = RandomString(len, rng);
		const String b = RandomString(len, rng);
		const std::string n = std::to_string(len);
		bench.run("random/" + n, [&]() { doNotOptimizeAway(a.levenshteinDistanceFrom(b)); });

		if (len)
		{
			const String repeated(len, U'a');
			String edited = repeated;
			edited[len / 2] = U'b';
			bench.run("single edit/" + n, [&]() { doNotOptimizeAway(repeated.levenshteinDistanceFrom(edited)); });
		}
	}
}

TEST_CASE("String.operator ==.Benchmark", "[.benchmark]")
{
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;

	constexpr size_t Lengths[] = { 0, 3, 5, 8, 10, 15, 20, 31, 32, 100, 445, 999, 9999 };

	const auto runBenchSuite = [&](const char* title, const auto makeString)
	{
		DefaultRNG rng{ uint64{ 42 } };
		Bench bench;
		bench.title(title);

		for (const size_t len : Lengths)
		{
			const auto s = makeString(RandomString(len, rng));
			auto t = s;
			const std::string n = std::to_string(len);
			bench.run("equal/" + n, [&]() { doNotOptimizeAway(s == t); });

			if (len)
			{
				t.back() = U'X';
				bench.run("last differs/" + n, [&]() { doNotOptimizeAway(s == t); });

				t.back() = s.back();
				t.front() = U'X';
				bench.run("first differs/" + n, [&]() { doNotOptimizeAway(s == t); });
			}
		}
	};

	runBenchSuite("std::u32string::operator ==", [](std::u32string s) { return s; });
	runBenchSuite("String::operator ==", [](std::u32string s) { return String{ std::move(s) }; });
}
