//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <cmath>

namespace
{
	template <class T>
	concept BorrowsFromTemporary = requires(T&& value) { std::move(value).text(); }
		|| requires(T&& value) { std::move(value).spans(); }
		|| requires(T&& value) { std::move(value).graphemes(); }
		|| requires(T&& value) { std::move(value).lines(); }
		|| requires(T&& value) { std::move(value).runs(); }
		|| requires(T&& value) { std::move(value).glyphs(); };

	static_assert(not BorrowsFromTemporary<RichText> && not BorrowsFromTemporary<const RichText>);
	static_assert(not BorrowsFromTemporary<TextLine> && not BorrowsFromTemporary<const TextLine>);
	static_assert(not BorrowsFromTemporary<TextLayout> && not BorrowsFromTemporary<const TextLayout>);
	static_assert(std::same_as<decltype(std::declval<const RichText&>().spans()), const Array<TextSpan>&>);
	static_assert(std::same_as<decltype(std::declval<const TextLine&>().glyphs()), const Array<TextLineGlyph>&>);
	static_assert(std::same_as<decltype(std::declval<const TextLayout&>().lines()), const Array<TextLayoutLine>&>);
	static_assert(std::same_as<decltype(std::declval<RichText&>().append(U"A").append(TextIcon{})), RichText&>);
	static_assert(std::same_as<decltype(RichText{}.append(U"A")), RichText>);
	static_assert(std::same_as<decltype(RichText{}.append(TextIcon{})), RichText>);

	static_assert(requires(const DrawableRichText& label, const TextStyle& style)
	{
		{ label.draw(style, { 40.0, 60.0 }) } -> std::same_as<RectF>;
		{ label.draw(style, { 40, 60 }, Palette::Black) } -> std::same_as<RectF>;
		{ label.draw(style, Rect{ 40, 60 }) } -> std::same_as<TextDrawResult>;
		{ label.fits({}, {}) } -> std::same_as<TextLayoutResult>;
	});

