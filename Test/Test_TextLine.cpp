//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "TextShapingFont.hpp"
# include <algorithm>

namespace
{
	struct ScriptRun
	{
		uint32 end;
		hb_script_t script;
	};

	// Shape explicit script ranges on a separate FreeType face. Keep the full input
	// so HarfBuzz returns absolute clusters even for a run after the first one.
	void CheckShaping(const TextLine& line, const Typeface typeface, const std::initializer_list<ScriptRun> runs,
		const double size = 40, const EnableLigatures ligatures = EnableLigatures::Yes)
	{
		REQUIRE(line);
		const auto source = GetTypefaceInfo(typeface, FontMethod::Bitmap);
		const Test::ShapingFont reference{ source.path, 40, source.faceIndex };
		const Array<uint32> input(line.text().begin(), line.text().end());
		constexpr hb_feature_t disabled[]{
			{ HB_TAG('l', 'i', 'g', 'a'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('d', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('c', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
		};
		const double scale = (size / 40 / 64);
		Vec2 pen{ 0, 0 };
		uint32 begin = 0;
		size_t index = 0;
		for (const auto& [end, script] : runs)
		{
			REQUIRE(end <= input.size());
			auto* buffer = reference.buffer;
			hb_buffer_clear_contents(buffer);
			hb_buffer_set_direction(buffer, HB_DIRECTION_LTR);
			hb_buffer_set_script(buffer, script);
			hb_buffer_set_language(buffer, hb_language_from_string("en", -1));
			hb_buffer_add_utf32(buffer, input.data(), static_cast<int32>(input.size()), begin, static_cast<int32>(end - begin));
			hb_shape(reference.font, buffer, disabled, ligatures ? 0u : 3u);
			REQUIRE(hb_buffer_allocation_successful(buffer));
			uint32 count = 0;
			const auto* info = hb_buffer_get_glyph_infos(buffer, &count);
			const auto* positions = hb_buffer_get_glyph_positions(buffer, nullptr);
			REQUIRE((index + count) <= line.glyphs().size());
			for (uint32 i = 0; i < count; ++i)
			{
				CAPTURE(index);
				const auto& glyph = line.glyphs()[index++];
				const auto& pos = positions[i];
				const Vec2 advance{ pos.x_advance * scale, -pos.y_advance * scale };
				CHECK(glyph.glyphIndex == info[i].codepoint);
				CHECK(glyph.source.begin == info[i].cluster);
				CHECK(glyph.pen == pen);
				CHECK(glyph.offset == Vec2{ pos.x_offset * scale, -pos.y_offset * scale });
				CHECK(glyph.advance == advance);
				CHECK(glyph.unsafeToBreak == ((hb_glyph_info_get_glyph_flags(&info[i]) & HB_GLYPH_FLAG_UNSAFE_TO_BREAK) != 0));
				pen += advance;
			}
			begin = end;
		}
		CHECK(begin == input.size());
		CHECK(index == line.glyphs().size());
		CHECK(line.width() == pen.x);
	}
}

TEST_CASE("TextLine.kerning_across_color_change")
{
	const Font font{ FontMethod::Bitmap, 40, Typeface::ChangaOne_Italic };
	RichText text;
	text.append(U"A").append(U"V", { .color = Palette::Orange });
	const TextLine line{ font, text, { .size = 60.0, .language = U"en" } };
	text.append(U"!");
	REQUIRE(line.text() == U"AV");
	CheckShaping(line, Typeface::ChangaOne_Italic, { { 2, HB_SCRIPT_LATIN } }, 60);
	REQUIRE(line.glyphs().size() == 2);
	REQUIRE(line.runs().size() == 2);
	const auto& second = line.runs()[1];
	CHECK(second.source == TextRange{ 1, 2 });
	CHECK(second.color == ColorF{ Palette::Orange });
	CHECK(second.firstGlyph == 1);
	CHECK(second.glyphCount == 1);
	CHECK(second.pen == line.glyphs()[1].pen);
	CHECK(second.advance == line.glyphs()[1].advance);
	CHECK(line.width() < (TextLine{ font, U"A", { .size = 60.0 } }.width()
		+ TextLine{ font, U"V", { .size = 60.0 } }.width()));
}

TEST_CASE("TextLine.japanese_language_on_non_japanese_faces")
{
	for (const auto face : { Typeface::CJK_Regular_SC, Typeface::CJK_Regular_TC })
	{
		CAPTURE(face);
		const auto source = GetTypefaceInfo(face, FontMethod::Bitmap);
		if (FileSystem::Extension(source.path) != U"ttc")
		{
			SKIP("Regional typefaces require the bundled Noto Sans CJK collection.");
		}
		const Font font{ FontMethod::Bitmap, 40, face };
		const Test::ShapingFont reference{ source.path, 40, source.faceIndex };
		hb_codepoint_t nominal = 0;
		REQUIRE(hb_font_get_nominal_glyph(reference.font, U'骨', &nominal));
		const TextLine ja{ font, U"骨", { .language = U"ja" } };
		REQUIRE(ja.glyphs().size() == 1);
		const auto japanese = ja.glyphs().front().glyphIndex;
		REQUIRE(japanese != nominal);
		// qaa has no language system in these faces. Omitting the tag would use the host locale.
		for (const String tag : { U"ja-JP", U"qaa", U"ja-jp", U"ja" })
		{
			CAPTURE(tag);
			const auto expected = ((tag == U"qaa") ? nominal : japanese);
			const TextLine line{ font, U"骨", { .language = tag } };
			const TextLayout paragraph{ font, U"骨", { .language = tag } };
			REQUIRE(line.glyphs().size() == 1);
			REQUIRE(paragraph.glyphs().size() == 1);
			CHECK(line.glyphs().front().glyphIndex == expected);
			CHECK(paragraph.glyphs().front().glyphIndex == expected);
		}
	}
}

TEST_CASE("TextLine.relative_span_size")
{
	static_assert(1.5_em == TextSpanSize::Em(1.5));
	static_assert(1_em != TextSpanSize{ 1 });
	static_assert((2_em).resolve(30) == 60);
	static_assert(TextSpanSize{ 46 }.resolve(30) == 46);

	const Font font{ 30 };
	const Font bold{ 46, Typeface::Bold };
	const Image image{ 4, 4, Palette::White };
	const TextIcon icon{ image, U"coin", { .height = 0.5, .advance = 1.25 } };
	const Optional<double> fixed = 46;
	const RichText text = RichText{}
		.append(U"A", { .font = bold })
		.append(U"B", { .font = bold, .size = fixed })
		.append(U"C", { .font = bold, .size = 1.5_em })
		.append(icon, { .size = 2_em })
		.append(U"D", { .size = none });

	for (const auto body : { Optional<double>{}, Optional<double>{ 40 } })
	{
		const double size = body.value_or(30);
		CAPTURE(size);
		const TextLine line{ font, text, { .size = body } };
		REQUIRE(line);
		REQUIRE(line.runs().size() == 5);
		CHECK(line.runs()[0].size == size);
		CHECK(line.runs()[1].size == 46);
		CHECK(line.runs()[2].size == (size * 1.5));
		CHECK(line.runs()[2].advance.x == Test::Approx(bold.getXAdvance(U'C') * (size * 1.5 / 46)));
		const auto& coin = line.runs()[3];
		REQUIRE(coin.icon);
		CHECK(coin.size == (size * 2));
		CHECK(coin.advance.x == (size * 2 * 1.25));
		CHECK(coin.icon.regionBase(coin.size, coin.pen).h == size);
		CHECK(line.runs()[4].size == size);
	}

	for (const auto invalid : { 0_em, TextSpanSize::Em(-0.5) })
	{
		CHECK_FALSE(TextLine{ font, RichText{}.append(U"A", { .size = invalid }) });
		CHECK_FALSE(TextLine{ font, RichText{}.append(icon, { .size = invalid }) });
	}
}

TEST_CASE("TextLine.ligature_across_equivalent_span_sizes")
{
	constexpr auto face = Typeface::CJK_Regular_JP;
	const Font font{ FontMethod::Bitmap, 40, face };
	const RichText word = RichText{}.append(U"of", { .size = 1.5_em }).append(U"fice", { .size = 60 });
	const TextLine line{ font, word, { .language = U"en" } };
	CheckShaping(line, face, { { 6, HB_SCRIPT_LATIN } }, 60);
	REQUIRE(line.runs().size() == 1);
	REQUIRE(line.glyphs().size() == 4);
	CHECK(line.glyphs()[1].source == TextRange{ 1, 4 });
}

TEST_CASE("TextLine.span_text_style_preserves_shaping")
{
	constexpr auto face = Typeface::CJK_Regular_JP;
	const Font font{ FontMethod::Bitmap, 40, face };
	constexpr auto outline = TextStyle::Outline(3, Palette::Red);
	auto spaced = outline;
	spaced.characterSpacing = 9;
	spaced.lineHeightScale = 2;
	const RichText word = RichText{}
		.append(U"o", { .textStyle = spaced })
		.append(U"f", { .textStyle = outline })
		.append(U"fi", { .textStyle = TextStyle::Default() })
		.append(U"c", { .textStyle = TextStyle::Outline(3, Palette::Blue) })
		.append(U"e")
		.append(U"s", { .textStyle = TextStyle::Default() });
	const TextLine line{ font, word, { .language = U"en" } };
	CheckShaping(line, face, { { 7, HB_SCRIPT_LATIN } });
	CHECK(line.height() == TextLine{ font, U"offices" }.height());
	REQUIRE(line.glyphs().size() == 5);
	CHECK(line.glyphs()[1].source == TextRange{ 1, 4 });

	const auto& runs = line.runs();
	REQUIRE(runs.size() == 4);
	CHECK(runs[0].source == TextRange{ 0, 4 });
	REQUIRE(runs[0].textStyle);
	CHECK(runs[0].textStyle->type == TextStyle::Type::Outline);
	CHECK(runs[1].source == TextRange{ 4, 5 });
	REQUIRE(runs[1].textStyle);
	CHECK(runs[1].textStyle->type == TextStyle::Type::Outline);
	CHECK_FALSE(runs[2].textStyle);
	REQUIRE(runs[3].textStyle);
	CHECK(runs[3].textStyle->type == TextStyle::Type::Default);
}

TEST_CASE("TextLine.positioned_mark_in_one_grapheme")
{
	const Font font{ FontMethod::Bitmap, 40, Typeface::Oxanium_ExtraBold };
	RichText text;
	text.append(U"t", { .color = Palette::Orange, .textStyle = TextStyle::Shadow({ 1, 1 }) })
		.append(U"\u0301", { .color = Palette::Blue, .textStyle = TextStyle::Default() });
	const TextLine line{ font, text, { .language = U"en" } };
	CheckShaping(line, Typeface::Oxanium_ExtraBold, { { 2, HB_SCRIPT_LATIN } });
	REQUIRE(line.glyphs().size() == 2);
	CHECK(line.graphemes() == Array<TextRange>{ { 0, 2 } });
	REQUIRE(line.runs().size() == 1);
	CHECK(line.runs().front().color == ColorF{ Palette::Orange });
	REQUIRE(line.runs().front().textStyle);
	CHECK(line.runs().front().textStyle->type == TextStyle::Type::Shadow);
	CHECK(line.glyphs()[0].source == TextRange{ 0, 2 });
	const auto& mark = line.glyphs()[1];
	CHECK(mark.source == TextRange{ 0, 2 });
	CHECK(mark.advance == Vec2{ 0, 0 });
	CHECK(mark.offset.x != 0);
	CHECK(mark.offset.y != 0);
}

TEST_CASE("TextLine.ligature_and_script_ranges")
{
	constexpr auto face = Typeface::CJK_Regular_JP;
	const Font font{ FontMethod::Bitmap, 40, face };
	RichText word;
	word.append(U"of").append(U"fice", { .color = Palette::Blue });
	for (const auto ligatures : { EnableLigatures::Yes, EnableLigatures::No })
	{
		const TextLine line{ font, word, { .ligatures = ligatures, .language = U"en" } };
		CheckShaping(line, face, { { 6, HB_SCRIPT_LATIN } }, 40, ligatures);
		CHECK(line.graphemes().size() == 6);
		REQUIRE(line.glyphs().size() == (ligatures ? 4u : 6u));
		const size_t end = (ligatures ? 4 : 2);
		CHECK(line.glyphs()[1].source == TextRange{ 1, end });
		REQUIRE(line.runs().size() == 2);
		CHECK(line.runs()[0].source == TextRange{ 0, end });
		CHECK_FALSE(line.runs()[0].color);
		CHECK(line.runs()[0].glyphCount == 2);
		CHECK(line.runs()[1].source == TextRange{ end, 6 });
		CHECK(line.runs()[1].firstGlyph == 2);
		CHECK(line.runs()[1].color == ColorF{ Palette::Blue });
	}
	const TextLine mixed{ font, U"日本AV", { .language = U"en" } };
	CheckShaping(mixed, face, { { 2, HB_SCRIPT_HAN }, { 4, HB_SCRIPT_LATIN } });
	CHECK(mixed.glyphs().back().source == TextRange{ 3, 4 });

	const TextLine kana{ font, U"にはボタンを", { .language = U"en" } };
	CheckShaping(kana, face, { { 2, HB_SCRIPT_HIRAGANA }, { 5, HB_SCRIPT_KATAKANA }, { 6, HB_SCRIPT_HIRAGANA } });
}

TEST_CASE("TextLine.emoji_zwj_fallback")
{
	const Font primary{ FontMethod::MSDF, 40, Typeface::ChangaOne_Italic };
	const Font emoji{ FontMethod::Bitmap, 32, Typeface::ColorEmoji };
	REQUIRE(primary.addFallback(emoji));
	const GlyphIndex astronaut = emoji.getGlyphIndex(U"\U0001F469\u200D\U0001F680");
	REQUIRE(astronaut != GlyphIndexNotdef);
	const GlyphIndex expected[]{ primary.getGlyphIndex(U'A'), astronaut, primary.getGlyphIndex(U'B') };
	RichText text;
	text.append(U"A\U0001F469", { .color = Palette::Orange })
		.append(U"\u200D\U0001F680B", { .color = Palette::Blue });

	// The bundled emoji face composes this sequence even when optional ligatures are off.
	for (const auto ligatures : { EnableLigatures::Yes, EnableLigatures::No })
	{
		CAPTURE(ligatures.getBool());
		const TextLine line{ primary, text, { .ligatures = ligatures } };
		REQUIRE(line);
		REQUIRE(line.graphemes() == Array<TextRange>{ { 0, 1 }, { 1, 4 }, { 4, 5 } });
		REQUIRE(line.glyphs().size() == 3);
		REQUIRE(line.runs().size() == 3);
		for (size_t i = 0; i < 3; ++i)
		{
			CAPTURE(i);
			const auto& run = line.runs()[i];
			CHECK(run.font == (i == 1 ? emoji : primary));
			CHECK(run.color == ColorF{ i == 2 ? Palette::Blue : Palette::Orange });
			CHECK(run.source == line.graphemes()[i]);
			CHECK(run.firstGlyph == i);
			CHECK(run.glyphCount == 1);
			CHECK(line.glyphs()[i].source == run.source);
			CHECK(line.glyphs()[i].glyphIndex == expected[i]);
		}
	}
}

TEST_CASE("TextLine.measure_without_atlas")
{
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font primary{ method, 40, Typeface::ChangaOne_Italic };
		const Font fallback{ method, 32, Typeface::CJK_Regular_JP };
		REQUIRE(primary.addFallback(fallback));
		REQUIRE_FALSE(primary.getTexture());
		REQUIRE_FALSE(fallback.getTexture());
		const TextLine line{ primary, U"AあV" };
		REQUIRE(line);
		REQUIRE(line.runs().size() == 3);
		REQUIRE(line.glyphs().size() == 3);
		CHECK(line.runs()[0].font == primary);
		CHECK(line.runs()[1].font == fallback);
		CHECK(line.runs()[1].size == 40);
		CHECK(line.runs()[2].font == primary);
		CHECK(line.glyphs()[1].source == TextRange{ 1, 2 });
		CHECK(line.glyphs()[1].glyphIndex == fallback.getGlyphIndex(U'あ'));
		CHECK(line.glyphs()[1].advance.x == TextLine{ fallback, U"あ", { .size = 40.0 } }.width());
		CHECK(line.height() == (line.ascender() + line.descender()));
		CHECK(line.region({ 10, 20 }) == RectF{ 10, 20, line.width(), line.height() });
		CHECK(line.regionBase({ 10, 20 + line.ascender() }) == line.region({ 10, 20 }));
		CHECK_FALSE(primary.getTexture());
		CHECK_FALSE(fallback.getTexture());

		// Cached MSDF images keep their original padding even after this change.
		if (method == FontMethod::MSDF)
		{
			const int32 padding = (primary.getBufferThickness() + 1);
			primary.setBufferThickness(padding);
			fallback.setBufferThickness(padding);
			CHECK(primary.getGlyph(U'A').bufferThickness == padding);
			CHECK(fallback.getGlyph(U'あ').bufferThickness == padding);
		}
	}
}

TEST_CASE("TextLine.retained_mixed_drawing")
{
	const TextLine line = []
	{
		const Font regular{ FontMethod::Bitmap, 32, Typeface::Regular };
		const Font bold{ FontMethod::MSDF, 40, Typeface::Bold };
		const Font emoji{ FontMethod::Bitmap, 32, Typeface::ColorEmoji };
		const Image blue{ 4, 4, Color{ 0, 0, 255 } };
		RichText text;
		text.append(U"A", { .color = ColorF{ 1, 0, 0 } })
			.append(U"B", { .font = bold, .size = 36.0, .color = ColorF{ 0, 1, 0 } })
			.append(TextIcon{ blue, U"button" }, { .size = 24.0, .color = Palette::Black })
			.append(U"\U0001F600", { .font = emoji, .color = Palette::Black });
		return TextLine{ regular, text };
	}();
	REQUIRE(line);
	REQUIRE(line.text() == U"AB\uFFFC\U0001F600");
	REQUIRE(line.runs().size() == 4);
	REQUIRE(line.glyphs().size() == 3);
	CHECK(line.runs()[1].size == 36);
	const auto& button = line.runs()[2];
	REQUIRE(button.icon);
	CHECK(button.icon.altText() == U"button");
	CHECK(button.source == TextRange{ 2, 3 });
	CHECK(button.glyphCount == 0);
	CHECK(button.advance == Vec2{ 24, 0 });
	CHECK(line.glyphs()[2].source == TextRange{ 3, 4 });
	CHECK(line.glyphs()[2].pen == (button.pen + button.advance));

	REQUIRE(System::Update());
	const Vec2 origin{ 12, 12 };
	const Vec2 baseline{ origin.x, (origin.y + line.ascender()) };
	const auto render = [&](const TextLine& input, const bool useBaseline, const ColorF& body = Palette::White,
		const ColorF& multiply = Palette::White)
	{
		const RenderTexture canvas{ Size{ 200, 96 }, Palette::Black };
		REQUIRE(canvas);
		const ScopedRenderTarget2D target{ canvas };
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		const ScopedScissorRect2D scissor{ none };
		const ScopedColorMul2D mul{ multiply, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
		const ScopedRenderStates2D states{ BlendState::Default2D, RasterizerState::Default2D, SamplerState::ClampLinear };
		REQUIRE((useBaseline ? input.drawBase({ origin.x, origin.y + input.ascender() }, body) : input.draw(origin, body)));
		Image result;
		REQUIRE(canvas.readAsImage(result));
		return result;
	};
	const Image pixels = render(line, false);
	CHECK(render(line, true) == pixels);
	const Point center = button.icon.regionBase(button.size, (baseline + button.pen)).center().asPoint();
	REQUIRE(((0 <= center.x) && (center.x < pixels.width()) && (0 <= center.y) && (center.y < pixels.height())));
	CHECK(pixels[center] == Color{ 0, 0, 255 });
	CHECK(std::ranges::any_of(pixels, [](Color c) { return (c.r > 200) && (c.g == 0) && (c.b == 0); }));
	CHECK(std::ranges::any_of(pixels, [](Color c) { return (c.g > 200) && (c.r == 0) && (c.b == 0); }));
	// The color emoji stays multicolored even with black as the span's text color.
	CHECK(std::ranges::any_of(pixels, [](Color c) { return (c.r > 180) && (c.g > 100) && (c.b < 100); }));

	// Every span has an explicit color. Only the draw alpha affects these glyphs and the untinted icon.
	CHECK(render(line, true, Palette::Black) == pixels);
	const ColorF fade{ 1.0, 0.4 };
	const Image faded = render(line, false, ColorF{ 0.0, fade.a });
	CHECK(faded == render(line, true, Palette::White, fade));
	CHECK(faded[center] == Color{ 0, 0, 102 });
	const Image dark = render(line, false, Palette::White, Palette::Black);
	CHECK(std::ranges::all_of(dark, [](Color c) { return c == Palette::Black; }));

	const Image white{ 4, 4, Palette::White };
	const TextIcon mask{ white, U"key", { .tint = true } };
	const auto makeLine = [&](const Optional<ColorF> body)
	{
		RichText text;
		text.append(U"A", { .color = body }).append(U"V", { .color = Palette::White })
			.append(mask, { .color = body }).append(mask, { .color = ColorF{ 1.0, 0.5 } });
		return TextLine{ line.runs().front().font, text };
	};
	const TextLine inherited = makeLine(none);
	REQUIRE(inherited.runs().size() == 4);
	CHECK_FALSE(inherited.runs()[0].color);
	CHECK(inherited.runs()[1].color == ColorF{ Palette::White });
	const ColorF ink{ 0, 1, 0 };
	const Image themed = render(inherited, false, ink.withAlpha(fade.a));
	CHECK(themed == render(makeLine(ink), true, Palette::White, fade));
	const Vec2 base{ origin.x, origin.y + inherited.ascender() };
	const auto maskCenter = [&](const TextLineRun& run)
	{
		return mask.regionBase(run.size, (base + run.pen)).center().asPoint();
	};
	CHECK(themed[maskCenter(inherited.runs()[2])] == Color{ 0, 102, 0 });
	CHECK(themed[maskCenter(inherited.runs()[3])] == Color{ 51, 51, 51 });
}

TEST_CASE("TextLine.atlas_failure_and_retry")
{
	const Font font{ FontMethod::MSDF, 16, Typeface::Regular };
	REQUIRE(font);
	REQUIRE(font.preload(U"A"));
	const TextLine line{ font, RichText{}.append(U"AB", { .underline = true, .backgroundColor = Palette::Red }) };
	REQUIRE(line);
	const RenderTexture canvas{ Size{ 80, 48 }, Palette::Black };
	REQUIRE(canvas);
	const ScopedRenderTarget2D target{ canvas };
	// B with this padding cannot fit even on an empty row of the 512 px atlas.
	font.setBufferThickness(256);
	CHECK_FALSE(line.draw({ 4, 4 }));
	Image result;
	REQUIRE(canvas.readAsImage(result));
	CHECK(std::all_of(result.begin(), result.end(), [](Color pixel) { return pixel == Palette::Black; }));

	font.setBufferThickness(2);
	REQUIRE(line.draw({ 4, 4 }));
	const auto b = font.getGlyph(U'B');
	REQUIRE(b.texture.texture);
	CHECK(b.bufferThickness == 2);
	CHECK(b.texture.uvRect.right <= 1);
}

TEST_CASE("TextLine.boundaries")
{
	const Font font{ 30 };
	const TextLine empty{ font, U"" };
	REQUIRE(empty);
	CHECK(empty.text().isEmpty());
	CHECK(empty.glyphs().isEmpty());
	CHECK(empty.runs().isEmpty());
	CHECK(empty.width() == 0);
	CHECK(empty.height() == font.height());
	CHECK(empty.regionBase({ 1, 2 }) == RectF{ 1, 2 - font.ascender(), 0, font.height() });
	CHECK_FALSE(TextLine{});
	CHECK_FALSE(TextLine{ Font{}, U"A" });
	CHECK_FALSE(TextLine{ font, U"A", { .size = 0.0 } });
	CHECK_FALSE(TextLine{ font, U"A", { .direction = ReadingDirection::TopToBottom } });
	for (StringView text : { U"\r", U"\n", U"\r\n", U"\v", U"\f", U"\x85", U"\u2028", U"\u2029" })
	{
		const TextLine invalid{ font, text };
		CHECK_FALSE(invalid);
		CHECK_FALSE(invalid.draw());
		CHECK(invalid.height() == 0);
	}

	RichText message;
	message.append(U"").append(TextIcon{}).append(U"A").append(U"B", { .size = -1.0 });
	REQUIRE(message.spans().size() == 2);
	CHECK_FALSE(TextLine{ font, message });
	const TextLine missing{ font, U"\U0010FFFF" };
	REQUIRE(missing);
	REQUIRE(missing.glyphs().size() == 1);
	CHECK(missing.glyphs()[0].glyphIndex == GlyphIndexNotdef);
	CHECK(missing.glyphs()[0].source == TextRange{ 0, 1 });
}

TEST_CASE("TextLine.stored_tabs_and_signed_icon")
{
	const Font font{ 32 };
	font.setTabSize(4);
	const TextLine tab{ font, U"\t" };
	REQUIRE(tab);
	REQUIRE(tab.runs().size() == 1);
	CHECK(tab.glyphs().isEmpty());
	CHECK(tab.width() > 0);
	const TextLine line{ font, U"A\tV" };
	REQUIRE(line.runs().size() == 3);
	REQUIRE(line.glyphs().size() == 2);
	CHECK(line.glyphs()[1].pen.x == tab.width());
	const double width = line.width();
	font.setTabSize(0);
	CHECK(TextLine{ font, U"\t" }.width() == 0);
	CHECK(line.width() == width);

	const Texture texture{ Image{ 4, 2, Palette::White } };
	const TextIcon icon{ texture.scaled(-1, 1), U"key", { .height = 2, .baseline = 0.5 } };
	RichText text;
	text.append(U"\uFFFC").append(icon, { .size = 48.0 }).append(U"\u0301");
	REQUIRE(text.spans().size() == 3);
	CHECK_FALSE(text.spans()[0].icon);
	CHECK(text.spans()[1].icon);
	const TextLine objects{ font, text };
	REQUIRE(objects);
	CHECK(objects.text() == U"\uFFFC\uFFFC\u0301");
	CHECK(objects.graphemes() == Array<TextRange>{ { 0, 1 }, { 1, 2 }, { 2, 3 } });
	REQUIRE(objects.runs().size() == 3);
	CHECK_FALSE(objects.runs()[0].icon);
	CHECK(objects.runs()[1].icon);
	CHECK(objects.runs()[1].advance == Vec2{ 192, 0 });
	CHECK(objects.ascender() == 48);
	CHECK(objects.descender() == 48);
}

TEST_CASE("TextLine.rtl_absolute_ranges_and_fallback")
{
	const Font primary{ 32, Typeface::ChangaOne_Italic };
	const Font fallback{ 32, Typeface::Regular };
	REQUIRE(primary.addFallback(fallback));
	RichText message;
	message.append(U"Aあ", { .color = Palette::Orange, .underline = true, .textStyle = TextStyle::Outline(3) })
		.append(U"いB", { .color = Palette::Blue, .backgroundColor = Palette::Gold });
	const TextLine line{ primary, message, { .direction = ReadingDirection::RightToLeft } };
	REQUIRE(line);
	REQUIRE(line.glyphs().size() == 4);
	REQUIRE(line.runs().size() == 4);
	for (size_t i = 0; i < 4; ++i)
	{
		const auto& run = line.runs()[i];
		CHECK(run.font == ((i == 0 || i == 3) ? primary : fallback));
		CHECK(run.color == ColorF{ i < 2 ? Palette::Blue : Palette::Orange });
		CHECK(run.underline.usesTextColor() == (i >= 2));
		CHECK(static_cast<bool>(run.textStyle) == (i >= 2));
		CHECK(run.backgroundColor == (i < 2 ? Palette::Gold : Color{ 0, 0 }));
		CHECK(line.glyphs()[i].source == TextRange{ 3 - i, 4 - i });
		CHECK(line.glyphs()[i].glyphIndex == run.font.getGlyphIndex(message.text()[3 - i]));
	}
}

TEST_CASE("TextLine.styled_grapheme_and_synthetic_weight")
{
	const Font regular{ 40 };
	const Font bold{ 40, Typeface::Regular, FontOptions{ .bold = true } };
	RichText message;
	message.append(U"か").append(U"\u3099A", { .font = bold, .size = 60, .color = Palette::Orange });
	const TextLine line{ regular, message };
	REQUIRE(line);
	REQUIRE(line.runs().size() == 2);
	CHECK(line.runs()[0].font == regular);
	CHECK(line.runs()[0].source == TextRange{ 0, 2 });
	CHECK(line.runs()[1].font == bold);
	CHECK(line.runs()[1].source == TextRange{ 2, 3 });
	CHECK(line.runs()[1].advance.x == Test::Approx(bold.getXAdvance(U'A') * 1.5));
	CHECK(line.ascender() == bold.ascender() * 1.5);
	CHECK_FALSE(bold.getTexture());
}
