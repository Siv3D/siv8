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

[[nodiscard]]
static std::u32string RandomString(size_t length)
{
	std::u32string s;

	s.reserve(length);

	for (size_t i = 0; i < length; ++i)
	{
		s.push_back(static_cast<char32_t>(Random(0x110000)));
	}

	return s;
}

TEST_CASE("String.operator ==")
{
	const String s0 = RandomString(0);
	const String s3 = RandomString(3);
	const String s5 = RandomString(5);
	const String s8 = RandomString(8);
	const String s15 = RandomString(15);
	const String s9999 = RandomString(9999);
	const String s10000a = (s9999 + U'a');
	const String s10000b = (s9999 + U'b');
	const String sa10000 = (U'a' + s9999);
	const String sb10000 = (U'b' + s9999);

	CHECK((s0) == (s0));
	CHECK((s3) == (s3));
	CHECK((s5) == (s5));
	CHECK((s8) == (s8));
	CHECK((s15) == (s15));

	CHECK((s9999) == (s9999));
	CHECK((s10000a) == (s10000a));
	CHECK((s10000b) == (s10000b));
	CHECK((sa10000) == (sa10000));
	CHECK((sb10000) == (sb10000));

	CHECK((s0) != (s3));
	CHECK((s0) != (s9999));
	CHECK((s3) != (s5));
	CHECK((s3) != (s9999));
	CHECK((s5) != (s8));
	CHECK((s5) != (s9999));
	CHECK((s8) != (s15));
	CHECK((s8) != (s9999));
	CHECK((s15) != (s9999));

	CHECK((s9999) != (s0));
	CHECK((s9999) != (s10000a));
	CHECK((s9999) != (s10000b));
	CHECK((s9999) != (sa10000));
	CHECK((s9999) != (sb10000));

	CHECK((s10000a) != (s0));
	CHECK((s10000a) != (s9999));
	CHECK((s10000a) != (s10000b));
	CHECK((s10000a) != (sa10000));
	CHECK((s10000a) != (sb10000));

	CHECK((s10000b) != (s0));
	CHECK((s10000b) != (s9999));
	CHECK((s10000b) != (s10000a));
	CHECK((s10000b) != (sa10000));
	CHECK((s10000b) != (sb10000));

	CHECK((sa10000) != (s0));
	CHECK((sa10000) != (s9999));
	CHECK((sa10000) != (s10000a));
	CHECK((sa10000) != (s10000b));
	CHECK((sa10000) != (sb10000));

	CHECK((sb10000) != (s0));
	CHECK((sb10000) != (s9999));
	CHECK((sb10000) != (s10000a));
	CHECK((sb10000) != (s10000b));
	CHECK((sb10000) != (sa10000));
}

TEST_CASE("String.replacedAll")
{
	{
		const String text = UR"(<Div class="Test">Hello <SPAN>World</SPAN></Div>)";
		const String result = text.replacedAll(U"<(/?)([A-Za-z][A-Za-z0-9]*)([^>]*)>"_re,
			[](const MatchResults& match)
			{
				return U"<{}{}{}>"_fmt(match[1], match[2].lowercased(), match[3]);
			});
		const String expected = UR"(<div class="Test">Hello <span>World</span></div>)";
		CHECK((result) == (expected));
	}

	{
		const String text = U"I have 8 apples, 9 oranges, and 10 bananas.";
		const String result = text.replacedAll(U"\\d+"_re,
			[](const MatchResults& match)
			{
				return Format(Parse<int32>(match[0]) + 1);
			});
		const String expected = U"I have 9 apples, 10 oranges, and 11 bananas.";
		CHECK((result) == (expected));
	}
}

# if SIV3D_RUN_BENCHMARK

TEST_CASE("String.levenshteinDistanceFrom.Benchmark")
{
	const ScopedLogSilencer logSilencer;

	{
		const String s0a = RandomString(0);
		const String s0b = RandomString(0);

		const String s10a = RandomString(10);
		const String s10b = RandomString(10);

		const String s100a = RandomString(100);
		const String s100b = RandomString(100);

		const String s1000a = RandomString(1000);
		const String s1000b = RandomString(1000);

		const String s4000a = RandomString(4000);
		const String s4000b = RandomString(4000);

		{
			Bench{}.title("String::levenshteinDistanceFrom").run("s0", [&]() { doNotOptimizeAway(s0a.levenshteinDistanceFrom(s0b)); });
			Bench{}.title("String::levenshteinDistanceFrom").run("s10", [&]() { doNotOptimizeAway(s10a.levenshteinDistanceFrom(s10b)); });
			Bench{}.title("String::levenshteinDistanceFrom").run("s100", [&]() { doNotOptimizeAway(s100a.levenshteinDistanceFrom(s100b)); });
			Bench{}.title("String::levenshteinDistanceFrom").run("s1000", [&]() { doNotOptimizeAway(s1000a.levenshteinDistanceFrom(s1000b)); });
			Bench{}.title("String::levenshteinDistanceFrom").run("s4000", [&]() { doNotOptimizeAway(s4000a.levenshteinDistanceFrom(s4000b)); });
		}
	}
}

