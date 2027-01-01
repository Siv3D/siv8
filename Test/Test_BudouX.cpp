//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("BudouX.japanese_reference")
{
	REQUIRE(BudouX::IsJapaneseModelAvailable());
	const JSON fixture = JSON::Load(U"../../Test/data/budoux/japanese.json", AllowExceptions::Yes);
	REQUIRE(fixture["budoux"].getString() == U"0.11.0");
	const auto examples = fixture["examples"].arrayView();
	REQUIRE(examples.size() == 56);
	for (const auto& example : examples)
	{
		const auto text = example["text"].getString();
		const auto expected = example["boundaries"].get<Array<size_t>>();
		CAPTURE(text);
		CHECK(BudouX::JapanesePhraseBoundaries(text) == expected);

		// The raw reference sees one string. Hard breaks start new inference windows in JapaneseLineBreaks.
		if (text.find_first_of(U"\r\n\v\f\x85\u2028\u2029") != String::npos)
		{
			continue;
		}
		for (const auto mode : { LineBreakMode::Unicode, LineBreakMode::Japanese, LineBreakMode::JapaneseStrict })
		{
			CAPTURE(mode);
			auto breaks = Unicode::LineBreaks(text, mode);
			for (const size_t i : expected)
			{
				REQUIRE(i < breaks.size());
				if (breaks[i] == LineBreak::Allowed)
				{
					breaks[i] = LineBreak::Preferred;
				}
			}
			CHECK(BudouX::JapaneseLineBreaks(text, mode) == breaks);
		}
	}
}

TEST_CASE("BudouX.japanese_kinsoku")
{
	using enum LineBreak;
	constexpr StringView text = U"どうもッ";
	const auto plain = Unicode::LineBreaks(text, LineBreakMode::Japanese);
	CHECK(plain == Array<LineBreak>{ Prohibited, Allowed, Allowed, Allowed, EndOfText });
	CHECK(BudouX::JapanesePhraseBoundaries(text) == Array<size_t>{ 3 });
	CHECK(BudouX::JapaneseLineBreaks(text) == Array<LineBreak>{ Prohibited, Allowed, Allowed, Preferred, EndOfText });
	CHECK(BudouX::JapaneseLineBreaks(text, LineBreakMode::JapaneseStrict)
		== Array<LineBreak>{ Prohibited, Allowed, Allowed, Prohibited, EndOfText });
	CHECK(Unicode::LineBreaks(text, LineBreakMode::Japanese) == plain);

	// Neither side of the parenthesized phrase is a legal line break.
	constexpr StringView brackets = U"（これを）";
	CHECK(BudouX::JapanesePhraseBoundaries(brackets) == Array<size_t>{ 1, 4 });
	CHECK(BudouX::JapaneseLineBreaks(brackets) == Unicode::LineBreaks(brackets, LineBreakMode::Japanese));
}

TEST_CASE("BudouX.unicode_marks")
{
	// U+0897 is a combining mark in the engine's Unicode data, unassigned in Unicode 15.0.
	CHECK(BudouX::JapanesePhraseBoundaries(U"今日は晴れです。") == Array<size_t>{ 3 });
	CHECK(BudouX::JapanesePhraseBoundaries(U"今日は\u0897晴れです。").isEmpty());
}

TEST_CASE("BudouX.hard_breaks")
{
	// Context across LF suppresses the break after は. A fresh paragraph restores it.
	CHECK(BudouX::JapanesePhraseBoundaries(U"明日だ\nはい、行こう。") == Array<size_t>{ 7 });
	CHECK(BudouX::JapanesePhraseBoundaries(U"はい、行こう。") == Array<size_t>{ 1, 3 });
	for (const StringView separator : { U"\r", U"\n", U"\r\n", U"\v", U"\f", U"\x85", U"\u2028", U"\u2029", U"\r\n\n" })
	{
		CAPTURE(separator);
		const String text = (String{ U"明日だ" } + separator + U"はい、行こう。");
		const size_t start = (3 + separator.size());
		auto expected = Unicode::LineBreaks(text, LineBreakMode::Japanese);
		REQUIRE(expected[start] == LineBreak::Mandatory);
		expected[start + 1] = LineBreak::Preferred;
		expected[start + 3] = LineBreak::Preferred;
		CHECK(BudouX::JapaneseLineBreaks(text) == expected);
	}
	CHECK(BudouX::JapaneseLineBreaks(U"\n\r\n") == Array<LineBreak>{
		LineBreak::Prohibited, LineBreak::Mandatory, LineBreak::Prohibited, LineBreak::Mandatory });
}

TEST_CASE("BudouX.inline_objects")
{
	constexpr auto mode = LineBreakMode::Japanese;
	constexpr StringView text = U"これは\uFFFCです。\uFFFC今日は晴れです。";
	constexpr size_t second[]{ 7 };
	constexpr size_t both[]{ 3, 7 };
	auto expected = Unicode::LineBreaks(text, mode);
	expected[11] = LineBreak::Preferred;
	CHECK(BudouX::JapaneseLineBreaks(text, mode, both) == expected);
	expected[3] = LineBreak::Preferred;
	CHECK(BudouX::JapaneseLineBreaks(text, mode, second) == expected);
	expected[7] = LineBreak::Preferred;
	CHECK(BudouX::JapaneseLineBreaks(text) == expected);

	// Starting a new inference window also changes candidates away from the image itself.
	constexpr StringView phrase = U"明日だ\uFFFCはい、行こう。";
	constexpr size_t image[]{ 3 };
	CHECK(BudouX::JapaneseLineBreaks(phrase)[5] == LineBreak::Allowed);
	CHECK(BudouX::JapaneseLineBreaks(phrase, mode, image)[5] == LineBreak::Preferred);

	// Leading, adjacent and trailing images leave empty segments and preserve absolute offsets.
	constexpr StringView edges = U"\uFFFC\uFFFC今日は晴れです。\uFFFC";
	constexpr size_t images[]{ 0, 1, 10 };
	auto edgeBreaks = Unicode::LineBreaks(edges, mode);
	edgeBreaks[5] = LineBreak::Preferred;
	Array<LineBreak> result;
	BudouX::JapaneseLineBreaks(edges, result, mode, images);
	CHECK(result == edgeBreaks);
}

TEST_CASE("BudouX.destination_reuse")
{
	Array<size_t> boundaries(64);
	Array<LineBreak> breaks(64);
	const auto* boundaryStorage = boundaries.data();
	const auto* breakStorage = breaks.data();
	for (const StringView text : { U"今日はいい天気ですね。", U"", U"\u200B", U"あ", U"明日は\r\nどうもッ", U"その名はー" })
	{
		CAPTURE(text);
		BudouX::JapanesePhraseBoundaries(text, boundaries);
		CHECK(boundaries == BudouX::JapanesePhraseBoundaries(text));
		BudouX::JapaneseLineBreaks(text, breaks);
		CHECK(breaks == BudouX::JapaneseLineBreaks(text));
		BudouX::JapaneseLineBreaks(text, breaks, LineBreakMode::JapaneseStrict);
		CHECK(breaks == BudouX::JapaneseLineBreaks(text, LineBreakMode::JapaneseStrict));
	}
	CHECK(boundaries.data() == boundaryStorage);
	CHECK(breaks.data() == breakStorage);
}
