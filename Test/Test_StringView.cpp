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

namespace
{
	struct CustomStringViewOwner
	{
		char32 buffer[5] = { U'x', U'a', U'b', U'c', U'y' };

		constexpr const char32* begin() const noexcept { return buffer; }
		constexpr const char32* end() const noexcept { return (buffer + 5); }
		constexpr const char32* data() const noexcept { return buffer; }
		constexpr size_t size() const noexcept { return 5; }

		constexpr operator StringView() const noexcept
		{
			return StringView{ (buffer + 1), 3 };
		}
	};

	template <class T>
	constexpr bool CanMapVoidView = requires(const T& view) { view.map([](char32) {}); };

	static_assert(std::ranges::enable_view<StringView>);
	static_assert(std::ranges::borrowed_range<StringView>);
	static_assert(not CanMapVoidView<StringView>);
	static_assert(noexcept(StringView{ std::declval<const String&>() }));
	static_assert(noexcept(std::declval<StringView>().compare(StringView{})));
	static_assert(noexcept(std::declval<StringView>().compare(U"")));
	static_assert(not noexcept(std::declval<StringView>().compare(0, 0, StringView{})));
	static_assert(not noexcept(std::declval<StringView>().compare(0, 0, StringView{}, 0, 0)));
	static_assert(not noexcept(std::declval<StringView>().compare(0, 0, U"")));
	static_assert(not noexcept(std::declval<StringView>().compare(0, 0, U"", 0)));
	static_assert(noexcept(std::declval<StringView>().find_first_not_of(U"a", 0, 1)));
	static_assert(noexcept(std::declval<StringView>().find_first_not_of(U"a", 0)));
	static_assert(noexcept(std::declval<StringView>().splitAt(0)));
	static_assert(std::same_as<decltype(std::declval<StringView>().take(0)), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().tail(0)), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().drop(0)), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().take_while([](char32) { return true; })), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().drop_while([](char32) { return true; })), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().trimmed()), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().trimmed(StringView{})), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().leftTrimmed()), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().leftTrimmed(StringView{})), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().rightTrimmed()), StringView>);
	static_assert(std::same_as<decltype(std::declval<StringView>().rightTrimmed(StringView{})), StringView>);
	static_assert(noexcept(std::declval<StringView>().take(0)));
	static_assert(noexcept(std::declval<StringView>().tail(0)));
	static_assert(noexcept(std::declval<StringView>().drop(0)));
	static_assert(noexcept(std::declval<StringView>().trimmed()));
	static_assert(noexcept(std::declval<StringView>().trimmed(StringView{})));
	static_assert(noexcept(std::declval<StringView>().leftTrimmed()));
	static_assert(noexcept(std::declval<StringView>().leftTrimmed(StringView{})));
	static_assert(noexcept(std::declval<StringView>().rightTrimmed()));
	static_assert(noexcept(std::declval<StringView>().rightTrimmed(StringView{})));
	static_assert(noexcept(std::declval<StringView>().get_if(0)));
	static_assert(noexcept(std::declval<StringView>().reverse_view()));
	static_assert(noexcept(std::declval<StringView>().count(StringView{})));
}

