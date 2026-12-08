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

TEST_CASE("StringView.view")
{
	static_assert(std::ranges::enable_view<StringView>);
	static_assert(std::ranges::borrowed_range<StringView>);
}

TEST_CASE("StringView.owner_lifetime_contract")
{
	const String owner = U"alpha,beta";
	// A temporary view is safe when its backing owner remains alive.
	const auto data = StringView{ owner }.data();
	CHECK((data) == (owner.data()));
	const auto parts = StringView{ owner }.splitView(U',');
	CHECK((parts) == (Array<StringView>{ U"alpha", U"beta" }));
	CHECK((parts[0].data()) == (owner.data()));
	CHECK((parts[1].data()) == (owner.data() + 6));
	const auto [left, right] = StringView{ owner }.splitAt(5);
	CHECK((left) == (U"alpha"));
	CHECK((right) == (U",beta"));
	CHECK((left.data()) == (owner.data()));
	CHECK((right.data()) == (owner.data() + 5));
	const auto length = [](StringView v) { return v.size(); };
	CHECK((length(String{ U"temporary" })) == (size_t{ 9 }));
	CHECK((StringView{ U"abc" }.map([](char32 ch) { return static_cast<int32>(ch); })) == (Array<int32>{ 97, 98, 99 }));
	CHECK_THROWS_AS((void) StringView{ U"abc" }.filter([](char32) -> bool { throw std::runtime_error("predicate"); }), std::runtime_error);
}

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

TEST_CASE("StringView.range_and_conversion_constructor")
{
	static constexpr CustomStringViewOwner customOwner;
	constexpr StringView converted{ customOwner };
	static_assert(converted == U"abc");
	CHECK((converted) == (U"abc"));

	const Array<char32> chars = { U'S', U'i', U'v' };
	const StringView fromArray{ chars };
	CHECK((fromArray) == (U"Siv"));
	CHECK((fromArray.data()) == (chars.data()));

	const std::span<const char32> span{ chars };
	const StringView fromSpan{ span };
	CHECK((fromSpan) == (U"Siv"));
}

TEST_CASE("StringView.compare_and_splitAt")
{
	constexpr StringView sv = U"abcdef";
	static_assert(sv.splitAt(0).first == U"");
	static_assert(sv.splitAt(0).second == U"abcdef");
	static_assert(sv.splitAt(2).first == U"ab");
	static_assert(sv.splitAt(2).second == U"cdef");
	static_assert(sv.splitAt(6).first == U"abcdef");
	static_assert(sv.splitAt(6).second == U"");
	static_assert(sv.splitAt(99).first == U"abcdef");
	static_assert(sv.splitAt(99).second == U"");

	CHECK((sv.compare(2, 3, StringView{ U"cde" })) == (0));
	CHECK((sv.compare(6, 0, StringView{ U"" })) == (0));
	CHECK((sv.compare(1, 2, StringView{ U"zzbcyy" }, 2, 2)) == (0));
	CHECK((sv.compare(2, 3, U"cde")) == (0));
	CHECK((sv.compare(2, 2, U"cde", 2)) == (0));

	CHECK_THROWS_AS((void) sv.compare(7, 1, StringView{ U"a" }), std::out_of_range);
	CHECK_THROWS_AS((void) sv.compare(0, 1, StringView{ U"a" }, 2, 1), std::out_of_range);
	CHECK_THROWS_AS((void) sv.compare(7, 1, U"a"), std::out_of_range);
	CHECK_THROWS_AS((void) sv.compare(7, 1, U"a", 1), std::out_of_range);
}

TEST_CASE("StringView.splitLines")
{
	CHECK(StringView{}.splitLines().isEmpty());
	CHECK(StringView{ U"" }.splitLines().isEmpty());
	CHECK((StringView{ U"single" }.splitLines()) == (Array<StringView>{ U"single" }));
	CHECK((StringView{ U"a\nb\nc" }.splitLines()) == (Array<StringView>{ U"a", U"b", U"c" }));
	CHECK((StringView{ U"a\r\nb\r\nc" }.splitLines()) == (Array<StringView>{ U"a", U"b", U"c" }));
	CHECK((StringView{ U"a\rb\rc" }.splitLines()) == (Array<StringView>{ U"a", U"b", U"c" }));
	CHECK((StringView{ U"\n" }.splitLines()) == (Array<StringView>{ U"", U"" }));
	CHECK((StringView{ U"\r\n" }.splitLines()) == (Array<StringView>{ U"", U"" }));
	CHECK((StringView{ U"\r" }.splitLines()) == (Array<StringView>{ U"", U"" }));
	CHECK((StringView{ U"a\r\n\r\nb\r\r\nc\nd\r\n" }.splitLines()) == (Array<StringView>{ U"a", U"", U"b", U"", U"c", U"d", U"" }));

	const String owner = U"first\r\nsecond\rthird\n";
	const auto lines = StringView{ owner }.splitLines();
	REQUIRE((lines.size()) == (size_t{ 4 }));
	CHECK((lines[0].data()) == (owner.data()));
	CHECK((lines[1].data()) == (owner.data() + 7));
	CHECK((lines[2].data()) == (owner.data() + 14));
	CHECK((lines) == (Array<StringView>{ U"first", U"second", U"third", U"" }));

	for (const auto line : lines)
	{
		CHECK(not line.contains(U'\r'));
		CHECK(not line.contains(U'\n'));
	}
}