	Image RenderLayout(const auto& draw)
	{
		const RenderTexture canvas{ Size{ 192, 192 }, Palette::Black };
		REQUIRE(canvas);
		const ScopedRenderTarget2D target{ canvas };
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		const ScopedScissorRect2D scissor{ none };
		const ScopedColorMul2D mul{ 1.0, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
		const ScopedRenderStates2D states{ BlendState::Default2D, RasterizerState::Default2D, SamplerState::ClampLinear };
		draw();
		Image result;
		REQUIRE(canvas.readAsImage(result));
		return result;
	}

	struct ExpectedLine
	{
		size_t begin, end;
		TextLineBreak reason;
	};

	void CheckLines(const TextLayout& layout, const std::initializer_list<ExpectedLine> expected)
	{
		REQUIRE(layout);
		REQUIRE(layout.lines().size() == expected.size());
		size_t row = 0, runIndex = 0, glyphIndex = 0;
		const bool vertical = (layout.readingDirection() == ReadingDirection::TopToBottom);
		double longest = 0;
		for (const auto& [begin, end, reason] : expected)
		{
			CAPTURE(row);
			const auto& line = layout.lines()[row++];
			CHECK(line.source == TextRange{ begin, end });
			CHECK(line.lineBreak == reason);
			CHECK(line.firstRun == runIndex);
			REQUIRE((runIndex + line.runCount) <= layout.runs().size());
			Vec2 pen{ 0, 0 };
			for (size_t i = 0; i < line.runCount; ++i)
			{
				const auto& run = layout.runs()[runIndex++];
				CHECK(begin <= run.source.begin);
				CHECK(run.source.end <= end);
				CHECK(run.pen == pen);
				CHECK(run.firstGlyph == glyphIndex);
				REQUIRE((glyphIndex + run.glyphCount) <= layout.glyphs().size());
				for (size_t j = 0; j < run.glyphCount; ++j)
				{
					const auto& glyph = layout.glyphs()[glyphIndex++];
					CHECK(run.source.begin <= glyph.source.begin);
					CHECK(glyph.source.end <= run.source.end);
				}
				pen += run.advance;
			}
			CHECK((vertical ? line.width : line.height) == Test::Approx(line.ascender + line.descender));
			const double extent = (vertical ? line.height : line.width);
			CHECK(extent == Test::Approx(vertical ? pen.y : pen.x));
			longest = Max(longest, extent);
		}
		CHECK(runIndex == layout.runs().size());
		CHECK(glyphIndex == layout.glyphs().size());
		CHECK((vertical ? layout.height() : layout.width()) == longest);
	}
}

TEST_CASE("TextLayout.explicit_breaks_and_empty_lines")
{
	using enum TextLineBreak;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const TextLayout empty{ font, U"" };
	CheckLines(empty, { { 0, 0, EndOfText } });
	CHECK(empty.fits());
	CHECK(empty.height() == font.height());

	constexpr StringView text = U"A\r\n\nか\u3099\n";
	const TextLayout layout{ font, text, { .lineGap = 3.5 } };
	CheckLines(layout, { { 0, 1, Mandatory }, { 3, 3, Mandatory }, { 4, 6, Mandatory }, { 7, 7, EndOfText } });
	CHECK(layout.text() == text);
	CHECK(layout.graphemes() == Array<TextRange>{ { 0, 1 }, { 1, 3 }, { 3, 4 }, { 4, 6 }, { 6, 7 } });
	REQUIRE(layout.glyphs().size() == 2);
	CHECK(layout.glyphs()[1].source == TextRange{ 4, 6 });
	CHECK(layout.glyphs()[1].pen == Vec2{ 0, 0 });
	CHECK(layout.omittedRange() == TextRange{ 7, 7 });
	CHECK(layout.height() == (4 * font.height() + 3 * 3.5));
	for (size_t i = 0; i < layout.lines().size(); ++i)
	{
		const double y = (font.ascender() + static_cast<double>(i) * (font.height() + 3.5));
		CHECK(layout.lines()[i].baseline == Vec2{ 0, y });
	}

	const TextLayout clipped{ font, U"A\r\n", { .maxLines = 1, .overflow = TextOverflow::Stop } };
	CheckLines(clipped, { { 0, 1, Truncated } });
	CHECK(clipped.omittedRange() == TextRange{ 1, 3 });
	CHECK(clipped.isTruncated());
}

TEST_CASE("TextLayout.reflow_width_and_height")
{
	using enum TextLineBreak;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double width = TextLine{ font, U"あい" }.width();
	const double height = (2 * font.height() + 2);
	constexpr double step = (1.0 / 64);
	TextLayout layout{ font, U"あいうえ", { .width = width, .height = height, .overflow = TextOverflow::Stop, .lineGap = 2 } };
	CheckLines(layout, { { 0, 2, Allowed }, { 2, 4, EndOfText } });
	CHECK(layout.fits());
	CHECK(layout.region({ 7, 9 }) == RectF{ 7, 9, width, height });
	REQUIRE(layout.reflow({ .width = width, .height = height - step }));
	CheckLines(layout, { { 0, 2, Truncated } });
	CHECK(layout.omittedRange() == TextRange{ 2, 4 });
	CHECK_FALSE(layout.fits());
	CHECK(layout.height() == font.height());
	REQUIRE(layout.reflow({ .width = width - step }));
	CheckLines(layout, { { 0, 1, Allowed }, { 1, 2, Allowed }, { 2, 3, Allowed }, { 3, 4, EndOfText } });
	CHECK(layout.fits());
	REQUIRE(layout.reflow({ .width = width + step, .height = height + step }));
	CheckLines(layout, { { 0, 2, Allowed }, { 2, 4, EndOfText } });
	CHECK(layout.omittedRange() == TextRange{ 4, 4 });
	CHECK_FALSE(layout.isTruncated());
	CHECK_FALSE(layout.setWidthLimit(-1));
	CHECK_FALSE(layout.reflow({ .width = width, .height = -1 }));
	CHECK(layout.region() == RectF{ 0, 0, width, height });
	REQUIRE(layout.setWidthLimit(2 * width));
	CheckLines(layout, { { 0, 4, EndOfText } });
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("TextLayout.replace_constraints")
{
	TextLayout invalid;
	CHECK_FALSE(invalid.reflow({}));
	CHECK_FALSE(invalid.setWidthLimit(none));

	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	const double h = font.height();
	const double gap = 3.5;
	const TextLayoutConstraints initial{ 4 * em, 3 * h + 2 * gap, 2 };
	RichText message;
	message.append(U"あいうえ").append(U"おかきく", { .color = Palette::Orange }).append(U"\nけこ\n");
	const auto create = [&](const TextLayoutConstraints& limits)
	{
		return TextLayout{ font, message, { .width = limits.width, .height = limits.height,
			.wrap = TextWrap::Phrase, .maxLines = limits.maxLines, .lineGap = gap } };
	};
	const auto original = create(initial);
	REQUIRE(original);
	REQUIRE(original.lines().size() == 2);
	auto layout = original;
	const auto compare = [&](const TextLayoutConstraints& limits)
	{
		const auto fresh = create(limits);
		REQUIRE(layout);
		REQUIRE(fresh);
		CHECK(layout.constraints() == limits);
		CHECK(&layout.text() == &original.text());
		CHECK(layout.region() == fresh.region());
		CHECK(layout.fits() == fresh.fits());
		CHECK(layout.omittedRange() == fresh.omittedRange());
		CHECK(layout.isTruncated() == fresh.isTruncated());
		REQUIRE(layout.lines().size() == fresh.lines().size());
		for (size_t i = 0; i < layout.lines().size(); ++i)
		{
			const auto& row = layout.lines()[i];
			const auto& expected = fresh.lines()[i];
			CHECK(row.source == expected.source);
			CHECK(row.lineBreak == expected.lineBreak);
			CHECK(row.ellipsis == expected.ellipsis);
			CHECK(row.baseline == expected.baseline);
			CHECK(row.width == expected.width);
		}
	};

	REQUIRE(layout.setWidthLimit(2 * em));
	compare({ 2 * em, initial.height, 2 });
	REQUIRE(layout.setWidthLimit(none));
	compare({ .height = initial.height, .maxLines = 2 });
	REQUIRE(layout.setWidthLimit(initial.width));
	compare(initial);
	const auto* first = layout.lines().data();
	REQUIRE(layout.reflow(initial));
	CHECK_FALSE(layout.setWidthLimit(-1));
	CHECK_FALSE(layout.reflow({ .height = -1, .maxLines = 0 }));
	CHECK(layout.lines().data() == first);
	compare(initial);

	auto limits = layout.constraints();
	limits.maxLines = 0;
	REQUIRE(layout.reflow(limits));
	CHECK(layout.lines().isEmpty());
	compare(limits);
	limits.maxLines = none;
	REQUIRE(layout.reflow(limits));
	REQUIRE(layout.lines().size() == 3);
	compare(limits);
	REQUIRE(layout.reflow({ .height = 0 }));
	compare({ .height = 0 });
	REQUIRE(layout.reflow({}));
	compare({});
	CHECK(layout.fits());
	CHECK(layout.width() == (8 * em));
	CHECK(original.constraints() == initial);
	CHECK(original.lines().size() == 2);
	CHECK(original.isTruncated());
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("TextLayout.retained_tab_stops_and_fallback")
{
	using enum TextLineBreak;
	const Font primary{ 32, Typeface::ChangaOne_Italic };
	const Font fallback{ 40, Typeface::CJK_Regular_JP };
	REQUIRE(primary.addFallback(fallback));
	primary.setTabSize(16);
	const double tab = TextLine{ primary, U"\t" }.width();
	TextLayout layout{ primary, U"あい\r\nA\tV" };
	CheckLines(layout, { { 0, 2, Mandatory }, { 4, 7, EndOfText } });
	REQUIRE(layout.glyphs().size() == 4);
	CHECK(layout.glyphs().back().pen == Vec2{ tab, 0 });
	primary.setTabSize(0);
	REQUIRE(layout.setWidthLimit(tab));
	CheckLines(layout, { { 0, 2, Mandatory }, { 4, 6, Allowed }, { 6, 7, EndOfText } });
	REQUIRE(layout.runs().size() == 4);
	CHECK(layout.runs()[0].font == fallback);
	CHECK(layout.runs()[0].size == 32);
	CHECK(layout.runs()[2].source == TextRange{ 5, 6 });
	CHECK(layout.runs()[2].glyphCount == 0);
	CHECK(layout.lines()[1].width == tab);
	REQUIRE(layout.glyphs().size() == 4);
	CHECK(layout.glyphs().back().source == TextRange{ 6, 7 });
	CHECK(layout.glyphs().back().pen == Vec2{ 0, 0 });
	CHECK_FALSE(fallback.getTexture());
}

TEST_CASE("TextLayout.preload_visible_fonts")
{
	CHECK_FALSE(TextLayout{}.preload());
	const Font primary{ 32, Typeface::ChangaOne_Italic };
	const Font fallback{ 40, Typeface::CJK_Regular_JP };
	const Font hidden{ 32, Typeface::Bold };
	REQUIRE(primary.addFallback(fallback));
	RichText text;
	text.append(U"あ\n").append(U"い", { .font = hidden });
	TextLayout layout{ primary, text, { .maxLines = 0 } };
	REQUIRE(layout.preload());
	CHECK_FALSE(primary.getTexture());
	CHECK_FALSE(fallback.getTexture());
	REQUIRE(layout.reflow({ .maxLines = 1 }));
	REQUIRE(layout.lines().back().ellipsis);
	REQUIRE(layout.runs().front().font == fallback);
	REQUIRE(layout.runs().back().font == primary);
	REQUIRE(layout.preload());
	CHECK(primary.getTexture());
	CHECK(fallback.getTexture());
	CHECK_FALSE(hidden.getTexture());
	REQUIRE(layout.preload());
	REQUIRE(layout.reflow({}));
	CHECK_FALSE(hidden.getTexture());
	REQUIRE(layout.preload());
	CHECK(hidden.getTexture());
}

TEST_CASE("TextLayout.empty_bounds")
{
	const Font font{ 32 };
	CHECK_FALSE(TextLayout{});
	CHECK_FALSE(TextLayout{ Font{}, U"A" });
	CHECK_FALSE(TextLayout{ font, U"A", { .size = 0 } });
	CHECK_FALSE(TextLayout{ font, U"A", { .width = -1 } });
	CHECK_FALSE(TextLayout{ font, U"A", { .height = -1 } });
	CHECK_FALSE(TextLayout{ font, U"A", { .lineGap = -1 } });
	for (const auto& layout : { TextLayout{ font, U"A", { .width = 0 } },
		TextLayout{ font, U"A", { .height = font.height() - 0.25 } },
		TextLayout{ font, U"A", { .maxLines = 0 } } })
	{
		CheckLines(layout, {});
		CHECK(layout.isTruncated());
		CHECK_FALSE(layout.fits());
		CHECK(layout.omittedRange() == TextRange{ 0, 1 });
		CHECK(layout.height() == 0);
	}
}

TEST_CASE("TextLayout.japanese_and_phrase_breaks")
{
	using enum TextLineBreak;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		const bool vertical = (direction == ReadingDirection::TopToBottom);
		CAPTURE(vertical);
		const double advance = (vertical ? font(direction, U"あ").region().h : TextLine{ font, U"あ" }.width());
		const auto wrap = [&](const StringView text, const TextWrap mode = TextWrap::Japanese, const int32 count = 2)
		{
			TextLayoutOptions options{ .wrap = mode, .direction = direction };
			(vertical ? options.height : options.width) = (count * advance);
			return TextLayout{ font, text, options };
		};
		CheckLines(wrap(U"あい、う"), { { 0, 1, Allowed }, { 1, 3, Allowed }, { 3, 4, EndOfText } });
		CheckLines(wrap(U"あ「いう"), { { 0, 1, Allowed }, { 1, 3, Allowed }, { 3, 4, EndOfText } });
		CheckLines(wrap(U"あきゃ"), { { 0, 2, Allowed }, { 2, 3, EndOfText } });
		CheckLines(wrap(U"あきゃ", TextWrap::JapaneseStrict), { { 0, 1, Allowed }, { 1, 3, EndOfText } });
		CheckLines(wrap(U"あきゃ", TextWrap::Unicode), { { 0, 1, Allowed }, { 1, 3, EndOfText } });

		// The model prefers the break before ッ, which is illegal in strict mode.
		CheckLines(wrap(U"どうもッ", TextWrap::Phrase, 3), { { 0, 3, Preferred }, { 3, 4, EndOfText } });
		CheckLines(wrap(U"どうもッ", TextWrap::PhraseStrict, 3), { { 0, 2, Allowed }, { 2, 4, EndOfText } });
	}

	const double em = TextLine{ font, U"あ" }.width();
	RichText sentence;
	sentence.append(U"今日").append(U"はいい天気ですね。", { .color = Palette::Orange });
	TextLayout phrases{ font, sentence, { .width = 4 * em, .wrap = TextWrap::Phrase } };
	CheckLines(phrases, { { 0, 3, Preferred }, { 3, 5, Preferred }, { 5, 9, Allowed }, { 9, 11, EndOfText } });
	REQUIRE(phrases.setWidthLimit(6 * em));
	CheckLines(phrases, { { 0, 5, Preferred }, { 5, 11, EndOfText } });
	REQUIRE(phrases.setWidthLimit(11 * em));
	CheckLines(phrases, { { 0, 11, EndOfText } });
}

TEST_CASE("TextLayout.phrase_inside_no_break")
{
	using enum TextLineBreak;
	const Font font{ 28 }, bold{ 28, Typeface::Heavy };
	const Image pixel{ 1, 1, Palette::White };
	const TextIcon button{ pixel, U"A", { .advance = 1.4 } };
	RichText message;
	message.append(U"扉を開くには").append(button, { .noBreak = true })
		.append(U"を", { .noBreak = true }).append(U"長押し", { .font = bold, .noBreak = true })
		.append(U"してください。「月の石」が光ったら、");
	constexpr size_t images[]{ 6 };
	const auto breaks = BudouX::JapaneseLineBreaks(message.text(), LineBreakMode::JapaneseStrict, images);
	REQUIRE(breaks[6] == LineBreak::Allowed);
	REQUIRE(breaks[8] == LineBreak::Preferred);

	for (const auto wrap : { TextWrap::Phrase, TextWrap::PhraseStrict })
	{
		TextLayout dialogue{ font, message, { .width = 370, .wrap = wrap, .language = U"ja" } };
		REQUIRE(dialogue.lines().size() >= 2);
		CHECK(dialogue.lines()[0].source == TextRange{ 0, 6 });
		CHECK(dialogue.lines()[0].lineBreak == Preferred);
		CHECK(dialogue.lines()[1].source == TextRange{ 6, 18 });
		const double sentence = (dialogue.lines()[0].width + dialogue.lines()[1].width);
		REQUIRE(dialogue.setWidthLimit(sentence - 0.25));
		CHECK(dialogue.lines().front().source == TextRange{ 0, 6 });
		REQUIRE(dialogue.setWidthLimit(sentence));
		CHECK(dialogue.lines().front().source == TextRange{ 0, 18 });
	}
	// A preferred break inside the group must not leave an opening quote at the end of a line.
	RichText quoted;
	quoted.append(U"あ「").append(button, { .noBreak = true })
		.append(U"を長押し", { .noBreak = true }).append(U"してください」");
	const double em = TextLine{ font, U"あ" }.width();
	const TextLayout strict{ font, quoted, { .width = 7 * em, .wrap = TextWrap::PhraseStrict } };
	REQUIRE_FALSE(strict.lines().isEmpty());
	CHECK(strict.lines().front().source == TextRange{ 0, 1 });

	RichText plain;
	plain.append(U"今日はい").append(U"い天気", { .noBreak = true }).append(U"ですね。");
	const TextLayout words{ font, plain, { .width = 5 * em, .wrap = TextWrap::Phrase } };
	REQUIRE_FALSE(words.lines().isEmpty());
	CHECK(words.lines().front().source == TextRange{ 0, 4 });
	CHECK(words.lines().front().lineBreak == Preferred);
}

TEST_CASE("TextLayout.no_break_and_overflow")
{
	using enum TextLineBreak;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	RichText text;
	text.append(U"あ").append(U"いう", { .noBreak = true })
		.append(U"え", { .color = Palette::Orange, .noBreak = true }).append(U"お");
	const TextLayout grouped{ font, text, { .width = 3 * em } };
	CheckLines(grouped, { { 0, 1, Allowed }, { 1, 4, Allowed }, { 4, 5, EndOfText } });
	CHECK(grouped.fits());
	CHECK(grouped.lines()[1].runCount == 2);
	const TextLayout stopped{ font, text, { .width = 2 * em, .overflow = TextOverflow::Stop } };
	CheckLines(stopped, { { 0, 1, Truncated } });
	CHECK(stopped.omittedRange() == TextRange{ 1, 5 });
	const TextLayout allowed{ font, text, { .width = 2 * em, .overflow = TextOverflow::Allow } };
	CheckLines(allowed, { { 0, 1, Allowed }, { 1, 4, Allowed }, { 4, 5, EndOfText } });
	CHECK(allowed.width() == (3 * em));
	CHECK_FALSE(allowed.fits());
	CHECK_FALSE(allowed.isTruncated());
	CHECK(allowed.omittedRange() == TextRange{ 5, 5 });

	RichText forced;
	forced.append(U"あ\nい", { .noBreak = true });
	CheckLines(TextLayout{ font, forced }, { { 0, 1, Mandatory }, { 2, 3, EndOfText } });
	const TextLayout one{ font, forced, { .maxLines = 1, .overflow = TextOverflow::Allow } };
	CheckLines(one, { { 0, 1, Truncated } });
	CHECK(one.omittedRange() == TextRange{ 1, 3 });
}

TEST_CASE("TextLayout.reflow_restores_source_glyphs")
{
	const Font font{ 40, Typeface::ChangaOne_Italic };
	const Font marks{ 40, Typeface::Oxanium_ExtraBold };
	const Font cjk{ 40, Typeface::CJK_Regular_JP };
	const Image image{ 8, 8, Palette::Blue };
	const TextIcon icon{ image, U"button" };
	for (const int32 marksCount : { 0, 1, 2 })
	{
		CAPTURE(marksCount);
		RichText text;
		text.append(U"AV\t").append(icon).append(U"VA", { .color = Palette::Orange });
		if (marksCount == 2)
		{
			// One ffi and two decomposed accents cancel out in the glyph count.
			// Their positions must survive a color change, a tab and an icon.
			text.append(U" start of", { .font = cjk }).append(U"fice\t", { .font = cjk, .color = Palette::Orange });
			text.append(icon).append(U"t\u0301", { .font = marks });
			text.append(U" end ");
		}
		if (marksCount)
		{
			text.append(U"t\u0301", { .font = marks });
		}
		const TextLine reference{ font, text };
		REQUIRE(reference);
		REQUIRE(reference.runs().size() >= 4);
		if (marksCount)
		{
			REQUIRE_FALSE(reference.glyphs().back().offset.isZero());
		}
		if (marksCount == 2)
		{
			REQUIRE(reference.glyphs().size() == (reference.graphemes().size() - 4));
		}

		for (const auto height : { Optional<double>{ 0.0 }, Optional<double>{} })
		{
			TextLayout layout{ font, text, { .height = height } };
			REQUIRE(layout);
			CHECK(layout.glyphs().isEmpty() == height.has_value());
			const TextLayout saved = layout;
			// Lift the initial height limit before restoring the full line.
			REQUIRE(layout.reflow({ .width = 1.0 }));
			REQUIRE(layout.setWidthLimit(reference.width()));
			REQUIRE(layout.fits());
			REQUIRE(layout.lines().size() == 1);
			if (marksCount == 2)
			{
				const size_t word = layout.text().find(U"office");
				REQUIRE(word != String::npos);
				CHECK(layout.selectedText({ word + 2, word + 3 }) == U"f");
				CHECK(layout.caretRect({ word + 2 }));
				CHECK_FALSE(layout.caretRect({ layout.text().size() - 1 }));
				CHECK(layout.selectedText({ layout.text().size() - 1, layout.text().size() }) == U"t\u0301");
			}
			REQUIRE(layout.glyphs().size() == reference.glyphs().size());
			for (size_t i = 0; i < reference.glyphs().size(); ++i)
			{
				const auto& a = layout.glyphs()[i];
				const auto& b = reference.glyphs()[i];
				CHECK(a.source == b.source);
				CHECK(a.glyphIndex == b.glyphIndex);
				CHECK(a.pen == b.pen);
				CHECK(a.advance == b.advance);
				CHECK(a.offset == b.offset);
				CHECK(a.unsafeToBreak == b.unsafeToBreak);
			}
			CHECK(saved.glyphs().isEmpty() == height.has_value());
		}
	}
}

TEST_CASE("TextLayout.emergency_break_reshapes_word")
{
	using enum TextLineBreak;
	const Font font{ 40, Typeface::ChangaOne_Italic };
	const TextLine pair{ font, U"AV" };
	const TextLine a{ font, U"A" };
	const TextLine v{ font, U"V" };
	REQUIRE(pair.glyphs().size() == 2);
	const double kerned = pair.glyphs().front().advance.x;
	REQUIRE(kerned < a.width());
	TextLayout word{ font, U"AV", { .width = Max(a.width(), v.width()), .overflow = TextOverflow::Stop } };
	CheckLines(word, { { 0, 1, Emergency }, { 1, 2, EndOfText } });
	REQUIRE(word.glyphs().size() == 2);
	CHECK(word.lines()[0].width == a.width());
	CHECK(word.lines()[1].width == v.width());
	CHECK(word.glyphs()[1].pen == Vec2{ 0, 0 });
	// The first letter would fit with the pair adjustment, but not on its own.
	REQUIRE(word.setWidthLimit((kerned + a.width()) / 2));
	CheckLines(word, {});
	CHECK(word.omittedRange() == TextRange{ 0, 2 });
	REQUIRE(word.setWidthLimit(pair.width()));
	CheckLines(word, { { 0, 2, EndOfText } });
	CHECK(word.width() == pair.width());

	const Font marks{ 40, Typeface::Oxanium_ExtraBold };
	const double width = TextLine{ marks, U"t\u0301" }.width();
	const TextLayout combined{ marks, U"t\u0301t\u0301", { .width = width } };
	CheckLines(combined, { { 0, 2, Emergency }, { 2, 4, EndOfText } });
	REQUIRE(combined.glyphs().size() == 4);
	CHECK(combined.glyphs()[2].source == TextRange{ 2, 4 });
	CHECK(combined.glyphs()[3].source == TextRange{ 2, 4 });
	CHECK(combined.glyphs()[3].offset == combined.glyphs()[1].offset);
}

TEST_CASE("TextLayout.ligature_at_width_limit")
{
	using enum TextLineBreak;
	const Font font{ 40, Typeface::CJK_Regular_JP };
	const TextLine full{ font, U"あffi" };
	REQUIRE(full.glyphs().size() == 2);
	// The full advance must survive wrapping without a round trip through thirds.
	TextLayout whole{ font, full.text(), { .width = full.width(), .maxLines = 1 } };
	CHECK(whole.fits());
	CheckLines(whole, { { 0, 4, EndOfText } });
	REQUIRE(whole.setWidthLimit(std::nextafter(full.width(), 0.0)));
	CHECK(whole.isTruncated());
	REQUIRE(whole.setWidthLimit(full.width()));
	CHECK(whole.fits());

	const double marker = TextLine{ font, U"…" }.width();
	TextLayout cut{ font, U"あffi\n末尾", { .width = (full.width() + marker), .maxLines = 1 } };
	CheckLines(cut, { { 0, 4, Truncated } });
	CHECK(cut.lines().front().ellipsis);
	CHECK(cut.width() == (full.width() + marker));
	const double shortened = (TextLine{ font, U"あf" }.width() + marker);
	REQUIRE(cut.setWidthLimit(shortened));
	CheckLines(cut, { { 0, 2, Truncated } });
	CHECK(cut.lines().front().ellipsis);
	CHECK(cut.width() == shortened);

	// After breaking ffi, the remaining fi is narrower than two thirds of ffi.
	const TextLine fi{ font, U"fi" };
	REQUIRE(fi.glyphs().size() == 1);
	TextLayout split{ font, U"ffi", { .width = fi.width(), .maxLines = 2, .overflow = TextOverflow::Stop } };
	CHECK(split.fits());
	CheckLines(split, { { 0, 1, Emergency }, { 1, 3, EndOfText } });
	CHECK(split.lines()[1].width == fi.width());
	REQUIRE(split.setWidthLimit(std::nextafter(fi.width(), 0.0)));
	CHECK(split.omittedRange() == TextRange{ 2, 3 });
	REQUIRE(split.setWidthLimit(fi.width()));
	CHECK(split.fits());

	const TextLayout hard{ font, U"ffi\ni", { .width = fi.width() } };
	CheckLines(hard, { { 0, 1, Emergency }, { 1, 3, Mandatory }, { 4, 5, EndOfText } });

	const double gap = 2;
	const double width = (fi.width() + gap + TextLine{ font, U"i" }.width());
	const TextLayout spaced{ font, U"iffii", { .width = width, .characterSpacing = gap } };
	CheckLines(spaced, { { 0, 2, Emergency }, { 2, 5, EndOfText } });
	CHECK(spaced.lines()[1].width == width);
}

TEST_CASE("TextLayout.generated_ellipsis")
{
	using enum TextLineBreak;
	const Font primary{ 32, Typeface::CJK_Regular_JP };
	const Font emphasis{ 32, Typeface::Bold };
	const double symbol = TextLine{ primary, U"…" }.width();
	const double first = TextLine{ emphasis, U"あ" }.width();
	RichText text;
	text.append(U"あいうえ", { .font = emphasis, .color = Palette::Orange });
	TextLayout layout{ primary, text, { .width = (first + symbol), .maxLines = 1 } };
	CheckLines(layout, { { 0, 1, Truncated } });
	CHECK(layout.isTruncated());
	CHECK_FALSE(layout.fits());
	CHECK(layout.lines().front().ellipsis);
	CHECK(layout.width() == (first + symbol));
	CHECK(layout.text() == U"あいうえ");
	CHECK(layout.omittedRange() == TextRange{ 1, 4 });
	REQUIRE(layout.spans().size() == 1);
	CHECK(layout.spans().front().source == TextRange{ 0, 4 });
	REQUIRE(layout.runs().size() == 2);
	CHECK(layout.runs()[0].font == emphasis);
	CHECK(layout.runs()[1].font == primary);
	CHECK(layout.runs()[1].source == TextRange{ 1, 1 });
	REQUIRE(layout.glyphs().size() == 2);
	CHECK(layout.glyphs().back().source == TextRange{ 1, 1 });
	CHECK(layout.glyphs().back().glyphIndex == primary.getGlyphIndex(U'…'));
	CHECK(layout.glyphs().back().pen == Vec2{ first, 0 });
	REQUIRE(layout.setWidthLimit(symbol));
	CheckLines(layout, { { 0, 0, Truncated } });
	CHECK(layout.lines().front().ellipsis);
	CHECK(layout.omittedRange() == TextRange{ 0, 4 });
	REQUIRE(layout.setWidthLimit(4 * first));
	CheckLines(layout, { { 0, 4, EndOfText } });
	CHECK_FALSE(layout.lines().front().ellipsis);
	CHECK(layout.fits());
	CHECK_FALSE(primary.getTexture());
	CHECK_FALSE(emphasis.getTexture());

	// Even when the marker cannot fit, the narrow leading glyph is still visible.
	const double narrow = TextLine{ primary, U"i" }.width();
	REQUIRE(narrow < symbol);
	const TextLayout small{ primary, U"iあ", { .width = narrow, .maxLines = 1 } };
	CheckLines(small, { { 0, 1, Truncated } });
	CHECK_FALSE(small.lines().front().ellipsis);
	CHECK(small.omittedRange() == TextRange{ 1, 2 });
}

TEST_CASE("TextLayout.ellipsis_uses_last_visible_line")
{
	using enum TextLineBreak;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double h = font.height();
	const double marker = TextLine{ font, U"…" }.width();
	const Image pixel{ 1, 1, Palette::White };
	const TextIcon icon{ pixel, U"key", { .height = 4, .advance = 4 } };
	for (const bool image : { false, true })
	{
		CAPTURE(image);
		RichText text;
		if (image)
		{
			text.append(icon);
		}
		else
		{
			text.append(U"大", { .size = 128 });
		}
		const double w = TextLine{ font, text }.width();
		REQUIRE(marker < w);
		TextLayout layout{ font, text, { .height = h } };
		for (const double width : { w - 0.25, w, w + 0.25, w - 0.25 })
		{
			CAPTURE(width);
			REQUIRE(layout.setWidthLimit(width));
			CheckLines(layout, { { 0, 0, Truncated } });
			CHECK(layout.lines().front().ellipsis);
			CHECK(layout.omittedRange() == TextRange{ 0, 1 });
			CHECK(layout.width() == marker);
			CHECK(layout.height() == h);
			const auto hit = layout.hitTest({ marker / 2, h / 2 });
			REQUIRE(hit);
			CHECK(hit->ellipsis);
			CHECK(hit->position.index == 0);
		}
		REQUIRE(layout.reflow({ .width = w }));
		CHECK(layout.fits());
		REQUIRE(layout.reflow({ .width = w, .height = h - 0.25 }));
		CheckLines(layout, {});
		CheckLines(TextLayout{ font, text, { .height = h, .overflow = TextOverflow::Stop } }, {});
	}

	RichText lines;
	lines.append(U"上\r\n").append(U"大", { .size = 128 });
	TextLayout layout{ font, lines, { .width = 128, .height = 2 * h } };
	CheckLines(layout, { { 0, 1, Mandatory }, { 3, 3, Truncated } });
	CHECK(layout.omittedRange() == TextRange{ 3, 4 });
	CHECK(layout.lines().back().ellipsis);
	REQUIRE(layout.reflow({ .width = 128, .height = 2 * h - 0.25 }));
	CheckLines(layout, { { 0, 1, Truncated } });
	CHECK(layout.omittedRange() == TextRange{ 1, 4 });
}

TEST_CASE("TextLayout.ellipsis_beyond_preferred_break")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double marker = TextLine{ font, U"…" }.width();
	constexpr StringView text = U"A 1234567890";
	const double width = (TextLine{ font, U"A 123" }.width() + marker);
	// Wrapping moves the word to the next line. Truncation can keep the digits that fit.
	TextLayout layout{ font, text, { .width = width } };
	REQUIRE(layout.fits());
	REQUIRE(layout.lines().size() > 1);
	CHECK(layout.lines().front().source == TextRange{ 0, 2 });
	for (const TextLayoutConstraints limits : { TextLayoutConstraints{ .width = width, .maxLines = 1 },
		TextLayoutConstraints{ .width = width, .height = font.height() } })
	{
		REQUIRE(layout.reflow(limits));
		REQUIRE(layout.lines().size() == 1);
		CHECK(layout.lines().front().ellipsis);
		CHECK(layout.omittedRange() == TextRange{ 5, text.size() });
		CHECK(layout.width() == width);
		CHECK(layout.selectedText(layout.lines().front().source) == U"A 123");
	}
	REQUIRE(TextLine{ font, U"A 1234" }.width() <= width);
	REQUIRE(width < TextLine{ font, U"A 12345" }.width());
	const TextLayout stopped{ font, text, { .width = width, .maxLines = 1, .overflow = TextOverflow::Stop } };
	REQUIRE(stopped.lines().size() == 1);
	CHECK_FALSE(stopped.lines().front().ellipsis);
	CHECK(stopped.omittedRange() == TextRange{ 6, text.size() });
	const TextLayout twoLines{ font, text, { .width = width, .maxLines = 2, .overflow = TextOverflow::Stop } };
	REQUIRE(twoLines.lines().size() == 2);
	CHECK(twoLines.lines().front().source == TextRange{ 0, 2 });
	CHECK(twoLines.lines().back().lineBreak == TextLineBreak::Truncated);

	const TextLayoutOptions options{ .width = width, .maxLines = 1 };
	RichText grouped;
	grouped.append(U"A ").append(U"1234567890", { .noBreak = true });
	CHECK(TextLayout{ font, grouped, options }.omittedRange().begin == 2);
	CHECK(TextLayout{ font, grouped, { .width = width, .maxLines = 1, .overflow = TextOverflow::Stop } }.omittedRange().begin == 2);
	CHECK(TextLayout{ font, U"A \n1234567890", options }.omittedRange().begin == 2);
	const double em = TextLine{ font, U"あ" }.width();
	const TextLayout phrase{ font, U"今日はいい天気ですね。", { .width = 6 * em + marker, .wrap = TextWrap::Phrase, .maxLines = 1 } };
	CHECK(phrase.omittedRange().begin == 6);
	const TextLayout strict{ font, U"今日はいい天、気ですね。", { .width = 6 * em + marker, .wrap = TextWrap::PhraseStrict, .maxLines = 1 } };
	CHECK(strict.omittedRange().begin == 5);
}

TEST_CASE("TextLayout.label_draw_bounds_and_status")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	const double h = font.height();
	const RectF area{ 11, 17, (2 * em), (3 * h) };
	REQUIRE(System::Update());