TEST_CASE("StringView.construction_and_access")
{
	constexpr StringView emptyView;
	static_assert(emptyView.empty());
	static_assert(emptyView.isEmpty());
	static_assert(not static_cast<bool>(emptyView));
	static_assert(emptyView.size() == 0);
	static_assert(emptyView.ssize() == 0);
	static_assert(emptyView.size_bytes() == 0);
	static_assert(emptyView.length() == 0);
	static_assert(not emptyView.indexInBounds(0));
	static_assert(emptyView.max_size() > 0);

	constexpr StringView lit = U"abc\0d"_sv;
	static_assert(lit.size() == 5);
	static_assert(lit.ssize() == 5);
	static_assert(lit.size_bytes() == (5 * sizeof(char32)));
	static_assert(lit.length() == 5);
	static_assert(static_cast<bool>(lit));
	static_assert(lit.indexInBounds(4));
	static_assert(not lit.indexInBounds(5));
	static_assert(lit[0] == U'a');
	static_assert(lit.at(3) == U'\0');
	static_assert(lit.front() == U'a');
	static_assert(lit.back() == U'd');
	static_assert(lit.view() == std::u32string_view{ U"abc\0d", 5 });
	static_assert(static_cast<std::u32string_view>(lit) == std::u32string_view{ U"abc\0d", 5 });

	static constexpr CustomStringViewOwner customOwner;
	constexpr StringView fromCustom{ customOwner };
	static_assert(fromCustom == U"abc");
	CHECK((fromCustom) == (U"abc"));

	const String owner = U"alpha,beta";
	const std::u32string stdStr = U"hello";
	const Array<char32> chars = { U'S', U'i', U'v' };
	const std::span<const char32> span{ chars };

	CHECK((StringView{ owner }.data()) == (owner.data()));
	CHECK((StringView{ stdStr }) == (U"hello"));
	CHECK((StringView{ std::u32string_view{ U"sv" } }) == (U"sv"));
	CHECK((StringView{ U"abcdef", 3 }) == (U"abc"));
	CHECK((StringView{ owner.data(), 5 }) == (U"alpha"));
	CHECK((StringView{ chars }) == (U"Siv"));
	CHECK((StringView{ chars }.data()) == (chars.data()));
	CHECK((StringView{ span }) == (U"Siv"));
	CHECK((StringView{ owner }.toString()) == (owner));

	// Temporary String passed to StringView parameter remains valid for the full-expression
	const auto measure = [](StringView v) { return v.size(); };
	CHECK((measure(String{ U"temporary" })) == (size_t{ 9 }));

	// Iterators
	const StringView sv = U"abcd";
	CHECK((String{ sv.begin(), sv.end() }) == (U"abcd"));
	CHECK((String{ sv.cbegin(), sv.cend() }) == (U"abcd"));
	CHECK((String{ sv.rbegin(), sv.rend() }) == (U"dcba"));
	CHECK((String{ sv.crbegin(), sv.crend() }) == (U"dcba"));

	// Mutating view bounds, copy, substr, swap
	StringView v = U"abcdef";
	v.remove_prefix(2);
	CHECK((v) == (U"cdef"));
	v.remove_suffix(1);
	CHECK((v) == (U"cde"));
	CHECK((v.substr(1, 2)) == (U"de"));
	CHECK((v.substr(1, 99)) == (U"de"));
	CHECK((v.substr(3)) == (U""));
	CHECK_THROWS_AS((void) v.at(3), std::out_of_range);
	CHECK_THROWS_AS((void) v.substr(4), std::out_of_range);

	char32 buf[4] = {};
	CHECK((v.copy(buf, 2, 1)) == (size_t{ 2 }));
	CHECK((StringView{ buf, 2 }) == (U"de"));
	CHECK_THROWS_AS((void) v.copy(buf, 1, 4), std::out_of_range);

	StringView other = U"xy";
	v.swap(other);
	CHECK((v) == (U"xy"));
	CHECK((other) == (U"cde"));
	swap(v, other);
	CHECK((v) == (U"cde"));
	v.clear();
	CHECK(v.isEmpty());
}

