//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <algorithm>
# include <type_traits>
# if SIV3D_PLATFORM(MACOS)
#	include "TextShapingFont.hpp"
#	include <Siv3D/Engine/Siv3DEngine.hpp>
#	include <Siv3D/Font/IFont.hpp>
#	include <ThirdParty-prebuilt/harfbuzz/hb-ot.h>
# endif

namespace
{
	static_assert(std::is_trivially_copyable_v<PlacedTextLayout>);
	static_assert(std::is_invocable_r_v<PlacedTextLayout, const TextLayout&, Vec2>);
	static_assert(not std::is_invocable_v<TextLayout&&, Vec2>);
	static_assert(not std::is_invocable_v<const TextLayout&&, Vec2>);
	static_assert(not std::is_constructible_v<PlacedTextLayout, TextLayout&&, Vec2>);

	TextHit CheckHit(const TextLayout& layout, const Vec2 point, const size_t line, const size_t caret,
		const TextRange source, const size_t span = 0)
	{
		CAPTURE(point);
		const auto hit = layout.hitTest(point);
		REQUIRE(hit);
		CHECK(hit->inside);
		CHECK_FALSE(hit->ellipsis);
		CHECK(hit->lineIndex == line);
		CHECK(hit->position.index == caret);
		CHECK(hit->source == source);
		CHECK(hit->spanIndex == span);
		return *hit;
	}

	void CheckOutside(const TextLayout& layout, const Vec2 point, const size_t line, const size_t caret)
	{
		CAPTURE(point);
		const auto hit = layout.hitTest(point);
		REQUIRE(hit);
		CHECK_FALSE(hit->inside);
		CHECK_FALSE(hit->ellipsis);
		CHECK(hit->lineIndex == line);
		CHECK(hit->position.index == caret);
		CHECK(hit->source == TextRange{ caret, caret });
		CHECK_FALSE(hit->spanIndex);
	}
}

TEST_CASE("TextLayoutSelection.placed_layout")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	const double h = font.height();
	const double next = (h + 6);
	TextLayout layout{ font, U"あいうえ", { .width = 2 * em, .lineGap = 6 } };
	REQUIRE(layout.lines().size() == 2);
	const Vec2 origin{ -27.5, 86.25 };
	const auto placed = layout(origin);
	CHECK(placed.region() == layout.region(origin));
	const Vec2 point = (origin + Vec2{ 0.25 * em, next + 1 });
	const auto hit = placed.hitTest(point);
	REQUIRE(hit);
	CHECK(hit->inside);
	CHECK(hit->lineIndex == 1);
	CHECK(hit->position == TextPosition{ 2, TextAffinity::Downstream });
	CHECK(hit->source == TextRange{ 2, 3 });
	CHECK(placed.caretRect(hit->position, 2) == RectF{ origin.x, origin.y + next, 2, h });
	const auto end = layout.positionAfterGraphemes(2);
	CHECK(placed.caretRect(end) == RectF{ origin.x + 2 * em, origin.y, 1, h });
	CHECK_FALSE(placed.caretRect(end, 0));
	const auto hidden = placed.hitTest(point, end);
	REQUIRE(hidden);
	CHECK_FALSE(hidden->inside);
	CHECK_FALSE(hidden->spanIndex);
	CHECK(hidden->lineIndex == 0);
	const auto shown = placed.hitTest(point, layout.positionAfterGraphemes(3));
	REQUIRE(shown);
	CHECK(shown->spanIndex == 0);
	CHECK(shown->source == hit->source);

	const Array<RectF> expected{ { origin.x + em, origin.y, em, h }, { origin.x, origin.y + next, em, h } };
	const TextRange range{ .begin = 1, .end = 3 };
	CHECK(placed.selectionRects(range) == expected);
	Array<RectF> dst(4);
	const auto* storage = dst.data();
	placed.selectionRects({ 3, 1 }, dst);
	CHECK(dst == expected);
	CHECK(dst.data() == storage);
	const Vec2 other{ 42, 40 };
	CHECK(layout(other).caretRect(end) == RectF{ other.x + 2 * em, other.y, 1, h });
	REQUIRE(layout.setWidthLimit(none));
	CHECK(placed.region() == RectF{ origin, 4 * em, h });
	CHECK(placed.caretRect(hit->position) == placed.caretRect(end));
	placed.selectionRects(range, dst);
	CHECK(dst == Array<RectF>{ { origin.x + em, origin.y, 2 * em, h } });
	REQUIRE(layout.reflow({ .maxLines = 0 }));
	CHECK_FALSE(placed.hitTest(point));
	CHECK_FALSE(placed.caretRect(end));
	placed.selectionRects(range, dst);
	CHECK(dst.empty());
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("TextLayoutSelection.wrap_affinity_and_reflow")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	const double h = font.height();
	const double next = (h + 6);
	TextLayout layout{ font, U"あいうえ", { .width = 2 * em, .lineGap = 6 } };
	REQUIRE(layout.lines().size() == 2);
	CheckHit(layout, { 0, 0 }, 0, 0, { 0, 1 });
	CheckHit(layout, { 0.5 * em, 1 }, 0, 1, { 0, 1 });
	CheckHit(layout, { em, 1 }, 0, 1, { 1, 2 });
	const auto left = CheckHit(layout, { 1.75 * em, 1 }, 0, 2, { 1, 2 });
	const auto right = CheckHit(layout, { 0.25 * em, next }, 1, 2, { 2, 3 });
	CHECK(left.position.affinity == TextAffinity::Upstream);
	CHECK(right.position.affinity == TextAffinity::Downstream);
	CHECK(layout.caretRect(left.position, 2.5) == RectF{ 2 * em, 0, 2.5, h });
	CHECK(layout.caretRect(right.position) == RectF{ 0, next, 1, h });
	CHECK(layout.caretRect({ 2 }) == layout.caretRect(right.position));
	CheckOutside(layout, { 2 * em, 1 }, 0, 2);
	CheckOutside(layout, { -1, -1 }, 0, 0);
	CheckOutside(layout, { em, h }, 0, 1);
	CheckOutside(layout, { em, next - 1 }, 1, 3);
	CheckOutside(layout, { em, layout.height() }, 1, 3);

	const Array<RectF> expected{ { em, 0, em, h }, { 0, next, em, h } };
	CHECK(layout.selectionRects({ 1, 3 }) == expected);
	Array<RectF> dst(8);
	layout.selectionRects({ 3, 1 }, dst);
	CHECK(dst == expected);
	CHECK(layout.selectedText({ 3, 1 }) == U"いう");
	REQUIRE(layout.setWidthLimit(3 * em));
	CHECK(layout.caretRect(left.position) == RectF{ 2 * em, 0, 1, h });
	CHECK(layout.caretRect(right.position) == layout.caretRect(left.position));
	CheckHit(layout, { 0, next }, 1, 3, { 3, 4 });
	layout.selectionRects({ 1, 3 }, dst);
	CHECK(dst == Array<RectF>{ { em, 0, 2 * em, h } });
	layout.selectionRects({ 2, 2 }, dst);
	CHECK(dst.empty());
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("TextLayoutSelection.affinity_before_wrap")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	TextLayout layout{ font, U"あいう" };
	const auto end = CheckHit(layout, { 1.75 * em, 1 }, 0, 2, { 1, 2 }).position;
	const auto start = CheckHit(layout, { 2.25 * em, 1 }, 0, 2, { 2, 3 }).position;
	CHECK(end == TextPosition{ 2, TextAffinity::Upstream });
	CHECK(start == TextPosition{ 2, TextAffinity::Downstream });
	CHECK(layout.caretRect(start) == layout.caretRect(end));
	CHECK(layout.positionAfterGraphemes(2) == end);
	REQUIRE(layout.setWidthLimit(2 * em));
	CHECK(layout.caretRect(end) == RectF{ 2 * em, 0, 1, font.height() });
	CHECK(layout.caretRect(start) == RectF{ 0, font.height(), 1, font.height() });
	const auto hidden = layout.hitTest({ 0.25 * em, font.height() + 1 }, start);
	REQUIRE(hidden);
	CHECK_FALSE(hidden->inside);
	CHECK_FALSE(hidden->spanIndex);
	CHECK(hidden->lineIndex == 0);
	// As with a full layout, dragging below the text uses the nearest line at the same x.
	CHECK(hidden->position == TextPosition{});
	const auto after = layout.hitTest({ 2 * em, font.height() + 1 }, start);
	REQUIRE(after);
	CHECK_FALSE(after->inside);
	CHECK(after->position == end);
	REQUIRE(layout.setWidthLimit(none));
	CHECK(layout.caretRect(start) == layout.caretRect(end));
}

