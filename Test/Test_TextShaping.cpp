//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "TextShapingFont.hpp"
# include <ThirdParty-prebuilt/harfbuzz/hb-ot.h>
# include <algorithm>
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
		bool unsafeToBreak;

		// The benchmark compares glyphs and positions independently of line break metadata.
		bool operator ==(const ShapedGlyph& other) const
		{
			return ((id == other.id) && (cluster == other.cluster) && (advance == other.advance) && (offset == other.offset));
		}
	};

	Array<ShapedGlyph> Shape(const Test::ShapingFont& reference, const StringView text, const hb_direction_t direction,
		const std::initializer_list<Run> runs, const EnableLigatures ligatures, const bool legacyFeatures,
		const bool defaultLanguage = false)
	{
		constexpr hb_feature_t disabled[]{
			{ HB_TAG('l', 'i', 'g', 'a'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('d', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('c', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			// For the P0 comparison only, also disable required ligatures and contextual alternates.
			{ HB_TAG('r', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('c', 'a', 'l', 't'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
		};
		const uint32 count = ligatures ? 0u : (legacyFeatures ? 5u : 3u);
		const Array<uint32> utf32(text.begin(), text.end());
		Array<ShapedGlyph> result;
		const bool rtl = (direction == HB_DIRECTION_RTL);
		uint32 begin = (rtl ? static_cast<uint32>(text.size()) : 0);
		for (size_t r = 0; r < runs.size(); ++r)
		{
			const auto& [length, script, language] = runs.begin()[rtl ? (runs.size() - 1 - r) : r];
			if (rtl)
			{
				REQUIRE(length <= begin);
				begin -= length;
			}
			REQUIRE((begin + length) <= text.size());
			auto* buffer = reference.buffer;
			hb_buffer_clear_contents(buffer);
			hb_buffer_set_direction(buffer, direction);
			hb_buffer_set_script(buffer, script);
			hb_buffer_set_language(buffer, (language && (not defaultLanguage)) ? hb_language_from_string(language, -1) : hb_language_get_default());
			// Supply surrounding context and keep cluster positions relative to the full input.
			hb_buffer_add_utf32(buffer, utf32.data(), static_cast<int32>(utf32.size()), begin, static_cast<int32>(length));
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
					{ pos[i].x_offset / 64.0, -pos[i].y_offset / 64.0 },
					((hb_glyph_info_get_glyph_flags(&info[i]) & HB_GLYPH_FLAG_UNSAFE_TO_BREAK) != 0) });
			}
			if (not rtl)
			{
				begin += length;
			}
		}
		REQUIRE(begin == (rtl ? 0 : text.size()));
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
		const auto baseline = Shape(reference, text, hbDirection, whole, ligatures, false);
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
			const auto legacy = Shape(reference, text, hbDirection, whole, ligatures, true);
			std::cout << "features sample=" << name << " disabled_five=" << legacy.size()
				<< " disabled_three=" << baseline.size() << " matches_explicit=" << (baseline == explicitRuns) << '\n';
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
		// Shape the scripts directly with the default language used by labels and Font queries.
		// Keep the single-script comparison above independent of this rendering reference.
		const auto rendered = Shape(reference, text, hbDirection, runs, ligatures, false, true);
		hb_ot_font_set_funcs(reference.font);
		const auto openType = Shape(reference, text, hbDirection, whole, ligatures, false);

		const DrawableText label{ font, String{ text }, direction, ligatures };
		REQUIRE(label.resolvedGlyphs().size() == rendered.size());

		// Reuse the font buffer with a different direction before checking the retained label.
		const auto other = font.getResolvedGlyphs(U"AV", { .direction = (rtl ? ReadingDirection::LeftToRight : ReadingDirection::RightToLeft) });
		REQUIRE_FALSE(other.isEmpty());
		const auto repeated = font.getResolvedGlyphs(text, { .direction = direction, .ligatures = ligatures }, EnableFontFallback::No);
		REQUIRE(repeated.size() == rendered.size());
		// The next distinct HarfBuzz start in source order ends this cluster, including in RTL runs.
		Array<size_t> boundaries(Arg::reserve = (rendered.size() + 1));
		for (const auto& glyph : rendered)
		{
			boundaries.push_back(glyph.cluster);
		}
		boundaries.push_back(text.size());
		std::sort(boundaries.begin(), boundaries.end());
		for (size_t i = 0; i < rendered.size(); ++i)
		{
			CAPTURE(i);
			CHECK(repeated[i].fontIndex == 0);
			CHECK(repeated[i].glyphIndex == rendered[i].id);
			const auto end = std::upper_bound(boundaries.begin(), boundaries.end(), rendered[i].cluster);
			CHECK(repeated[i].source() == TextRange{ rendered[i].cluster, *end });
			CHECK(repeated[i].source() == label.resolvedGlyphs()[i].source());
		}

		const auto xAdvances = ttb ? Array<double>{} : label.getXAdvances();
		if (not ttb)
		{
			REQUIRE(xAdvances.size() == rendered.size());
		}
		// Capture texture origins at twice the base size to avoid pixel snapping.
		CapturePositions capture;
		const RectF drawn = label.drawBase(SizePx * 2.0, Vec2{ 0, 0 }, capture);
		REQUIRE(capture.positions.size() == rendered.size());

		Vec2 pen{ 0, 0 };
		double maxOriginError = 0;
		double maxAdvanceError = 0;
		size_t missing = 0;
		for (size_t i = 0; i < rendered.size(); ++i)
		{
			CAPTURE(i);
			const auto& expected = rendered[i];
			const auto& actual = label.resolvedGlyphs()[i];
			CHECK(actual.fontIndex == 0);
			REQUIRE(actual.glyphIndex == expected.id);
			CHECK(actual.pos == expected.cluster);
			missing += (expected.id == 0);

			// HB positions use the horizontal glyph origin even when the vertical offset is nonzero.
			const auto glyph = font.getGlyphByGlyphIndex(expected.id);
			const Vec2 origin = (capture.positions[i] / 2.0 - glyph.getBase());
			maxOriginError = Max(maxOriginError, origin.distanceFrom(pen + expected.offset));
			if (ttb)
			{
				// Recover the next pen from the next texture origin, or the end of the column.
				double next = (drawn.h / 2.0);
				if ((i + 1) < rendered.size())
				{
					const auto& following = rendered[i + 1];
					const auto base = font.getGlyphByGlyphIndex(following.id).getBase();
					next = (capture.positions[i + 1].y / 2.0 - base.y - following.offset.y);
				}
				maxAdvanceError = Max(maxAdvanceError, Abs(next - (origin.y - expected.offset.y) - expected.advance.y));
			}
			else
			{
				maxAdvanceError = Max(maxAdvanceError, Abs(xAdvances[i] - expected.advance.x));
			}
			pen += expected.advance;
		}
		if (text == U"A")
		{
			CHECK(missing == 0);
		}
		CHECK(maxOriginError == Test::Approx(0.0));
		CHECK(maxAdvanceError == Test::Approx(0.0));
		std::cout << "shaping sample=" << name << " font=" << font.postscriptName().toUTF8()
			<< " direction=" << hb_direction_to_string(hbDirection) << " ligatures=" << ligatures.getBool()
			<< " missing=" << missing << " glyphs=" << rendered.size() << " single_run_glyphs=" << baseline.size()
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

	void CheckRepeated(const Font& font, const Test::ShapingFont& reference, const StringView unit,
		const std::initializer_list<Run> runs, const size_t copies, const bool rtl = false,
		const EnableLigatures ligatures = EnableLigatures::Yes)
	{
		CAPTURE(rtl, ligatures.getBool());
		const auto expected = Shape(reference, unit, rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR, runs, ligatures, false);
		const String text = unit.repeat(copies);
		const auto direction = (rtl ? ReadingDirection::RightToLeft : ReadingDirection::LeftToRight);
		const TextLine line{ font, text, { .direction = direction, .ligatures = ligatures } };
		const DrawableText label{ font, text, direction, ligatures };
		const auto advances = label.getXAdvances();
		REQUIRE(line.glyphs().size() == (expected.size() * copies));
		REQUIRE(label.resolvedGlyphs().size() == line.glyphs().size());
		REQUIRE(advances.size() == line.glyphs().size());
		Vec2 pen{ 0, 0 };
		for (size_t i = 0; i < line.glyphs().size(); ++i)
		{
			CAPTURE(i);
			const size_t copy = (i / expected.size());
			const size_t base = ((rtl ? (copies - 1 - copy) : copy) * unit.size());
			const auto& ref = expected[i % expected.size()];
			size_t end = unit.size();
			bool unsafe = false;
			for (const auto& other : expected)
			{
				if (ref.cluster < other.cluster)
				{
					end = Min(end, static_cast<size_t>(other.cluster));
				}
				unsafe |= ((ref.cluster == other.cluster) && other.unsafeToBreak);
			}
			const auto& glyph = line.glyphs()[i];
			CHECK(glyph.source == TextRange{ base + ref.cluster, base + end });
			CHECK(glyph.glyphIndex == ref.id);
			CHECK(glyph.unsafeToBreak == unsafe);
			CHECK(glyph.pen == pen);
			CHECK(glyph.advance == ref.advance);
			CHECK(glyph.offset == ref.offset);
			CHECK(label.resolvedGlyphs()[i].pos == (base + ref.cluster));
			CHECK(label.resolvedGlyphs()[i].glyphIndex == ref.id);
			CHECK(advances[i] == ref.advance.x);
			pen += ref.advance;
		}
		CHECK(line.width() == pen.x);
	}
}

TEST_CASE("TextShaping.library_versions")
{
	const Test::ShapingFont reference{ Test::JoiningPrimary, 40 };
	FT_Int major, minor, patch;
	FT_Library_Version(reference.library, &major, &minor, &patch);
	CHECK(major == FREETYPE_MAJOR);
	CHECK(minor == FREETYPE_MINOR);
	CHECK(patch == FREETYPE_PATCH);

	unsigned int hbMajor, hbMinor, hbMicro;
	hb_version(&hbMajor, &hbMinor, &hbMicro);
	CHECK(hbMajor == HB_VERSION_MAJOR);
	CHECK(hbMinor == HB_VERSION_MINOR);
	CHECK(hbMicro == HB_VERSION_MICRO);
}

TEST_CASE("TextShaping.arabic_joining_across_styles")
{
	const Font font{ FontMethod::Bitmap, 40, Test::JoiningFallback };
	const Test::ShapingFont reference{ Test::JoiningFallback, 40 };
	const TextLineOptions options{ .direction = ReadingDirection::RightToLeft };
	const auto whole = Shape(reference, U"بتب", HB_DIRECTION_RTL, { { 3, HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::Yes, false);
	REQUIRE(whole.size() == 3);
	CHECK(font.getGlyphNameByGlyphIndex(whole[1].id) == U"teh.medi");
	for (const double size : { 40.0, 20.0 })
	{
		CAPTURE(size);
		RichText text;
		text.append(U"ب").append(U"ت", { .size = size, .color = Palette::Orange }).append(U"ب");
		const TextLine line{ font, text, options };
		REQUIRE(line.runs().size() == 3);
		REQUIRE(line.glyphs().size() == 3);
		CHECK(line.runs()[1].color == ColorF{ Palette::Orange });
		CHECK(line.runs()[1].size == size);
		for (size_t i = 0; i < 3; ++i)
		{
			const auto& glyph = line.glyphs()[i];
			CHECK(glyph.glyphIndex == whole[i].id);
			CHECK(glyph.source == TextRange{ 2 - i, 3 - i });
			CHECK(glyph.advance == (whole[i].advance * ((i == 1) ? size / 40 : 1.0)));
		}
	}
}

TEST_CASE("TextShaping.arabic_joined_fallback")
{
	const Font primary{ FontMethod::Bitmap, 40, Test::JoiningPrimary };
	const Font fallback{ FontMethod::Bitmap, 40, Test::JoiningFallback };
	REQUIRE(primary.addFallback(fallback));
	REQUIRE_FALSE(primary.hasGlyph(U'ت'));
	REQUIRE_FALSE(primary.hasGlyph(U'ا'));
	constexpr auto rtl = ReadingDirection::RightToLeft;
	const Test::ShapingFont reference{ Test::JoiningFallback, 40 };
	for (const StringView text : { U"بتب", U"بَتَب", U"بَب", U"بلا", U"لا", U"ب\u200Dتب" })
	{
		CAPTURE(text.toUTF8());
		const auto expected = Shape(reference, text, HB_DIRECTION_RTL,
			{ { static_cast<uint32>(text.size()), HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::No, false);
		const TextLine line{ primary, text, { .direction = rtl, .ligatures = EnableLigatures::No, .language = U"ar" } };
		const DrawableText label{ primary, String{ text }, rtl, EnableLigatures::No };
		const auto resolved = primary.getResolvedGlyphs(text, { .direction = rtl, .ligatures = EnableLigatures::No });
		REQUIRE(line.runs().size() == 1);
		CHECK(line.runs().front().font == fallback);
		REQUIRE(line.glyphs().size() == expected.size());
		REQUIRE(label.resolvedGlyphs().size() == expected.size());
		REQUIRE(resolved.size() == expected.size());
		Vec2 pen{ 0, 0 };
		size_t end = text.size();
		for (size_t i = 0; i < expected.size(); ++i)
		{
			const auto& glyph = line.glyphs()[i];
			const auto& ref = expected[i];
			if (i && (expected[i - 1].cluster != ref.cluster))
			{
				end = expected[i - 1].cluster;
			}
			CHECK(glyph.source == TextRange{ ref.cluster, end });
			CHECK(glyph.glyphIndex == ref.id);
			CHECK(glyph.advance == ref.advance);
			CHECK(glyph.offset == ref.offset);
			CHECK(glyph.pen == pen);
			pen += ref.advance;
			for (const auto& g : { label.resolvedGlyphs()[i], resolved[i] })
			{
				CHECK(g.fontIndex == 1);
				CHECK(g.glyphIndex == ref.id);
				CHECK(g.pos == ref.cluster);
			}
		}
		CHECK(line.width() == pen.x);
	}
	// Required lam-alef spans the color boundary, even with optional ligatures off.
	RichText colored;
	colored.append(U"ل", { .color = Palette::Orange }).append(U"ا");
	const TextLine pair{ primary, colored, { .direction = rtl, .ligatures = EnableLigatures::No } };
	REQUIRE(pair.glyphs().size() == 1);
	CHECK(pair.glyphs()[0].source == TextRange{ 0, 2 });
	CHECK(pair.runs()[0].color == ColorF{ Palette::Orange });
	CHECK(fallback.getGlyphNameByGlyphIndex(pair.glyphs()[0].glyphIndex) == U"lam_alef");

	// The fixture's ink reaches the advance boundary on each connected side.
	const TextLine word{ primary, U"بتب", { .direction = rtl } };
	REQUIRE(word.glyphs().size() == 3);
	double right = 0;
	for (const auto& glyph : word.glyphs())
	{
		const auto bitmap = fallback.generateBitmapGlyphByGlyphIndex(glyph.glyphIndex);
		REQUIRE(bitmap.image);
		const double left = (glyph.pen.x + glyph.offset.x + bitmap.getBase().x);
		if (right != 0)
		{
			CHECK(left == right);
		}
		right = (left + bitmap.image.width());
	}
}

TEST_CASE("TextShaping.arabic_fallback_boundaries")
{
	const Font primary{ FontMethod::Bitmap, 40, Test::JoiningPrimary };
	const Font fallback{ FontMethod::Bitmap, 40, Test::JoiningFallback };
	REQUIRE(primary.addFallback(fallback));
	constexpr auto rtl = ReadingDirection::RightToLeft;

	// Leave nearby text in the primary face. Alef does not connect to its logical successor.
	const TextLine line{ primary, U"ب بلاب بتب ب", { .direction = rtl } };
	REQUIRE(line.runs().size() == 5);
	CHECK(line.runs()[1].source == TextRange{ 7, 10 });
	CHECK(line.runs()[3].source == TextRange{ 2, 5 });
	for (size_t i = 0; i < line.runs().size(); ++i)
	{
		CHECK(line.runs()[i].font == ((i % 2) ? fallback : primary));
	}
	const auto separated = primary.getResolvedGlyphs(U"ب\u200Cتب", { .direction = rtl });
	REQUIRE(separated.size() == 4);
	for (const auto& glyph : separated)
	{
		CHECK(glyph.fontIndex == ((glyph.pos < 2) ? 0u : 1u));
	}

	// Neither face covers the entire sequence. Keep each available cluster, including
	// both neighbors of the missing theh, without duplicating or dropping any.
	const auto mixed = primary.getResolvedGlyphs(U"نتثب", { .direction = rtl });
	REQUIRE(mixed.size() == 4);
	for (size_t i = 0; i < mixed.size(); ++i)
	{
		CHECK(mixed[i].pos == (3 - i));
		CHECK(mixed[i].fontIndex == ((i == 2) ? 1u : 0u));
		CHECK((mixed[i].glyphIndex == GlyphIndexNotdef) == (i == 1));
	}
	const auto disabled = primary.getResolvedGlyphs(U"بتب", { .direction = rtl }, EnableFontFallback::No);
	REQUIRE(disabled.size() == 3);
	CHECK(disabled[1].glyphIndex == GlyphIndexNotdef);

	// Prefer a face covering the whole joining group over a partial match.
	// The same letters on their own keep the original registration order.
	const Font latin{ FontMethod::Bitmap, 40, Typeface::ChangaOne_Italic };
	REQUIRE(latin.addFallback(primary));
	REQUIRE(latin.addFallback(fallback));
	const auto ordered = latin.getResolvedGlyphs(U"ب بتب ب", { .direction = rtl });
	REQUIRE(ordered.size() == 7);
	constexpr uint32 indices[]{ 1, 0, 2, 2, 2, 0, 1 };
	for (size_t i = 0; i < ordered.size(); ++i)
	{
		CHECK(ordered[i].pos == (6 - i));
		CHECK(ordered[i].fontIndex == indices[i]);
	}

	RichText styled;
	styled.append(U"ب").append(U"ت", { .size = 20 }).append(U"ب");
	const TextLine resized{ primary, styled, { .direction = rtl } };
	REQUIRE(resized.runs().size() == 3);
	CHECK(resized.runs()[0].font == primary);
	CHECK(resized.runs()[1].font == fallback);
	CHECK(resized.runs()[1].size == 20);
	CHECK(resized.runs()[2].font == primary);
}

TEST_CASE("TextShaping.arabic_partial_joining_cluster")
{
	const Font primary{ FontMethod::Bitmap, 40, Test::JoiningPrimary };
	const Font fallback{ FontMethod::Bitmap, 40, Test::JoiningFallback };
	REQUIRE(primary.addFallback(fallback));
	constexpr auto rtl = ReadingDirection::RightToLeft;
	const Test::ShapingFont reference{ Test::JoiningFallback, 40 };
	const TextLineOptions options{ .direction = rtl, .ligatures = EnableLigatures::No, .language = U"ar" };

	// The fallback lacks noon. Its lam-alef and any mark attached to it still form
	// a single cluster. Shaping just the suffix would lose the unsafe boundary.
	for (const StringView text : { U"نلا", U"نلا\u064E" })
	{
		CAPTURE(text.toUTF8());
		const auto ref = Shape(reference, text, HB_DIRECTION_RTL,
			{ { static_cast<uint32>(text.size()), HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::No, false);
		REQUIRE(ref.size() == (text.size() - 1));
		REQUIRE(ref.back().id == GlyphIndexNotdef);
		const TextLine line{ primary, text, options };
		const DrawableText label{ primary, String{ text }, rtl, EnableLigatures::No };
		const auto ids = primary.getResolvedGlyphs(text, { .direction = rtl, .ligatures = EnableLigatures::No });
		REQUIRE(line.glyphs().size() == ref.size());
		REQUIRE(ids.size() == ref.size());
		REQUIRE(label.resolvedGlyphs().size() == ref.size());
		REQUIRE(line.runs().size() == 2);
		CHECK(line.runs()[0].font == fallback);
		CHECK(line.runs()[1].font == primary);
		Vec2 pen{ 0, 0 };
		for (size_t i = 0; i < (ref.size() - 1); ++i)
		{
			const auto& glyph = line.glyphs()[i];
			CHECK(glyph.source == TextRange{ 1, text.size() });
			CHECK(glyph.glyphIndex == ref[i].id);
			CHECK(glyph.advance == ref[i].advance);
			CHECK(glyph.offset == ref[i].offset);
			CHECK(glyph.unsafeToBreak);
			CHECK(glyph.pen == pen);
			pen += glyph.advance;
			for (const auto& g : { ids[i], label.resolvedGlyphs()[i] })
			{
				CHECK(g.fontIndex == 1);
				CHECK(g.glyphIndex == ref[i].id);
				CHECK(g.pos == 1);
			}
		}
		const auto& noon = line.glyphs().back();
		CHECK(noon.source == TextRange{ 0, 1 });
		CHECK(noon.pen == pen);
		CHECK(primary.getGlyphNameByGlyphIndex(noon.glyphIndex) == U"noon.init");
		CHECK(line.width() == (pen.x + noon.advance.x));
	}

	// With one fallback the two faces together cover the full group. Preserve
	// the positioning and break flags on the ordinary missing letters as well.
	constexpr StringView connected = U"نتبتلا";
	const TextLine chain{ primary, connected, options };
	const auto shapes = Shape(reference, connected, HB_DIRECTION_RTL,
		{ { static_cast<uint32>(connected.size()), HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::No, false);
	REQUIRE(chain.glyphs().size() == 5);
	REQUIRE(chain.glyphs().size() == shapes.size());
	REQUIRE(chain.runs().size() == 4);
	CHECK(chain.runs()[0].font == fallback);
	CHECK(chain.runs()[1].font == primary);
	CHECK(chain.runs()[2].font == fallback);
	CHECK(chain.runs()[3].font == primary);
	for (const size_t i : { 0, 1, 3 })
	{
		const auto& glyph = chain.glyphs()[i];
		CHECK(glyph.source.begin == shapes[i].cluster);
		CHECK(glyph.glyphIndex == shapes[i].id);
		CHECK(glyph.advance == shapes[i].advance);
		CHECK(glyph.offset == shapes[i].offset);
		CHECK(glyph.unsafeToBreak == shapes[i].unsafeToBreak);
	}

	// Earlier candidates can draw individual letters. Prefer the intact cluster.
	const Font latin{ FontMethod::Bitmap, 40, Typeface::ChangaOne_Italic };
	REQUIRE(latin.addFallback(primary));
	REQUIRE(latin.addFallback(fallback));
	const auto ordered = latin.getResolvedGlyphs(U"نلا", { .direction = rtl });
	REQUIRE(ordered.size() == 2);
	CHECK(ordered[0].fontIndex == 2);
	CHECK(ordered[0].pos == 1);
	CHECK(fallback.getGlyphNameByGlyphIndex(ordered[0].glyphIndex) == U"lam_alef.fina");
	CHECK(ordered[1].fontIndex == 1);
	CHECK(ordered[1].pos == 0);

	// Retain an unresolved missing letter and the following independent group.
	const TextLine mixed{ primary, U"نتثلاب", options };
	REQUIRE(mixed.glyphs().size() == 5);
	CHECK(mixed.glyphs()[0].source == TextRange{ 5, 6 });
	CHECK(mixed.glyphs()[1].source == TextRange{ 3, 5 });
	CHECK(mixed.glyphs()[2].glyphIndex == GlyphIndexNotdef);
	CHECK(mixed.glyphs()[3].source == TextRange{ 1, 2 });
	CHECK(mixed.glyphs()[3].glyphIndex != GlyphIndexNotdef);
	CHECK(mixed.glyphs()[4].source == TextRange{ 0, 1 });

	RichText colored;
	colored.append(U"ن").append(U"ل", { .color = Palette::Orange }).append(U"ا");
	const TextLine joined{ primary, colored, options };
	REQUIRE(joined.glyphs().size() == 2);
	CHECK(joined.runs().front().color == ColorF{ Palette::Orange });
	RichText sized;
	sized.append(U"نل").append(U"ا", { .size = 28 });
	const TextLine split{ primary, sized, options };
	CHECK(split.glyphs().size() == 3);
	CHECK(primary.getResolvedGlyphs(U"نل\u200Cا", { .direction = rtl }).size() == 4);
	CHECK(primary.getResolvedGlyphs(U"نلا", { .direction = rtl }, EnableFontFallback::No).size() == 3);

	// The joining boundary falls inside a stretch of missing primary glyphs.
	// The mark still needs the base on the other side of that boundary.
	constexpr StringView controls = U"ت\u200C\u064E\u200Dن";
	const TextLine accents{ primary, controls, options };
	const auto marks = Shape(reference, controls, HB_DIRECTION_RTL,
		{ { static_cast<uint32>(controls.size()), HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::No, false);
	REQUIRE(marks.size() == 5);
	REQUIRE(accents.glyphs().size() == marks.size());
	REQUIRE_FALSE(marks[2].offset.isZero());
	CHECK(accents.glyphs()[2].source == TextRange{ 1, 4 });
	CHECK(accents.glyphs()[2].offset == marks[2].offset);
	CHECK(accents.glyphs()[2].unsafeToBreak);
}

TEST_CASE("TextShaping.arabic_partial_joining_order")
{
	const Font fallback{ FontMethod::Bitmap, 40, Test::JoiningFallback };
	const Font alternate{ FontMethod::Bitmap, 40, Test::JoiningAlternate };
	const Test::ShapingFont reference{ Test::JoiningFallback, 40 };
	constexpr auto rtl = ReadingDirection::RightToLeft;
	for (const bool alternateFirst : { false, true })
	{
		CAPTURE(alternateFirst);
		const Font latin{ FontMethod::Bitmap, 40, Typeface::ChangaOne_Italic };
		const Font& first = (alternateFirst ? alternate : fallback);
		REQUIRE(latin.addFallback(first));
		REQUIRE(latin.addFallback(alternateFirst ? fallback : alternate));

		// Full coverage wins even if an earlier face already formed a lam-alef.
		const TextLine whole{ latin, U"نلا", { .direction = rtl } };
		REQUIRE(whole.runs().size() == 1);
		CHECK(whole.runs()[0].font == alternate);
		REQUIRE(whole.glyphs().size() == 2);

		// Both faces join lam-alef. Only the alternate joins noon-noon, and only
		// the fallback has teh. Its pair adjustment needs both teh and lam-alef.
		constexpr StringView text = U"ننتلا";
		const auto ref = Shape(reference, text, HB_DIRECTION_RTL, { { 5, HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::Yes, false);
		REQUIRE(ref.size() == 4);
		REQUIRE(ref[1].advance.x == 22);
		const TextLine line{ latin, text, { .direction = rtl } };
		const auto ids = latin.getResolvedGlyphs(text, { .direction = rtl });
		REQUIRE(line.glyphs().size() == 3);
		REQUIRE(ids.size() == 3);
		CHECK(line.glyphs()[0].source == TextRange{ 3, 5 });
		CHECK(line.glyphs()[1].source == TextRange{ 2, 3 });
		CHECK(line.glyphs()[2].source == TextRange{ 0, 2 });
		CHECK(ids[0].fontIndex == 1);
		CHECK(ids[1].fontIndex == (alternateFirst ? 2u : 1u));
		CHECK(ids[2].fontIndex == (alternateFirst ? 1u : 2u));
		CHECK(first.getGlyphNameByGlyphIndex(ids[0].glyphIndex) == U"lam_alef.fina");
		CHECK(fallback.getGlyphNameByGlyphIndex(ids[1].glyphIndex) == U"teh.medi");
		CHECK(alternate.getGlyphNameByGlyphIndex(ids[2].glyphIndex) == U"noon_noon");
		CHECK(line.glyphs()[0].advance.x == (alternateFirst ? 28 : 24));
		CHECK(line.glyphs()[1].advance.x == (alternateFirst ? 24 : ref[1].advance.x));
		CHECK(line.glyphs()[2].advance.x == 28);
		CHECK(line.glyphs()[2].pen.x == (alternateFirst ? 52 : 46));

		const auto required = latin.getResolvedGlyphs(text, { .direction = rtl, .ligatures = EnableLigatures::No });
		REQUIRE(required.size() == 4);
		CHECK(required[0].pos == 3);
		CHECK(required[0].fontIndex == 1);

		// A missing mark disqualifies the alternate's entire lam-alef cluster.
		// With that face first, the later candidate must precede noon-noon on screen.
		const TextLine marked{ latin, U"ننتلا\u064E", { .direction = rtl } };
		REQUIRE(marked.glyphs().size() == 4);
		REQUIRE(marked.runs().size() == 2);
		CHECK(marked.runs()[0].font == fallback);
		CHECK(marked.runs()[1].font == alternate);
		CHECK(marked.glyphs()[0].source == TextRange{ 3, 6 });
		CHECK(marked.glyphs()[1].source == TextRange{ 3, 6 });
		CHECK(marked.glyphs()[2].source == TextRange{ 2, 3 });
		CHECK(marked.glyphs()[3].source == TextRange{ 0, 2 });
		CHECK(marked.glyphs()[0].glyphIndex != GlyphIndexNotdef);
		CHECK(marked.glyphs()[2].advance == ref[1].advance);
		CHECK(marked.width() == 74);

		const TextLine afterJoiner{ latin, U"نلا\u200Dت", { .direction = rtl } };
		REQUIRE(afterJoiner.glyphs().size() == 4);
		CHECK(afterJoiner.glyphs().front().source == TextRange{ 4, 5 });
		CHECK(afterJoiner.glyphs().front().unsafeToBreak);
	}

	// The alternate's optional ligature must not replace two healthy primary letters.
	const Font primary{ FontMethod::Bitmap, 40, Test::JoiningPrimary };
	REQUIRE(primary.addFallback(fallback));
	REQUIRE(primary.addFallback(alternate));
	const auto retained = primary.getResolvedGlyphs(U"ننتلا", { .direction = rtl });
	REQUIRE(retained.size() == 4);
	CHECK(retained[2].fontIndex == 0);
	CHECK(retained[3].fontIndex == 0);
}

TEST_CASE("TextShaping.arabic_joining_buffer_reuse")
{
	const Font latin{ FontMethod::Bitmap, 40, Typeface::ChangaOne_Italic };
	const Font fallback{ FontMethod::Bitmap, 40, Test::JoiningFallback };
	const Font alternate{ FontMethod::Bitmap, 40, Test::JoiningAlternate };
	REQUIRE(latin.addFallback(fallback));
	REQUIRE(latin.addFallback(alternate));

	// A missing theh forces both faces to be consulted again before the rest
	// of this long joining group has been emitted. Neither face covers it all.
	constexpr auto rtl = ReadingDirection::RightToLeft;
	constexpr StringView text = U"ننتبتبتبثتلا";
	const Test::ShapingFont reference{ Test::JoiningFallback, 40 };
	const auto ref = Shape(reference, text, HB_DIRECTION_RTL,
		{ { static_cast<uint32>(text.size()), HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::Yes, false);
	const TextLine line{ latin, text, { .direction = rtl, .language = U"ar" } };
	const auto ids = latin.getResolvedGlyphs(text, { .direction = rtl });
	REQUIRE(ref.size() == 11);
	REQUIRE(line.glyphs().size() == 10);
	REQUIRE(ids.size() == line.glyphs().size());
	for (size_t i = 0; i < 9; ++i)
	{
		CAPTURE(i);
		const auto& glyph = line.glyphs()[i];
		CHECK(glyph.source.begin == ref[i].cluster);
		CHECK(glyph.glyphIndex == ref[i].id);
		CHECK(ids[i].glyphIndex == glyph.glyphIndex);
		CHECK(ids[i].source() == glyph.source);
		if (i == 2)
		{
			CHECK(ids[i].fontIndex == 0);
			CHECK(glyph.glyphIndex == GlyphIndexNotdef);
		}
		else
		{
			CHECK(ids[i].fontIndex == 1);
			CHECK(glyph.advance == ref[i].advance);
			CHECK(glyph.offset == ref[i].offset);
		}
	}
	CHECK(line.glyphs().back().source == TextRange{ 0, 2 });
	CHECK(ids.back().fontIndex == 2);
	CHECK(alternate.getGlyphNameByGlyphIndex(ids.back().glyphIndex) == U"noon_noon");
}

TEST_CASE("TextShaping.arabic_repeated_fallback_context")
{
	const Font primary{ FontMethod::Bitmap, 40, Test::JoiningPrimary };
	const Font fallback{ FontMethod::Bitmap, 40, Test::JoiningFallback };
	const Font latin{ FontMethod::Bitmap, 40, Typeface::ChangaOne_Italic };
	REQUIRE(primary.addFallback(fallback));
	REQUIRE(latin.addFallback(primary));
	REQUIRE(latin.addFallback(fallback));
	constexpr auto rtl = ReadingDirection::RightToLeft;

	// Compare each occurrence against a separate shaping call. Include marks, required
	// ligatures, missing letters, and the same missing cluster in different joining forms.
	constexpr StringView words[]{ U" بَتَب ", U" بلا ", U" بَتَب ", U" بلا ", U" نتب ", U" نت ",
		U" تن ", U" نتب ", U" نت ", U" تن ", U" ب\u200Cتب ", U" ب\u200Dتب ", U" بتبتبتبت ", U" بتبتبتبتب ",
		U" تنبت ", U" تنبت ", U" تنبت ", U" نلا ", U" نلا\u064E ", U" نلا ", U" نلا\u064E " };
	String text;
	for (const auto word : words)
	{
		text += word;
	}
	for (const auto& font : { primary, latin })
	{
		const TextLineOptions options{ .direction = rtl, .ligatures = EnableLigatures::No, .language = U"ar" };
		const TextLine line{ font, text, options };
		const DrawableText label{ font, text, rtl, EnableLigatures::No };
		const auto resolved = font.getResolvedGlyphs(text, { .direction = rtl, .ligatures = EnableLigatures::No });
		REQUIRE(line);
		REQUIRE(line.glyphs().size() == resolved.size());
		REQUIRE(label.resolvedGlyphs().size() == resolved.size());
		size_t index = 0, base = text.size();
		Vec2 pen{ 0, 0 };
		for (size_t i = std::size(words); i > 0; --i)
		{
			const auto word = words[i - 1];
			CAPTURE(word.toUTF8());
			base -= word.size();
			const TextLine part{ font, word, options };
			const auto ids = font.getResolvedGlyphs(word, { .direction = rtl, .ligatures = EnableLigatures::No });
			REQUIRE(part.glyphs().size() == ids.size());
			REQUIRE((index + ids.size()) <= resolved.size());
			for (size_t j = 0; j < ids.size(); ++j, ++index)
			{
				const auto& actual = line.glyphs()[index];
				const auto& expected = part.glyphs()[j];
				CHECK(actual.source == TextRange{ base + expected.source.begin, base + expected.source.end });
				CHECK(actual.glyphIndex == expected.glyphIndex);
				CHECK(actual.advance == expected.advance);
				CHECK(actual.offset == expected.offset);
				CHECK(actual.unsafeToBreak == expected.unsafeToBreak);
				CHECK(actual.pen == pen);
				pen += expected.advance;
				for (const auto& g : { resolved[index], label.resolvedGlyphs()[index] })
				{
					CHECK(g.source() == actual.source);
					CHECK(g.source() == TextRange{ base + ids[j].pos, base + ids[j].endPos });
					CHECK(g.fontIndex == ids[j].fontIndex);
					CHECK(g.glyphIndex == ids[j].glyphIndex);
				}
			}
		}
		CHECK(index == resolved.size());
		CHECK(pen.x == line.width());
	}
}

TEST_CASE("TextShaping.unhinted_outline_metrics")
{
	const auto source = GetTypefaceInfo(Typeface::Regular, FontMethod::Bitmap);
	bool differs = false;
	for (const int32 size : { 11, 13, 17, 23, 40 })
	{
		CAPTURE(size);
		// Use separate faces so a cached advance from one load policy cannot mask the other.
		const Test::ShapingFont outline{ source.path, size, source.faceIndex };
		const Test::ShapingFont hinted{ source.path, size, source.faceIndex };
		hb_ft_font_set_load_flags(outline.font, FT_LOAD_NO_BITMAP | FT_LOAD_NO_HINTING);
		hb_ft_font_set_load_flags(hinted.font, FT_LOAD_NO_BITMAP);
		const auto advance = [](const Test::ShapingFont& face)
		{
			return Shape(face, U"A", HB_DIRECTION_LTR, { { 1, HB_SCRIPT_LATIN, "en" } },
				EnableLigatures::Yes, false).front().advance.x;
		};
		const double expected = advance(outline);
		const double hintedAdvance = advance(hinted);
		differs |= (expected != hintedAdvance);
		CAPTURE(expected, hintedAdvance);
		const auto pair = Shape(outline, U"AV", HB_DIRECTION_LTR, { { 2, HB_SCRIPT_LATIN, "en" } },
			EnableLigatures::Yes, false);
		for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
		{
			CAPTURE(method);
			const Font font{ method, size, Typeface::Regular };
			REQUIRE(font);
			CHECK(font.getXAdvance(U'A') == expected);
			CHECK(TextLine{ font, U"A" }.width() == expected);
			const TextLine line{ font, U"AV", { .language = U"en" } };
			REQUIRE(line.glyphs().size() == pair.size());
			for (size_t i = 0; i < pair.size(); ++i)
			{
				CHECK(line.glyphs()[i].advance == pair[i].advance);
				CHECK(line.glyphs()[i].offset == pair[i].offset);
			}
			CHECK_FALSE(font.getTexture());
			CHECK(font.getGlyph(U'A').advance == expected);
		}
	}
	CHECK(differs);
}

TEST_CASE("TextShaping.emoji")
{
	const auto source = GetTypefaceInfo(Typeface::ColorEmoji, FontMethod::Bitmap);
	const Test::ShapingFont ref{ source.path, Emoji::DefaultSize, source.faceIndex };
	const auto check = [&](const StringView text)
	{
		CAPTURE(text);
		const Array<uint32> input(text.begin(), text.end());
		hb_buffer_reset(ref.buffer);
		hb_buffer_add_utf32(ref.buffer, input.data(), static_cast<int32>(input.size()), 0, static_cast<int32>(input.size()));
		hb_buffer_guess_segment_properties(ref.buffer);
		hb_shape(ref.font, ref.buffer, nullptr, 0);
		REQUIRE(hb_buffer_allocation_successful(ref.buffer));
		uint32 count = 0;
		const auto* info = hb_buffer_get_glyph_infos(ref.buffer, &count);
		const GlyphIndex expected = ((count == 1) ? info[0].codepoint : GlyphIndexNotdef);
		CHECK(Emoji::HasGlyph(text) == (expected != GlyphIndexNotdef));
		CHECK(Emoji::GetGlyphIndex(text) == expected);
	};

	for (const StringView text : { U"", U"🍎", U"🍎🍊", U"❤\uFE0F", U"🇯🇵", U"👩🏽‍🚀", U"1\uFE0F\u20E3",
		U"\u200D", U"\U000E0030", U"🏴\U000E0067\U000E0062\U000E0065\U000E006E\U000E0067\U000E007F" })
	{
		check(text);
	}
	// Reuse the same storage with different contents and a longer input with the same prefix.
	String text = U"🍎";
	check(text);
	text[0] = U'🍊';
	check(text);
	text.append(20, U'🍊');
	check(text);
	check(U"🍎\0"_sv);
}

TEST_CASE("TextShaping.embedded_bitmap_positions")
{
	// At 16 px A has an 8 px strike and a 12 px outline. At 17 px only the outline is available.
	constexpr FilePathView path = U"../../Test/data/font/strikes.ttf";
	for (const int32 size : { 16, 17 })
	{
		for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
		{
			for (const bool prefer : { false, true })
			{
				CAPTURE(size, method, prefer);
				const bool embedded = (prefer && method == FontMethod::Bitmap);
				const Font font{ method, size, path, FontOptions{ .preferEmbeddedBitmap = prefer } };
				REQUIRE(font);
				const double width = ((embedded && (size == 16)) ? 8.0 : (size * 0.75));
				CHECK(font.getXAdvance(U'A') == width);
				CHECK(TextLine{ font, U"A" }.width() == width);

				const Test::ShapingFont reference{ path, size };
				hb_ft_font_set_load_flags(reference.font, FT_LOAD_NO_HINTING | (embedded ? 0 : FT_LOAD_NO_BITMAP));
				const auto expected = Shape(reference, U"A", HB_DIRECTION_TTB, { { 1, HB_SCRIPT_LATIN, nullptr } },
					EnableLigatures::Yes, false).front();
				const auto label = font(ReadingDirection::TopToBottom, U"A");
				CHECK(font.getYAdvance(U'A') == expected.advance.y);
				CHECK_FALSE(font.getTexture());
				// Recover the HarfBuzz origin without pixel rounding or texture padding.
				CapturePositions capture;
				const auto region = label.draw(2.0 * size, Vec2{ 0, 0 }, capture);
				REQUIRE(capture.positions.size() == 1);
				const Vec2 origin = (capture.positions.front() / 2 - font.getGlyphByGlyphIndex(expected.id).getBase());
				CHECK(region.h == (2 * expected.advance.y));
				CHECK(origin == expected.offset);
			}
		}
	}
}

TEST_CASE("TextShaping.vertical_origins_and_column_height")
{
	constexpr StringView text = U"「縦。」か\u3099A  ";
	const auto source = GetTypefaceInfo(Typeface::CJK_Regular_JP, FontMethod::Bitmap);
	const Test::ShapingFont reference{ source.path, 40, source.faceIndex };
	const auto expected = Shape(reference, text, HB_DIRECTION_TTB,
		{ { 4, HB_SCRIPT_HAN, nullptr }, { 2, HB_SCRIPT_HIRAGANA, nullptr }, { 3, HB_SCRIPT_LATIN, nullptr } },
		EnableLigatures::Yes, false);
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		CAPTURE(method);
		const Font font{ method, 40, Typeface::CJK_Regular_JP };
		const auto label = font(ReadingDirection::TopToBottom, text);
		REQUIRE(label.resolvedGlyphs().size() == expected.size());
		CHECK(font.getYAdvance(U"") == 0);
		CHECK(font.getYAdvance(U'「') == expected.front().advance.y);
		constexpr Vec2 start{ 120, 15 };
		const RectF region = label.region(80, start);
		CHECK_FALSE(font.getTexture());
		CapturePositions capture;
		CHECK(label.draw(80, start, capture) == region);
		REQUIRE(capture.positions.size() == expected.size());
		Vec2 pen = start;
		for (size_t i = 0; i < expected.size(); ++i)
		{
			CAPTURE(i);
			const auto& glyph = expected[i];
			CHECK(label.resolvedGlyphs()[i].glyphIndex == glyph.id);
			CHECK(label.resolvedGlyphs()[i].pos == glyph.cluster);
			// HB's vertical offset already moves from the column pen to the horizontal glyph origin.
			const auto base = font.getGlyphByGlyphIndex(glyph.id).getBase(2);
			CHECK(capture.positions[i] == (pen + glyph.offset * 2 + base));
			pen += (glyph.advance * 2);
		}
		CHECK(region.h == (pen.y - start.y));
	}
}

TEST_CASE("TextShaping.vertical_repeated_and_distinct_glyphs")
{
	// Force collisions and revisit glyphs after evictions. The reference uses unmodified hb-ft.
	String text = U"「縦。」";
	for (char32 ch = U'一'; ch < (U'一' + 320); ++ch)
	{
		text.push_back(ch);
	}
	text.append(U"「縦。」");
	const auto source = GetTypefaceInfo(Typeface::CJK_Regular_JP, FontMethod::Bitmap);
	Compare(GetTypefaceInfo(Typeface::Oxanium_ExtraBold, FontMethod::Bitmap), "vertical-marks",
		U"t\u0301tt\u0301t", ReadingDirection::TopToBottom, { { 6, HB_SCRIPT_LATIN, nullptr } });
	Compare(source, "vertical-distinct", text, ReadingDirection::TopToBottom,
		{ { static_cast<uint32>(text.size()), HB_SCRIPT_HAN, nullptr } });
}

TEST_CASE("TextShaping.repeated_script_runs")
{
	const auto source = GetTypefaceInfo(Typeface::Regular, FontMethod::Bitmap);
	const Test::ShapingFont reference{ source.path, 40, source.faceIndex };
	const Font font{ FontMethod::Bitmap, 40, Typeface::Regular };
	// M+ uses a kana-specific substitution for KA + combining handakuten.
	for (const bool rtl : { false, true })
	{
		for (const auto ligatures : { EnableLigatures::Yes, EnableLigatures::No })
		{
			CheckRepeated(font, reference, U"漢か\u309A骨かな駅AVoffice",
				{ { 1, HB_SCRIPT_HAN, nullptr }, { 2, HB_SCRIPT_HIRAGANA, nullptr },
				  { 1, HB_SCRIPT_HAN, nullptr }, { 2, HB_SCRIPT_HIRAGANA, nullptr },
				  { 1, HB_SCRIPT_HAN, nullptr }, { 8, HB_SCRIPT_LATIN, nullptr } }, 8, rtl, ligatures);
		}
	}
}

TEST_CASE("TextShaping.vertical_repeated_script_runs")
{
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const auto source = GetTypefaceInfo(Typeface::CJK_Regular_JP, FontMethod::Bitmap);
	const Test::ShapingFont reference{ source.path, 40, source.faceIndex };
	const Font font{ FontMethod::Bitmap, 40, Typeface::CJK_Regular_JP };
	constexpr StringView unit = U"駅コー骨か\u3099。街AV";
	const auto expected = Shape(reference, unit, HB_DIRECTION_TTB,
		{ { 1, HB_SCRIPT_HAN, nullptr }, { 2, HB_SCRIPT_HIRAGANA, nullptr },
		  { 1, HB_SCRIPT_HAN, nullptr }, { 3, HB_SCRIPT_HIRAGANA, nullptr },
		  { 1, HB_SCRIPT_HAN, nullptr }, { 2, HB_SCRIPT_LATIN, nullptr } }, EnableLigatures::Yes, false);
	const auto text = unit.repeat(64);
	const auto label = font(vertical, text);
	const TextLayout layout{ font, text, { .direction = vertical } };
	REQUIRE(layout.glyphs().size() == (expected.size() * 64));
	REQUIRE(label.resolvedGlyphs().size() == layout.glyphs().size());
	Vec2 pen{ 0, 0 };
	for (size_t i = 0; i < layout.glyphs().size(); ++i)
	{
		CAPTURE(i);
		const auto& ref = expected[i % expected.size()];
		const auto& glyph = layout.glyphs()[i];
		CHECK(glyph.source.begin == ((i / expected.size()) * unit.size() + ref.cluster));
		CHECK(glyph.source == label.resolvedGlyphs()[i].source());
		CHECK(glyph.glyphIndex == ref.id);
		CHECK(glyph.pen == pen);
		CHECK(glyph.advance == ref.advance);
		CHECK(glyph.offset == ref.offset);
		pen += ref.advance;
	}
	CHECK(layout.height() == pen.y);
	CHECK(label.region().size == layout.region().size);
}

TEST_CASE("TextShaping.kerning_and_ligatures_respect_original_neighbors")
{
	const auto source = GetTypefaceInfo(Typeface::CJK_Regular_JP, FontMethod::Bitmap);
	const Test::ShapingFont reference{ source.path, 40, source.faceIndex };
	const Font font{ FontMethod::Bitmap, 40, Typeface::CJK_Regular_JP };
	constexpr Run han{ 1, HB_SCRIPT_HAN, nullptr };
	constexpr Run kana{ 1, HB_SCRIPT_HIRAGANA, nullptr };
	constexpr Run pair{ 2, HB_SCRIPT_HIRAGANA, nullptr };

	// Noto kerns アノ within a run. Isolated ア and ノ must remain unkerned even
	// when their runs are temporarily adjacent during shaping.
	CheckRepeated(font, reference, U"ア骨ノ駅", { kana, han, kana, han }, 70);
	CheckRepeated(font, reference, U"アノ骨す。駅", { pair, han, pair, han }, 8);

	// Concatenating the Latin segments must not turn the separate f and i into a ligature.
	constexpr Run latin{ 1, HB_SCRIPT_LATIN, nullptr };
	CheckRepeated(font, reference, U"f骨i駅", { latin, han, latin, han }, 8);
}

TEST_CASE("TextShaping.repeated_spans_keep_face_language_and_size")
{
	const Font primary{ FontMethod::Bitmap, 40, Typeface::CJK_Regular_JP };
	const Font latin{ FontMethod::Bitmap, 40, Typeface::ChangaOne_Italic };
	const Font mplus{ FontMethod::Bitmap, 40, Typeface::Regular };
	REQUIRE(latin.addFallback(mplus));
	REQUIRE(latin.addFallback(primary));
	const auto source = GetTypefaceInfo(Typeface::CJK_Regular_JP, FontMethod::Bitmap);
	const Test::ShapingFont reference{ source.path, 40, source.faceIndex };
	constexpr StringView unit = U"骨あ你い";
	const auto shape = [&](const char* language)
	{
		const Run han{ 1, HB_SCRIPT_HAN, language };
		const Run kana{ 1, HB_SCRIPT_HIRAGANA, language };
		return Shape(reference, unit, HB_DIRECTION_LTR, { han, kana, han, kana }, EnableLigatures::Yes, false);
	};
	const auto ja = shape("ja");
	const auto zh = shape("zh-Hans");
	REQUIRE(ja.size() == unit.size());
	REQUIRE(zh.size() == unit.size());

	RichText text;
	for (size_t i = 0; i < 8; ++i)
	{
		text.append(unit).append(unit, { .language = U"zh-Hans" })
			.append(unit, { .size = 20.0 }).append(unit, { .font = latin });
	}
	const TextLine line{ primary, text, { .language = U"ja" } };
	REQUIRE(line.glyphs().size() == text.text().size());
	size_t i = 0;
	for (const auto& run : line.runs())
	{
		REQUIRE(run.firstGlyph == i);
		REQUIRE(run.glyphCount <= (line.glyphs().size() - i));
		for (size_t j = 0; j < run.glyphCount; ++j, ++i)
		{
			CAPTURE(i);
			const size_t variant = ((i / unit.size()) % 4);
			const size_t pos = (i % unit.size());
			const auto& glyph = line.glyphs()[i];
			CHECK(glyph.source == TextRange{ i, i + 1 });
			// The Latin face lacks all four. M+ covers all except 你, which needs Noto.
			if ((variant == 3) && (unit[pos] != U'你'))
			{
				CHECK(run.font == mplus);
				CHECK(glyph.glyphIndex == mplus.getGlyphIndex(unit[pos]));
			}
			else
			{
				const auto& expected = ((variant == 1) ? zh : ja)[pos];
				CHECK(run.font == primary);
				CHECK(glyph.glyphIndex == expected.id);
				CHECK(glyph.advance == (expected.advance * ((variant == 2) ? 0.5 : 1.0)));
			}
		}
	}
	CHECK(i == line.glyphs().size());

	// A missing glyph amidst batched runs must be retried in the original font order.
	REQUIRE(mplus.addFallback(primary));
	const auto label = mplus(unit.repeat(8));
	REQUIRE(label.resolvedGlyphs().size() == (unit.size() * 8));
	for (size_t index = 0; index < label.resolvedGlyphs().size(); ++index)
	{
		const auto& glyph = label.resolvedGlyphs()[index];
		CHECK(glyph.pos == index);
		const char32 ch = label.text()[index];
		CHECK(glyph.fontIndex == ((ch == U'你') ? 1u : 0u));
		CHECK(glyph.glyphIndex == ((ch == U'你') ? primary : mplus).getGlyphIndex(ch));
	}
}

TEST_CASE("TextShaping.drawable_control_indices")
{
	const Font font{ 40, Typeface::ChangaOne_Italic };
	const Font japanese{ 32, Typeface::Regular };
	REQUIRE(font.addFallback(japanese));
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::RightToLeft })
	{
		CAPTURE(direction);
		const auto label = font(direction, U"Aあ\r\n\x85\tB");
		const auto advances = label.getXAdvances();
		REQUIRE(label.resolvedGlyphs().size() == label.text().size());
		REQUIRE(advances.size() == label.text().size());
		for (size_t i = 0; i < label.text().size(); ++i)
		{
			CAPTURE(i);
			constexpr size_t RTLPositions[]{ 1, 0, 2, 3, 6, 5, 4 };
			const size_t pos = ((direction == ReadingDirection::RightToLeft) ? RTLPositions[i] : i);
			const auto& glyph = label.resolvedGlyphs()[i];
			CHECK(glyph.pos == pos);
			CHECK(glyph.fontIndex == ((pos == 1) ? 1u : 0u));
			if (IsControl(label.text()[pos]))
			{
				CHECK(glyph.glyphIndex == 0);
				if (label.text()[pos] != U'\t')
				{
					CHECK(advances[i] == 0);
				}
			}
		}
	}
	CHECK_FALSE(font.getTexture());
	CHECK_FALSE(japanese.getTexture());
}

TEST_CASE("TextShaping.reference", "[.benchmark]")
{
	const auto jp = GetTypefaceInfo(Typeface::CJK_Regular_JP, FontMethod::Bitmap);
	const auto latin = GetTypefaceInfo(Typeface::ChangaOne_Italic, FontMethod::Bitmap);
	constexpr auto LTR = ReadingDirection::LeftToRight;
	constexpr auto RTL = ReadingDirection::RightToLeft;
	Compare(latin, "control", U"A", LTR, { { 1, HB_SCRIPT_LATIN, "en" } });
	Compare(latin, "kerning", U"AV", LTR, { { 2, HB_SCRIPT_LATIN, "en" } });
	Compare(GetTypefaceInfo(Typeface::Oxanium_ExtraBold, FontMethod::Bitmap), "positioned-mark", U"t\u0301", LTR,
		{ { 2, HB_SCRIPT_LATIN, "en" } });
	Compare(GetTypefaceInfo(Typeface::Regular, FontMethod::Bitmap), "dialogue", U"扉を開くにはボタンを長押し", LTR,
		{ { 1, HB_SCRIPT_HAN, "ja" }, { 1, HB_SCRIPT_HIRAGANA, "ja" }, { 1, HB_SCRIPT_HAN, "ja" },
		  { 3, HB_SCRIPT_HIRAGANA, "ja" }, { 3, HB_SCRIPT_KATAKANA, "ja" }, { 1, HB_SCRIPT_HIRAGANA, "ja" },
		  { 2, HB_SCRIPT_HAN, "ja" }, { 1, HB_SCRIPT_HIRAGANA, "ja" } });
	Compare(jp, "language-zh", U"骨直者", LTR, { { 3, HB_SCRIPT_HAN, "zh-Hans" } });
	Compare(jp, "combining", U"か\u3099", LTR, { { 2, HB_SCRIPT_HIRAGANA, "ja" } });
	Compare(jp, "mixed", U"日本AV", LTR, { { 2, HB_SCRIPT_HAN, "ja" }, { 2, HB_SCRIPT_LATIN, "en" } });
	Compare(jp, "vertical", U"「縦。」", ReadingDirection::TopToBottom, { { 4, HB_SCRIPT_HAN, nullptr } });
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

	// Supplement the portable joining tests with a system font when available.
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

		# if SIV3D_PLATFORM(MACOS)
			const auto other = (FileSystem::GetFolderPath(SpecialFolder::SystemFonts) + U"SFArabic.ttf");
			const Font primary{ FontMethod::Bitmap, 40, path };
			if (FileSystem::Exists(other) && (not primary.hasGlyph(U'\u08B0')))
			{
				const Font fallback{ FontMethod::Bitmap, 40, other };
				if (fallback.hasGlyph(U'\u08B0') && fallback.hasGlyph(U'ب'))
				{
					REQUIRE(primary.addFallback(fallback));
					constexpr StringView joined = U"ب\u08B0ب";
					const Test::ShapingFont alternate{ other, 40 };
					const auto expected = Shape(alternate, joined, HB_DIRECTION_RTL,
						{ { 3, HB_SCRIPT_ARABIC, "ar" } }, EnableLigatures::Yes, false);
					const TextLine resolved{ primary, joined, { .direction = RTL, .language = U"ar" } };
					REQUIRE(resolved.runs().size() == 1);
					CHECK(resolved.runs().front().font == fallback);
					REQUIRE(resolved.glyphs().size() == expected.size());
					for (size_t i = 0; i < expected.size(); ++i)
					{
						const auto& glyph = resolved.glyphs()[i];
						CHECK(glyph.glyphIndex == expected[i].id);
						CHECK(glyph.source.begin == expected[i].cluster);
						CHECK(glyph.advance == expected[i].advance);
						CHECK(glyph.offset == expected[i].offset);
					}
					std::cout << "arabic GeezaPro to SFArabic glyphs=" << expected.size() << '\n';
				}
			}
		# endif

		// Only the neighbors distinguish the initial and final forms at the same size.
		RichText text;
		for (size_t i = 0; i < 64; ++i)
		{
			text.append(U"ب").append(U"ب", { .size = 20.0 }).append(U"ب\t");
		}
		const TextLine line{ Font{ FontMethod::Bitmap, 40, path }, text, { .direction = RTL, .language = U"ar" } };
		REQUIRE(line.glyphs().size() == (64 * pieces.size()));
		for (size_t i = 0; i < line.glyphs().size(); ++i)
		{
			CHECK(line.glyphs()[i].glyphIndex == pieces[i % pieces.size()].id);
		}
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