TEST_CASE("StringView.search_and_compare")
{
	constexpr StringView sv = U"ab_cd_ab_ef";
	static_assert(sv.starts_with(U'a'));
	static_assert(not sv.starts_with(U'b'));
	static_assert(sv.starts_with(U"ab_"));
	static_assert(sv.starts_with(StringView{ U"ab" }));
	static_assert(sv.ends_with(U'f'));
	static_assert(sv.ends_with(U"_ef"));
	static_assert(sv.ends_with(StringView{ U"ef" }));
	static_assert(sv.contains(U'd'));
	static_assert(sv.contains(U"cd_"));
	static_assert(sv.contains(StringView{ U"ab" }));
	static_assert(not sv.contains(U"zz"));

	static_assert(sv.find(StringView{ U"ab" }) == 0);
	static_assert(sv.find(StringView{ U"ab" }, 1) == 6);
	static_assert(sv.find(U"ab_x", 0, 3) == 0);
	static_assert(sv.find(U'e') == 9);
	static_assert(sv.find(U"") == 0);
	static_assert(sv.find(U"zz") == StringView::npos);

	static_assert(sv.rfind(StringView{ U"ab" }) == 6);
	static_assert(sv.rfind(StringView{ U"ab" }, 5) == 0);
	static_assert(sv.rfind(U"ab_x", StringView::npos, 3) == 6);
	static_assert(sv.rfind(U'_') == 8);
	static_assert(sv.rfind(U'z') == StringView::npos);

	static_assert(sv.find_first_of(StringView{ U"ef" }) == 9);
	static_assert(sv.find_first_of(U'c') == 3);
	static_assert(sv.find_first_of(U"cdx", 0, 2) == 3);
	static_assert(sv.find_last_of(StringView{ U"ab" }) == 7);
	static_assert(sv.find_last_of(U'a') == 6);
	static_assert(sv.find_first_not_of(StringView{ U"ab_" }) == 3);
	static_assert(sv.find_first_not_of(U'a') == 1);
	static_assert(sv.find_first_not_of(U"ab_x", 0, 3) == 3);
	static_assert(sv.find_last_not_of(StringView{ U"ef_" }) == 7);
	static_assert(sv.find_last_not_of(U'f') == 9);

	// compare and out_of_range
	constexpr StringView abc = U"abcdef";
	static_assert(abc.compare(StringView{ U"abcdef" }) == 0);
	static_assert(abc.compare(U"abcdeg") < 0);
	static_assert(abc.compare(U"abc") > 0);
	CHECK((abc.compare(2, 3, StringView{ U"cde" })) == (0));
	CHECK((abc.compare(6, 0, StringView{ U"" })) == (0));
	CHECK((abc.compare(1, 2, StringView{ U"zzbcyy" }, 2, 2)) == (0));
	CHECK((abc.compare(2, 3, U"cde")) == (0));
	CHECK((abc.compare(2, 2, U"cde", 2)) == (0));
	CHECK_THROWS_AS((void) abc.compare(7, 1, StringView{ U"a" }), std::out_of_range);
	CHECK_THROWS_AS((void) abc.compare(0, 1, StringView{ U"a" }, 2, 1), std::out_of_range);
	CHECK_THROWS_AS((void) abc.compare(7, 1, U"a"), std::out_of_range);
	CHECK_THROWS_AS((void) abc.compare(7, 1, U"a", 1), std::out_of_range);

	// Case-insensitive compare/equals
	CHECK((StringView{ U"Siv3D" }.case_insensitive_compare(U"siv3d")) == (0));
	CHECK((StringView{ U"abc" }.case_insensitive_compare(U"ABD")) < (0));
	CHECK((StringView{ U"abcd" }.case_insensitive_compare(U"ABC")) > (0));
	CHECK((StringView{ U"ab" }.case_insensitive_compare(U"ABC")) < (0));
	CHECK(StringView{ U"Hello123" }.case_insensitive_equals(U"hElLo123"));
	CHECK_FALSE(StringView{ U"Hello" }.case_insensitive_equals(U"Hello!"));

	// Equality & ordering across SIMD lane boundaries
	static_assert(StringView{ U"abc" } == U"abc");
	static_assert((StringView{ U"abc" } <=> StringView{ U"abd" }) < 0);
	static_assert((StringView{ U"abc" } <=> U"ab") > 0);

	for (const size_t len : { size_t{ 0 }, size_t{ 1 }, size_t{ 3 }, size_t{ 4 }, size_t{ 7 }, size_t{ 8 },
		size_t{ 15 }, size_t{ 16 }, size_t{ 31 }, size_t{ 32 }, size_t{ 33 }, size_t{ 64 }, size_t{ 129 } })
	{
		String a(len, U'x');
		for (size_t i = 0; i < len; ++i)
		{
			a[i] = static_cast<char32>(U'a' + (i % 26));
		}
		String b = a;
		const StringView va{ a };
		const StringView vb{ b };
		CHECK((va) == (va));
		CHECK((va) == (vb));
		CHECK((va) == (b.c_str()));
		CHECK((va <=> vb) == (std::strong_ordering::equal));

		if (0 < len)
		{
			for (const size_t diffPos : { size_t{ 0 }, (len / 2), (len - 1) })
			{
				String c = a;
				++c[diffPos];
				CHECK((va) != (StringView{ c }));
				CHECK((va) != (c.c_str()));
				CHECK((va < StringView{ c }));
			}
		}
	}
}

