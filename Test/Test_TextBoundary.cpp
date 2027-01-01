//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <fstream>
# include <sstream>

namespace
{
	// The Unicode test files alternate boundary markers and hexadecimal code points.
	bool ParseExample(const std::string& line, String& text, Array<size_t>& boundaries)
	{
		text.clear();
		boundaries.clear();
		std::istringstream input{ line };
		for (std::string marker; input >> marker;)
		{
			if (marker == "÷")
			{
				boundaries.push_back(text.size());
			}
			else if (marker != "×")
			{
				return false;
			}

			input >> std::ws;
			if (input.eof())
			{
				return (marker == "÷") && (not text.isEmpty());
			}
			uint32 codePoint;
			if (not (input >> std::hex >> codePoint))
			{
				return false;
			}
			text.push_back(static_cast<char32>(codePoint));
		}
		return false;
	}

	void CheckExamples(const char* path, const size_t expectedCount, auto check)
	{
		CAPTURE(path);
		std::ifstream file{ path };
		REQUIRE(file.is_open());
		size_t count = 0;
		String text;
		Array<size_t> boundaries;
		for (std::string line; std::getline(file, line);)
		{
			if (line.empty() || (line.front() == '#'))
			{
				continue;
			}
			++count;
			CAPTURE(count, line);
			REQUIRE(ParseExample(line, text, boundaries));
			check(text, boundaries);
		}
		REQUIRE(file.eof());
		CHECK(count == expectedCount);
	}
}

TEST_CASE("TextBoundary.unicode_grapheme_break_test")
{
	CheckExamples("../../Test/data/unicode/GraphemeBreakTest.txt", 766, [](const String& text, const Array<size_t>& boundaries)
	{
		REQUIRE(boundaries.front() == 0);
		Array<TextRange> expected;
		for (size_t i = 1; i < boundaries.size(); ++i)
		{
			expected.push_back({ boundaries[i - 1], boundaries[i] });
		}
		CHECK(Unicode::GraphemeRanges(text) == expected);
	});
}

TEST_CASE("TextBoundary.unicode_line_break_test")
{
	CheckExamples("../../Test/data/unicode/LineBreakTest.txt", 19'338, [](const String& text, const Array<size_t>& boundaries)
	{
		REQUIRE(boundaries.front() != 0);
		Array<LineBreak> expected(text.size() + 1, LineBreak::Prohibited);
		for (const size_t i : boundaries)
		{
			// The file uses the same marker for allowed breaks, hard breaks and end of text.
			constexpr StringView hardBreaks = U"\r\n\v\f\x85\u2028\u2029";
			expected[i] = hardBreaks.contains(text[i - 1]) ? LineBreak::Mandatory
				: ((i == text.size()) ? LineBreak::EndOfText : LineBreak::Allowed);
		}
		CHECK(Unicode::LineBreaks(text) == expected);
	});
}

TEST_CASE("TextBoundary.original_positions")
{
	using enum LineBreak;
	CHECK(Unicode::GraphemeRanges(U"").isEmpty());
	CHECK(Unicode::LineBreaks(U"") == Array<LineBreak>{ EndOfText });
	CHECK(Unicode::GraphemeRanges(U"か\u3099👩‍🚀A") == Array<TextRange>{ { 0, 2 }, { 2, 5 }, { 5, 6 } });
	CHECK(Unicode::GraphemeRanges(U"🇯🇵👍🏽葛\U000E0100") == Array<TextRange>{ { 0, 2 }, { 2, 4 }, { 4, 6 } });

	constexpr StringView lines = U"あ\r\nい\rう\n";
	CHECK(Unicode::GraphemeRanges(lines) == Array<TextRange>{ { 0, 1 }, { 1, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 } });
	for (const auto mode : { LineBreakMode::Unicode, LineBreakMode::Japanese, LineBreakMode::JapaneseStrict })
	{
		CAPTURE(mode);
		CHECK(Unicode::LineBreaks(lines, mode) == Array<LineBreak>{
			Prohibited, Prohibited, Prohibited, Mandatory, Prohibited, Mandatory, Prohibited, Mandatory });
		CHECK(Unicode::LineBreaks(U"\n\nA", mode) == Array<LineBreak>{ Prohibited, Mandatory, Mandatory, EndOfText });
	}
}

TEST_CASE("TextBoundary.invalid_utf32")
{
	// Even a pair of surrogate values occupies two distinct UTF-32 positions.
	constexpr char32 invalid[]{ U'A', 0xD800, 0xDC00, 0x110000, U'\u0308', U'\0', U'あ' };
	constexpr char32 replaced[]{ U'A', U'\uFFFD', U'\uFFFD', U'\uFFFD', U'\u0308', U'\0', U'あ' };
	const StringView text{ invalid, std::size(invalid) };
	const StringView expected{ replaced, std::size(replaced) };
	CHECK(Unicode::GraphemeRanges(text) == Array<TextRange>{
		{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 5 }, { 5, 6 }, { 6, 7 } });
	for (const auto mode : { LineBreakMode::Unicode, LineBreakMode::Japanese, LineBreakMode::JapaneseStrict })
	{
		CAPTURE(mode);
		CHECK(Unicode::LineBreaks(text, mode) == Unicode::LineBreaks(expected, mode));
	}
}