TEST_CASE("TextLayoutSelection.vertical_wrap_and_reflow")
{
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = font(vertical, U"あ").region().h;
	const double pitch = (em + 2);
	const double width = (font.height() * 0.25);
	const double right = (width + 6);
	TextLayout layout{ font, U"あいうえ", { .height = pitch + em, .lineGap = 6, .characterSpacing = 2,
		.lineHeightScale = 0.25, .direction = vertical } };
	REQUIRE(layout.lines().size() == 2);
	REQUIRE(layout.lines().front().descender < 0);
	CheckHit(layout, { right, 0 }, 0, 0, { 0, 1 });
	CheckHit(layout, { right, pitch * 0.5 }, 0, 1, { 0, 1 });
	CheckOutside(layout, { layout.width(), 0 }, 0, 0);
	CheckOutside(layout, { right, pitch + em }, 0, 2);
	CheckOutside(layout, { right - 1, pitch }, 0, 1);
	CheckOutside(layout, { width + 1, pitch }, 1, 3);
	CheckOutside(layout, { width, pitch }, 1, 3);
	CheckOutside(layout, { -1, -1 }, 1, 2);
	const auto end = CheckHit(layout, { right, pitch + em - 1 }, 0, 2, { 1, 2 }).position;
	const auto start = CheckHit(layout, { 0, 1 }, 1, 2, { 2, 3 }).position;
	CHECK(end.affinity == TextAffinity::Upstream);
	CHECK(start.affinity == TextAffinity::Downstream);
	CHECK(layout.caretRect(end, 2.5) == RectF{ right, pitch + em, width, 2.5 });
	CHECK(layout.caretRect(start) == RectF{ 0, 0, width, 1 });
	const Vec2 origin{ -12.5, 36.25 };
	const auto placed = layout(origin);
	const auto hidden = placed.hitTest(origin, end);
	REQUIRE(hidden);
	CHECK_FALSE(hidden->inside);
	CHECK(hidden->lineIndex == 0);
	const auto shown = placed.hitTest(origin, { 3 });
	REQUIRE(shown);
	CHECK(shown->inside);
	CHECK(shown->position == start);
	CHECK(placed.caretRect(start) == RectF{ origin, width, 1 });
	Array<RectF> rects;
	placed.selectionRects({ 3, 1 }, rects);
	CHECK(rects == Array<RectF>{ { origin.x + right, origin.y + pitch, width, em }, { origin, width, pitch } });
	REQUIRE(layout.reflow({}));
	CHECK(layout.caretRect(end) == RectF{ 0, 2 * pitch, width, 1 });
	CHECK(layout.caretRect(start) == layout.caretRect(end));
	placed.selectionRects({ 1, 3 }, rects);
	CHECK(rects == Array<RectF>{ { origin.x, origin.y + pitch, width, 2 * pitch } });
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("TextLayoutSelection.vertical_links_and_reveal")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const Image image{ 16, 8, Palette::Blue };
	const TextIcon icon{ image, U"決定", { .height = 1.5, .advance = 0.75 } };
	RichText text;
	text.append(U"か\u3099").append(icon).append(U"い\r\nうえ", { .color = Palette::Skyblue });
	const TextLayout layout{ font, text, { .direction = ReadingDirection::TopToBottom } };
	REQUIRE(layout.lines().size() == 2);
	CHECK_FALSE(layout.caretRect({ 1 }));
	CHECK_FALSE(layout.caretRect({ 5 }));
	const TextRange link{ 2, 7 };
	CHECK(layout.selectedText(link) == U"決定い\r\nう");
	const auto rects = layout.selectionRects(link);
	REQUIRE(rects.size() == 2);
	CHECK(rects.front().w == layout.lines().front().width);
	CHECK(rects.back().w == layout.lines().back().width);
	const auto button = layout.selectionRects({ 2, 3 });
	REQUIRE(button.size() == 1);
	CHECK(button.front().h == icon.verticalAdvance(32));
	const Vec2 point = rects.front().tl() + Vec2{ 1, 1 };
	const auto hidden = layout.hitTest(point, { 2 });
	REQUIRE(hidden);
	CHECK_FALSE(hidden->spanIndex);
	CHECK_FALSE(hidden->inside);
	const auto shown = layout.hitTest(point, layout.positionAfterGraphemes(2));
	REQUIRE(shown);
	CHECK(shown->spanIndex == 1);
	CHECK(shown->source == TextRange{ 2, 3 });
	CheckHit(layout, rects.back().bl() + Vec2{ 1, -1 }, 1, 7, { 6, 7 }, 2);
	const auto next = layout.hitTest(rects.back().center(), { 6 });
	REQUIRE(next);
	CHECK_FALSE(next->inside);
	CHECK(next->lineIndex == 1);
	CHECK(next->position.index == 6);
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("TextLayoutSelection.vertical_ligature_spacing")
{
	// The two horizontal bars form a single vertical glyph without GDEF carets.
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const TextLayout layout{ font, U"――あ", { .characterSpacing = -8, .direction = ReadingDirection::TopToBottom } };
	REQUIRE(layout.glyphs().size() == 2);
	REQUIRE(layout.glyphs()[0].source == TextRange{ 0, 2 });
	const double half = (layout.glyphs()[1].pen.y * 0.5);
	CHECK(layout.caretRect({ 1 }) == RectF{ 0, half, layout.width(), 1 });
	CHECK(layout.selectionRects({ 1, 2 }) == Array<RectF>{ { 0, half, layout.width(), half } });
	CheckHit(layout, { 1, half + 1 }, 0, 1, { 1, 2 });
	const auto hidden = layout.hitTest({ 1, 1 }, { 1 });
	REQUIRE(hidden);
	CHECK_FALSE(hidden->inside);
	CHECK(hidden->position == TextPosition{});
}

TEST_CASE("TextLayoutSelection.reveal_positions_and_links")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const Image image{ 8, 8, Palette::Blue };
	const TextIcon button{ image, U"決定" };
	RichText text;
	text.append(U"か\u3099").append(button).append(U"X\r\n").append(U"🧑‍🚀");
	const TextLayout layout{ font, text };
	REQUIRE(layout);
	const size_t boundaries[] = { 0, 2, 3, 4, 6, 9 };
	REQUIRE(layout.graphemes().size() == 5);
	for (size_t i = 0; i <= layout.graphemes().size(); ++i)
	{
		CAPTURE(i);
		const auto position = layout.positionAfterGraphemes(i);
		CHECK(position.index == boundaries[i]);
		CHECK(layout.graphemeCountBefore(position) == i);
		CHECK(layout.caretRect(position));
	}
	CHECK(layout.positionAfterGraphemes(0) == TextPosition{});
	CHECK(layout.positionAfterGraphemes(99) == TextPosition{ 9, TextAffinity::Upstream });
	CHECK(layout.graphemeCountBefore({ 1 }) == 0);
	CHECK(layout.graphemeCountBefore({ 5 }) == 3);
	CHECK(layout.graphemeCountBefore({ 8 }) == 4);
	CHECK(layout.graphemeCountBefore({ 99 }) == 5);
	const auto mark = layout.hitTest({ 1, 1 }, { 1 });
	REQUIRE(mark);
	CHECK_FALSE(mark->inside);
	CHECK_FALSE(mark->spanIndex);
	const auto rects = layout.selectionRects({ 2, 3 });
	REQUIRE(rects.size() == 1);
	const Vec2 point = rects.front().tl() + Vec2{ 1, 1 };
	const auto end = layout.positionAfterGraphemes(1);
	const auto hidden = layout.hitTest(point, end);
	REQUIRE(hidden);
	CHECK_FALSE(hidden->inside);
	CHECK_FALSE(hidden->spanIndex);
	CHECK(hidden->source == TextRange{ 2, 2 });
	CHECK(hidden->position == end);
	const auto shown = layout.hitTest(point, layout.positionAfterGraphemes(2));
	REQUIRE(shown);
	CHECK(shown->inside);
	CHECK(shown->spanIndex == 1);
	CHECK(shown->source == TextRange{ 2, 3 });
	CHECK(shown->position == TextPosition{ 2, TextAffinity::Downstream });
	const auto newLine = layout.hitTest({ 1, layout.height() - 1 }, { 6 });
	REQUIRE(newLine);
	CHECK_FALSE(newLine->inside);
	CHECK(newLine->lineIndex == 1);
	CHECK(newLine->position.index == 6);
	CHECK(layout.selectedText({ newLine->position.index, shown->position.index }) == U"決定X\r\n");
	CHECK_FALSE(font.getTexture());
}