TEST_CASE("StringView.zero_copy_slicing_and_trimming")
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

	constexpr StringView padded{ U"\0 \t\r\n\u3000core\u3000\x7F\x9F ", 14 };
	static_assert(padded.leftTrimmed() == U"\u3000core\u3000\x7F\x9F ");
	static_assert(padded.rightTrimmed() == StringView{ U"\0 \t\r\n\u3000core\u3000", 11 });
	static_assert(padded.trimmed() == U"\u3000core\u3000");
	static_assert(StringView{ U" \t\r\n" }.trimmed().isEmpty());
	static_assert(StringView{}.trimmed().isEmpty());
	static_assert(StringView{ U"--==abc==--" }.trimmed(U"-=") == U"abc");
	static_assert(StringView{ U"--==abc==--" }.leftTrimmed(U"-=") == U"abc==--");
	static_assert(StringView{ U"--==abc==--" }.rightTrimmed(U"-=") == U"--==abc");

	const String owner = U"  alpha,beta  ";
	const StringView trimmed = StringView{ owner }.trimmed();
	const StringView taken = StringView{ owner }.drop(2).take(5);
	const StringView tailed = StringView{ owner }.rightTrimmed().tail(4);
	const StringView takenWhile = StringView{ owner }.leftTrimmed().take_while([](char32 ch) { return ch != U','; });
	const StringView droppedWhile = StringView{ owner }.leftTrimmed().drop_while([](char32 ch) { return ch != U','; });
	CHECK((trimmed) == (U"alpha,beta"));
	CHECK((trimmed.data()) == (owner.data() + 2));
	CHECK((taken) == (U"alpha"));
	CHECK((taken.data()) == (owner.data() + 2));
	CHECK((tailed) == (U"beta"));
	CHECK((tailed.data()) == (owner.data() + 8));
	CHECK((takenWhile) == (U"alpha"));
	CHECK((takenWhile.data()) == (owner.data() + 2));
	CHECK((droppedWhile) == (U",beta  "));
	CHECK((droppedWhile.data()) == (owner.data() + 7));
}

TEST_CASE("StringView.queries_and_text_utilities")
{
	constexpr StringView sv = U"abCde";
	static_assert(*sv.get_if(2) == U'C');
	static_assert(sv.get_if(5) == nullptr);
	static_assert(*sv.find_if([](char32 ch) { return (U'A' <= ch) && (ch <= U'Z'); }) == U'C');
	static_assert(sv.find_if([](char32 ch) { return ch == U'z'; }) == nullptr);
	static_assert(sv.indexOf_if([](char32 ch) { return (U'A' <= ch) && (ch <= U'Z'); }) == Optional<size_t>{ 2 });
	static_assert(sv.indexOf_if([](char32 ch) { return ch == U'z'; }) == none);

	const String owner = U"xyz";
	CHECK((StringView{ owner }.get_if(1)) == (owner.data() + 1));
	CHECK((StringView{ owner }.find_if([](char32 ch) { return ch == U'z'; })) == (owner.data() + 2));

	String reversed;
	for (const char32 ch : StringView{ owner }.reverse_view())
	{
		reversed.push_back(ch);
	}
	CHECK((reversed) == (U"zyx"));

	StringView a = U"one";
	StringView b = U"two";
	swap(a, b);
	CHECK((a) == (U"two"));
	CHECK((b) == (U"one"));

	CHECK((StringView{ U"aaa" }.count(U"aa")) == (2));
	CHECK((StringView{ U"aaa" }.count(U"")) == (0));
	CHECK((StringView{ U"<tag attr=\"a\" single='b'>\\&</tag>" }.xml_escaped())
		== (U"&lt;tag attr=&quot;a&quot; single=&apos;b&apos;&gt;\\&amp;&lt;/tag&gt;"));
	CHECK((StringView{ U"ab\r\ncde" }.layout(2)) == (U"ab\ncd\ne"));
	CHECK((StringView{ U"abc" }.layout(0)) == (U"a\nb\nc"));

	CHECK(StringView{ U"" }.split(U',').isEmpty());
	CHECK(StringView{ U"" }.splitView(U',').isEmpty());
	CHECK((StringView{ U"," }.split(U',')) == (Array<String>{ U"", U"" }));
	CHECK((StringView{ U"," }.splitView(U',')) == (Array<StringView>{ U"", U"" }));
	CHECK((StringView{ U"a,b," }.split(U',')) == (Array<String>{ U"a", U"b", U"" }));
	CHECK((StringView{ U"a,b," }.splitView(U',')) == (Array<StringView>{ U"a", U"b", U"" }));
	CHECK((StringView{ U"abc" }.split(U',')) == (Array<String>{ U"abc" }));
	CHECK((StringView{ U"abc" }.splitView(U',')) == (Array<StringView>{ U"abc" }));
	CHECK((StringView{ U"abracadabra" }.stable_uniqued()) == (U"abrcd"));
}