	const auto complete = font(U"あい、う").draw(area, Palette::Black);
	REQUIRE(complete.succeeded());
	CHECK(complete.fits());
	CHECK_FALSE(complete.isTruncated());
	CHECK(complete.region == area);
	CHECK(complete.omittedRange == TextRange{ 4, 4 });

	const auto clipped = font(U"あきゃ").draw(area, { .wrap = TextWrap::JapaneseStrict, .maxLines = 1, .overflow = TextOverflow::Stop });
	REQUIRE(clipped.succeeded());
	CHECK_FALSE(clipped.fits());
	CHECK(clipped.isTruncated());
	CHECK(clipped.region == RectF{ area.pos, em, h });
	CHECK(clipped.omittedRange == TextRange{ 1, 3 });

	const auto limited = font(U"あ\nい").draw(RectF{ area.pos, area.w, h });
	REQUIRE(limited.isTruncated());
	CHECK(limited.region.w == (em + TextLine{ font, U"…" }.width()));
	CHECK(limited.omittedRange == TextRange{ 1, 3 });

	const auto tiny = font(U"か\u3099X").draw(RectF{ area.pos, area.w, 1 });
	REQUIRE(tiny.succeeded());
	CHECK(tiny.isTruncated());
	CHECK(tiny.region == RectF{ area.pos, 0, 0 });
	CHECK(tiny.omittedRange == TextRange{ 0, 3 });