TEST_CASE("StringView.slicing_split_and_trim")
{
	constexpr StringView sv = U"abcdef";
	static_assert(sv.take(0) == U"");
	static_assert(sv.take(3) == U"abc");
	static_assert(sv.take(99) == U"abcdef");
	static_assert(sv.tail(0) == U"");
	static_assert(sv.tail(2) == U"ef");
	static_assert(sv.tail(99) == U"abcdef");
	static_assert(sv.drop(0) == U"abcdef");
	static_assert(sv.drop(2) == U"cdef");
	static_assert(sv.drop(99) == U"");
	static_assert(sv.take_while([](char32 ch) { return ch < U'd'; }) == U"abc");
	static_assert(sv.drop_while([](char32 ch) { return ch < U'd'; }) == U"def");
	static_assert(sv.splitAt(0) == std::pair<StringView, StringView>{ U"", U"abcdef" });
	static_assert(sv.splitAt(2) == std::pair<StringView, StringView>{ U"ab", U"cdef" });
	static_assert(sv.splitAt(6) == std::pair<StringView, StringView>{ U"abcdef", U"" });
	static_assert(sv.splitAt(99) == std::pair<StringView, StringView>{ U"abcdef", U"" });

	// Default trimming removes ASCII control + space only (preserves U+3000)
	constexpr StringView padded{ U"\0 \t\r\n\u3000core\u3000\x7F\x9F ", 14 };
	static_assert(padded.leftTrimmed() == U"\u3000core\u3000\x7F\x9F ");
	static_assert(padded.rightTrimmed() == StringView{ U"\0 \t\r\n\u3000core\u3000", 11 });
	static_assert(padded.trimmed() == U"\u3000core\u3000");
	static_assert(StringView{ U" \t\r\n" }.trimmed().isEmpty());
	static_assert(StringView{}.trimmed().isEmpty());
	static_assert(StringView{ U"--==abc==--" }.trimmed(U"-=") == U"abc");
	static_assert(StringView{ U"--==abc==--" }.leftTrimmed(U"-=") == U"abc==--");
	static_assert(StringView{ U"--==abc==--" }.rightTrimmed(U"-=") == U"--==abc");

	// Zero-copy pointer identity into backing owner
	const String owner = U"  alpha,beta  ";
	const StringView trimmed = StringView{ owner }.trimmed();
	const StringView taken = StringView{ owner }.drop(2).take(5);
	const StringView tailed = StringView{ owner }.rightTrimmed().tail(4);
	const StringView takenWhile = StringView{ owner }.leftTrimmed().take_while([](char32 ch) { return ch != U','; });
	const StringView droppedWhile = StringView{ owner }.leftTrimmed().drop_while([](char32 ch) { return ch != U','; });
	const auto [splitL, splitR] = StringView{ owner }.trimmed().splitAt(5);
	CHECK((trimmed.data()) == (owner.data() + 2));
	CHECK((taken.data()) == (owner.data() + 2));
	CHECK((tailed.data()) == (owner.data() + 8));
	CHECK((takenWhile.data()) == (owner.data() + 2));
	CHECK((droppedWhile.data()) == (owner.data() + 7));
	CHECK((splitL) == (U"alpha"));
	CHECK((splitR) == (U",beta"));
	CHECK((splitL.data()) == (owner.data() + 2));
	CHECK((splitR.data()) == (owner.data() + 7));

	// split & splitView
	CHECK(StringView{ U"" }.split(U',').isEmpty());
	CHECK(StringView{ U"" }.splitView(U',').isEmpty());
	CHECK((StringView{ U"," }.split(U',')) == (Array<String>{ U"", U"" }));
	CHECK((StringView{ U"," }.splitView(U',')) == (Array<StringView>{ U"", U"" }));
	CHECK((StringView{ U"a,b," }.split(U',')) == (Array<String>{ U"a", U"b", U"" }));
	CHECK((StringView{ U"abc" }.splitView(U',')) == (Array<StringView>{ U"abc" }));
	const auto parts = StringView{ owner }.trimmed().splitView(U',');
	REQUIRE((parts.size()) == (size_t{ 2 }));
	CHECK((parts[0].data()) == (owner.data() + 2));
	CHECK((parts[1].data()) == (owner.data() + 8));

	// splitLines handles LF, CRLF, CR without retaining '\r' or '\n'
	CHECK(StringView{}.splitLines().isEmpty());
	CHECK((StringView{ U"single" }.splitLines()) == (Array<StringView>{ U"single" }));
	CHECK((StringView{ U"a\nb\nc" }.splitLines()) == (Array<StringView>{ U"a", U"b", U"c" }));
	CHECK((StringView{ U"a\r\nb\r\nc" }.splitLines()) == (Array<StringView>{ U"a", U"b", U"c" }));
	CHECK((StringView{ U"a\rb\rc" }.splitLines()) == (Array<StringView>{ U"a", U"b", U"c" }));
	CHECK((StringView{ U"\n" }.splitLines()) == (Array<StringView>{ U"", U"" }));
	CHECK((StringView{ U"\r\n" }.splitLines()) == (Array<StringView>{ U"", U"" }));
	CHECK((StringView{ U"\r" }.splitLines()) == (Array<StringView>{ U"", U"" }));
	CHECK((StringView{ U"a\r\n\r\nb\r\r\nc\nd\r\n" }.splitLines())
		== (Array<StringView>{ U"a", U"", U"b", U"", U"c", U"d", U"" }));

	const String ml = U"first\r\nsecond\rthird\n";
	const auto lines = StringView{ ml }.splitLines();
	REQUIRE((lines.size()) == (size_t{ 4 }));
	CHECK((lines[0].data()) == (ml.data()));
	CHECK((lines[1].data()) == (ml.data() + 7));
	CHECK((lines[2].data()) == (ml.data() + 14));
	CHECK((lines) == (Array<StringView>{ U"first", U"second", U"third", U"" }));
	for (const auto line : lines)
	{
		CHECK_FALSE(line.contains(U'\r'));
		CHECK_FALSE(line.contains(U'\n'));
	}
}