TEST_CASE("TextLayoutSelection.reveal_ligature_and_ellipsis")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	TextLayout word{ font, U"office", { .overflow = TextOverflow::Stop } };
	REQUIRE(word.glyphs().size() == 4);
	REQUIRE(word.glyphs()[1].source == TextRange{ 1, 4 });
	const Vec2 point{ word.glyphs()[1].pen.x + 1, 1 };
	for (const size_t n : { 1, 2, 3, 4 })
	{
		const auto hit = word.hitTest(point, word.positionAfterGraphemes(n));
		REQUIRE(hit);
		CHECK(hit->inside == (n == 4));
		CHECK(hit->spanIndex.has_value() == (n == 4));
		CHECK(hit->source == (n == 4 ? TextRange{ 1, 2 } : TextRange{ 1, 1 }));
	}
	// The first f is no longer part of ffi after line breaking.
	REQUIRE(word.setWidthLimit(TextLine{ font, U"of" }.width()));
	REQUIRE(word.lines().front().source == TextRange{ 0, 2 });
	const auto split = word.hitTest(point, { 2 });
	REQUIRE(split);
	CHECK(split->inside);
	CHECK(split->source == TextRange{ 1, 2 });

	const double em = TextLine{ font, U"あ" }.width();
	const TextLayout layout{ font, U"あいう", { .width = em, .maxLines = 2 } };
	REQUIRE(layout.lines().size() == 2);
	REQUIRE(layout.lines().back().ellipsis);
	REQUIRE(layout.lines().back().source == TextRange{ 1, 1 });
	const Vec2 marker{ em * 0.5, font.height() + 1 };
	const auto hidden = layout.hitTest(marker, { 1 });
	REQUIRE(hidden);
	CHECK_FALSE(hidden->inside);
	CHECK_FALSE(hidden->ellipsis);
	CHECK(hidden->lineIndex == 0);
	const auto shown = layout.hitTest(marker, { 2 });
	REQUIRE(shown);
	CHECK(shown->inside);
	CHECK(shown->ellipsis);
	CHECK_FALSE(shown->spanIndex);
	CHECK(shown->source == TextRange{ 1, 1 });
	CHECK(shown->position == TextPosition{ 1, TextAffinity::Downstream });
	CHECK(layout.caretRect(shown->position) == RectF{ 0, font.height(), 1, font.height() });
	CHECK(layout.selectedText({ 0, 3 }) == layout.text());
}