	RichText group;
	group.append(U"あいう", { .noBreak = true });
	const auto overflow = font(group).draw(area, { .overflow = TextOverflow::Allow });
	REQUIRE(overflow.succeeded());
	CHECK_FALSE(overflow.fits());
	CHECK_FALSE(overflow.isTruncated());
	CHECK(overflow.region.w == (3 * em));
	CHECK(overflow.omittedRange == TextRange{ 3, 3 });

	for (const auto& failed : { Font{}(U"A").draw(area), font(U"A").draw(RectF{ 0, 0, -1, h }),
		font(group).draw(area, { .size = 0 }), font(U"A").draw(area, { .lineGap = -1 }) })
	{
		CHECK_FALSE(failed.succeeded());
		CHECK_FALSE(failed.fits());
		CHECK_FALSE(failed.isTruncated());
		CHECK(failed.region == RectF{});
		CHECK(failed.omittedRange == TextRange{});
	}
}

TEST_CASE("TextLayout.retained_plain_and_rich_labels")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	const double h = font.height();
	const RectF box{ 11, 13, (3 * em), (3 * h) };
	const Vec2 pos{ 17, 19 };
	const String text = U"あいうえ\nお";
	RichText rich;
	rich.append(U"あい", { .color = Palette::Orange }).append(U"うえ\nお");
	const auto plain = font(text);
	const auto styled = font(rich);
	rich.append(U"変更しました");
	const TextLayout unbounded{ font, text };
	const auto check = [&](const auto& label)
	{
		const auto original = label.fits(box);
		REQUIRE(original.fits);
		CHECK(original.region == box);
		const auto copy = label;
		CHECK(copy.fits(box, { .maxLines = 0 }).region.h == 0);
		CHECK(copy.fits(box, { .maxLines = 1 }).region.h == h);
		CHECK(copy.fits(box, { .maxLines = 2 }).region.h == (2 * h));
		CHECK(copy.fits(box).region == box);
		CHECK(copy.fits(RectF{ pos, em, h }).region.h == h);
		CHECK_FALSE(copy.fits(RectF{ pos, em, h }).fits);
		CHECK(label.fits(box).region == original.region);
		CHECK_FALSE(label.fits(box, { .maxLines = 1 }).fits);
		CHECK(label.fits(box, { .size = 16 }).region.w == (2 * em));
		CHECK_FALSE(label.fits(box, { .size = 0 }).fits);
		CHECK(label.fits(box).fits);
		CHECK_FALSE(label.fits(RectF{ pos, -1, h }).fits);
		CHECK(label.fits(box).region == box);
		CHECK(label.region(pos) == unbounded.region(pos));
		CHECK(label.regionAt(pos).center() == pos);
		CHECK(label.regionBase(pos).y == (pos.y - unbounded.lines().front().ascender));
	};
	check(plain);
	check(styled);
	CHECK_FALSE(font.getTexture());
	REQUIRE(System::Update());
	const auto draw = [&](const auto& label)
	{
		CHECK(label.draw(pos) == unbounded.region(pos));
		CHECK(label.drawAt(pos) == label.regionAt(pos));
		CHECK(label.drawBase(pos) == label.regionBase(pos));
		CHECK(label.draw(box).region == box);
		CHECK(label.draw(RectF{ pos, box.size }, Palette::Orange).region == RectF{ pos, box.size });
		const auto cut = label.draw(box, { .maxLines = 1, .overflow = TextOverflow::Stop });
		CHECK(cut.isTruncated());
		CHECK(cut.omittedRange == TextRange{ 3, text.size() });
		CHECK(label.draw(pos) == unbounded.region(pos));
	};
	draw(plain);
	draw(styled);
	const auto temporary = font(RichText{}.append(text));
	CHECK(temporary.draw(box).region == box);
	CHECK(font(std::move(rich)).draw(box).isTruncated());
	const auto rtl = font(ReadingDirection::RightToLeft, text);
	CHECK_FALSE(rtl.draw(box).succeeded());
	CHECK_FALSE(rtl.fits(box).fits);
	CHECK_FALSE(rtl.draw(TextStyle::Default(), box).fits());
	CHECK(rtl.fits(TextStyle::Default(), box).region == RectF{});
	CHECK_FALSE(TextLayout{ font, text, { .direction = ReadingDirection::RightToLeft } });

	const auto vertical = font(ReadingDirection::TopToBottom, text);
	const RectF area{ pos, 3 * h, 4 * em };
	const auto measured = vertical.fits(area);
	REQUIRE(measured.fits);
	CHECK(measured.region == RectF{ pos.movedBy(h, 0), 2 * h, 4 * em });
	CHECK(vertical.draw(area).region == measured.region);
	CHECK(vertical.draw(TextStyle::Default(), area).fits());
	CHECK(vertical.fits(TextStyle::Default(), area).region == measured.region);
}

TEST_CASE("TextLayout.rich_label_style")
{
	REQUIRE(System::Update());
	const Font font{ FontMethod::MSDF, 32, 8, Typeface::CJK_Regular_JP };
	const String text = U"あいうえ";
	const auto plain = font(text);
	const auto label = font(RichText{}.append(text));
	const RectF area{ 12, 16, 96, 144 };
	const TextDrawOptions options{ .size = 24, .maxLines = 1 };
	const ColorF ink{ 0.6, 0.8, 1, 0.75 };
	const auto outline = TextStyle::Outline(0, 4, Palette::Orange);
	auto spaced = TextStyle::Shadow(Vec2{ 4, 5 }, Palette::Red);
	spaced.characterSpacing = 4;
	auto tall = spaced;
	tall.lineHeightScale = 1.25;

	// Change only the effect, then the spacing and height independently on the same label.
	for (const auto& style : { TextStyle::Default(), outline, spaced, tall, outline })
	{
		CAPTURE(style.type, style.characterSpacing, style.lineHeightScale);
		const auto measured = label.fits(style, area, options);
		CHECK(measured.fits == (style.characterSpacing == 0));
		CHECK(measured.region == plain.fits(style, area, options).region);
		CHECK(label.region(style, area.pos) == plain.region(style, 32, area.pos));
		TextDrawResult expected;
		const Image pixels = RenderLayout([&] { expected = plain.draw(style, area, options, ink); });
		const Image actual = RenderLayout([&]
		{
			const auto result = label.draw(style, area, options, ink);
			REQUIRE(result.succeeded());
			CHECK(result.region == measured.region);
			CHECK(result.status == expected.status);
			CHECK(result.omittedRange == expected.omittedRange);
		});
		CHECK(actual == pixels);
	}

	const Vec2 pos = area.pos;
	const RectF bounds = label.region(tall, pos);
	const Vec2 base = pos.movedBy(0, font.ascender());
	CHECK(label.regionAt(tall, bounds.center()) == bounds);
	CHECK(label.regionBase(tall, base) == bounds);
	const Image expected = RenderLayout([&] { plain.draw(tall, pos, ink); });
	CHECK(RenderLayout([&] { CHECK(label.draw(tall, pos, ink) == bounds); }) == expected);
	CHECK(RenderLayout([&] { CHECK(label.draw(tall, pos.x, pos.y, ink) == bounds); }) == expected);
	CHECK(RenderLayout([&] { CHECK(label.drawAt(tall, bounds.center(), ink) == bounds); }) == expected);
	CHECK(RenderLayout([&] { CHECK(label.drawBase(tall, base, ink) == bounds); }) == expected);
	CHECK(label.region(pos) == plain.region(pos));
}

TEST_CASE("TextLayout.rich_style_mixed_runs")
{
	REQUIRE(System::Update());
	const Font font{ FontMethod::MSDF, 32, 8, Typeface::CJK_Regular_JP };
	const Font other{ FontMethod::MSDF, 64, 8, Typeface::CJK_Regular_JP };
	const Image image{ 8, 8, Palette::Blue };
	const TextIcon icon{ image, U"key", { .height = 0.5, .advance = 1.25 } };
	const TextSpanStyle badge{ .underline = Palette::Gold, .backgroundColor = Color{ Palette::Green, 128 } };
	const ColorF accent{ Palette::Orange, 0.5 }, body{ Palette::Skyblue, 0.8 };
	const auto text = RichText{}.append(U"あ").append(U"い", { .font = other, .size = 24, .color = accent })
		.append(icon, badge).append(U"う");
	const auto label = font(text);
	const RectF area{ 16, 20, 160, 128 };
	const Vec2 base = area.pos.movedBy(0, font.ascender());
	const auto style = TextStyle::OutlineShadow(0, 3, Palette::Red, Vec2{ 3, 4 }, Palette::White);
	REQUIRE(label.fits(style, area).fits);
	CHECK(label.fits(style, area).region == label.region(area.pos));
	CHECK_FALSE(font.getTexture());
	CHECK_FALSE(other.getTexture());

	// Each MSDF face uses its own base size. The line on the icon also inherits the style.
	const Image expected = RenderLayout([&]
	{
		font(U"あ").drawBase(style, base, body);
		other(U"い").drawBase(style, 24, base.movedBy(32, 0), ColorF{ accent, (accent.a * body.a) });
		font(RichText{}.append(icon, badge)).drawBase(style, base.movedBy(56, 0), body);
		font(U"う").drawBase(style, base.movedBy(96, 0), body);
	});
	CHECK(RenderLayout([&] { REQUIRE(label.draw(style, area, body).fits()); }) == expected);
	CHECK(RenderLayout([&] { label.draw(style, area.pos, body); }) == expected);
	CHECK(RenderLayout([&] { label.draw(area.pos, body); }) != expected);
}