TEST_CASE("StringView.text_transforms_and_distance")
{
	CHECK((StringView{ U"123hello World" }.capitalized()) == (U"123Hello World"));
	CHECK((StringView{ U"" }.capitalized()) == (U""));
	CHECK((StringView{ U"AbC123あ" }.lowercased()) == (U"abc123あ"));
	CHECK((StringView{ U"AbC123あ" }.uppercased()) == (U"ABC123あ"));
	CHECK((StringView{ U"AbC123あ" }.swapcased()) == (U"aBc123あ"));

	CHECK((StringView{ U"a\tb\tc" }.expandTabs()) == (U"a    b    c"));
	CHECK((StringView{ U"a\tb" }.expandTabs(2)) == (U"a  b"));
	CHECK((StringView{ U"a\tb" }.expandTabs(0)) == (U"a\tb"));

	CHECK((StringView{ U"ab\r\ncde" }.layout(2)) == (U"ab\ncd\ne"));
	CHECK((StringView{ U"abc" }.layout(0)) == (U"a\nb\nc"));
	CHECK((StringView{ U"" }.layout(4)) == (U""));

	CHECK((StringView{ U"42" }.leftPadded(5, U'0')) == (U"00042"));
	CHECK((StringView{ U"42" }.leftPadded(2, U'0')) == (U"42"));
	CHECK((StringView{ U"42" }.rightPadded(5, U'.')) == (U"42..."));
	CHECK((StringView{ U"42" }.rightPadded(1, U'.')) == (U"42"));

	CHECK((StringView{ U"ab" }.repeat(0)) == (U""));
	CHECK((StringView{ U"ab" }.repeat(3)) == (U"ababab"));
	CHECK((StringView{ U"" }.repeat(5)) == (U""));
	CHECK_THROWS_AS((void) StringView{ U"ab" }.repeat(String{}.max_size()), std::length_error);

	CHECK((StringView{ U"<tag attr=\"a\" single='b'>\\&</tag>" }.xml_escaped())
		== (U"&lt;tag attr=&quot;a&quot; single=&apos;b&apos;&gt;\\&amp;&lt;/tag&gt;"));

	CHECK((StringView{ U"a-b-c" }.replaced(U'-', U'_')) == (U"a_b_c"));
	CHECK((StringView{ U"ab_ab" }.replaced(U"ab", U"XYZ")) == (U"XYZ_XYZ"));
	CHECK((StringView{ U"ab_ab" }.replaced(U"", U"X")) == (U"ab_ab"));
	CHECK((StringView{ U"a1b2" }.replaced_if([](char32 ch) { return (U'0' <= ch) && (ch <= U'9'); }, U'#')) == (U"a#b#"));
	CHECK_THROWS_AS((void) StringView{ U"ab" }.replaced_if([](char32) -> bool { throw std::runtime_error("pred"); }, U'x'), std::runtime_error);
	CHECK((StringView{ U"a1b22c" }.replacedFirst(U"\\d+"_re, U"#")) == (U"a#b22c"));
	CHECK((StringView{ U"a1b22c" }.replacedAll(U"\\d+"_re, U"#")) == (U"a#b#c"));
	CHECK((StringView{ U"a1b2" }.replacedAll(U"\\d+"_re, [](const MatchResults& m) { return U"[{}]"_fmt(m[0]); })) == (U"a[1]b[2]"));

	// Levenshtein distance
	CHECK((StringView{ U"" }.levenshteinDistanceFrom(U"")) == (size_t{ 0 }));
	CHECK((StringView{ U"kitten" }.levenshteinDistanceFrom(U"sitting")) == (size_t{ 3 }));
	CHECK((StringView{ U"kitten" }.levenshteinDistanceTo(U"sitting")) == (size_t{ 3 }));
	CHECK((StringView{ U"あいう" }.levenshteinDistanceFrom(U"あえう")) == (size_t{ 1 }));
}