TEST_CASE("String.operator ==.Benchmark")
{
	const ScopedLogSilencer logSilencer;
	
	{
		const std::u32string s0 = RandomString(0);
		const std::u32string s3 = RandomString(3);
		const std::u32string s5 = RandomString(5);
		const std::u32string s8 = RandomString(8);
		const std::u32string s10 = RandomString(10);
		const std::u32string s15 = RandomString(15);
		const std::u32string s20 = RandomString(20);
		const std::u32string s31 = RandomString(31);
		const std::u32string s32 = RandomString(32);
		const std::u32string s100 = RandomString(100);
		const std::u32string s445 = RandomString(445);
		const std::u32string s999 = RandomString(999);
		const std::u32string s9999 = RandomString(9999);

		{
			Bench{}.title("std::u32string::operator ==").run("s0", [&]() { doNotOptimizeAway(s0 == s0); });
			Bench{}.title("std::u32string::operator ==").run("s3", [&]() { doNotOptimizeAway(s3 == s3); });
			Bench{}.title("std::u32string::operator ==").run("s5", [&]() { doNotOptimizeAway(s5 == s5); });
			Bench{}.title("std::u32string::operator ==").run("s8", [&]() { doNotOptimizeAway(s8 == s8); });
			Bench{}.title("std::u32string::operator ==").run("s10", [&]() { doNotOptimizeAway(s10 == s10); });
			Bench{}.title("std::u32string::operator ==").run("s15", [&]() { doNotOptimizeAway(s15 == s15); });
			Bench{}.title("std::u32string::operator ==").run("s20", [&]() { doNotOptimizeAway(s20 == s20); });
			Bench{}.title("std::u32string::operator ==").run("s31", [&]() { doNotOptimizeAway(s31 == s31); });
			Bench{}.title("std::u32string::operator ==").run("s32", [&]() { doNotOptimizeAway(s32 == s32); });
			Bench{}.title("std::u32string::operator ==").run("s100", [&]() { doNotOptimizeAway(s100 == s100); });
			Bench{}.title("std::u32string::operator ==").run("s445", [&]() { doNotOptimizeAway(s445 == s445); });
			Bench{}.title("std::u32string::operator ==").run("s999", [&]() { doNotOptimizeAway(s999 == s999); });
			Bench{}.title("std::u32string::operator ==").run("s9999", [&]() { doNotOptimizeAway(s9999 == s9999); });
		}

		{
			std::u32string t0 = s0;
			std::u32string t3 = s3;
			std::u32string t5 = s5;
			std::u32string t8 = s8;
			std::u32string t10 = s10;
			std::u32string t15 = s15;
			std::u32string t20 = s20;
			std::u32string t31 = s31;
			std::u32string t32 = s32;
			std::u32string t100 = s100;
			std::u32string t445 = s445;
			std::u32string t999 = s999;
			std::u32string t9999 = s9999;

			++t3.back();
			++t5.back();
			++t8.back();
			++t10.back();
			++t15.back();
			++t20.back();
			++t31.back();
			++t32.back();
			++t100.back();
			++t445.back();
			++t999.back();
			++t9999.back();

			Bench{}.title("std::u32string::operator ==").run("t0", [&]() { doNotOptimizeAway(s0 == t0); });
			Bench{}.title("std::u32string::operator ==").run("t3", [&]() { doNotOptimizeAway(s3 == t3); });
			Bench{}.title("std::u32string::operator ==").run("t5", [&]() { doNotOptimizeAway(s5 == t5); });
			Bench{}.title("std::u32string::operator ==").run("t8", [&]() { doNotOptimizeAway(s8 == t8); });
			Bench{}.title("std::u32string::operator ==").run("t10", [&]() { doNotOptimizeAway(s10 == t10); });
			Bench{}.title("std::u32string::operator ==").run("t15", [&]() { doNotOptimizeAway(s15 == t15); });
			Bench{}.title("std::u32string::operator ==").run("t20", [&]() { doNotOptimizeAway(s20 == t20); });
			Bench{}.title("std::u32string::operator ==").run("t31", [&]() { doNotOptimizeAway(s31 == t31); });
			Bench{}.title("std::u32string::operator ==").run("t32", [&]() { doNotOptimizeAway(s32 == t32); });
			Bench{}.title("std::u32string::operator ==").run("t100", [&]() { doNotOptimizeAway(s100 == t100); });
			Bench{}.title("std::u32string::operator ==").run("t445", [&]() { doNotOptimizeAway(s445 == t445); });
			Bench{}.title("std::u32string::operator ==").run("t999", [&]() { doNotOptimizeAway(s999 == t999); });
			Bench{}.title("std::u32string::operator ==").run("t9999", [&]() { doNotOptimizeAway(s9999 == t9999); });
		}

		{
			std::u32string u0 = s0;
			std::u32string u3 = s3;
			std::u32string u5 = s5;
			std::u32string u8 = s8;
			std::u32string u10 = s10;
			std::u32string u15 = s15;
			std::u32string u20 = s20;
			std::u32string u31 = s31;
			std::u32string u32 = s32;
			std::u32string u100 = s100;
			std::u32string u445 = s445;
			std::u32string u999 = s999;
			std::u32string u9999 = s9999;

			++u3.front();
			++u5.front();
			++u8.front();
			++u10.front();
			++u15.front();
			++u20.front();
			++u31.front();
			++u32.front();
			++u100.front();
			++u445.front();
			++u999.front();
			++u9999.front();

			Bench{}.title("std::u32string::operator ==").run("u0", [&]() { doNotOptimizeAway(s0 == u0); });
			Bench{}.title("std::u32string::operator ==").run("u3", [&]() { doNotOptimizeAway(s3 == u3); });
			Bench{}.title("std::u32string::operator ==").run("u5", [&]() { doNotOptimizeAway(s5 == u5); });
			Bench{}.title("std::u32string::operator ==").run("u8", [&]() { doNotOptimizeAway(s8 == u8); });
			Bench{}.title("std::u32string::operator ==").run("u10", [&]() { doNotOptimizeAway(s10 == u10); });
			Bench{}.title("std::u32string::operator ==").run("u15", [&]() { doNotOptimizeAway(s15 == u15); });
			Bench{}.title("std::u32string::operator ==").run("u20", [&]() { doNotOptimizeAway(s20 == u20); });
			Bench{}.title("std::u32string::operator ==").run("u31", [&]() { doNotOptimizeAway(s31 == u31); });
			Bench{}.title("std::u32string::operator ==").run("u32", [&]() { doNotOptimizeAway(s32 == u32); });
			Bench{}.title("std::u32string::operator ==").run("u100", [&]() { doNotOptimizeAway(s100 == u100); });
			Bench{}.title("std::u32string::operator ==").run("u445", [&]() { doNotOptimizeAway(s445 == u445); });
			Bench{}.title("std::u32string::operator ==").run("u999", [&]() { doNotOptimizeAway(s999 == u999); });
			Bench{}.title("std::u32string::operator ==").run("u9999", [&]() { doNotOptimizeAway(s9999 == u9999); });
		}
	}

	{
		const String s0 = RandomString(0);
		const String s3 = RandomString(3);
		const String s5 = RandomString(5);
		const String s8 = RandomString(8);
		const String s10 = RandomString(10);
		const String s15 = RandomString(15);
		const String s20 = RandomString(20);
		const String s31 = RandomString(31);
		const String s32 = RandomString(32);
		const String s100 = RandomString(100);
		const String s445 = RandomString(445);
		const String s999 = RandomString(999);
		const String s9999 = RandomString(9999);

		{
			Bench{}.title("String::operator ==").run("s0", [&]() { doNotOptimizeAway(s0 == s0); });
			Bench{}.title("String::operator ==").run("s3", [&]() { doNotOptimizeAway(s3 == s3); });
			Bench{}.title("String::operator ==").run("s5", [&]() { doNotOptimizeAway(s5 == s5); });
			Bench{}.title("String::operator ==").run("s8", [&]() { doNotOptimizeAway(s8 == s8); });
			Bench{}.title("String::operator ==").run("s10", [&]() { doNotOptimizeAway(s10 == s10); });
			Bench{}.title("String::operator ==").run("s15", [&]() { doNotOptimizeAway(s15 == s15); });
			Bench{}.title("String::operator ==").run("s20", [&]() { doNotOptimizeAway(s20 == s20); });
			Bench{}.title("String::operator ==").run("s31", [&]() { doNotOptimizeAway(s31 == s31); });
			Bench{}.title("String::operator ==").run("s32", [&]() { doNotOptimizeAway(s32 == s32); });
			Bench{}.title("String::operator ==").run("s100", [&]() { doNotOptimizeAway(s100 == s100); });
			Bench{}.title("String::operator ==").run("s445", [&]() { doNotOptimizeAway(s445 == s445); });
			Bench{}.title("String::operator ==").run("s999", [&]() { doNotOptimizeAway(s999 == s999); });
			Bench{}.title("String::operator ==").run("s9999", [&]() { doNotOptimizeAway(s9999 == s9999); });
		}

		{
			String t0 = s0;
			String t3 = s3;
			String t5 = s5;
			String t8 = s8;
			String t10 = s10;
			String t15 = s15;
			String t20 = s20;
			String t31 = s31;
			String t32 = s32;
			String t100 = s100;
			String t445 = s445;
			String t999 = s999;
			String t9999 = s9999;

			++t3.back();
			++t5.back();
			++t8.back();
			++t10.back();
			++t15.back();
			++t20.back();
			++t31.back();
			++t32.back();
			++t100.back();
			++t445.back();
			++t999.back();
			++t9999.back();

			Bench{}.title("String::operator ==").run("t0", [&]() { doNotOptimizeAway(s0 == t0); });
			Bench{}.title("String::operator ==").run("t3", [&]() { doNotOptimizeAway(s3 == t3); });
			Bench{}.title("String::operator ==").run("t5", [&]() { doNotOptimizeAway(s5 == t5); });
			Bench{}.title("String::operator ==").run("t8", [&]() { doNotOptimizeAway(s8 == t8); });
			Bench{}.title("String::operator ==").run("t10", [&]() { doNotOptimizeAway(s10 == t10); });
			Bench{}.title("String::operator ==").run("t15", [&]() { doNotOptimizeAway(s15 == t15); });
			Bench{}.title("String::operator ==").run("t20", [&]() { doNotOptimizeAway(s20 == t20); });
			Bench{}.title("String::operator ==").run("t31", [&]() { doNotOptimizeAway(s31 == t31); });
			Bench{}.title("String::operator ==").run("t32", [&]() { doNotOptimizeAway(s32 == t32); });
			Bench{}.title("String::operator ==").run("t100", [&]() { doNotOptimizeAway(s100 == t100); });
			Bench{}.title("String::operator ==").run("t445", [&]() { doNotOptimizeAway(s445 == t445); });
			Bench{}.title("String::operator ==").run("t999", [&]() { doNotOptimizeAway(s999 == t999); });
			Bench{}.title("String::operator ==").run("t9999", [&]() { doNotOptimizeAway(s9999 == t9999); });
		}

		{
			String u0 = s0;
			String u3 = s3;
			String u5 = s5;
			String u8 = s8;
			String u10 = s10;
			String u15 = s15;
			String u20 = s20;
			String u31 = s31;
			String u32 = s32;
			String u100 = s100;
			String u445 = s445;
			String u999 = s999;
			String u9999 = s9999;

			++u3.front();
			++u5.front();
			++u8.front();
			++u10.front();
			++u15.front();
			++u20.front();
			++u31.front();
			++u32.front();
			++u100.front();
			++u445.front();
			++u999.front();
			++u9999.front();

			Bench{}.title("String::operator ==").run("u0", [&]() { doNotOptimizeAway(s0 == u0); });
			Bench{}.title("String::operator ==").run("u3", [&]() { doNotOptimizeAway(s3 == u3); });
			Bench{}.title("String::operator ==").run("u5", [&]() { doNotOptimizeAway(s5 == u5); });
			Bench{}.title("String::operator ==").run("u8", [&]() { doNotOptimizeAway(s8 == u8); });
			Bench{}.title("String::operator ==").run("u10", [&]() { doNotOptimizeAway(s10 == u10); });
			Bench{}.title("String::operator ==").run("u15", [&]() { doNotOptimizeAway(s15 == u15); });
			Bench{}.title("String::operator ==").run("u20", [&]() { doNotOptimizeAway(s20 == u20); });
			Bench{}.title("String::operator ==").run("u31", [&]() { doNotOptimizeAway(s31 == u31); });
			Bench{}.title("String::operator ==").run("u32", [&]() { doNotOptimizeAway(s32 == u32); });
			Bench{}.title("String::operator ==").run("u100", [&]() { doNotOptimizeAway(s100 == u100); });
			Bench{}.title("String::operator ==").run("u445", [&]() { doNotOptimizeAway(s445 == u445); });
			Bench{}.title("String::operator ==").run("u999", [&]() { doNotOptimizeAway(s999 == u999); });
			Bench{}.title("String::operator ==").run("u9999", [&]() { doNotOptimizeAway(s9999 == u9999); });
		}
	}
}