TEST_CASE("TextLayout.span_style_wrap_and_ellipsis")
{
	REQUIRE(System::Update());
	const Font font{ FontMethod::MSDF, 32, 8, Typeface::CJK_Regular_JP };
	const auto base = TextStyle::Outline(0, 4, Palette::Gold);
	const auto shadow = TextStyle::Shadow({ 4, 6 }, Palette::Red);
	auto accent = shadow;
	accent.characterSpacing = 8;
	accent.lineHeightScale = 1.5;
	const auto text = RichText{}.append(U"あ").append(U"いうえお", { .textStyle = accent }).append(U"か");
	const auto label = font(text);
	const Vec2 pos{ 12, 16 };
	const double em = font(U"あ").region().w;
	const RectF area{ pos, (3 * em), (2 * font.height()) };
	const Vec2 next = pos.movedBy(0, font.height());
	CHECK(label.region(pos) == font(text.text()).region(pos));
	CHECK(label.fits(base, area).fits);
	const Image wrapped = RenderLayout([&]
	{
		font(U"あ").draw(base, pos);
		font(U"いう").draw(shadow, pos.movedBy(em, 0));
		font(U"えお").draw(shadow, next);
		font(U"か").draw(base, next.movedBy((2 * em), 0));
	});
	CHECK(RenderLayout([&] { REQUIRE(label.draw(base, area).fits()); }) == wrapped);

	// The generated marker takes the drawing style, even when the omitted range starts inside the accent.
	const RectF shortArea{ pos, (2 * em + font(U"…").region().w), font.height() };
	const Image shortened = RenderLayout([&]
	{
		font(U"あ").draw(base, pos);
		font(U"い").draw(shadow, pos.movedBy(em, 0));
		font(U"…").draw(base, pos.movedBy((2 * em), 0));
	});
	CHECK(RenderLayout([&]
	{
		const auto result = label.draw(base, shortArea);
		REQUIRE(result.isTruncated());
		CHECK(result.omittedRange == TextRange{ 2, 6 });
	}) == shortened);
	CHECK(RenderLayout([&] { REQUIRE(label.draw(base, area).fits()); }) == wrapped);
}

TEST_CASE("TextLayout.retained_relative_span_size")
{
	REQUIRE(System::Update());
	const Font body{ FontMethod::MSDF, 30, Typeface::CJK_Regular_JP };
	const Font accent{ FontMethod::MSDF, 46, Typeface::Bold };
	const Image image{ 8, 8, Palette::Orange };
	const TextIcon icon{ image, U"star", { .advance = 1.25 } };
	const auto message = [&](const TextSpanSize emphasis, const TextSpanSize badge)
	{
		return RichText{}.append(U"あ").append(U"5", { .font = accent, .size = emphasis })
			.append(icon, { .size = badge }).append(U"い", { .size = 24 });
	};
	const auto rich = message(1.5_em, 0.75_em);
	const auto label = body(rich);
	const Vec2 pos{ 8, 7 };
	for (const double size : { 30.0, 40.0, 30.0 })
	{
		CAPTURE(size);
		const auto absolute = message(size * 1.5, size * 0.75);
		TextLayout retained{ body, rich, { .size = size, .maxLines = 1 } };
		REQUIRE(retained);
		REQUIRE(retained.runs().size() == 4);
		CHECK(retained.runs()[1].size == (size * 1.5));
		CHECK(retained.runs()[2].size == (size * 0.75));
		CHECK(retained.runs()[3].size == 24);
		for (const double width : { 176.0, 72.0, 176.0 })
		{
			CAPTURE(width);
			const RectF area{ pos, width, 176 };
			const TextDrawOptions options{ .size = size, .maxLines = 1 };
			const TextLayout reference{ body, absolute, { .size = size, .width = width, .maxLines = 1 } };
			REQUIRE(reference);
			REQUIRE(retained.setWidthLimit(width));
			CHECK(reference.isTruncated() == (width == 72));
			CHECK(retained.omittedRange() == reference.omittedRange());
			CHECK(retained.region(pos) == reference.region(pos));
			CHECK(label.fits(area, options).region == reference.region(pos));
			const auto expected = RenderLayout([&] { REQUIRE(reference.draw(pos)); });
			const auto drawn = RenderLayout([&]
			{
				const auto result = label.draw(area, options);
				REQUIRE(result.succeeded());
				CHECK(result.omittedRange == reference.omittedRange());
			});
			CHECK(drawn == expected);
		}
	}
	CHECK(label.region(pos) == TextLayout{ body, message(45, 22.5) }.region(pos));
}

TEST_CASE("TextLayout.source_lifetime")
{
	const Font font{ 32, Typeface::Regular };
	const auto& message = RichText{}.append(U"冒頭").append(U"末尾", { .color = Palette::Orange });
	REQUIRE(message.spans().size() == 2);
	CHECK(message.spans()[1].style.color == ColorF{ Palette::Orange });

	TextLayout layout{ font, message };
	const TextLayout copy = layout;
	const auto& source = layout.text();
	const auto& spans = layout.spans();
	const auto& graphemes = layout.graphemes();
	REQUIRE(layout.setWidthLimit(TextLine{ font, U"冒頭" }.width()));
	REQUIRE(layout.lines().size() == 2);
	CHECK(copy.lines().size() == 1);
	CHECK(&source == &copy.text());
	CHECK(&spans == &copy.spans());
	CHECK(&graphemes == &copy.graphemes());
	CHECK(&source == &layout.text());
	CHECK(&spans == &layout.spans());
	CHECK(&graphemes == &layout.graphemes());
	CHECK(source == U"冒頭末尾");
	CHECK(spans[1].source == TextRange{ 2, 4 });
	CHECK(graphemes.size() == 4);
}

TEST_CASE("TextLayout.retained_label_language")
{
	REQUIRE(System::Update());
	const Vec2 pos{ 8, 8 };
	RichText text;
	text.append(U"骨").append(U"骨", { .language = U"ja" }).append(U"骨骨");
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 32, Typeface::CJK_Regular_JP };
		const TextLine ja{ font, U"骨", { .language = U"ja" } };
		const TextLine zh{ font, U"骨", { .language = U"zh-Hans" } };
		REQUIRE(ja.glyphs().size() == 1);
		REQUIRE(zh.glyphs().size() == 1);
		REQUIRE(ja.glyphs().front().glyphIndex != zh.glyphs().front().glyphIndex);
		REQUIRE(ja.width() == zh.width());
		const double em = ja.width();
		const RectF box{ pos, (4 * em), font.height() };

		// The localized forms have the same advance, so measuring the box cannot detect a stale glyph.
		const auto reference = [&](const TextLine& body, const TextLine& second)
		{
			return RenderLayout([&]
			{
				REQUIRE(body.draw(pos));
				REQUIRE(second.draw(pos.movedBy(em, 0)));
				REQUIRE(body.draw(pos.movedBy(2 * em, 0)));
				REQUIRE(body.draw(pos.movedBy(3 * em, 0)));
			});
		};
		const Image japanese = reference(ja, ja);
		const Image chinese = reference(zh, zh);
		const Image mixed = reference(zh, ja);
		REQUIRE(japanese != mixed);
		REQUIRE(chinese != mixed);
		const auto check = [&](const auto& label, const Image& expected)
		{
			const auto draw = [&](const TextDrawOptions& options)
			{
				CHECK(label.fits(box, options).region == box);
				return RenderLayout([&] { REQUIRE(label.draw(box, options).fits()); });
			};
			CHECK(draw({ .language = U"ja" }) == japanese);
			CHECK(draw({ .language = U"zh-Hans" }) == expected);
			CHECK(draw({ .language = U"ja" }) == japanese);
		};
		check(font(text.text()), chinese);
		check(font(text), mixed);

		const TextLine marker{ font, U"…", { .language = U"zh-Hans" } };
		REQUIRE(marker.glyphs().size() == 1);
		TextLayout layout{ font, text, { .width = (2 * em + marker.width()), .maxLines = 1, .language = U"zh-Hans" } };
		REQUIRE(layout.omittedRange() == TextRange{ 2, 4 });
		REQUIRE(layout.glyphs().size() == 3);
		CHECK(layout.glyphs()[0].glyphIndex == zh.glyphs().front().glyphIndex);
		CHECK(layout.glyphs()[1].glyphIndex == ja.glyphs().front().glyphIndex);
		CHECK(layout.glyphs()[2].glyphIndex == marker.glyphs().front().glyphIndex);
		REQUIRE(layout.setWidthLimit(none));
		REQUIRE(layout.fits());
		CHECK(RenderLayout([&] { REQUIRE(layout.draw(pos)); }) == mixed);
	}
}

TEST_CASE("TextLayout.body_and_span_colors")
{
	REQUIRE(System::Update());
	const Vec2 pos{ 8, 8 };
	const ColorF accent{ 1, 0, 0, 0.5 };
	RichText message;
	message.append(U"あ").append(U"い", { .color = Palette::White }).append(U"うえお", { .color = accent });
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 32, Typeface::CJK_Regular_JP };
		const double em = TextLine{ font, U"あ" }.width();
		const double width = (3 * em + TextLine{ font, U"…" }.width());
		const RectF box{ pos, width, font.height() };
		const auto label = font(message);
		TextLayout layout{ font, message, { .width = width, .maxLines = 1 } };
		REQUIRE(layout.omittedRange() == TextRange{ 3, 5 });
		REQUIRE(layout.lines().front().ellipsis);
		REQUIRE(layout.runs().size() == 4);
		CHECK_FALSE(layout.runs()[0].color);
		CHECK(layout.runs()[1].color == ColorF{ Palette::White });
		CHECK(layout.runs()[2].color == accent);
		CHECK_FALSE(layout.runs()[3].color);
		CHECK_FALSE(font.getTexture());

		// Independent draws put the marker in the body color even after a colored run.
		const TextLine first{ font, U"あ" }, white{ font, U"い" }, red{ font, U"う" };
		const TextLine marker{ font, U"…" }, rest{ font, U"うえお" };
		for (const ColorF body : { ColorF{ Palette::Black }, ColorF{ 0, 0, 1, 0.5 }, ColorF{ 1, 0 } })
		{
			const auto reference = [&](const bool full, const bool ellipsis)
			{
				return RenderLayout([&]
				{
					REQUIRE(first.draw(pos, body));
					REQUIRE(white.draw(pos.movedBy(em, 0), ColorF{ 1.0, body.a }));
					REQUIRE((full ? rest : red).draw(pos.movedBy(2 * em, 0), ColorF{ accent, (accent.a * body.a) }));
					if (ellipsis)
					{
						REQUIRE(marker.draw(pos.movedBy(3 * em, 0), body));
					}
				});
			};
			const auto expected = reference(false, true);
			CHECK(RenderLayout([&] { REQUIRE(layout.draw(pos, body)); }) == expected);
			CHECK(RenderLayout([&] { REQUIRE(layout.drawGraphemes(3, pos, body)); }) == reference(false, false));
			CHECK(RenderLayout([&] { REQUIRE(layout.drawUntil({ 4 }, pos, body)); }) == expected);
			CHECK(RenderLayout([&] { REQUIRE(label.draw(box, body).isTruncated()); }) == expected);
			CHECK(RenderLayout([&] { CHECK(label.draw(pos, body) == label.region(pos)); }) == reference(true, false));
		}
		REQUIRE(layout.setWidthLimit(none));
		REQUIRE(layout.fits());
		CHECK(RenderLayout([&] { REQUIRE(layout.draw(pos, Palette::Blue)); })
			== RenderLayout([&] { label.draw(pos, Palette::Blue); }));
		REQUIRE(layout.setWidthLimit(width));
		CHECK(layout.omittedRange() == TextRange{ 3, 5 });
		CHECK_FALSE(layout.runs().back().color);
	}
}

TEST_CASE("TextLayout.span_backgrounds")
{
	REQUIRE(System::Update());
	const Font font{ 24, Typeface::CJK_Regular_JP };
	const Vec2 pos{ 8, 8 };
	const ColorF body{ 0, 0, 1, 0.5 };
	const auto message = [](const Color background)
	{
		return RichText{}.append(U"あ", { .color = Palette::White, .backgroundColor = background })
			.append(U"いうえ", { .color = ColorF{ 0, 1, 0, 0.4 }, .backgroundColor = background })
			.append(U"お", { .backgroundColor = Color{ 255, 0 } });
	};
	const auto text = message(Color{ Palette::Red, 102 });
	const auto plain = message(Color{ 0, 0 });
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		CAPTURE(direction);
		const bool vertical = (direction == ReadingDirection::TopToBottom);
		const TextLayoutOptions options{ .width = (vertical ? 160 : 52), .height = (vertical ? 52 : 160),
			.lineGap = 6, .characterSpacing = 4, .lineHeightScale = 1.2, .direction = direction };
		TextLayout layout{ font, text, options }, reference{ font, plain, options };
		REQUIRE(layout.lines().size() == 3);
		const auto check = [&](const size_t count)
		{
			CAPTURE(count);
			CHECK(layout.region() == reference.region());
			// One rectangle per visible line, even at the boundary between different text colors.
			const auto expected = RenderLayout([&]
			{
				for (const auto& box : reference(pos).selectionRects({ 0, Min(count, size_t{ 4 }) }))
				{
					box.draw(ColorF{ 1, 0, 0, 0.2 });
				}
				REQUIRE(reference.drawGraphemes(count, pos, body));
			});
			CHECK(RenderLayout([&] { REQUIRE(layout.drawGraphemes(count, pos, body)); }) == expected);
		};
		check(3);
		check(5);
		auto limits = layout.constraints();
		limits.maxLines = 1;
		REQUIRE(layout.reflow(limits));
		REQUIRE(reference.reflow(limits));
		REQUIRE(layout.lines().size() == 1);
		REQUIRE(layout.lines().front().ellipsis);
		check(5);
	}

	const TextLine line{ font, text };
	const TextLayout paragraph{ font, text };
	CHECK(RenderLayout([&] { REQUIRE(line.drawBase(pos.movedBy(0, line.ascender()), body)); })
		== RenderLayout([&] { REQUIRE(paragraph.draw(pos, body)); }));

	const Image image{ 8, 8, Palette::Skyblue };
	const TextIcon icon{ image };
	const TextSpanStyle style{ .backgroundColor = Palette::Gold };
	const auto mixed = RichText{}.append(U"\t", style).append(icon, style).append(U"\nA");
	const TextLayout control{ font, RichText{}.append(U"\t").append(icon).append(U"\nA") };
	const auto expected = RenderLayout([&]
	{
		for (const auto& rect : control(pos).selectionRects({ 0, 2 }))
		{
			rect.draw(Palette::Gold);
		}
		REQUIRE(control.draw(pos));
	});
	CHECK(RenderLayout([&] { REQUIRE(font(mixed).draw(RectF{ pos, 180, 180 }).fits()); }) == expected);
}

