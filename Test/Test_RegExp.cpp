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

# include <concepts>
# include <stdexcept>
# include <utility>
# include "Siv3DTest.hpp"

namespace
{
	template <class T>
	concept HasTemporaryBegin = requires { std::declval<T&&>().begin(); };

	static_assert(std::same_as<decltype(std::declval<const MatchResults&>()[0]), const StringView&>);
	static_assert(std::same_as<decltype(std::declval<MatchResults&&>()[0]), StringView>);
	static_assert(not HasTemporaryBegin<MatchResults>);
}

TEST_CASE("RegExp.match_search_and_full_match")
{
	const RegExp pattern{ U"b" };
	REQUIRE(pattern.isValid());
	CHECK(pattern.match(U"ba"));
	CHECK_FALSE(pattern.match(U"ab"));
	const auto found = pattern.search(U"ab");
	REQUIRE(found.size() == 1);
	CHECK(found[0] == U"b");
	const auto& view = pattern.search(U"ab")[0];
	CHECK(view == U"b");
	CHECK(pattern.search(U"aa").isEmpty());
	CHECK(pattern.fullMatch(U"b"));
	CHECK_FALSE(pattern.fullMatch(U"ba"));
	CHECK_FALSE(pattern.fullMatch(U"ab"));

	// A shorter first choice can still backtrack to a whole-string match.
	CHECK(U"a|ab"_re.fullMatch(U"ab"));
	CHECK(U"a+?"_re.fullMatch(U"aaa"));
	const auto keep = U"a\\Kb"_re;
	CHECK(keep.fullMatch(U"ab"));
	const auto suffix = keep.match(U"ab");
	REQUIRE(suffix);
	CHECK(suffix[0] == U"b");
}

TEST_CASE("RegExp.captures_and_utf32")
{
	constexpr StringView text = U"\U0001F600漢12 漢"_sv;
	const auto pattern = U"(\\p{Han})([0-9]+)?"_re;
	const auto matches = pattern.findAll(text);
	REQUIRE(matches.size() == 2);
	REQUIRE(matches[0].size() == 3);
	REQUIRE(matches[1].size() == 3);
	CHECK(matches[0][0] == U"漢12");
	CHECK(matches[0][1].data() == (text.data() + 1));
	CHECK(matches[0][2] == U"12");
	CHECK(matches[1][0] == U"漢");
	CHECK(matches[1][2].empty());
	CHECK(U"a\0b"_re.fullMatch(U"a\0b"_sv));
	CHECK(U"\\X"_re.fullMatch(U"e\u0301"));
	CHECK(U"(?<=abc)\\z"_re.search(U"123abc"));

	// Cyrillic Tje was added in Unicode 16.0.
	CHECK(U"\\p{Lu}"_re.fullMatch(U"\u1C89"));
	CHECK(U"(?i)\u1C89"_re.fullMatch(U"\u1C8A"));
}

TEST_CASE("RegExp.zero_width_matches")
{
	const auto check = [](const RegExp& pattern, const StringView input, const size_t count, const StringView expected)
	{
		const auto matches = pattern.findAll(input);
		CHECK(matches.size() == count);
		for (const auto& match : matches)
		{
			REQUIRE(match.size() == 1);
			CHECK(match[0].empty());
		}

		CHECK(pattern.replaceAll(input, U"#") == expected);
		size_t calls = 0;
		const String result = pattern.replaceAll(input, [&](const MatchResults&)
		{
			++calls;
			return String{ U"#" };
		});
		CHECK(result == expected);
		CHECK(calls == count);
	};

	check(U"(?=b)"_re, U"ab", 1, U"a#b");
	check(U"^"_re, U"ab", 1, U"#ab");
	check(U"$"_re, U"ab", 1, U"ab#");
	check(U""_re, U"あ\U0001F600", 3, U"#あ#\U0001F600#");
	check(U""_re, StringView{}, 1, U"#");
	CHECK(U""_re.fullMatch(StringView{}));
	CHECK(RegExp{ StringView{} }.fullMatch(U""));
	CHECK(U"(?=b)"_re.replaceFirst(U"ab", U"#") == U"a#b");
	CHECK(U"a*"_re.replaceAll(U"aa", U"#") == U"##");
	CHECK(U"a\\K"_re.replaceAll(U"aa", U"#") == U"a#a#");
}

TEST_CASE("RegExp.invalid_pattern_preserves_input")
{
	for (const auto& pattern : { RegExp{}, U"("_re })
	{
		CHECK_FALSE(pattern);
		CHECK_FALSE(pattern.fullMatch(U"abc"));
		CHECK(pattern.match(U"abc").empty());
		CHECK(pattern.search(U"abc").empty());
		CHECK(pattern.findAll(U"abc").empty());

		constexpr StringView input = U"abc"_sv;
		String text{ input };
		CHECK(text.replaceFirst(pattern, U"#") == input);
		CHECK(text.replaceAll(pattern, U"#") == input);
		CHECK(input.replacedFirst(pattern, U"#") == input);
		CHECK(input.replacedAll(pattern, U"#") == input);
		const auto unused = [](const MatchResults&) -> String { throw std::runtime_error{ "unexpected match" }; };
		CHECK(input.replacedAll(pattern, unused) == input);
		CHECK(text.replaceAll(pattern, unused) == input);
	}
}

TEST_CASE("RegExp.replacement_and_callback_exception")
{
	const auto pattern = U"(aa)"_re;
	CHECK(pattern.findAll(U"aaa").size() == 1);
	CHECK(pattern.replaceFirst(U"aaaa", U"$1") == U"$1aa");
	CHECK(pattern.replaceAll(U"bbb", U"x") == U"bbb");
	CHECK(U"(?<=\\Ka)a"_re.replaceAll(U"aaa", U"#") == U"##");

	String text = U"aaaa";
	size_t calls = 0;
	CHECK_THROWS_AS(text.replaceAll(pattern, [&](const MatchResults& match)
	{
		if (++calls == 2)
		{
			throw std::runtime_error{ "replacement" };
		}
		return match[1].uppercased();
	}), std::runtime_error);
	CHECK(calls == 2);
	CHECK(text == U"aaaa");
	CHECK(pattern.replaceAll(text, U"x") == U"xx");
}

TEST_CASE("RegExp.compiled_pattern_lifetime")
{
	RegExp source = U"a"_re;
	RegExp pattern = std::move(source);
	CHECK_FALSE(source);
	CHECK(source.replaceAll(U"aa", U"x") == U"aa");

	const String result = pattern.replaceAll(U"aa", [&](const MatchResults& match)
	{
		pattern = U"b"_re;
		return match[0].toString() + U"!";
	});
	CHECK(result == U"a!a!");
	CHECK(pattern.fullMatch(U"b"));
}