TEST_CASE("TextLayoutSelection.mandatory_breaks_and_empty_lines")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	const double h = font.height();
	const TextLayout layout{ font, U"あ\r\n\nい\n" };
	REQUIRE(layout.lines().size() == 4);
	CHECK(layout.caretRect({ 1 }) == RectF{ em, 0, 1, h });
	CHECK_FALSE(layout.caretRect({ 2 }));
	CHECK(layout.caretRect({ 3 }) == RectF{ 0, h, 1, h });
	CHECK(layout.caretRect({ 4, TextAffinity::Upstream }) == RectF{ 0, 2 * h, 1, h });
	CHECK(layout.caretRect({ 6 }) == RectF{ 0, 3 * h, 1, h });
	CheckOutside(layout, { 0, h }, 1, 3);
	CheckOutside(layout, { 10, 5 * h }, 3, 6);
	CHECK(layout.selectedText({ 2, 3 }) == U"\r\n");
	CHECK(layout.selectedText({ 99, 0 }) == layout.text());
	CHECK(layout.selectionRects({ 1, 4 }).empty());
	CHECK(layout.selectionRects({ 0, 99 }) == Array<RectF>{ { 0, 0, em, h }, { 0, 2 * h, em, h } });

	const TextLayout empty{ font, U"" };
	CheckOutside(empty, { 0, 0 }, 0, 0);
	CHECK(empty.caretRect({ 0 }) == RectF{ 0, 0, 1, h });
	CHECK_FALSE(empty.caretRect({ 0 }, 0));
	CHECK_FALSE(empty.caretRect({ 0 }, -1));
	CHECK_FALSE(empty.caretRect({ 1 }));
	const TextLayout hidden{ font, U"A", { .maxLines = 0 } };
	CHECK(hidden.selectedText({ 0, 1 }) == U"A");
	for (const auto& noLines : { hidden, TextLayout{} })
	{
		CHECK_FALSE(noLines.hitTest({ 0, 0 }));
		CHECK_FALSE(noLines.caretRect({ 0 }));
		CHECK(noLines.selectionRects({ 0, 1 }).empty());
	}
}

TEST_CASE("TextLayoutSelection.combining_mark_and_emoji")
{
	const Font primary{ FontMethod::Bitmap, 40, Typeface::Oxanium_ExtraBold };
	const Font emoji{ FontMethod::Bitmap, 32, Typeface::ColorEmoji };
	REQUIRE(primary.addFallback(emoji));
	RichText text;
	text.append(U"t").append(U"\u0301\U0001F469\u200D\U0001F680", { .color = Palette::Orange });
	const TextLayout layout{ primary, text, { .language = U"en" } };
	REQUIRE(layout.glyphs().size() == 3);
	const double x = layout.glyphs().back().pen.x;
	const double w = (layout.width() - x);
	const double h = layout.height();
	CheckHit(layout, { 0.75 * x, 1 }, 0, 2, { 0, 2 });
	CheckHit(layout, { x + 0.25 * w, 1 }, 0, 2, { 2, 5 }, 1);
	CheckHit(layout, { x + 0.75 * w, 1 }, 0, 5, { 2, 5 }, 1);
	CHECK(layout.caretRect({ 2 }) == RectF{ x, 0, 1, h });
	CHECK_FALSE(layout.caretRect({ 1 }));
	CHECK_FALSE(layout.caretRect({ 3 }));
	CHECK_FALSE(layout.caretRect({ 4 }));
	CHECK(layout.selectionRects({ 1, 2 }) == Array<RectF>{ { 0, 0, x, h } });
	CHECK(layout.selectionRects({ 3, 4 }) == Array<RectF>{ { x, 0, w, h } });
	CHECK(layout.selectionRects({ 3, 3 }).empty());
	CHECK(layout.selectedText({ 3, 3 }).empty());
	CHECK(layout.selectedText({ 4, 3 }) == U"\U0001F469\u200D\U0001F680");
	CHECK(layout.selectedText({ 1, 3 }) == layout.text());
	CHECK_FALSE(emoji.getTexture());
}

TEST_CASE("TextLayoutSelection.variation_selector_and_flag")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const Font emoji{ FontMethod::Bitmap, 32, Typeface::ColorEmoji };
	REQUIRE(font.addFallback(emoji));
	constexpr StringView text = U"葛\U000E0100\U0001F1EF\U0001F1F5";
	TextLayout layout{ font, text };
	REQUIRE(layout.graphemes() == Array<TextRange>{ { 0, 2 }, { 2, 4 } });
	const auto middle = layout.caretRect({ 2 });
	REQUIRE(middle);
	const double width = layout.width();
	const double narrow = Max(middle->x, (width - middle->x));
	REQUIRE(narrow < width);
	for (const double limit : { width, narrow, width })
	{
		CAPTURE(limit);
		REQUIRE(layout.setWidthLimit(limit));
		REQUIRE(layout.fits());
		const bool wrapped = (limit < width);
		REQUIRE(layout.lines().size() == (wrapped ? 2 : 1));
		for (const auto range : layout.graphemes())
		{
			const size_t inside = (range.begin + 1);
			CHECK_FALSE(layout.caretRect({ inside }));
			CHECK(layout.selectedText({ inside, range.end }) == text.substr(range.begin, 2));
			const auto rects = layout.selectionRects({ inside, range.begin });
			REQUIRE(rects.size() == 1);
			const auto& rect = rects.front();
			const size_t line = ((wrapped && range.begin) ? 1 : 0);
			const auto left = CheckHit(layout, rect.center().movedBy(-rect.w / 4, 0), line, range.begin, range);
			const auto right = CheckHit(layout, rect.center().movedBy(rect.w / 4, 0), line, range.end, range);
			CHECK(layout.caretRect(left.position) == RectF{ rect.x, rect.y, 1, rect.h });
			CHECK(layout.caretRect(right.position) == RectF{ rect.x + rect.w, rect.y, 1, rect.h });
		}
	}
}