TEST_CASE("TextLayout.span_lines")
{
	static_assert(not TextDecoration{});
	static_assert(TextDecoration{ Color{ 255, 0 } } == TextDecoration{ false });
	static_assert(TextDecoration{ true }.usesTextColor());
	static_assert(TextDecoration{ ColorF{ 1, 0, 0, 0.5 } } == TextDecoration{ Color{ Palette::Red, 128 } });

	REQUIRE(System::Update());
	const Font font{ 40, Typeface::CJK_Regular_JP };
	const Vec2 pos{ 8, 8 };
	const ColorF body{ 0, 0, 1, 0.4 };
	// Full-width spaces isolate the lines from the glyphs.
	RichText text;
	text.append(U"　", { .color = ColorF{ 0, 1, 0, 0.5 }, .underline = true, .strikethrough = Palette::Red })
		.append(U"　", { .size = 1.5_em, .underline = true });
	const TextLayout layout{ font, text };
	REQUIRE(layout.lines().size() == 1);
	const Image all = RenderLayout([&] { REQUIRE(layout.draw(pos, body)); });
	const Image first = RenderLayout([&] { REQUIRE(layout.drawGraphemes(1, pos, body)); });
	const Rect left{ 0, 0, 48, all.height() };
	CHECK(ImageProcessing::Clipped(first, left) == ImageProcessing::Clipped(all, left));
	CHECK(RenderLayout([&] { font(text).draw(pos, body); }) == all);

	const double baseline = (pos.y + layout.lines().front().baseline.y);
	bool crossed = false, underlined = false;
	for (int32 y = 0; y < all.height(); ++y)
	{
		const Color a = all[Point{ 28, y }], b = all[Point{ 78, y }];
		crossed |= ((y < baseline) && (a == Color{ 102, 0, 0 }) && (b == Palette::Black));
		underlined |= ((y > baseline) && (a == Color{ 0, 51, 0 }) && (b == Color{ 0, 0, 102 }));
	}
	CHECK(crossed);
	CHECK(underlined);
	const auto ps = Font::GetPixelShader(FontMethod::MSDF);
	const ScopedCustomShader2D custom{ ps };
	CHECK(RenderLayout([&] { REQUIRE(layout.draw(pos, body)); }) == all);
	CHECK(Graphics2D::GetCustomPixelShader() == ps);
}

TEST_CASE("TextLayout.decoration_effects")
{
	REQUIRE(System::Update());
	const Font font{ FontMethod::MSDF, 40, 8, Typeface::CJK_Regular_JP };
	const Vec2 base{ 20, 80 };
	const ColorF ink{ 0, 1, 0, 0.4 };
	const TextLine strike{ font, RichText{}.append(U"　　", { .strikethrough = true }) };
	const auto render = [&](const TextLine& line, const TextStyle& style)
	{
		return RenderLayout([&] { REQUIRE(line.drawBase(style, base, ink)); });
	};

	// A 40 px em puts the middle of the strike at y = 66. A hard shadow only covers the exposed part.
	const ColorF shadow{ Palette::Red, 0.5 };
	const Image hard = render(strike, TextStyle::Shadow({ 5, 2.5 }, shadow));
	CHECK(hard[Point{ 40, 66 }] == Color{ 0, 102, 0 });
	CHECK(hard[Point{ 40, 68 }] == Color{ 51, 0, 0 });
	CHECK(hard[Point{ 101, 66 }] == Color{ 51, 0, 0 });
	CHECK(hard == render(strike, TextStyle::SoftShadow({ 5, 2.5 }, 0, shadow)));
	CHECK(render(strike, TextStyle::Shadow({ 0, 0 }, shadow)) == render(strike, TextStyle::Default()));

	// A subpixel change in offset or blur must not tint the entire translucent stroke.
	for (const double shift : { -0.1, 0.0, 0.1, 5.0, 12.5, 20.0 })
	{
		CAPTURE(shift);
		const auto style = TextStyle::RoundOutlineShadow(0, 5, Palette::Blue, { shift, shift }, shadow);
		const Image pixels = render(strike, style);
		CHECK(pixels[Point{ 40, 66 }] == Color{ 0, 102, 0 });
		CHECK(pixels[Point{ 40, 69 }] == Color{ 0, 0, 102 });
		if (5 <= shift)
		{
			CHECK(pixels[Point{ 40, 68 + static_cast<int32>(shift * 0.4) }] == Color{ 51, 0, 0 });
		}
	}
	const Image nearZero = render(strike, TextStyle::SoftShadow({ 5, 2.5 }, 0.1, shadow));
	CHECK(nearZero[Point{ 40, 66 }].r <= 2);
	CHECK(nearZero[Point{ 40, 68 }].r >= 49);
	const Image halfway = render(strike, TextStyle::SoftShadow({ 0, 10 }, 1.25, Palette::Red));
	CHECK(Abs(halfway[Point{ 40, 70 }].r - 102) <= 1);

	// A tab has an advance but no glyphs. Its own style still replaces the global one.
	const TextLine tab{ font, RichText{}.append(U"\t", { .strikethrough = true, .textStyle = TextStyle::Shadow({ 0, 15 }, shadow) }) };
	REQUIRE(tab.width() > 0);
	const Image tabPixels = render(tab, TextStyle::Outline(0, 5, Palette::Blue));
	CHECK(tabPixels[Point{ 20, 72 }] == Color{ 51, 0, 0 });
	CHECK(tabPixels[Point{ 20, 63 }] == Palette::Black);

	// The requested inner outline is wider than the stroke itself.
	const Image thick = render(strike, TextStyle::Outline(8, 4, Palette::Red));
	CHECK(thick[Point{ 40, 66 }] == Color{ 0, 102, 0 });
	CHECK(thick[Point{ 40, 64 }] == Color{ 102, 0, 0 });
	const auto soft = TextStyle::SoftShadow({ 5, 15 }, 5, shadow);
	CHECK(render(strike, soft) == RenderLayout([&]
	{
		Line{ 20, 66, 100, 66 }.drawShadow(LineCap::Flat, 3.2, { 2, 6 }, 5, 0, ColorF{ Palette::Red, 0.2 });
		RectF{ 20, 64.4, 80, 3.2 }.draw(ink);
	}));

	// Both underlines span 80 px. Splitting the text must not leave a cap, seam or step at x = 60.
	const TextLine whole{ font, RichText{}.append(U"　　", { .underline = Palette::Gold }) };
	const TextLine split{ font, RichText{}.append(U"　", { .underline = Palette::Gold })
		.append(U"　　", { .size = 20, .color = Palette::Blue, .underline = Palette::Gold }) };
	REQUIRE(split.runs().size() == 2);
	const auto square = TextStyle::OutlineShadow(0, 10, Palette::Blue, { 8, 10 }, shadow);
	const auto round = TextStyle::RoundOutlineShadow(0, 10, Palette::Blue, { 8, 10 }, shadow);
	CHECK(render(whole, square) != render(whole, round));
	for (const auto& style : { square, round, soft })
	{
		CHECK(render(whole, style) == render(split, style));
	}
}

TEST_CASE("TextLayout.inline_object_and_drawing")
{
	using enum TextLineBreak;
	const Font font{ FontMethod::Bitmap, 32, Typeface::CJK_Regular_JP };
	const Font bold{ FontMethod::MSDF, 40, Typeface::Bold };
	const Image image{ 4, 8, Palette::Blue };
	TextIcon button{ image, U"key", { .height = 2, .baseline = 0.5 } };
	const TextSpanStyle style{ .font = bold, .size = 48, .color = Palette::Orange };
	auto message = RichText{}.append(U"あ").append(button);
	const TextLine first{ font, message };
	message.append(U"い", style);
	const TextLine second{ font, RichText{}.append(U"い", style) };
	constexpr double spacing = 5;
	TextLayout layout{ font, message, { .width = first.width(), .lineGap = spacing } };
	CheckLines(layout, { { 0, 2, Allowed }, { 2, 3, EndOfText } });
	CHECK(layout.text() == U"あ\uFFFCい");
	CHECK(layout.graphemes() == Array<TextRange>{ { 0, 1 }, { 1, 2 }, { 2, 3 } });
	REQUIRE(layout.runs().size() == 3);
	CHECK(layout.runs()[1].icon.altText() == U"key");
	CHECK(layout.runs()[1].glyphCount == 0);
	CHECK(layout.runs()[1].advance.x == button.advance(32));
	CHECK(layout.runs()[2].font == bold);
	REQUIRE(layout.glyphs().size() == 2);
	CHECK(layout.glyphs()[1].source == TextRange{ 2, 3 });
	CHECK(layout.glyphs()[1].pen == Vec2{ 0, 0 });
	CHECK(layout.lines()[0].descender == Max(32.0, font.descender()));
	CHECK(layout.lines()[1].baseline.y == Test::Approx(first.height() + spacing + second.ascender()));
	CHECK(layout.height() == Test::Approx(first.height() + spacing + second.height()));
	CHECK_FALSE(font.getTexture());
	CHECK_FALSE(bold.getTexture());

	REQUIRE(System::Update());
	const Vec2 pos{ 14, 12 };
	const auto drawLayout = [&] { REQUIRE(layout.draw(pos)); };
	const Image pixels = RenderLayout(drawLayout);
	const Image reference = RenderLayout([&]
	{
		REQUIRE(first.draw(pos));
		REQUIRE(second.draw({ pos.x, pos.y + first.height() + spacing }));
	});
	CHECK(pixels == reference);
	const RectF area{ pos, first.width(), layout.height() };
	const ColorF bodyColor{ 0.4, 0.8, 1.0, 0.75 };
	const Image colored = RenderLayout([&] { REQUIRE(layout.draw(pos, bodyColor)); });
	const Image direct = RenderLayout([&]
	{
		const auto result = font(message).draw(area, { .lineGap = spacing }, bodyColor);
		REQUIRE(result.fits());
		CHECK(result.region == layout.region(pos));
		CHECK(result.omittedRange == layout.omittedRange());
	});
	CHECK(direct == colored);
	CHECK(direct != pixels);

	const auto richLabel = font(message);
	const TextLayout freeLayout{ font, message };
	const Image freeReference = RenderLayout([&] { REQUIRE(freeLayout.draw(pos, bodyColor)); });
	const Image freeDrawn = RenderLayout([&] { CHECK(richLabel.draw(pos, bodyColor) == freeLayout.region(pos)); });
	CHECK(freeDrawn == freeReference);
	const Image cached = RenderLayout([&] { REQUIRE(richLabel.draw(area, { .lineGap = spacing }, bodyColor).fits()); });
	CHECK(cached == colored);

	const StringView plain = U"今日はいい天気ですね。";
	const TextLayout paragraph{ font, plain, { .size = 24, .width = area.w, .height = area.h,
		.wrap = TextWrap::Phrase, .maxLines = 2, .language = U"ja" } };
	REQUIRE(paragraph.isTruncated());
	const Image wrapped = RenderLayout([&] { REQUIRE(paragraph.draw(pos, Palette::Orange)); });
	const Image immediate = RenderLayout([&]
	{
		const auto result = font(plain).draw(area, { .size = 24, .wrap = TextWrap::Phrase, .maxLines = 2, .language = U"ja" }, Palette::Orange);
		REQUIRE(result.isTruncated());
		CHECK(result.region == paragraph.region(pos));
		CHECK(result.omittedRange == paragraph.omittedRange());
	});
	CHECK(immediate == wrapped);

	const Point center = button.regionBase(32, pos + layout.lines()[0].baseline + layout.runs()[1].pen).center().asPoint();
	REQUIRE(((0 <= center.x) && (center.x < pixels.width()) && (0 <= center.y) && (center.y < pixels.height())));
	CHECK(pixels[center] == Palette::Blue);
	const Image replacement{ 8, 16, Palette::Red };
	REQUIRE(button.replace(replacement));
	const Image updated = RenderLayout(drawLayout);
	CHECK(updated[center] == Palette::Red);
	const Image refreshed = RenderLayout([&] { REQUIRE(richLabel.draw(area, { .lineGap = spacing }).fits()); });
	CHECK(refreshed == updated);

	// A placeholder inserted as an icon starts a fresh BudouX inference window.
	RichText phrase;
	phrase.append(U"明日だ").append(button).append(U"はい、行こう。");
	const TextLayout split{ font, phrase, { .width = 5 * button.advance(32), .wrap = TextWrap::Phrase } };
	REQUIRE(split.lines().size() >= 2);
	CHECK(split.lines()[0].source == TextRange{ 0, 5 });
	CHECK(split.lines()[0].lineBreak == Preferred);
}