# endif

namespace
{
	template <class T>
	constexpr void CheckStringBorrowing()
	{
		static_assert(not requires(const T&& v) { std::move(v).str(); });
		static_assert(not requires(const T&& v) { std::move(v).toUTF32(); });
		static_assert(not requires(T&& v) { std::move(v).c_str(); });
		static_assert(not requires(const T&& v) { std::move(v).c_str(); });
		static_assert(not requires(T&& v) { std::move(v).subview(); });
		static_assert(not requires(const T&& v) { std::move(v).subview(); });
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
}

TEST_CASE("String.array_like_contract")
{
	CheckStringBorrowing<String>();
	static_assert(std::same_as<decltype(String{}.str()), std::u32string>);
	static_assert(std::same_as<decltype(std::declval<const String&>().toUTF32()), const std::u32string&>);
	static_assert(std::same_as<decltype(String{}.toUTF32()), std::u32string>);
	static_assert(std::same_as<decltype(String{}.append(U'a')), String>);
	static_assert(std::same_as<decltype(String{} += U'a'), String>);
	static_assert(std::same_as<decltype(String{} << U'a'), String>);
	String s = U"a\U0001F600bc";
	CHECK((s.size()) == (size_t{ 4 }));
	CHECK((s.get_if(1)) == (&s[1]));
	CHECK((std::as_const(s).get_if(1)) == (&s[1]));
	CHECK((s.get_if(4)) == (nullptr));
	CHECK((s.find_if([](char32 ch) { return ch == U'b'; })) == (&s[2]));
	CHECK((s.find_if([](char32 ch) { return ch == U'z'; })) == (nullptr));
	CHECK((s.indexOf_if([](char32 ch) { return ch == U'b'; })) == (Optional<size_t>{ 2 }));
	CHECK((s.indexOf_if([](char32 ch) { return ch == U'z'; })) == (none));
	CHECK((s.drop(1)) == (U"\U0001F600bc"));
	CHECK(s.drop(100).isEmpty());
	CHECK((s.drop_while([](char32 ch) { return ch != U'b'; })) == (U"bc"));
	CHECK((s.drop_while([](char32) { return false; })) == (s));
	CHECK(s.drop_while([](char32) { return true; }).isEmpty());
	CHECK((s.filter([](char32 ch) { return ch <= U'z'; })) == (U"abc"));
	s.reserve(128);
	const auto storage = s.data();
	auto result = std::move(s).drop(1).filter([](char32 ch) { return ch <= U'z'; }).append(U'd');
	CHECK((result) == (U"bcd"));
	CHECK((result.data()) == (storage));
	CHECK((String{ U"abc" }.append(StringView{ U"def" })) == (U"abcdef"));
	CHECK((String{ U"abc" }.assign(2, U'z').append(2, U'x')) == (U"zzxx"));
	CHECK((String{ U"abc" }.insert(1, U"XY").erase(0, 1)) == (U"XYbc"));
	CHECK(((String{ U"ab" } += U"cd")) == (U"abcd"));
	CHECK((String{ U"ab" }.keep_if([](char32 ch) { return ch == U'b'; })) == (U"b"));
	CHECK_THROWS_AS((void) result.filter([](char32) -> bool { throw std::runtime_error("predicate"); }), std::runtime_error);
	CHECK_THROWS_AS((void) result.erase_all_if([](char32) -> bool { throw std::runtime_error("predicate"); }), std::runtime_error);
	CHECK_THROWS_AS((void) result.replace_if([](char32) -> bool { throw std::runtime_error("predicate"); }, U'x'), std::runtime_error);
	CHECK_THROWS_AS((void) String{ U"abc" }.take_while([](char32) -> bool { throw std::runtime_error("predicate"); }), std::runtime_error);
	CHECK_THROWS_AS((void) result.sort_by([](char32, char32) -> bool { throw std::runtime_error("comparison"); }), std::runtime_error);
}

TEST_CASE("String.owning_storage_transfer")
{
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

	const String multiline = U"alpha\r\nbeta\rgamma\n";
	CHECK((multiline.splitLines()) == (Array<StringView>{ U"alpha", U"beta", U"gamma", U"" }));
}

TEST_CASE("String.trimmedView_erase_and_fill")
{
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

	const String customPadded = U"--==Siv3D==--";
	CHECK((customPadded.trimmedView(U"-=")) == (U"Siv3D"));
	CHECK((customPadded.trimmedView(U"-=").data()) == (customPadded.data() + 4));
	CHECK((customPadded.leftTrimmedView(U"-=")) == (U"Siv3D==--"));
	CHECK((customPadded.rightTrimmedView(U"-=")) == (U"--==Siv3D"));

	String filled(5, U'a');
	CHECK((&(filled.fill(U'b'))) == (&filled));
	CHECK((filled) == (U"bbbbb"));
	filled.reserve(64);
	const auto filledStorage = filled.data();
	auto movedFilled = std::move(filled).fill(U'c').append(U'!');
	CHECK((movedFilled) == (U"ccccc!"));
	CHECK((movedFilled.data()) == (filledStorage));

	String erased = U"abcd";
	CHECK((&(erased.erase_at(1))) == (&erased));
	CHECK((erased) == (U"acd"));
	CHECK_THROWS_AS(erased.erase_at(3), std::out_of_range);
	CHECK_THROWS_AS((void) String{ U"xy" }.erase_at(2), std::out_of_range);
	CHECK((String{ U"xyz" }.erase_at(0)) == (U"yz"));

	String firstTarget = U"ab_cd_ab_cd";
	CHECK(firstTarget.erase_first(U'_'));
	CHECK((firstTarget) == (U"abcd_ab_cd"));
	CHECK_FALSE(firstTarget.erase_first(U'?'));
	CHECK_FALSE(firstTarget.erase_first(U""));
	CHECK(firstTarget.erase_first(U"ab"));
	CHECK((firstTarget) == (U"cd_ab_cd"));
	CHECK_FALSE(firstTarget.erase_first(U"xyz"));
	CHECK(firstTarget.erase_first_if([](char32 ch) { return ch == U'_'; }));
	CHECK((firstTarget) == (U"cdab_cd"));
	CHECK_FALSE(firstTarget.erase_first_if([](char32 ch) { return ch == U'!'; }));
}

TEST_CASE("String.replace_and_stable_unique")
{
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

	// Self-aliasing replace must stay safe
	String aliased = U"ababcc";
	aliased.replace(aliased.subview(0, 2), aliased.subview(4, 2));
	CHECK((aliased) == (U"cccccc"));
	String aliasedShrink = U"abcabc";
	aliasedShrink.replace(U"abc", aliasedShrink.subview(0, 1));
	CHECK((aliasedShrink) == (U"aa"));

	// Rvalue replace reuses storage
	String rv = U"foo_bar_foo";
	rv.reserve(128);
	const auto rvStorage = rv.data();
	auto rvResult = std::move(rv).replace(U"foo", U"x");
	CHECK((rvResult) == (U"x_bar_x"));
	CHECK((rvResult.data()) == (rvStorage));

	// In-place stable_unique preserves storage
	String dup = U"abracadabra_abracadabra";
	dup.reserve(128);
	const auto dupStorage = dup.data();
	dup.stable_unique();
	CHECK((dup) == (U"abrcd_"));
	CHECK((dup.data()) == (dupStorage));
}

TEST_CASE("String.StringView_overload_unification")
{
	struct SivViewAdapter
	{
		StringView sv;
		constexpr operator StringView() const noexcept { return sv; }
	};

	static_assert(not std::is_convertible_v<StringView, String>);
	static_assert(not std::is_convertible_v<std::u32string_view, String>);
	static_assert(not std::is_convertible_v<SivViewAdapter, String>);
	static_assert(std::is_convertible_v<const std::u32string&, String>);
	static_assert(not std::is_constructible_v<String, std::nullptr_t>);
	static_assert(not std::is_assignable_v<String&, std::nullptr_t>);

	const String str = U"abcdef";
	std::u32string u32 = U"abcdef";
	const std::u32string cu32 = U"abcdef";
	const std::u32string_view stdsv = U"abcdef";
	const StringView sv = U"abcdef";
	const SivViewAdapter adapter{ U"abcdef" };

	// Constructors
	String implicitFromU32 = cu32;
	CHECK((implicitFromU32) == (U"abcdef"));
	{
		std::u32string movedU32(64, U'z');
		const auto movedPtr = movedU32.data();
		String fromMovedU32{ std::move(movedU32) };
		CHECK((fromMovedU32.data()) == (movedPtr));
	}
	CHECK((String{ sv }) == (U"abcdef"));
	CHECK((String{ stdsv }) == (U"abcdef"));
	CHECK((String{ adapter }) == (U"abcdef"));
	CHECK((String{ U"abcdef", 2 }) == (U"ab"));
	CHECK((String{ U"abcdef", 2, 3 }) == (U"cde"));
	CHECK((String{ str, 2 }) == (U"cdef"));
	CHECK((String{ str, 2, 3 }) == (U"cde"));
	CHECK((String{ cu32, 2 }) == (U"cdef"));
	CHECK((String{ cu32, 2, 3 }) == (U"cde"));
	CHECK((String{ stdsv, 2 }) == (U"cdef"));
	CHECK((String{ stdsv, 2, 3 }) == (U"cde"));
	CHECK((String{ sv, 2 }) == (U"cdef"));
	CHECK((String{ sv, 2, 3 }) == (U"cde"));
	CHECK((String{ adapter, 2 }) == (U"cdef"));
	CHECK((String{ adapter, 2, 3 }) == (U"cde"));
	CHECK_THROWS_AS((void) String(sv, 7), std::out_of_range);

	// operator =
	String s;
	s = str;
	CHECK((s) == (U"abcdef"));
	s = u32;
	CHECK((s) == (U"abcdef"));
	s = cu32;
	CHECK((s) == (U"abcdef"));
	s = stdsv;
	CHECK((s) == (U"abcdef"));
	s = sv;
	CHECK((s) == (U"abcdef"));
	s = adapter;
	CHECK((s) == (U"abcdef"));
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

	// assign (& and &&)
	s.assign(str);
	CHECK((s) == (U"abcdef"));
	s.assign(s);
	CHECK((s) == (U"abcdef"));
	s.assign(s.subview(1, 3));
	CHECK((s) == (U"bcd"));
	s.assign(u32);
	CHECK((s) == (U"abcdef"));
	s.assign(cu32);
	CHECK((s) == (U"abcdef"));
	s.assign(stdsv);
	CHECK((s) == (U"abcdef"));
	s.assign(sv);
	CHECK((s) == (U"abcdef"));
	s.assign(adapter);
	CHECK((s) == (U"abcdef"));
	s.assign(U"abcdef", 2);
	CHECK((s) == (U"ab"));
	s.assign(str, 2);
	CHECK((s) == (U"cdef"));
	s.assign(str, 2, 2);
	CHECK((s) == (U"cd"));
	s.assign(cu32, 1, 3);
	CHECK((s) == (U"bcd"));
	s.assign(stdsv, 3);
	CHECK((s) == (U"def"));
	s.assign(adapter, 1, 2);
	CHECK((s) == (U"bc"));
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
	CHECK((String{}.assign(str)) == (U"abcdef"));
	CHECK((String{}.assign(cu32)) == (U"abcdef"));
	CHECK((String{}.assign(stdsv, 1, 2)) == (U"bc"));
	CHECK((String{}.assign(adapter)) == (U"abcdef"));

	// insert (& and &&)
	s = U"[]";
	s.insert(1, str);
	CHECK((s) == (U"[abcdef]"));
	s.insert(1, s.subview(1, 2));
	CHECK((s) == (U"[ababcdef]"));
	s = U"[]";
	s.insert(1, cu32);
	CHECK((s) == (U"[abcdef]"));
	s = U"[]";
	s.insert(1, stdsv, 2, 2);
	CHECK((s) == (U"[cd]"));
	s = U"[]";
	s.insert(1, adapter, 4);
	CHECK((s) == (U"[ef]"));
	s = U"[]";
	s.insert(1, U"abcdef", 2);
	CHECK((s) == (U"[ab]"));
	CHECK((String{ U"[]" }.insert(1, str)) == (U"[abcdef]"));
	CHECK((String{ U"[]" }.insert(1, adapter, 1, 2)) == (U"[bc]"));

	// append (& and &&)
	s = U"0";
	s.append(str).append(cu32).append(stdsv).append(sv).append(adapter);
	CHECK((s) == (U"0abcdefabcdefabcdefabcdefabcdef"));
	s = U"ab";
	s.append(s);
	CHECK((s) == (U"abab"));
	s = U"0";
	s.append(U"abcdef", 2).append(U"abcdef", 2, 2).append(str, 4).append(adapter, 1, 2);
	CHECK((s) == (U"0abcd" U"efbc"));
	CHECK((String{ U"0" }.append(str).append(cu32, 1, 2).append(adapter)) == (U"0abcdefbcabcdef"));

	// operator += (& and &&)
	s = U"";
	s += str;
	s += cu32;
	s += stdsv;
	s += sv;
	s += adapter;
	s += U"!";
	s += U'?';
	s += { U'1', U'2' };
	CHECK((s) == (U"abcdefabcdefabcdefabcdefabcdef!?12"));
	s = U"ab";
	s += s;
	CHECK((s) == (U"abab"));
	CHECK((String{ U"x" } += str) == (U"xabcdef"));
	CHECK((String{ U"x" } += cu32) == (U"xabcdef"));
	CHECK((String{ U"x" } += adapter) == (U"xabcdef"));

	// replace (& and &&)
	s = U"012345";
	s.replace(1, 2, str);
	CHECK((s) == (U"0abcdef345"));
	s.replace(s.begin() + 1, s.begin() + 7, cu32);
	CHECK((s) == (U"0abcdef345"));
	s.replace(1, 6, stdsv);
	CHECK((s) == (U"0abcdef345"));
	s.replace(s.begin() + 1, s.begin() + 7, adapter);
	CHECK((s) == (U"0abcdef345"));
	s.replace(0, 1, s.subview(1, 2));
	CHECK((s) == (U"ababcdef345"));
	CHECK((String{ U"0123" }.replace(1, 2, str)) == (U"0abcdef3"));
	CHECK((String{ U"0123" }.replace(1, 2, adapter)) == (U"0abcdef3"));

	// find, rfind, find_first_of, find_first_not_of, find_last_of, find_last_not_of, compare
	const String hay = U"__abcdef__abcdef__";
	const String needleStr = U"bcd";
	const std::u32string needleU32 = U"bcd";
	const std::u32string_view needleStdSV = U"bcd";
	const StringView needleSV = U"bcd";
	const SivViewAdapter needleAd{ U"bcd" };

	CHECK((hay.find(needleStr)) == (size_t{ 3 }));
	CHECK((hay.find(needleU32)) == (size_t{ 3 }));
	CHECK((hay.find(needleStdSV)) == (size_t{ 3 }));
	CHECK((hay.find(needleSV)) == (size_t{ 3 }));
	CHECK((hay.find(needleAd)) == (size_t{ 3 }));
	CHECK((hay.find(U"bcd")) == (size_t{ 3 }));

	CHECK((hay.rfind(needleStr)) == (size_t{ 11 }));
	CHECK((hay.rfind(needleU32)) == (size_t{ 11 }));
	CHECK((hay.rfind(needleStdSV)) == (size_t{ 11 }));
	CHECK((hay.rfind(needleSV)) == (size_t{ 11 }));
	CHECK((hay.rfind(needleAd)) == (size_t{ 11 }));

	CHECK((hay.find_first_of(needleStr)) == (size_t{ 3 }));
	CHECK((hay.find_first_of(needleU32)) == (size_t{ 3 }));
	CHECK((hay.find_first_of(needleAd)) == (size_t{ 3 }));

	CHECK((hay.find_first_not_of(String{ U"_" })) == (size_t{ 2 }));
	CHECK((hay.find_first_not_of(std::u32string{ U"_" })) == (size_t{ 2 }));
	CHECK((hay.find_first_not_of(SivViewAdapter{ U"_" })) == (size_t{ 2 }));

	CHECK((hay.find_last_of(needleStr)) == (size_t{ 13 }));
	CHECK((hay.find_last_of(needleU32)) == (size_t{ 13 }));
	CHECK((hay.find_last_of(needleAd)) == (size_t{ 13 }));

	CHECK((hay.find_last_not_of(String{ U"_" })) == (size_t{ 15 }));
	CHECK((hay.find_last_not_of(std::u32string{ U"_" })) == (size_t{ 15 }));
	CHECK((hay.find_last_not_of(SivViewAdapter{ U"_" })) == (size_t{ 15 }));

	CHECK((str.compare(str)) == (0));
	CHECK((str.compare(cu32)) == (0));
	CHECK((str.compare(stdsv)) == (0));
	CHECK((str.compare(sv)) == (0));
	CHECK((str.compare(adapter)) == (0));
	CHECK((str.compare(U"abcdef")) == (0));
	CHECK((str.compare(SivViewAdapter{ U"abcdeg" })) < (0));
}