TEST_CASE("TextLayoutSelection.ligature_across_color_change")
{
	const Font font{ FontMethod::Bitmap, 40, Typeface::CJK_Regular_JP };
	RichText word;
	word.append(U"of").append(U"fice", { .color = Palette::Blue });
	const TextLayout layout{ font, word, { .language = U"en" } };
	REQUIRE(layout.glyphs().size() == 4);
	const auto& ffi = layout.glyphs()[1];
	REQUIRE(ffi.source == TextRange{ 1, 4 });
	// The bundled face does not supply ligature caret positions.
	const double part = (ffi.advance.x / 3);
	const double x = (ffi.pen.x + part);
	const auto caret = layout.caretRect({ 2 });
	REQUIRE(caret);
	CHECK(caret->x == Test::Approx(x));
	CheckHit(layout, { x + 0.25 * part, 1 }, 0, 2, { 2, 3 }, 1);
	CheckHit(layout, { x + 0.75 * part, 1 }, 0, 3, { 2, 3 }, 1);
	const auto rects = layout.selectionRects({ 2, 3 });
	REQUIRE(rects.size() == 1);
	CHECK(rects[0].x == Test::Approx(x));
	CHECK(rects[0].w == Test::Approx(part));
	CHECK(layout.selectedText({ 2, 3 }) == U"f");
}

TEST_CASE("TextLayoutSelection.icons_and_tabs")
{
	const Font font{ 32 };
	const Image image{ 4, 4, Palette::Blue };
	const TextIcon icon{ image, U"決定", { .height = 2, .baseline = 0.5, .advance = 1.5 } };
	REQUIRE(icon);
	RichText text;
	text.append(U"A").append(icon).append(U"B\uFFFC");
	const TextLayout layout{ font, text };
	const double x = TextLine{ font, U"A" }.width();
	const double w = icon.advance(32);
	CHECK(layout.text() == U"A\uFFFCB\uFFFC");
	CHECK(layout.selectedText({ 0, 99 }) == U"A決定B\uFFFC");
	CHECK(layout.selectedText({ 1, 2 }) == icon.altText());
	CHECK(layout.selectionRects({ 1, 2 }) == Array<RectF>{ { x, 0, w, layout.height() } });
	CheckHit(layout, { x, 1 }, 0, 1, { 1, 2 }, 1);
	CheckHit(layout, { x + 0.75 * w, 1 }, 0, 2, { 1, 2 }, 1);
	CheckHit(layout, { x + w, 1 }, 0, 2, { 2, 3 }, 2);

	const TextLayout tab{ font, U"\t" };
	CheckHit(tab, { tab.width() * 0.75, 1 }, 0, 1, { 0, 1 });
	CHECK(tab.selectionRects({ 0, 1 }) == Array<RectF>{ tab.region() });
	font.setTabSize(0);
	const TextLayout zero{ font, U"\t" };
	CHECK(zero.selectionRects({ 0, 1 }).empty());
	CHECK(zero.selectedText({ 0, 1 }) == U"\t");
}

TEST_CASE("TextLayoutSelection.link_across_lines_and_ellipsis")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"月" }.width();
	RichText text;
	text.append(U"次は");
	const size_t begin = text.text().size();
	const Image image{ 8, 8, Palette::Gold };
	text.append(TextIcon{ image, U"月" }).append(U"影の港", { .color = Palette::Skyblue });
	const TextRange link{ begin, text.text().size() };
	text.append(U"へ");

	TextLayout layout{ font, text, { .width = 3 * em } };
	Array<RectF> rects;
	layout.selectionRects(link, rects);
	REQUIRE(rects.size() == 2);
	CheckHit(layout, rects[0].tl() + Vec2{ 1, 1 }, 0, 2, { 2, 3 }, 1);
	CheckHit(layout, rects[1].tr() + Vec2{ -1, 1 }, 1, 6, { 5, 6 }, 2);
	CHECK(layout.selectedText(link) == U"月影の港");

	const auto original = rects;
	const double mark = TextLine{ font, U"…" }.width();
	REQUIRE(layout.reflow({ .width = 4 * em + mark, .maxLines = 1 }));
	REQUIRE(layout.omittedRange().begin == 4);
	layout.selectionRects(link, rects);
	REQUIRE(rects.size() == 1);
	CHECK(rects.front().w == (2 * em));
	const auto hit = layout.hitTest(rects.front().tr() + Vec2{ mark / 2, 1 });
	REQUIRE(hit);
	CHECK(hit->ellipsis);
	CHECK_FALSE(hit->spanIndex);
	CHECK(hit->source == TextRange{ 4, 4 });
	CHECK(layout.selectedText(link) == U"月影の港");
	REQUIRE(layout.reflow({ .width = 3 * em }));
	layout.selectionRects(link, rects);
	CHECK(rects == original);
}

TEST_CASE("TextLayoutSelection.end_with_negative_spacing")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	const auto checkEnd = [em](const TextLayout& layout, const double end)
	{
		CAPTURE(end);
		REQUIRE(layout.width() == em);
		const TextPosition last{ 2, TextAffinity::Upstream };
		CHECK(layout.caretRect(last) == RectF{ end, 0, 1, layout.height() });
		CHECK(layout.selectionRects({ 0, 2 }) == Array<RectF>{ { 0, 0, end, layout.height() } });
		// The first character extends past the last caret. This area belongs to neither link.
		const Vec2 point{ end, 1 };
		for (const auto& hit : { layout.hitTest(point), layout.hitTest(point, last) })
		{
			REQUIRE(hit);
			CHECK(hit->inside);
			CHECK_FALSE(hit->ellipsis);
			CHECK(hit->position == last);
			CHECK(hit->source == TextRange{ 2, 2 });
			CHECK_FALSE(hit->spanIndex);
		}
		CheckOutside(layout, { em, 1 }, 0, 2);
	};

	const TextLayout zero{ font, U"あ\u200B", { .characterSpacing = -2 } };
	checkEnd(zero, (em - 2));
	CHECK(zero.selectionRects({ 1, 2 }).empty());
	CheckHit(zero, { em - 2.5, 1 }, 0, 1, { 0, 1 });

	RichText text;
	text.append(U"あ").append(U"い", { .size = 16 });
	const TextLayout small{ font, text, { .characterSpacing = -20 } };
	checkEnd(small, (em - 20 + 16));
	CHECK(small.selectionRects({ 1, 2 }) == Array<RectF>{ { em - 20, 0, 16, small.height() } });
	CheckHit(small, { em - 20 + 15, 1 }, 0, 2, { 1, 2 }, 1);
}