TEST_CASE("StringView.algorithms_and_random")
{
	constexpr StringView sv = U"abCde";
	static_assert(sv.all([](char32 ch) { return ch >= U'A'; }));
	static_assert(not sv.all([](char32 ch) { return ch >= U'a'; }));
	static_assert(sv.any([](char32 ch) { return ch == U'C'; }));
	static_assert(sv.none([](char32 ch) { return ch == U'z'; }));
	static_assert(sv.contains_if([](char32 ch) { return ch == U'C'; }));
	static_assert(sv.count(U'C') == 1);
	static_assert(sv.count_if([](char32 ch) { return ch >= U'a'; }) == 4);
	static_assert(sv.fetch(2, U'?') == U'C');
	static_assert(sv.fetch(9, U'?') == U'?');
	static_assert(*sv.get_if(2) == U'C');
	static_assert(sv.get_if(5) == nullptr);
	static_assert(*sv.find_if([](char32 ch) { return (U'A' <= ch) && (ch <= U'Z'); }) == U'C');
	static_assert(sv.find_if([](char32 ch) { return ch == U'z'; }) == nullptr);
	static_assert(sv.indexOf_if([](char32 ch) { return (U'A' <= ch) && (ch <= U'Z'); }) == Optional<size_t>{ 2 });
	static_assert(sv.indexOf_if([](char32 ch) { return ch == U'z'; }) == none);
	static_assert(StringView{ U"abccde" }.isSorted());
	static_assert(not StringView{ U"acb" }.isSorted());

	// Overlapping substring count
	CHECK((StringView{ U"aaa" }.count(U"aa")) == (int64{ 2 }));
	CHECK((StringView{ U"aaa" }.count(U"")) == (int64{ 0 }));

	// Iteration helpers
	String collected;
	size_t idxSum = 0;
	int64 sidxSum = 0;
	StringView{ U"xyz" }.each([&](char32 ch) { collected.push_back(ch); });
	StringView{ U"xyz" }.each_index([&](size_t i, char32) { idxSum += i; });
	StringView{ U"xyz" }.each_sindex([&](ptrdiff_t i, char32) { sidxSum += i; });
	CHECK((collected) == (U"xyz"));
	CHECK((idxSum) == (size_t{ 3 }));
	CHECK((sidxSum) == (int64{ 3 }));

	String revEach;
	StringView{ U"xyz" }.reverse_each([&](char32 ch) { revEach.push_back(ch); });
	CHECK((revEach) == (U"zyx"));

	String revView;
	for (const char32 ch : StringView{ U"xyz" }.reverse_view())
	{
		revView.push_back(ch);
	}
	CHECK((revView) == (U"zyx"));

	// filter, map, values_at, without*
	CHECK((StringView{ U"a1b2c" }.filter([](char32 ch) { return ch >= U'a'; })) == (U"abc"));
	CHECK_THROWS_AS((void) StringView{ U"abc" }.filter([](char32) -> bool { throw std::runtime_error("pred"); }), std::runtime_error);
	CHECK((StringView{ U"abc" }.map([](char32 ch) { return static_cast<int32>(ch); })) == (Array<int32>{ 97, 98, 99 }));
	CHECK((StringView{ U"abcde" }.values_at({ 4, 0, 2, 0 })) == (U"eaca"));
	CHECK_THROWS_AS((void) StringView{ U"abc" }.values_at({ 0, 3 }), std::out_of_range);
	CHECK((StringView{ U"abacada" }.without(U'a')) == (U"bcd"));
	CHECK((StringView{ U"ab_cd_ab" }.without(U"ab")) == (U"_cd_"));
	CHECK((StringView{ U"ab" }.without(U"")) == (U"ab"));
	CHECK((StringView{ U"abcd" }.without_at(1)) == (U"acd"));
	CHECK_THROWS_AS((void) StringView{ U"ab" }.without_at(2), std::out_of_range);
	CHECK((StringView{ U"a1b2" }.without_if([](char32 ch) { return ch < U'a'; })) == (U"ab"));

	// Reordering & deduplication
	CHECK((StringView{ U"abcd" }.reversed()) == (U"dcba"));
	CHECK((StringView{ U"abcdef" }.rotated(2)) == (U"cdefab"));
	CHECK((StringView{ U"abcdef" }.rotated(0)) == (U"abcdef"));
	CHECK((StringView{ U"abcdef" }.rotated(9)) == (U"abcdef"));
	CHECK((StringView{ U"dcab" }.sorted()) == (U"abcd"));
	CHECK((StringView{ U"dcab" }.rsorted()) == (U"dcba"));
	CHECK((StringView{ U"acbd" }.sorted_by([](char32 a, char32 b) { return a > b; })) == (U"dcba"));
	CHECK_THROWS_AS((void) StringView{ U"ba" }.sorted_by([](char32, char32) -> bool { throw std::runtime_error("cmp"); }), std::runtime_error);
	CHECK((StringView{ U"abracadabra" }.stable_uniqued()) == (U"abrcd"));
	CHECK((StringView{ U"abracadabra" }.sorted_and_uniqued()) == (U"abcdr"));
	CHECK((StringView{ U"aaabbbccaa" }.uniqued_consecutive()) == (U"abca"));

	// Deterministic random (choice / shuffled)
	DefaultRNG rng1{ uint64{ 12345 } };
	DefaultRNG rng2{ uint64{ 12345 } };
	const StringView alpha = U"abcdefgh";
	const char32 picked1 = alpha.choice(rng1);
	const char32 picked2 = alpha.choice(rng2);
	CHECK((picked1) == (picked2));
	CHECK(alpha.contains(picked1));
	CHECK(alpha.contains(alpha.choice()));
	CHECK_THROWS_AS((void) StringView{}.choice(rng1), std::out_of_range);

	const String shuf1 = alpha.shuffled(rng1);
	const String shuf2 = alpha.shuffled(rng2);
	CHECK((shuf1) == (shuf2));
	CHECK((shuf1.sorted()) == (alpha));
	CHECK((alpha.shuffled().sorted()) == (alpha));
	CHECK(StringView{}.shuffled(rng1).isEmpty());
}