TEST_CASE("TextLayout.truncation_before_tall_content")
{
	using enum TextLineBreak;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	RichText message;
	message.append(U"本文").append(U"大", { .size = 128 }).append(U"続き");
	const TextLayout clipped{ font, message, { .width = 400, .height = font.height() } };
	CheckLines(clipped, { { 0, 2, Truncated } });
	CHECK(clipped.lines()[0].ellipsis);
	CHECK(clipped.omittedRange() == TextRange{ 2, 5 });
	CHECK(clipped.height() == font.height());
	CHECK(clipped.spans().size() == 3);
	CHECK(clipped.graphemes().size() == 5);
	const TextLayout stopped{ font, message, { .height = font.height(), .overflow = TextOverflow::Stop } };
	CheckLines(stopped, { { 0, 2, Truncated } });
	CHECK_FALSE(stopped.lines()[0].ellipsis);

	const Image pixel{ 1, 1, Palette::White };
	const TextIcon overlay{ pixel, U"overlay", { .advance = 0.0 } };
	RichText many;
	many.append(U"ああ");
	for (int32 i = 0; i < 512; ++i)
	{
		many.append(overlay);
	}
	many.append(U"\nあ");
	const TextLayout limited{ font, many, { .width = 64, .maxLines = 1 } };
	CheckLines(limited, { { 0, 1, Truncated } });
	CHECK(limited.lines()[0].ellipsis);
	CHECK(limited.width() == 64);
}

TEST_CASE("TextLayout.emergency_preserves_prohibitions")
{
	using enum TextLineBreak;
	const Font font{ 40, Typeface::ChangaOne_Italic };
	const TextLine word{ font, U"XAV" };
	REQUIRE(word.glyphs().size() == 3);
	const double limit = word.glyphs()[2].pen.x;
	REQUIRE(TextLine{ font, U"XA" }.width() > limit);
	const TextLayout allowed{ font, word.text(), { .width = limit, .overflow = TextOverflow::Allow } };
	REQUIRE(allowed.lines().size() >= 2);
	CHECK(allowed.lines()[0].source == TextRange{ 0, 1 });
	CHECK(allowed.fits());
	// After the space, the provisional A fits only while it is kerned with V.
	const TextLine spaced{ font, U"X AV" };
	REQUIRE(spaced.glyphs().size() == 4);
	const double clipped = spaced.glyphs()[3].pen.x;
	REQUIRE(TextLine{ font, U"X A" }.width() > clipped);
	const TextLayout stopped{ font, spaced.text(), { .width = clipped, .maxLines = 1, .overflow = TextOverflow::Stop } };
	CheckLines(stopped, { { 0, 2, Truncated } });
	CHECK(stopped.width() <= clipped);

	const double single = TextLine{ font, U"A" }.width();
	for (const StringView sample : { U"A\u2060B", U"A\u200DB", U"A\u00A0B", U"A\u202FB" })
	{
		const TextLayout grouped{ font, sample, { .width = single, .overflow = TextOverflow::Stop } };
		CheckLines(grouped, {});
		CHECK(grouped.omittedRange() == TextRange{ 0, sample.size() });
	}
}

TEST_CASE("TextLayout.reflow_across_ligatures_and_styles")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	RichText text;
	text.append(U"of").append(U"fice", { .color = Palette::Orange });
	TextLayout layout{ font, text, { .overflow = TextOverflow::Stop } };
	REQUIRE(layout.glyphs().size() == 4);
	REQUIRE(layout.spans().size() == 2);
	CHECK(layout.glyphs()[1].source == TextRange{ 1, 4 });
	const TextLayout copy = layout;
	for (int32 width = 32; width <= 126; ++width)
	{
		CAPTURE(width);
		REQUIRE(layout.setWidthLimit(width));
		REQUIRE(layout.fits());
		CHECK(layout.width() <= width);
		size_t pos = 0;
		for (const auto& line : layout.lines())
		{
			REQUIRE(line.source.begin == pos);
			REQUIRE(pos < line.source.end);
			const TextLine expected{ font, StringView{ layout.text() }.substr(pos, (line.source.end - pos)) };
			CHECK(line.width == expected.width());
			pos = line.source.end;
		}
		CHECK(pos == layout.text().size());
	}
	CHECK(copy.lines().size() == 1);
	CHECK(copy.glyphs().size() == 4);
	CHECK(copy.spans()[1].source == TextRange{ 2, 6 });
}

TEST_CASE("TextLayout.character_spacing_and_line_height")
{
	using enum TextLineBreak;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	constexpr double gap = 3.5;
	const double width = (2 * em + gap);
	const double height = (font.height() * 1.25);
	RichText message;
	message.append(U"あ").append(U"いう", { .color = Palette::Orange });
	TextLayout layout{ font, message, { .width = width, .lineGap = 4, .characterSpacing = gap, .lineHeightScale = 1.25 } };
	CheckLines(layout, { { 0, 2, Allowed }, { 2, 3, EndOfText } });
	CHECK(layout.width() == width);
	CHECK(layout.height() == (2 * height + 4));
	CHECK(layout.lines().front().baseline.y == font.ascender());
	CHECK(layout.lines().back().baseline.y == (font.ascender() + height + 4));
	REQUIRE(layout.glyphs().size() == 3);
	CHECK(layout.glyphs()[1].pen.x == (em + gap));
	CHECK(layout.glyphs()[2].pen.x == 0);
	const auto caret = layout.caretRect({ 1 });
	REQUIRE(caret);
	CHECK(caret->x == (em + gap));
	CHECK(caret->h == height);
	CHECK(layout.selectionRects({ 0, 1 }) == Array<RectF>{ RectF{ 0, 0, em + gap, height } });
	const auto hit = layout.hitTest({ em + gap + 1, 1 });
	REQUIRE(hit);
	CHECK(hit->source == TextRange{ 1, 2 });

	const double clipped = (em + gap + TextLine{ font, U"…" }.width());
	REQUIRE(layout.reflow({ .width = clipped, .height = height }));
	REQUIRE(layout.isTruncated());
	REQUIRE(layout.lines().size() == 1);
	CHECK(layout.lines().front().ellipsis);
	CHECK(layout.width() == clipped);
	CHECK(layout.omittedRange() == TextRange{ 1, 3 });
	CHECK(layout.runs().back().pen.x == (em + gap));
	REQUIRE(layout.reflow({ .width = width, .height = height - 1 }));
	CHECK(layout.lines().isEmpty());
	REQUIRE(layout.reflow({ .width = width }));
	CHECK(layout.fits());
	CHECK(layout.height() == (2 * height + 4));

	const TextLayout tight{ font, U"あ\nい", { .lineHeightScale = 0.5 } };
	REQUIRE(tight.lines().size() == 2);
	CHECK(tight.height() == font.height());
	CHECK(tight.lines().back().baseline.y == (font.ascender() + font.height() * 0.5));
	CHECK_FALSE(TextLayout{ font, U"あ", { .lineHeightScale = 0 } });
}

TEST_CASE("TextLayout.spacing_across_clusters")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const Font marks{ 40, Typeface::Oxanium_ExtraBold };
	constexpr double gap = 4;
	const TextLayout marksPlain{ marks, U"t\u0301t" };
	const TextLayout marksSpaced{ marks, U"t\u0301t", { .characterSpacing = gap } };
	REQUIRE(marksPlain.glyphs().size() == 3);
	REQUIRE(marksSpaced.glyphs().size() == 3);
	CHECK(marksSpaced.glyphs()[1].pen == marksPlain.glyphs()[1].pen);
	CHECK(marksSpaced.glyphs()[2].pen.x == (marksPlain.glyphs()[2].pen.x + gap));
	CHECK(marksSpaced.width() == (marksPlain.width() + gap));

	const Image image{ 8, 8, Palette::Blue };
	const TextIcon icon{ image, U"key" };
	RichText message;
	message.append(U"あ").append(icon).append(U"い");
	const TextLayout icons{ font, message, { .characterSpacing = gap } };
	const double em = TextLine{ font, U"あ" }.width();
	REQUIRE(icons.runs().size() == 3);
	CHECK(icons.runs()[1].pen.x == (em + gap));
	CHECK(icons.runs()[2].pen.x == (em + 2 * gap + icon.advance(32)));

	const double tabStop = TextLine{ font, U"あ\t" }.width();
	const double width = (tabStop + TextLine{ font, U"…" }.width());
	const TextLayout tab{ font, U"あ\t\nい", { .width = width, .maxLines = 1, .characterSpacing = tabStop } };
	REQUIRE(tab.isTruncated());
	CHECK(tab.omittedRange() == TextRange{ 2, 4 });
	CHECK(tab.width() == width);

	TextLayout word{ font, U"office", { .overflow = TextOverflow::Stop, .characterSpacing = gap } };
	REQUIRE(word.glyphs().size() == 4);
	CHECK(word.width() == (TextLine{ font, U"office" }.width() + 3 * gap));
	REQUIRE(word.setWidthLimit(32));
	REQUIRE(word.fits());
	REQUIRE(word.lines().size() > 1);
	for (const auto& row : word.lines())
	{
		const auto part = StringView{ word.text() }.substr(row.source.begin, row.source.end - row.source.begin);
		const TextLayout expected{ font, part, { .characterSpacing = gap } };
		CHECK(row.width == expected.width());
	}
}

TEST_CASE("TextLayout.vertical_column_metrics")
{
	using enum TextLineBreak;
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double width = font.height();
	const double em = font(vertical, U"あ").region().h;
	const TextLayout empty{ font, U"", { .direction = vertical } };
	CheckLines(empty, { { 0, 0, EndOfText } });
	CHECK(empty.region() == RectF{ 0, 0, width, 0 });
	CHECK(empty.fits());
	CHECK_FALSE(TextLine{ font, U"あ", { .direction = vertical } });

	constexpr StringView text = U"あ\r\n\rか\u3099　\n";
	constexpr double gap = 3.5;
	const double pitch = (width * 1.25);
	const TextLayout layout{ font, text, { .lineGap = gap, .lineHeightScale = 1.25, .direction = vertical } };
	CheckLines(layout, { { 0, 1, Mandatory }, { 3, 3, Mandatory }, { 4, 7, Mandatory }, { 8, 8, EndOfText } });
	CHECK(layout.readingDirection() == vertical);
	CHECK(layout.width() == (4 * pitch + 3 * gap));
	CHECK(layout.height() == (2 * em));
	for (size_t i = 0; i < layout.lines().size(); ++i)
	{
		const auto& line = layout.lines()[i];
		CHECK(line.width == pitch);
		CHECK(line.ascender == (width / 2));
		CHECK(line.baseline == Vec2{ layout.width() - width / 2 - i * (pitch + gap), 0 });
	}
	REQUIRE(layout.glyphs().size() == 3);
	CHECK(layout.glyphs()[1].source == TextRange{ 4, 6 });
	CHECK(layout.glyphs()[1].pen == Vec2{ 0, 0 });

	font.setTabSize(3);
	const double stop = (3 * font.spaceYAdvance());
	const TextLayout tabs{ font, U"あ\tい\n\tう", { .characterSpacing = 2, .direction = vertical } };
	REQUIRE(tabs.glyphs().size() == 3);
	CHECK(tabs.glyphs()[1].pen.y == stop);
	CHECK(tabs.glyphs()[2].pen.y == stop);
	CHECK(tabs.height() == (stop + em));
	font.setTabSize(0);
	const TextLayout zero{ font, U"あ\tい", { .characterSpacing = -2, .direction = vertical } };
	CHECK(zero.height() == (2 * em - 2));
	REQUIRE(zero.glyphs().size() == 2);
	CHECK(zero.glyphs()[0].advance.y == em);
	CHECK(zero.glyphs()[1].pen.y == (em - 2));
	const TextLayout tight{ font, U"あいう", { .characterSpacing = -2 * em, .lineHeightScale = 0.25, .direction = vertical } };
	CHECK(tight.height() == em);
	CHECK(tight.width() == (width * 0.25));
	REQUIRE(tight.lines().size() == 1);
	CHECK(tight.lines().front().descender == (-width * 0.25));
}