TEST_CASE("TextLayoutSelection.ellipsis_with_negative_spacing")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	RichText text;
	text.append(U"あ", { .size = 80 }).append(U"\nい");
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		const bool vertical = (direction == ReadingDirection::TopToBottom);
		CAPTURE(vertical);
		const TextLayout layout{ font, text, { .maxLines = 1, .characterSpacing = -40, .direction = direction } };
		REQUIRE(layout.runs().size() == 2);
		const auto& marker = layout.runs().back();
		const Vec2 end = (marker.pen + marker.advance);
		REQUIRE((vertical ? (end.y < layout.height()) : (end.x < layout.width())));
		const Vec2 point = (end + (vertical ? Vec2{ 1, -0.25 } : Vec2{ -0.25, 1 }));
		const auto hidden = layout.hitTest(point, { 1 });
		REQUIRE(hidden);
		CHECK_FALSE(hidden->inside);
		CHECK_FALSE(hidden->ellipsis);
		const auto onMarker = layout.hitTest(point);
		REQUIRE(onMarker);
		CHECK(onMarker->ellipsis);
		const auto pastMarker = layout.hitTest(end);
		REQUIRE(pastMarker);
		CHECK(pastMarker->inside);
		CHECK_FALSE(pastMarker->ellipsis);
		CHECK(pastMarker->position.index == 1);
		CHECK(pastMarker->source == TextRange{ 1, 1 });
		CHECK_FALSE(pastMarker->spanIndex);
	}
}

TEST_CASE("TextLayoutSelection.ellipsis_and_hidden_source")
{
	const Font font{ 32, Typeface::CJK_Regular_JP };
	const double em = TextLine{ font, U"あ" }.width();
	const double h = font.height();
	const double marker = TextLine{ font, U"…" }.width();
	TextLayout layout{ font, U"あいうえ", { .width = em + marker, .maxLines = 1 } };
	REQUIRE(layout.omittedRange() == TextRange{ 1, 4 });
	const auto hit = layout.hitTest({ em + 0.75 * marker, 1 });
	REQUIRE(hit);
	CHECK(hit->inside);
	CHECK(hit->ellipsis);
	CHECK_FALSE(hit->spanIndex);
	CHECK(hit->source == TextRange{ 1, 1 });
	CHECK(hit->position.index == 1);
	CHECK(layout.caretRect(hit->position) == RectF{ em, 0, 1, h });
	CHECK_FALSE(layout.caretRect({ 2 }));
	CHECK(layout.selectionRects({ 0, 4 }) == Array<RectF>{ { 0, 0, em, h } });
	CHECK(layout.selectionRects({ 1, 4 }).empty());
	CHECK(layout.selectedText({ 0, 4 }) == U"あいうえ");
	REQUIRE(layout.setWidthLimit(4 * em));
	CheckHit(layout, { 1.75 * em, 1 }, 0, 2, { 1, 2 });
	CHECK(layout.caretRect({ 4 }) == RectF{ 4 * em, 0, 1, h });
}

# if SIV3D_PLATFORM(MACOS)

TEST_CASE("TextLayoutSelection.font_ligature_carets")
{
	// The bundled faces lack GDEF caret records. Compare to an independent
	// HarfBuzz face when this supplementary collection is installed.
	const auto path = FileSystem::GetFolderPath(SpecialFolder::SystemFonts) + U"Supplemental/Iowan Old Style.ttc";
	if (not FileSystem::Exists(path))
	{
		SKIP("Iowan Old Style is not installed");
	}

	const Font font{ 32, path };
	REQUIRE(font);
	const TextLayout layout{ font, U"ffi", { .size = 48, .language = U"en" } };
	REQUIRE(layout);
	REQUIRE(layout.glyphs().size() == 1);
	const auto& glyph = layout.glyphs().front();
	const Test::ShapingFont reference{ path, 32 };
	hb_position_t carets[2]{};
	unsigned int count = 2;
	REQUIRE(hb_ot_layout_get_ligature_carets(reference.font, HB_DIRECTION_LTR, glyph.glyphIndex, 0, &count, carets) == 2);
	REQUIRE(count == 2);
	const double first = (glyph.offset.x + carets[0] * 1.5 / 64);
	const double second = (glyph.offset.x + carets[1] * 1.5 / 64);
	CHECK(first != Test::Approx(glyph.advance.x / 3));
	REQUIRE(layout.caretRect({ 1 }));
	REQUIRE(layout.caretRect({ 2 }));
	CHECK(layout.caretRect({ 1 })->x == Test::Approx(first));
	CHECK(layout.caretRect({ 2 })->x == Test::Approx(second));
	CheckHit(layout, { first + 0.25 * (second - first), 1 }, 0, 1, { 1, 2 });
	const auto rects = layout.selectionRects({ 1, 2 });
	REQUIRE(rects.size() == 1);
	CHECK(rects[0].w == Test::Approx(second - first));

	// Query the same GDEF record on the vertical axis, independent of whether
	// the font enables optional Latin ligatures in vertical text.
	count = 2;
	REQUIRE(hb_ot_layout_get_ligature_carets(reference.font, HB_DIRECTION_TTB, glyph.glyphIndex, 0, &count, carets) == 2);
	REQUIRE(count == 2);
	double vertical[2]{};
	REQUIRE(SIV3D_ENGINE(Font)->getLigatureCarets(font.id(), glyph.glyphIndex, 48, ReadingDirection::TopToBottom, vertical));
	CHECK(vertical[0] == Test::Approx(-carets[0] * 1.5 / 64));
	CHECK(vertical[1] == Test::Approx(-carets[1] * 1.5 / 64));
	CHECK_FALSE(font.getTexture());
}

# endif