TEST_CASE("TextBoundary.japanese")
{
	using enum LineBreak;
	// UAX #14 permits this break. Both Japanese modes also require a grapheme boundary.
	constexpr StringView modifier = U"©\U0001F3FF";
	CHECK(Unicode::LineBreaks(modifier) == Array<LineBreak>{ Prohibited, Allowed, EndOfText });
	for (const auto mode : { LineBreakMode::Japanese, LineBreakMode::JapaneseStrict })
	{
		CAPTURE(mode);
		CHECK(Unicode::LineBreaks(modifier, mode) == Array<LineBreak>{ Prohibited, Prohibited, EndOfText });
		CHECK(Unicode::LineBreaks(U"「あ、い。」", mode) == Array<LineBreak>{
			Prohibited, Prohibited, Prohibited, Allowed, Prohibited, Prohibited, EndOfText });
		CHECK(Unicode::LineBreaks(U"（時々）", mode) == Array<LineBreak>{
			Prohibited, Prohibited, Prohibited, Prohibited, EndOfText });
		CHECK(Unicode::LineBreaks(U"あ\n。", mode) == Array<LineBreak>{ Prohibited, Prohibited, Mandatory, EndOfText });
		CHECK(Unicode::LineBreaks(U"コー％", mode)[2] == Prohibited);
		CHECK(Unicode::LineBreaks(U"「 あ", mode)[2] == Prohibited);
		for (const StringView text : { U"あ ・", U"あ 々", U"あ 〱", U"― ―", U"… …", U"あ\uFFFC、" })
		{
			CAPTURE(text);
			CHECK(Unicode::LineBreaks(text, mode)[2] == Prohibited);
		}
	}

	for (const StringView pair : { U"きゃ", U"あっ", U"コー" })
	{
		CAPTURE(pair);
		CHECK(Unicode::LineBreaks(pair, LineBreakMode::Japanese) == Array<LineBreak>{ Prohibited, Allowed, EndOfText });
		CHECK(Unicode::LineBreaks(pair, LineBreakMode::JapaneseStrict) == Array<LineBreak>{ Prohibited, Prohibited, EndOfText });
	}
}

TEST_CASE("TextBoundary.ideographs_and_alphanumerics")
{
	using enum LineBreak;
	CHECK(Unicode::LineBreaks(U"文A12章末") == Array<LineBreak>{
		Prohibited, Allowed, Prohibited, Prohibited, Allowed, Allowed, EndOfText });
	CHECK(Unicode::LineBreaks(U"文\u200D字") == Array<LineBreak>{ Prohibited, Prohibited, Prohibited, EndOfText });
	CHECK(Unicode::LineBreaks(U"文\u0308字") == Array<LineBreak>{ Prohibited, Prohibited, Allowed, EndOfText });
}

TEST_CASE("TextBoundary.destination_reuse")
{
	Array<TextRange> ranges(64);
	Array<LineBreak> breaks(64);
	const auto* rangeStorage = ranges.data();
	const auto* breakStorage = breaks.data();
	for (const StringView text : { U"か\u3099\r\n次", U"", U"きゃ" })
	{
		Unicode::GraphemeRanges(text, ranges);
		CHECK(ranges == Unicode::GraphemeRanges(text));
		Unicode::LineBreaks(text, breaks, LineBreakMode::Japanese);
		CHECK(breaks == Unicode::LineBreaks(text, LineBreakMode::Japanese));
		Unicode::LineBreaks(text, breaks);
		CHECK(breaks == Unicode::LineBreaks(text));
	}
	CHECK(ranges.data() == rangeStorage);
	CHECK(breaks.data() == breakStorage);
}

TEST_CASE("TextBoundary.long_runs")
{
	// Pair regional indicators from the start of a run, leaving the last one unpaired.
	const String indicators(8193, U'\U0001F1EF');
	const auto ranges = Unicode::GraphemeRanges(indicators);
	const auto breaks = Unicode::LineBreaks(indicators);
	REQUIRE(ranges.size() == 4097);
	REQUIRE(breaks.size() == (indicators.size() + 1));
	CHECK(ranges.back() == TextRange{ 8192, 8193 });
	for (size_t i = 0; i < 4096; ++i)
	{
		CHECK(ranges[i] == TextRange{ (2 * i), (2 * i + 2) });
		CHECK(breaks[2 * i + 1] == LineBreak::Prohibited);
		CHECK(breaks[2 * i + 2] == LineBreak::Allowed);
	}
	CHECK(breaks.back() == LineBreak::EndOfText);

	String joined = U"👩";
	joined.append(8192, U'\u0308');
	joined += U"\u200D🚀";
	CHECK(Unicode::GraphemeRanges(joined) == Array<TextRange>{ { 0, joined.size() } });
}