TEST_CASE("TextLayout.vertical_limits_and_ellipsis")
{
	using enum TextLineBreak;
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double width = font.height();
	const double em = font(vertical, U"あ").region().h;
	constexpr StringView text = U"あいうえお";
	const TextLayout literal{ font, U"…", { .direction = vertical } };
	REQUIRE(literal.glyphs().size() == 1);
	CHECK_FALSE(literal.lines().front().ellipsis);
	CHECK(literal.glyphs().front().source == TextRange{ 0, 1 });
	TextLayout layout{ font, text, { .width = 2 * width, .height = 3 * em, .direction = vertical } };
	CheckLines(layout, { { 0, 3, Allowed }, { 3, 5, EndOfText } });
	CHECK(layout.fits());
	REQUIRE(layout.setWidthLimit(std::nextafter(2 * width, 0.0)));
	CheckLines(layout, { { 0, 2, Truncated } });
	CHECK(layout.omittedRange() == TextRange{ 2, 5 });
	CHECK(layout.lines().front().ellipsis);
	REQUIRE(layout.glyphs().size() == 3);
	const auto& symbol = layout.glyphs().back();
	CHECK(symbol.pen == Vec2{ 0, 2 * em });
	CHECK(symbol.source == TextRange{ 2, 2 });
	CHECK(symbol.glyphIndex == literal.glyphs().front().glyphIndex);
	CHECK(symbol.offset == literal.glyphs().front().offset);
	CHECK(symbol.advance == literal.glyphs().front().advance);
	REQUIRE(layout.reflow({ .width = width, .height = std::nextafter(3 * em, 0.0) }));
	CheckLines(layout, { { 0, 1, Truncated } });
	REQUIRE(layout.reflow({ .height = em, .maxLines = 1 }));
	CheckLines(layout, { { 0, 0, Truncated } });
	REQUIRE(layout.glyphs().size() == 1);
	CHECK(layout.glyphs().front().source == TextRange{ 0, 0 });
	CHECK(layout.omittedRange() == TextRange{ 0, 5 });
	REQUIRE(layout.reflow({ .height = std::nextafter(em, 0.0) }));
	CheckLines(layout, {});
	REQUIRE(layout.reflow({ .width = std::nextafter(width, 0.0) }));
	CheckLines(layout, {});
	CHECK(layout.isTruncated());
	REQUIRE_FALSE(layout.reflow({ .height = -1 }));
	CHECK(layout.isTruncated());
	REQUIRE(layout.reflow({}));
	CheckLines(layout, { { 0, 5, EndOfText } });
	CHECK(layout.fits());
	CHECK(layout.region() == RectF{ 0, 0, width, 5 * em });

	const TextLayout stopped{ font, text, { .height = 3 * em, .maxLines = 1, .overflow = TextOverflow::Stop, .direction = vertical } };
	CheckLines(stopped, { { 0, 3, Truncated } });
	CHECK(stopped.omittedRange() == TextRange{ 3, 5 });
	RichText small;
	small.append(U"あ", { .size = 0.5_em }).append(U"い");
	const TextLayout noRoom{ font, small, { .height = em / 2, .direction = vertical } };
	CheckLines(noRoom, { { 0, 1, Truncated } });
	CHECK_FALSE(noRoom.lines().front().ellipsis);
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("TextLayout.vertical_no_break_and_overflow")
{
	using enum TextLineBreak;
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = font(vertical, U"あ").region().h;
	const double width = font.height();
	RichText grouped;
	grouped.append(U"あ").append(U"いう", { .noBreak = true }).append(U"え", { .color = Palette::Orange, .noBreak = true }).append(U"お");
	TextLayout allowed{ font, grouped, { .height = 2 * em, .overflow = TextOverflow::Allow, .direction = vertical } };
	CheckLines(allowed, { { 0, 1, Allowed }, { 1, 4, Allowed }, { 4, 5, EndOfText } });
	CHECK(allowed.height() == (3 * em));
	CHECK_FALSE(allowed.fits());
	CHECK_FALSE(allowed.isTruncated());
	REQUIRE(allowed.setWidthLimit(2 * width));
	CheckLines(allowed, { { 0, 1, Allowed }, { 1, 4, Truncated } });
	CHECK(allowed.omittedRange() == TextRange{ 4, 5 });
	const TextLayout clipped{ font, grouped, { .height = 3 * em, .maxLines = 1, .direction = vertical } };
	CheckLines(clipped, { { 0, 1, Truncated } });
	CHECK(clipped.lines().front().ellipsis);

	const RectF area{ 10, 20, 2 * width, em / 2 };
	const auto label = font(vertical, U"あ");
	CHECK_FALSE(label.fits(area, { .overflow = TextOverflow::Allow }).fits);
	REQUIRE(System::Update());
	const auto drawn = label.draw(area, { .overflow = TextOverflow::Allow });
	CHECK(drawn.status == TextDrawResult::Status::Overflow);
	CHECK(drawn.region == RectF{ 10 + width, 20, width, em });
	for (const auto& options : { TextDrawOptions{ .maxLines = 0 }, TextDrawOptions{ .size = 96 } })
	{
		const auto measured = label.fits(area, options);
		const auto result = label.draw(area, options);
		CHECK(result.isTruncated());
		CHECK(result.region == RectF{ area.tr(), 0, 0 });
		CHECK(measured.region == result.region);
		CHECK_FALSE(measured.fits);
	}
	CHECK_FALSE(label.draw(RectF{ 0, 0, -1, em }).succeeded());
}

TEST_CASE("TextLayout.vertical_reflow_matches_fresh_layout")
{
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const Font marks{ 40, Typeface::Oxanium_ExtraBold };
	font.setTabSize(2);
	const Image image{ 18, 8, Palette::Orange };
	const TextIcon icon{ image, U"画像" };
	RichText text;
	text.append(U"あい、う").append(U"え", { .size = 1.5_em }).append(U"\tか\u3099")
		.append(icon, { .noBreak = true }).append(U"お", { .color = Palette::Green, .noBreak = true })
		.append(U"\n――").append(U"t\u0301t", { .font = marks }).append(U" ABCDEFG");
	TextLayoutOptions options{ .width = 0, .wrap = TextWrap::PhraseStrict, .lineGap = 3, .characterSpacing = 1.5, .direction = vertical };
	TextLayout retained{ font, text, options };
	REQUIRE(retained);
	CHECK(retained.lines().isEmpty());
	const TextLayout saved = retained;
	for (const auto limits : { TextLayoutConstraints{}, TextLayoutConstraints{ .height = 96 },
		TextLayoutConstraints{ .width = 160, .height = 170 }, TextLayoutConstraints{ .height = 100, .maxLines = 1 },
		TextLayoutConstraints{ .width = 48, .height = 32 }, TextLayoutConstraints{ .width = 0 }, TextLayoutConstraints{} })
	{
		REQUIRE(retained.reflow(limits));
		options.width = limits.width;
		options.height = limits.height;
		options.maxLines = limits.maxLines;
		const TextLayout fresh{ font, text, options };
		REQUIRE(fresh);
		CHECK(retained.constraints() == limits);
		CHECK(retained.region() == fresh.region());
		CHECK(retained.omittedRange() == fresh.omittedRange());
		CHECK(retained.fits() == fresh.fits());
		REQUIRE(retained.lines().size() == fresh.lines().size());
		for (size_t i = 0; i < retained.lines().size(); ++i)
		{
			const auto& a = retained.lines()[i];
			const auto& b = fresh.lines()[i];
			CHECK(a.baseline == b.baseline);
			CHECK(a.source == b.source);
			CHECK(a.lineBreak == b.lineBreak);
			CHECK(a.ellipsis == b.ellipsis);
			CHECK(a.width == b.width);
			CHECK(a.height == b.height);
		}
		REQUIRE(retained.glyphs().size() == fresh.glyphs().size());
		for (size_t i = 0; i < retained.glyphs().size(); ++i)
		{
			const auto& a = retained.glyphs()[i];
			const auto& b = fresh.glyphs()[i];
			CHECK(a.source == b.source);
			CHECK(a.glyphIndex == b.glyphIndex);
			CHECK(a.pen == b.pen);
			CHECK(a.advance == b.advance);
			CHECK(a.offset == b.offset);
		}
	}
	CHECK(saved.lines().isEmpty());
	REQUIRE(retained.lines().size() == 2);
	CHECK(retained.lines().front().width == Max(icon.regionBase(32).w, font.height(48)));
	CHECK(retained.lines().back().width == Max(font.height(), marks.height(32)));
	CHECK_FALSE(font.getTexture());
	CHECK_FALSE(marks.getTexture());
}

TEST_CASE("TextLayout.vertical_fractional_columns")
{
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ 40, Typeface::Regular };
	constexpr StringView text = U"あ\nい\nう";
	const auto label = font(vertical, text);
	for (const double size : { 27.0, 32.75, 42.0 })
	{
		for (const double scale : { 1.0, 1.15 })
		{
			CAPTURE(size, scale);
			TextStyle style;
			style.lineHeightScale = scale;
			const auto area = label.region(style, size, Anchor::TopRight, Vec2{ 200, 10 });
			const auto measured = label.fits(style, size, area);
			CHECK(measured.fits);
			CHECK(measured.region.size == area.size);
			const RectF smaller{ area.pos, std::nextafter(area.w, 0.0), area.h };
			CHECK_FALSE(label.fits(style, size, smaller).fits);
		}
	}
}

TEST_CASE("TextLayout.vertical_emergency_and_missing_ellipsis")
{
	using enum TextLineBreak;
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font sparse{ 40, U"../../Test/data/font/strikes.ttf" };
	const Font fallback{ 32, Typeface::CJK_Regular_JP };
	REQUIRE(sparse);
	const double height = sparse(vertical, U"AAAA").region().h;
	const TextLayoutOptions options{ .height = height, .maxLines = 1, .direction = vertical };
	const TextLayout word{ sparse, U"AAAAA", { .height = height, .direction = vertical } };
	CheckLines(word, { { 0, 4, Emergency }, { 4, 5, EndOfText } });
	const TextLayout unmarked{ sparse, U"AAAAA", options };
	CheckLines(unmarked, { { 0, 4, Truncated } });
	CHECK_FALSE(unmarked.lines().front().ellipsis);
	CHECK(unmarked.omittedRange() == TextRange{ 4, 5 });

	REQUIRE(sparse.addFallback(fallback));
	const TextLayout marked{ sparse, U"AAAAA", options };
	REQUIRE(marked.lines().size() == 1);
	REQUIRE(marked.lines().front().ellipsis);
	CHECK(marked.width() == sparse.height());
	CHECK(marked.height() <= height);
	CHECK(marked.omittedRange().begin < 4);
	REQUIRE(marked.runs().size() == 2);
	CHECK(marked.runs().back().font == fallback);
	CHECK(marked.runs().back().advance.y == fallback(vertical, U"…").region(40).h);
	CHECK_FALSE(sparse.getTexture());
	CHECK_FALSE(fallback.getTexture());
}