namespace
{
	Image CaptureReveal(const auto& draw)
	{
		const RenderTexture canvas{ Size{ 200, 160 }, Palette::Black };
		REQUIRE(canvas);
		const ScopedRenderTarget2D target{ canvas };
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		const ScopedScissorRect2D scissor{ none };
		const ScopedColorMul2D mul{ 1.0, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
		const ScopedRenderStates2D states{ BlendState::Default2D, RasterizerState::Default2D, SamplerState::ClampLinear };
		REQUIRE(draw());
		Image pixels;
		REQUIRE(canvas.readAsImage(pixels));
		return pixels;
	}
}

TEST_CASE("TextLayoutSelection.reveal_graphemes")
{
	CHECK_FALSE(TextLayout{}.drawGraphemes(0));
	CHECK_FALSE(TextLayout{}.drawUntil({ 1 }));
	CHECK_FALSE(TextLayout{}.hitTest({ 1, 1 }, { 1 }));
	CHECK(TextLayout{}.graphemeCountBefore({ 99 }) == 0);
	CHECK(TextLayout{}.positionAfterGraphemes(1) == TextPosition{});
	const Font font{ FontMethod::Bitmap, 32, Typeface::CJK_Regular_JP };
	const Font bold{ FontMethod::MSDF, 32, Typeface::Bold };
	const Image square{ 16, 16, Palette::Blue };
	const TextIcon button{ square, U"key" };
	RichText text;
	text.append(U"office\r\n").append(button).append(U"か\u3099！", { .font = bold });
	const TextLayout layout{ font, text };
	REQUIRE(layout);
	REQUIRE(layout.lines().size() == 2);
	REQUIRE(layout.graphemes().size() == 10);
	REQUIRE(layout.glyphs()[1].source == TextRange{ 1, 4 });

	REQUIRE(System::Update());
	const Vec2 origin{ 8, 8 };
	const auto render = [&](const TextLayout& input, const Optional<size_t> length, const bool byPosition = false)
	{
		return CaptureReveal([&]
		{
			if (byPosition)
			{
				return input.drawUntil({ *length }, origin);
			}
			return (length ? input.drawGraphemes(*length, origin) : input.draw(origin));
		});
	};

	const Image empty = render(layout, 0);
	CHECK(std::all_of(empty.begin(), empty.end(), [](Color c) { return c == Palette::Black; }));
	CHECK_FALSE(font.getTexture());
	const Image o = render(layout, 1);
	CHECK(o != empty);
	CHECK(o == render(layout, 2));
	CHECK(o == render(layout, 3));
	CHECK(o != render(layout, 4));
	const Image first = render(layout, 6);
	CHECK(first == render(layout, 7));
	const Image withButton = render(layout, 8);
	CHECK(first != withButton);
	CHECK_FALSE(bold.getTexture());
	const Image mark = render(layout, 9);
	CHECK(mark != withButton);
	CHECK(bold.getTexture());
	const Image all = render(layout, none);
	CHECK(all != mark);
	CHECK(all == render(layout, 10));
	CHECK(all == render(layout, 11));
	CHECK(o == render(layout, 3, true));
	CHECK(first == render(layout, 7, true));
	CHECK(withButton == render(layout, 10, true));
	CHECK(mark == render(layout, 11, true));
	CHECK(all == render(layout, 99, true));

	// Decorating only the first f covers the entire ffi ligature when it becomes visible.
	const TextSpanStyle accent{ .underline = true, .backgroundColor = Palette::Red };
	const TextLayout split{ font, RichText{}.append(U"o").append(U"f", accent).append(U"fice") };
	const TextLayout whole{ font, RichText{}.append(U"o").append(U"ffi", accent).append(U"ce") };
	REQUIRE(split.glyphs().size() == 4);
	CHECK(render(split, 3) == o);
	CHECK(render(split, 4) != render(layout, 4));
	CHECK(render(split, 4) == render(whole, 4));

	const auto placed = layout(origin);
	CHECK(all == CaptureReveal([&] { return placed.draw(); }));
	CHECK(withButton == CaptureReveal([&] { return placed.drawGraphemes(8); }));
	CHECK(mark == CaptureReveal([&] { return placed.drawUntil({ 11 }); }));
	const ColorF color{ 0.5, 0.7, 0.9 };
	CHECK(CaptureReveal([&] { return layout.draw(origin, color); }) == CaptureReveal([&] { return placed.draw(color); }));
	CHECK(CaptureReveal([&] { return layout.drawGraphemes(8, origin, color); }) == CaptureReveal([&] { return placed.drawUntil({ 10 }, color); }));

	const TextLayout truncated{ font, U"あいうえ", { .width = 64, .maxLines = 1 } };
	REQUIRE(truncated.omittedRange() == TextRange{ 1, 4 });
	CHECK(render(truncated, 1) != render(truncated, none));
	CHECK(render(truncated, 2) == render(truncated, none));
	CHECK(render(truncated, 1, true) == render(truncated, 1));
	CHECK(render(truncated, 2, true) == render(truncated, none));

	constexpr auto vertical = ReadingDirection::TopToBottom;
	const TextLayout columns{ font, U"あい\nか\u3099き", { .direction = vertical } };
	const TextLayout firstColumn{ font, U"あい", { .direction = vertical } };
	const TextLayout partial{ font, U"あい\nか\u3099", { .direction = vertical } };
	REQUIRE(columns.lines().size() == 2);
	CHECK(render(columns, 2) == CaptureReveal([&] { return firstColumn.draw(origin.movedBy(firstColumn.width(), 0)); }));
	CHECK(render(columns, 2) == render(columns, 4, true));
	CHECK(render(columns, 5, true) == render(partial, none));
	CHECK(render(columns, 4) == render(partial, none));
	CHECK(render(columns, 4) != render(columns, none));

	const TextLayout shortened{ font, U"あいうえ", { .height = 64, .maxLines = 1, .direction = vertical } };
	REQUIRE(shortened.omittedRange() == TextRange{ 1, 4 });
	CHECK(render(shortened, 1, true) != render(shortened, none));
	CHECK(render(shortened, 2, true) == render(shortened, none));
	const auto marker = shortened.hitTest({ 1, 48 }, { 2 });
	REQUIRE(marker);
	CHECK(marker->ellipsis);
	CHECK_FALSE(marker->spanIndex);
	CHECK(shortened.caretRect(marker->position) == RectF{ 0, 32, shortened.width(), 1 });
	CHECK(shortened.selectionRects({ 0, 4 }) == Array<RectF>{ { 0, 0, shortened.width(), 32 } });
	CHECK(shortened.selectedText({ 0, 4 }) == shortened.text());
}

TEST_CASE("TextLayoutSelection.styled_vertical_reveal")
{
	REQUIRE(System::Update());
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ FontMethod::MSDF, 32, 8, Typeface::CJK_Regular_JP };
	const Vec2 origin{ 12, 8 };
	const auto text = RichText{}.append(U"あい\nうえお", { .color = Palette::Orange });
	const TextLayout layout{ font, text, { .characterSpacing = 3, .lineHeightScale = 1.25, .direction = vertical } };
	REQUIRE(layout.lines().size() == 2);
	const auto placed = layout(origin);
	auto prepared = TextStyle::Outline(0, 5, Palette::Red);
	prepared.characterSpacing = 3;
	prepared.lineHeightScale = 1.25;
	const auto reference = [&](const StringView source)
	{
		return CaptureReveal([&] { return font(vertical, source).draw(prepared, Anchor::TopLeft, origin, Palette::Orange); });
	};
	const Image partial = reference(U"あい\nうえ");
	const Image full = reference(text.text());
	CHECK(partial != full);