TEST_CASE("StringView.encoding_format_and_operators")
{
	const StringView unicode = U"Aあ\U0001F600";
	CHECK((Unicode::FromUTF8(unicode.toUTF8())) == (unicode));
	CHECK((Unicode::FromUTF16(unicode.toUTF16())) == (unicode));
	CHECK((Unicode::FromWstring(unicode.toWstr())) == (unicode));
	CHECK((unicode.toUTF32()) == (std::u32string{ U"Aあ\U0001F600" }));
	CHECK(StringView{}.toUTF8().empty());

	// Hash consistency
	const String owned{ unicode };
	CHECK((unicode.hash()) == (owned.hash()));
	CHECK((std::hash<StringView>{}(unicode)) == (unicode.hash()));

	// operator + (all 5 friend overloads)
	constexpr StringView left = U"foo";
	constexpr StringView right = U"bar";
	CHECK((left + right) == (U"foobar"));
	CHECK((left + U"baz") == (U"foobaz"));
	CHECK((left + U'!') == (U"foo!"));
	CHECK((U"pre_" + right) == (U"pre_bar"));
	CHECK((U'[' + right) == (U"[bar"));

	// Stream output & Formatter
	std::ostringstream oss;
	oss << StringView{ U"Siv3D" };
	CHECK((oss.str()) == ("Siv3D"));

	std::wostringstream woss;
	woss << StringView{ U"Siv3D" };
	CHECK((woss.str()) == (L"Siv3D"));

	std::basic_ostringstream<char32> u32oss;
	u32oss << unicode;
	CHECK((u32oss.str()) == (std::u32string{ U"Aあ\U0001F600" }));

	CHECK((Format(StringView{ U"fmt" })) == (U"fmt"));
	CHECK((U"[{}]"_fmt(StringView{ U"abc" })) == (U"[abc]"));
}
