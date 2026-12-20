//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "TextShapingFont.hpp"
# include <ThirdParty-prebuilt/harfbuzz/hb-ot.h>
# include <iostream>

namespace
{
	struct Run
	{
		uint32 length;
		hb_script_t script;
		const char* language;
	};

	struct ShapedGlyph
	{
		uint32 id;
		uint32 cluster;
		Vec2 advance;
		Vec2 offset;

		bool operator ==(const ShapedGlyph&) const = default;
	};

	Array<ShapedGlyph> Shape(const Test::ShapingFont& reference, const StringView text, const hb_direction_t direction,
		const std::initializer_list<Run> runs, const EnableLigatures ligatures, const bool engineFeatures)
	{
		constexpr hb_feature_t disabled[]{
			{ HB_TAG('l', 'i', 'g', 'a'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('d', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('c', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			// The legacy Font path also disables required ligatures and contextual alternates.
			{ HB_TAG('r', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('c', 'a', 'l', 't'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
		};
		const uint32 count = ligatures ? 0u : (engineFeatures ? 5u : 3u);
		const Array<uint32> utf32(text.begin(), text.end());
		Array<ShapedGlyph> result;
		uint32 begin = 0;
		for (const auto& [length, script, language] : runs)
		{
			REQUIRE((begin + length) <= text.size());
			auto* buffer = reference.buffer;
			hb_buffer_clear_contents(buffer);
			hb_buffer_set_direction(buffer, direction);
			hb_buffer_set_script(buffer, script);
			hb_buffer_set_language(buffer, language ? hb_language_from_string(language, -1) : hb_language_get_default());
			// Supply surrounding context and keep cluster positions relative to the full input.
			hb_buffer_add_utf32(buffer, utf32.data(), static_cast<int>(utf32.size()), begin, static_cast<int>(length));
			hb_shape(reference.font, buffer, disabled, count);
			REQUIRE(hb_buffer_allocation_successful(buffer));
			uint32 size = 0;
			const auto* info = hb_buffer_get_glyph_infos(buffer, &size);
			const auto* pos = hb_buffer_get_glyph_positions(buffer, nullptr);
			for (uint32 i = 0; i < size; ++i)
			{
				REQUIRE(begin <= info[i].cluster);
				REQUIRE(info[i].cluster < (begin + length));
				result.push_back({ info[i].codepoint, info[i].cluster,
					{ pos[i].x_advance / 64.0, -pos[i].y_advance / 64.0 },
					{ pos[i].x_offset / 64.0, -pos[i].y_offset / 64.0 } });
			}
			begin += length;
		}
		REQUIRE(begin == text.size());
		REQUIRE_FALSE(result.isEmpty());
		return result;
	}

	struct CapturePositions final : ITextEffect
	{
		mutable Array<Vec2> positions;

		void draw(const TextureRegion&, const GlyphContext& context) const override
		{
			positions.push_back(context.pos);
		}
	};

	void Compare(const TypefaceInfo& source, const char* name, const StringView text, const ReadingDirection direction,
		const std::initializer_list<Run> runs, const EnableLigatures ligatures = EnableLigatures::Yes)
	{
		CAPTURE(name);
		constexpr int32 SizePx = 40;
		const Font font{ FontMethod::Bitmap, SizePx, source.path, FontOptions{ .faceIndex = source.faceIndex } };
		REQUIRE(font);
		const Test::ShapingFont reference{ source.path, SizePx, source.faceIndex };
		const bool ttb = (direction == ReadingDirection::TopToBottom);
		const bool rtl = (direction == ReadingDirection::RightToLeft);
		const auto hbDirection = (ttb ? HB_DIRECTION_TTB : (rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR));
		const auto script = (ttb ? HB_SCRIPT_HAN : (rtl ? HB_SCRIPT_ARABIC : HB_SCRIPT_COMMON));
		const std::initializer_list<Run> whole{ { static_cast<uint32>(text.size()), script, nullptr } };
		const auto baseline = Shape(reference, text, hbDirection, whole, ligatures, true);
		const auto explicitRuns = Shape(reference, text, hbDirection, runs, ligatures, false);
		if (not ttb)
		{
			// Supply only the languages. TextLine must find the script boundaries itself.
			RichText input;
			size_t begin = 0;
			for (const auto& run : runs)
			{
				input.append(text.substr(begin, run.length), { .language = Unicode::FromUTF8(run.language) });
				begin += run.length;
			}
			const TextLine line{ font, input, { .direction = direction, .ligatures = ligatures } };
			REQUIRE(line);
			REQUIRE(line.glyphs().size() == explicitRuns.size());
			Vec2 pen{ 0, 0 };
			for (size_t i = 0; i < explicitRuns.size(); ++i)
			{
				CAPTURE(i);
				const auto& glyph = line.glyphs()[i];
				const auto& expected = explicitRuns[i];
				CHECK(glyph.glyphIndex == expected.id);
				CHECK(glyph.source.begin == expected.cluster);
				CHECK(glyph.pen == pen);
				CHECK(glyph.advance == expected.advance);
				CHECK(glyph.offset == expected.offset);
				pen += expected.advance;
			}
			CHECK(line.width() == pen.x);
		}
		if (not ligatures)
		{
			const auto optionalOnly = Shape(reference, text, hbDirection, whole, ligatures, false);
			std::cout << "features sample=" << name << " disabled_five=" << baseline.size()
				<< " disabled_three=" << optionalOnly.size() << " matches_explicit=" << (optionalOnly == explicitRuns) << '\n';
		}
		if (text == U"骨直者")
		{
			const auto han = Shape(reference, text, hbDirection, { { 3, HB_SCRIPT_HAN, nullptr } }, ligatures, true);
			std::cout << "han default=" << han.front().id << " zh-Hans=" << explicitRuns.front().id << '\n';
		}
		int xScale, yScale;
		hb_font_get_scale(reference.font, &xScale, &yScale);
		std::cout << "source file=" << FileSystem::FileName(source.path).toUTF8() << " face=" << source.faceIndex
			<< " scale=" << xScale << ',' << yScale << " ft_flags=" << hb_ft_font_get_load_flags(reference.font)
			<< " cluster_level=" << hb_buffer_get_cluster_level(reference.buffer) << '\n';
		hb_ot_font_set_funcs(reference.font);
		const auto openType = Shape(reference, text, hbDirection, whole, ligatures, true);

		// DrawableText resolves once through Font::getResolvedGlyphs(). Capture texture origins without pixel snapping.
		const DrawableText label{ font, String{ text }, direction, ligatures };
		REQUIRE(label.resolvedGlyphs.size() == baseline.size());
		// A following call reuses the same font buffer with a different direction and feature set.
		const auto other = font.getResolvedGlyphs(U"AV", rtl ? ReadingDirection::LeftToRight : ReadingDirection::RightToLeft);
		REQUIRE_FALSE(other.isEmpty());
		const auto repeated = font.getResolvedGlyphs(text, direction, EnableFontFallback::No, ligatures);
		REQUIRE(repeated.size() == baseline.size());
		const auto xAdvances = ttb ? Array<double>{} : label.getXAdvances();
		if (not ttb)
		{
			REQUIRE(xAdvances.size() == baseline.size());
		}
		CapturePositions capture;
		label.drawBase(SizePx * 2.0, Vec2{ 0, 0 }, capture);
		REQUIRE(capture.positions.size() == baseline.size());

		Vec2 pen{ 0, 0 };
		double maxOriginError = 0;
		double maxAdvanceError = 0;
		size_t missing = 0;
		for (size_t i = 0; i < baseline.size(); ++i)
		{
			CAPTURE(i);
			const auto& expected = baseline[i];
			const auto& actual = label.resolvedGlyphs[i];
			CHECK(actual.fontIndex == 0);
			REQUIRE(actual.glyphIndex == expected.id);
			CHECK(actual.pos == expected.cluster);
			CHECK(repeated[i].glyphIndex == expected.id);
			CHECK(repeated[i].pos == expected.cluster);
			missing += (expected.id == 0);

			// HB positions use the horizontal glyph origin even when the vertical offset is nonzero.
			const auto glyph = font.getGlyphByGlyphIndex(expected.id);
			const Vec2 origin = (capture.positions[i] / 2.0 - glyph.getBase());
			maxOriginError = Max(maxOriginError, origin.distanceFrom(pen + expected.offset));
			const double advance = ttb ? font.getGlyphByGlyphIndex(expected.id, direction).advance : xAdvances[i];
			maxAdvanceError = Max(maxAdvanceError, Abs(advance - (ttb ? expected.advance.y : expected.advance.x)));
			pen += expected.advance;
		}
		// The isolated Latin control has no pair positioning, marks or vertical origin shift.
		if (text == U"A")
		{
			CHECK(missing == 0);
			CHECK(maxOriginError == Test::Approx(0.0));
			CHECK(maxAdvanceError == Test::Approx(0.0));
		}
		std::cout << "shaping sample=" << name << " font=" << font.postscriptName().toUTF8()
			<< " direction=" << hb_direction_to_string(hbDirection) << " ligatures=" << ligatures.getBool()
			<< " missing=" << missing << " glyphs=" << baseline.size()
			<< " max_advance_delta_px=" << maxAdvanceError << " max_origin_delta_px=" << maxOriginError
			<< " explicit_run_glyphs=" << explicitRuns.size() << " explicit_runs_differ=" << (baseline != explicitRuns)
			<< " ot_differs=" << (baseline != openType) << '\n';
		for (size_t i = 0; i < Min(baseline.size(), explicitRuns.size()); ++i)
		{
			const auto& a = baseline[i];
			const auto& b = explicitRuns[i];
			if (a != b)
			{
				std::cout << "  first run difference at " << i << " id=" << a.id << "->" << b.id
					<< " cluster=" << a.cluster << "->" << b.cluster
					<< " advance_delta_px=" << a.advance.distanceFrom(b.advance)
					<< " offset_delta_px=" << a.offset.distanceFrom(b.offset) << '\n';
				break;
			}
		}
	}
}

TEST_CASE("TextShaping.reference", "[.benchmark]")
{
	const auto jp = GetTypefaceInfo(Typeface::CJK_Regular_JP, FontMethod::Bitmap);
	const auto latin = GetTypefaceInfo(Typeface::ChangaOne_Italic, FontMethod::Bitmap);
	constexpr auto LTR = ReadingDirection::LeftToRight;
	constexpr auto RTL = ReadingDirection::RightToLeft;
	Compare(latin, "control", U"A", LTR, { { 1, HB_SCRIPT_LATIN, "en" } });
	Compare(latin, "kerning", U"AV", LTR, { { 2, HB_SCRIPT_LATIN, "en" } });
	Compare(GetTypefaceInfo(Typeface::Regular, FontMethod::Bitmap), "dialogue", U"扉を開くにはボタンを長押し", LTR,
		{ { 1, HB_SCRIPT_HAN, "ja" }, { 1, HB_SCRIPT_HIRAGANA, "ja" }, { 1, HB_SCRIPT_HAN, "ja" },
		  { 3, HB_SCRIPT_HIRAGANA, "ja" }, { 3, HB_SCRIPT_KATAKANA, "ja" }, { 1, HB_SCRIPT_HIRAGANA, "ja" },
		  { 2, HB_SCRIPT_HAN, "ja" }, { 1, HB_SCRIPT_HIRAGANA, "ja" } });
	Compare(jp, "language-zh", U"骨直者", LTR, { { 3, HB_SCRIPT_HAN, "zh-Hans" } });
	Compare(jp, "combining", U"か\u3099", LTR, { { 2, HB_SCRIPT_HIRAGANA, "ja" } });
	Compare(jp, "mixed", U"日本AV", LTR, { { 2, HB_SCRIPT_HAN, "ja" }, { 2, HB_SCRIPT_LATIN, "en" } });
	Compare(jp, "vertical", U"「縦。」", ReadingDirection::TopToBottom, { { 4, HB_SCRIPT_HAN, "ja" } });
	Compare(jp, "rtl-order", U"ABC", RTL, { { 3, HB_SCRIPT_LATIN, "en" } });
	for (const EnableLigatures ligatures : { EnableLigatures::Yes, EnableLigatures::No })
	{
		Compare(jp, "ligature", U"office", LTR, { { 6, HB_SCRIPT_LATIN, "en" } }, ligatures);
	}
	if (Font::IsAvailable(Typeface::ColorEmoji))
	{
		const auto emoji = GetTypefaceInfo(Typeface::ColorEmoji, FontMethod::Bitmap);
		Compare(emoji, "emoji-zwj", U"\U0001F469\u200D\U0001F680", LTR, { { 3, HB_SCRIPT_COMMON, "und" } });
	}
	else
	{
		std::cout << "shaping sample=emoji-zwj skipped (no color emoji face)\n";
	}

	// The bundled fonts do not provide a full Arabic face. Keep the RTL ordering check above unconditional.
	# if SIV3D_PLATFORM(WINDOWS)
		const auto path = (FileSystem::GetFolderPath(SpecialFolder::SystemFonts) + U"arial.ttf");
	# else
		const auto path = (FileSystem::GetFolderPath(SpecialFolder::SystemFonts) + U"GeezaPro.ttc");
	# endif
	if (FileSystem::Exists(path))
	{
		const Test::ShapingFont reference{ path, 40 };
		const auto isolated = Shape(reference, U"ب", HB_DIRECTION_RTL, { { 1, HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::Yes, true);
		const Run letter{ 1, HB_SCRIPT_ARABIC, "ar" };
		const auto pieces = Shape(reference, U"ببب", HB_DIRECTION_RTL, { letter, letter, letter }, EnableLigatures::Yes, true);
		const auto word = Shape(reference, U"ببب", HB_DIRECTION_RTL, { { 3, HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::Yes, true);
		REQUIRE(pieces.size() == 3);
		REQUIRE(word.size() == 3);
		std::cout << "arabic context isolated=" << isolated.front().id << " pieces=" << pieces[1].id
			<< " whole=" << word[1].id << '\n';
		for (const EnableLigatures ligatures : { EnableLigatures::Yes, EnableLigatures::No })
		{
			Compare(TypefaceInfo{ .path = path }, "arabic", U"سَلَام", RTL, { { 6, HB_SCRIPT_ARABIC, "ar" } }, ligatures);
		}
	}
	else
	{
		std::cout << "shaping sample=arabic skipped (no supplementary face)\n";
	}
}