	// Only the paint changes at draw time. The last visible glyph is inside the second column's run.
	auto style = prepared;
	style.characterSpacing = 12;
	style.lineHeightScale = 2;
	const TextPosition end{ 5 };
	CHECK(CaptureReveal([&] { return layout.drawGraphemes(style, 5, origin, Palette::Blue); }) == partial);
	CHECK(CaptureReveal([&] { return layout.drawUntil(style, end, origin, Palette::Blue); }) == partial);
	CHECK(CaptureReveal([&] { return placed.drawGraphemes(style, 5, Palette::Blue); }) == partial);
	CHECK(CaptureReveal([&] { return placed.drawUntil(style, end, Palette::Blue); }) == partial);
	CHECK(CaptureReveal([&] { return layout.draw(style, origin, Palette::Blue); }) == full);
	CHECK(CaptureReveal([&] { return placed.draw(style, Palette::Blue); }) == full);
	CHECK(CaptureReveal([&] { return placed.draw(); }) != full);
}

TEST_CASE("TextLayoutSelection.vertical_reveal_across_styled_span")
{
	REQUIRE(System::Update());
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ FontMethod::MSDF, 32, 8, Typeface::CJK_Regular_JP };
	const auto shadow = TextStyle::Shadow({ 5, 5 }, Palette::Red);
	auto accent = shadow;
	accent.characterSpacing = 12;
	accent.lineHeightScale = 2;
	const auto text = RichText{}.append(U"あ").append(U"いうえ", { .textStyle = accent });
	const double em = font(vertical, U"あ").region().h;
	const TextLayout layout{ font, text, { .height = (2 * em), .direction = vertical } };
	REQUIRE(layout.lines().size() == 2);
	const Vec2 origin{ 12, 8 };
	const Vec2 right = origin.movedBy(font.height(), 0);
	// The shadow continues after the wrap, stopping halfway through the second column.
	const Image expected = CaptureReveal([&]
	{
		font(vertical, U"あ").draw(Anchor::TopLeft, right);
		font(vertical, U"い").draw(shadow, Anchor::TopLeft, right.movedBy(0, em));
		return font(vertical, U"う").draw(shadow, Anchor::TopLeft, origin);
	});
	CHECK(CaptureReveal([&] { return layout.drawGraphemes(3, origin); }) == expected);
}

TEST_CASE("TextLayoutSelection.vertical_decoration_effects")
{
	REQUIRE(System::Update());
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ FontMethod::MSDF, 40, 8, Typeface::CJK_Regular_JP };
	const TextLayoutOptions options{ .height = (3 * font(vertical, U"　").region().h), .direction = vertical };
	const Vec2 origin{ 12, 12 };
	const ColorF ink{ 0, 1, 0, 0.4 };
	const auto style = TextStyle::OutlineShadow(0, 7.5, Palette::Red, { -25, 0 }, ColorF{ Palette::Blue, 0.5 });
	const TextSpanStyle lines{ .underline = true, .strikethrough = true };
	auto accent = lines, clear = lines;
	accent.textStyle = TextStyle::OutlineShadow(0, 7.5, Palette::Blue, { -25, 0 }, ColorF{ Palette::Red, 0.5 });
	clear.textStyle = TextStyle::Default();
	// Keep the sampled cells blank and give the paragraph a break opportunity between the kana.
	const auto text = RichText{}.append(U"　", lines).append(U"　あい　", accent).append(U"　", clear);
	const TextLayout layout{ font, text, options };
	REQUIRE(layout.lines().size() == 2);
	REQUIRE(layout.lines().front().source == TextRange{ 0, 3 });
	const auto placed = layout(origin);
	const Image full = CaptureReveal([&] { return placed.draw(style, ink); });
	const TextLayout shorter{ font, RichText{}.append(U"　", lines).append(U"　あい", accent), options };
	CHECK(CaptureReveal([&] { return placed.drawGraphemes(style, 4, ink); })
		== CaptureReveal([&] { return shorter.draw(style, origin, ink); }));

	// Locate each stroke on a plain row. At 40 px the outline extends 3 px and the shadow shifts 10 px left.
	const TextLayout control{ font, RichText{}.append(text.text(), lines), options };
	const Image plain = CaptureReveal([&] { return control.draw(origin, ink); });
	const auto check = [&](const size_t index, const Color outline, const Color shadow)
	{
		CAPTURE(index);
		const auto cells = placed.selectionRects({ index, index + 1 });
		REQUIRE(cells.size() == 1);
		const auto& cell = cells.front();
		const int32 y = cell.center().asPoint().y;
		const int32 split = static_cast<int32>(cell.x + cell.w * 0.75);
		for (const bool underline : { false, true })
		{
			CAPTURE(underline);
			int32 x = (underline ? split : static_cast<int32>(cell.x));
			const int32 end = (underline ? static_cast<int32>(cell.rightX()) : split);
			while ((x < end) && (plain[Point{ x, y }].g == 0))
			{
				++x;
			}
			REQUIRE(x < end);
			const Point center{ x + 1, y };
			CHECK(full[center].g == 102);
			CHECK(full[Point{ x - 2, y }] == outline);
			CHECK(full[center.movedBy(-10, 0)] == shadow);
		}
	};
	check(0, Color{ 102, 0, 0 }, Color{ 0, 0, 51 });
	check(1, Color{ 0, 0, 102 }, Color{ 51, 0, 0 });
	check(4, Color{ 0, 0, 102 }, Color{ 51, 0, 0 });
	check(5, Palette::Black, Palette::Black);
}
