//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "TextShapingFont.hpp"
# include <Siv3D/Print/CPrint.hpp>
# include <ThirdParty-prebuilt/harfbuzz/hb-ot.h>
# include <algorithm>
# include <array>
# include <chrono>
# include <iostream>

namespace
{
	using Clock = std::chrono::steady_clock;
	constexpr int32 FontSize = 40;
	constexpr std::array<size_t, 6> Lengths{ 16, 256, 4096, 16384, 32768, 65536 };
	constexpr StringView Dialogue = U"扉を開くにはボタンを長押ししてください。次の駅まであと 12 km。地図を開きますか？";
	using Samples = std::array<double, 31>;

	String Repeat(const StringView phrase, const size_t length)
	{
		String result;
		result.reserve(length);
		while (result.size() < length)
		{
			result.append(phrase.substr(0, length - result.size()));
		}
		return result;
	}

	void Report(const char* label, const size_t n, Samples samples)
	{
		std::sort(samples.begin(), samples.end());
		std::cout << fmt::format("text {:<22} n={:5} median_us={:10.3f} p95_us={:10.3f} us_per_k={:9.3f}\n",
			label, n, samples[15], samples[29], samples[15] * 1000 / static_cast<double>(n));
	}

	double MeasureBatch(const auto& operation, const size_t batch, double& sum)
	{
		const auto start = Clock::now();
		for (size_t i = 0; i < batch; ++i)
		{
			sum += static_cast<double>(operation());
		}
		return (MicrosecondsF{ Clock::now() - start }.count() / static_cast<double>(batch));
	}

	template <typename F>
	void Measure(const char* label, const size_t n, F operation, const size_t batch = 1)
	{
		Samples samples;
		double sum = static_cast<double>(operation());
		for (auto& time : samples)
		{
			time = MeasureBatch(operation, batch, sum);
		}
		REQUIRE(sum > 0);
		Report(label, n, samples);
	}

	// Keep each pair close in time and alternate the order to reduce clock and scheduling bias.
	void MeasurePair(const size_t n, const size_t batch, const char* nameA, const auto& a, const char* nameB, const auto& b)
	{
		Samples first{}, second{};
		double sumA = static_cast<double>(a());
		double sumB = static_cast<double>(b());
		for (size_t i = 0; i < first.size(); ++i)
		{
			if ((i % 2) == 0)
			{
				first[i] = MeasureBatch(a, batch, sumA);
				second[i] = MeasureBatch(b, batch, sumB);
			}
			else
			{
				second[i] = MeasureBatch(b, batch, sumB);
				first[i] = MeasureBatch(a, batch, sumA);
			}
		}
		REQUIRE(sumA > 0);
		REQUIRE(sumB > 0);
		Report(nameA, n, first);
		Report(nameB, n, second);
	}

	// Keep the P0 single-script reference and its three-field copy independent of the current label format.
	struct BaselineGlyph
	{
		uint32 fontIndex;
		GlyphIndex glyphIndex;
		uint32 pos;
	};

	void Shape(const char* label, const StringView text, const bool openType, const Typeface typeface = Typeface::Regular)
	{
		const auto source = GetTypefaceInfo(typeface, FontMethod::Bitmap);
		const Test::ShapingFont ref{ source.path, FontSize, source.faceIndex };
		auto* buffer = ref.buffer;
		if (openType)
		{
			hb_ot_font_set_funcs(ref.font);
		}
		const Array<uint32> input(text.begin(), text.end());
		Samples add{}, shape{}, copy{};
		const auto run = [&](double& addTime, double& shapeTime, double& copyTime)
		{
			const auto start = Clock::now();
			hb_buffer_clear_contents(buffer);
			hb_buffer_set_direction(buffer, HB_DIRECTION_LTR);
			hb_buffer_set_script(buffer, HB_SCRIPT_COMMON);
			hb_buffer_add_utf32(buffer, input.data(), static_cast<int32>(input.size()), 0, static_cast<int32>(input.size()));
			hb_buffer_guess_segment_properties(buffer);
			const auto ready = Clock::now();
			hb_shape(ref.font, buffer, nullptr, 0);
			const auto shaped = Clock::now();
			uint32 count = 0;
			const auto* info = hb_buffer_get_glyph_infos(buffer, &count);
			Array<BaselineGlyph> glyphs(count);
			for (uint32 i = 0; i < count; ++i)
			{
				glyphs[i] = { 0, info[i].codepoint, info[i].cluster };
			}
			const auto end = Clock::now();
			addTime = MicrosecondsF{ ready - start }.count();
			shapeTime = MicrosecondsF{ shaped - ready }.count();
			copyTime = MicrosecondsF{ end - shaped }.count();
			return glyphs;
		};

		double firstAdd, firstShape, firstCopy;
		const auto first = run(firstAdd, firstShape, firstCopy);
		REQUIRE_FALSE(first.isEmpty());
		std::cout << fmt::format("first {} n={} glyphs={} add_us={:.3f} shape_us={:.3f} copy_us={:.3f}\n",
			label, text.size(), first.size(), firstAdd, firstShape, firstCopy);
		for (size_t i = 0; i < shape.size(); ++i)
		{
			const auto result = run(add[i], shape[i], copy[i]);
			REQUIRE(result.size() == first.size());
			CHECK(result[i % result.size()].glyphIndex == first[i % result.size()].glyphIndex);
		}
		REQUIRE(hb_buffer_allocation_successful(buffer));
		if (not openType)
		{
			Report("prepare", text.size(), add);
			Report("copy", text.size(), copy);
		}
		Report(label, text.size(), shape);
	}
}

TEST_CASE("TextRendering.boundary_benchmark", "[.benchmark]")
{
	Array<TextRange> ranges;
	Array<LineBreak> breaks;
	for (const size_t n : Lengths)
	{
		const auto text = Repeat(Dialogue, n);
		const size_t batch = Max<size_t>(1, 4096 / n);
		Measure("grapheme-ranges", n, [&]
		{
			Unicode::GraphemeRanges(text, ranges);
			return ranges.size();
		}, batch);
		const auto measure = [&](const char* label, const LineBreakMode mode)
		{
			Measure(label, n, [&]
			{
				Unicode::LineBreaks(text, breaks, mode);
				return breaks.size();
			}, batch);
		};
		measure("line-unicode", LineBreakMode::Unicode);
		measure("line-japanese", LineBreakMode::Japanese);
		measure("line-japanese-strict", LineBreakMode::JapaneseStrict);
	}
}

TEST_CASE("TextRendering.budoux_benchmark", "[.benchmark]")
{
	REQUIRE(BudouX::IsJapaneseModelAvailable());
	Array<size_t> positions;
	Array<LineBreak> breaks;
	for (const size_t n : Lengths)
	{
		const auto text = Repeat(Dialogue, n);
		const size_t batch = Max<size_t>(1, 4096 / n);
		Measure("budoux-phrases", n, [&]
		{
			BudouX::JapanesePhraseBoundaries(text, positions);
			return positions.size();
		}, batch);
		Measure("budoux-line-japanese", n, [&]
		{
			BudouX::JapaneseLineBreaks(text, breaks);
			return breaks.size();
		}, batch);
	}
}

TEST_CASE("TextRendering.icon_benchmark", "[.benchmark]")
{
	for (const int32 side : { 32, 128 })
	{
		const Image sheet{ (side * 2), side, Palette::White };
		const ImageView view = sheet(1, 0, side, side);
		const Image packed = view.cloned();
		const Texture atlas{ sheet };
		REQUIRE(atlas);
		const TextureRegion regions[]{ atlas(0, 0, side, side), atlas(side, 0, side, side) };
		const size_t pixels = view.pixelCount();
		Measure("icon-clone", pixels, [&] { return view.cloned().pixelCount(); }, 128);
		Measure("icon-texture", pixels, [&] { return static_cast<bool>(Texture{ packed }); });
		Measure("icon-clone-texture", pixels, [&] { return static_cast<bool>(Texture{ view.cloned() }); });
		Measure("icon-view", pixels, [&] { return TextIcon{ view }.advance(FontSize); });
		Measure("icon-region", pixels, [&] { return TextIcon{ regions[0] }.advance(FontSize); }, 1024);

		TextIcon icon{ regions[0] };
		const TextIcon retained = icon;
		size_t index = 0;
		Measure("icon-replace", pixels, [&] { return icon.replace(regions[++index % 2]); }, 4096);
		Measure("icon-region-base", pixels, [&] { return retained.regionBase(FontSize).w; }, 4096);
	}
}

TEST_CASE("TextRendering.line_benchmark", "[.benchmark]")
{
	const Font font{ FontMethod::MSDF, FontSize, Typeface::Regular };
	REQUIRE(font);
	for (const size_t n : Lengths)
	{
		const auto text = Repeat(Dialogue, n);
		const size_t batch = Max<size_t>(1, 1024 / n);
		Measure("text-line", n, [&] { return TextLine{ font, text }.width(); }, batch);
		const TextLine retained{ font, text };
		REQUIRE(retained);
		std::cout << fmt::format("line n={} glyphs={} graphemes={} runs={} width={:.4f}\n",
			n, retained.glyphs().size(), retained.graphemes().size(), retained.runs().size(), retained.width());
		Measure("line-region", n, [&] { return retained.region().w; }, 4096);
		REQUIRE_FALSE(font.getTexture());
	}
}

TEST_CASE("TextRendering.construction_benchmark", "[.benchmark]")
{
	const Font font{ FontMethod::MSDF, FontSize, Typeface::Regular };
	REQUIRE(font);
	constexpr size_t Length = 65536;
	const auto measure = [&](const char* name, const Font& face, const String& text)
	{
		REQUIRE(text.size() == Length);
		Measure(name, Length, [&] { return face(text).resolvedGlyphs().size(); });
		REQUIRE_FALSE(face.getTexture());
	};
	measure("label-dialogue", font, Repeat(Dialogue, Length));

	// Vary the surrounding text, including the numbers in each message.
	String log;
	for (size_t i = 0; log.size() < Length; ++i)
	{
		log += U"第{}隊が{}から{}へ移動しました。残り{}秒。\n"_fmt(i, U"東西南北"[i % 4], U"街森港村山"[(i / 4) % 5], (i * 31 % 997));
	}
	log.resize(Length);
	measure("label-log", font, log);

	// All 16,384 two-kanji runs are different. Exclude missing glyphs from this comparison.
	String kanji;
	for (char32 ch = U'一'; (kanji.size() < 128) && (ch <= U'\u9FFF'); ++ch)
	{
		if (font.getGlyphIndex(ch))
		{
			kanji.push_back(ch);
		}
	}
	REQUIRE(kanji.size() == 128);
	String varied;
	varied.reserve(Length);
	for (size_t i = 0; i < (Length / 4); ++i)
	{
		varied.push_back(kanji[i / 128]);
		varied.push_back(kanji[i % 128]);
		varied.push_back(static_cast<char32>(U'あ' + (i % 80)));
		varied.push_back(static_cast<char32>(U'あ' + (i / 80 % 80)));
	}
	measure("label-varied", font, varied);
	measure("label-han", font, String(Length, U'駅'));
	measure("label-ascii", font, Repeat(U"office AV ", Length));

	const Font cjk{ FontMethod::MSDF, FontSize, Typeface::CJK_Regular_JP };
	REQUIRE(cjk);
	measure("label-log-cjk", cjk, log);
	measure("label-varied-cjk", cjk, varied);
	REQUIRE(font.addFallback(cjk));
	measure("label-log-fallback", font, log);
}

TEST_CASE("TextRendering.rich_layout_benchmark", "[.benchmark]")
{
	REQUIRE(BudouX::IsJapaneseModelAvailable());
	const Font font{ FontMethod::MSDF, FontSize, Typeface::Regular };
	REQUIRE(font);
	REQUIRE_FALSE(font.getTexture());
	constexpr double Narrow = 400, Wide = 640;
	const TextLayoutOptions options{ .width = Narrow, .wrap = TextWrap::Phrase };
	const double heightLimit = (3 * font.height());
	for (const size_t n : Lengths)
	{
		CAPTURE(n);
		const auto text = Repeat(Dialogue, n);
		const size_t batch = Max<size_t>(1, 1024 / n);
		Measure("layout-budoux", n, [&]
		{
			const TextLayout fresh{ font, text, options };
			return fresh.lines().size();
		}, batch);
		REQUIRE_FALSE(font.getTexture());

		TextLayout retained{ font, text, options };
		REQUIRE(retained.fits());
		const size_t fullLines = retained.lines().size();
		double width = Narrow;
		bool success = true;
		const auto reflow = [&]
		{
			width = ((width == Narrow) ? Wide : Narrow);
			success &= retained.setWidthLimit(width);
			return retained.lines().size();
		};

		// Each timed sample covers both widths equally, after one untimed warm-up.
		Measure("layout-reflow", n, reflow, (2 * batch));
		REQUIRE(success);
		REQUIRE(retained.fits());
		REQUIRE_FALSE(font.getTexture());
		REQUIRE(retained.reflow({ .width = width, .height = heightLimit }));
		Measure("layout-reflow-height", n, reflow, 16);
		REQUIRE(success);
		REQUIRE(retained.height() <= heightLimit);
		REQUIRE(retained.lines().size() <= 3);
		const auto current = retained.constraints();
		Measure("layout-same-limits", n, [&] { return retained.reflow(current); }, 1024);

		// Keep the box fixed, changing only the number of visible lines.
		const RectF box{ 0, 0, Narrow, heightLimit };
		const auto label = font(text);
		TextDrawOptions drawOptions{ .wrap = TextWrap::Phrase, .maxLines = 1 };
		Measure("label-max-lines", n, [&]
		{
			drawOptions.maxLines = ((drawOptions.maxLines == 1) ? 2 : 1);
			return label.fits(box, drawOptions).region.h;
		}, 16);
		drawOptions.maxLines = 3;
		Measure("label-copy-limits", n, [&]
		{
			const auto copy = label;
			return copy.fits(box, drawOptions).region.h;
		}, 16);
		REQUIRE_FALSE(font.getTexture());
		std::cout << fmt::format("layout n={} lines={} limited_lines={} height_limit={:.1f}\n",
			n, fullLines, retained.lines().size(), heightLimit);
	}
}

TEST_CASE("TextRendering.mixed_layout_benchmark", "[.benchmark]")
{
	const Font font{ FontMethod::MSDF, FontSize, Typeface::CJK_Regular_JP };
	const Font marks{ FontMethod::MSDF, FontSize, Typeface::Oxanium_ExtraBold };
	constexpr size_t n = Lengths.back();
	const TextLayoutOptions options{ .width = 400, .wrap = TextWrap::Phrase };
	const auto measure = [&](const char* name, const RichText& text)
	{
		REQUIRE(text.text().size() == n);
		TextLayout layout{ font, text, options };
		REQUIRE(layout.fits());
		std::cout << fmt::format("mixed-layout input={} glyphs={} lines={}\n", name, layout.glyphs().size(), layout.lines().size());
		Measure("mixed-build", n, [&]
		{
			const TextLayout fresh{ font, text, options };
			return fresh.lines().size();
		});
		bool wide = false;
		Measure("mixed-reflow", n, [&]
		{
			wide = (not wide);
			return layout.setWidthLimit(wide ? 640 : 400);
		}, 2);
		REQUIRE(layout.fits());
		size_t i = 0;
		Measure("mixed-caret", n, [&] { return layout.caretRect({ n - 1 - (i++ % 1024) })->y; }, 1024);
	};

	RichText plain, ligature, mark, frequent;
	measure("plain", plain.append(Repeat(Dialogue, n)));
	const String prefix = Repeat(Dialogue, (n / 2));
	measure("ligature", ligature.append(prefix).append(U"office").append(Repeat(Dialogue, (n / 2 - 6))));
	measure("mark", mark.append(prefix).append(U"t\u0301", { .font = marks }).append(Repeat(Dialogue, (n / 2 - 2))));
	measure("frequent", frequent.append(Repeat(U"本日の office は 12 km 先です。次の駅で降りてください。", n)));
}

TEST_CASE("TextRendering.span_size_benchmark", "[.benchmark]")
{
	const Font font{ FontMethod::MSDF, FontSize, Typeface::Regular };
	REQUIRE(font);
	const auto build = [](const size_t n, const TextSpanSize size)
	{
		RichText text;
		for (size_t i = 0; i < n; i += 16)
		{
			text.append(U"あいうえおかきく").append(U"けこさしすせそた", { .size = size });
		}
		return text;
	};
	for (const size_t n : { 16, 256, 4096 })
	{
		const auto absolute = build(n, (FontSize * 1.5));
		const auto relative = build(n, 1.5_em);
		const TextLayoutOptions options{ .width = 480 };
		const TextLayout reference{ font, absolute, options };
		const TextLayout scaled{ font, relative, options };
		REQUIRE(reference);
		REQUIRE(scaled);
		REQUIRE(reference.region() == scaled.region());
		REQUIRE(reference.lines().size() == scaled.lines().size());
		const auto batch = Max<size_t>(1, 1024 / n);
		MeasurePair(n, batch,
			"span-px", [&] { return TextLayout{ font, absolute, options }.height(); },
			"span-em", [&] { return TextLayout{ font, relative, options }.height(); });
	}
	REQUIRE_FALSE(font.getTexture());
}

TEST_CASE("TextRendering.selection_benchmark", "[.benchmark]")
{
	REQUIRE(BudouX::IsJapaneseModelAvailable());
	const Font font{ FontMethod::MSDF, FontSize, Typeface::Regular };
	REQUIRE(font);
	REQUIRE_FALSE(font.getTexture());
	const TextLayoutOptions options{ .width = 400, .wrap = TextWrap::Phrase };
	struct Query
	{
		Vec2 point;
		TextPosition position;
		TextRange range;
	};

	for (const size_t n : Lengths)
	{
		CAPTURE(n);
		const auto text = Repeat(Dialogue, n);
		const TextLayout layout{ font, text, options };
		REQUIRE(layout.fits());
		REQUIRE(layout.lines().size() > 1);

		// Probe the end of each paragraph. Check all inputs and warm the output storage before timing.
		std::array<Query, 8> queries;
		Array<RectF> rects;
		for (size_t i = 0; i < queries.size(); ++i)
		{
			const size_t end = (n - i);
			auto& query = queries[i];
			query.position = { (end - 1) };
			const auto caret = layout.caretRect(query.position);
			REQUIRE(caret);
			query.point = caret->center();
			const auto hit = layout.hitTest(query.point);
			REQUIRE(hit);
			REQUIRE(hit->inside);
			REQUIRE(hit->position.index == query.position.index);
			query.range = { (end - 8), end };
			layout.selectionRects(query.range, rects);
			REQUIRE_FALSE(rects.isEmpty());
		}
		REQUIRE_FALSE(font.getTexture());

		constexpr size_t Batch = 1024;
		size_t index = 0;
		Measure("hit-test", n, [&]
		{
			const auto& query = queries[index++ % queries.size()];
			return layout.hitTest(query.point)->position.index;
		}, Batch);
		Measure("hit-test-reveal", n, [&]
		{
			const auto& query = queries[index++ % queries.size()];
			const auto until = layout.positionAfterGraphemes(query.range.end);
			return layout.hitTest(query.point, until)->position.index;
		}, Batch);
		Measure("caret-rect", n, [&]
		{
			const auto& query = queries[index++ % queries.size()];
			return layout.caretRect(query.position)->y;
		}, Batch);
		Measure("selection-rects", n, [&]
		{
			const auto& query = queries[index++ % queries.size()];
			layout.selectionRects(query.range, rects);
			return rects.size();
		}, Batch);
		// Compare the same screen-space work, reusing the destination in both cases.
		const Vec2 origin{ 35.5, 26.25 };
		for (auto& query : queries) { query.point += origin; }
		MeasurePair(n, Batch, "selection-manual", [&]
		{
			const auto& query = queries[index++ % queries.size()];
			const auto hit = layout.hitTest(query.point - origin);
			const auto caret = layout.caretRect(hit->position)->movedBy(origin);
			layout.selectionRects(query.range, rects);
			for (auto& rect : rects) { rect.moveBy(origin); }
			return (caret.x + rects.back().y);
		}, "selection-placed", [&]
		{
			const auto& query = queries[index++ % queries.size()];
			const auto placed = layout(origin);
			const auto hit = placed.hitTest(query.point);
			const auto caret = placed.caretRect(hit->position);
			placed.selectionRects(query.range, rects);
			return (caret->x + rects.back().y);
		});
		REQUIRE_FALSE(font.getTexture());
	}
}

TEST_CASE("TextRendering.shaping_benchmark", "[.benchmark]")
{
	const Font font{ FontSize, Typeface::Regular };
	REQUIRE(font);
	const Test::ShapingFont ref{ GetTypefaceInfo(Typeface::Regular, FontMethod::Bitmap).path, FontSize };
	int major, minor, patch;
	FT_Library_Version(ref.library, &major, &minor, &patch);
	std::cout << fmt::format("font={} base={} hb={} ft={}.{}.{} lang={}\n", ref.face->family_name, FontSize,
		hb_version_string(), major, minor, patch, hb_language_to_string(hb_language_get_default()));
	for (const size_t n : Lengths)
	{
		const auto text = Repeat(Dialogue, n);
		Shape("hb-ft", text, false);
		Shape("hb-ot", text, true);
		const size_t batch = Max<size_t>(1, 4096 / n);
		Measure("resolve", n, [&] { return font.getResolvedGlyphs(text).size(); }, batch);
		Measure("construct", n, [&] { return font(text).resolvedGlyphs().size(); }, batch);
	}
	const size_t n = Lengths.back();
	for (const auto phrase : { U"あ", U"0123456789", U"AV office", U"扉を開くには\n長押ししてください。\n" })
	{
		const auto text = Repeat(phrase, n);
		std::cout << fmt::format("corpus first=U+{:04X}\n", static_cast<uint32>(text.front()));
		Shape("hb-ft", text, false);
		Measure("resolve", n, [&] { return font.getResolvedGlyphs(text).size(); });
		Measure("ligatures-off", n, [&] { return font.getResolvedGlyphs(text,
			{ .ligatures = EnableLigatures::No }, EnableFontFallback::No).size(); });
	}
	// The same volume, with thousands of distinct glyphs instead of a small repeated alphabet.
	String many;
	for (char32 ch = U'一'; ch < U'一' + 4096; ++ch)
	{
		many.push_back(ch);
	}
	const auto mixed = Repeat(many, n);
	const auto dialogue = Repeat(Dialogue, n);
	Shape("cjk-dialogue-ft", dialogue, false, Typeface::CJK_Regular_JP);
	Shape("cjk-dialogue-ot", dialogue, true, Typeface::CJK_Regular_JP);
	Shape("cjk-ft", mixed, false, Typeface::CJK_Regular_JP);
	Shape("cjk-ot", mixed, true, Typeface::CJK_Regular_JP);
}

TEST_CASE("TextRendering.fallback_benchmark", "[.benchmark]")
{
	const Font primary{ FontSize, Typeface::ChangaOne_Italic };
	const Font latin{ FontSize, Typeface::Oxanium_ExtraBold };
	const Font jp{ FontSize, Typeface::Regular };
	REQUIRE(primary);
	REQUIRE(latin);
	REQUIRE(jp);
	REQUIRE_FALSE(primary.hasGlyph(U'あ'));
	REQUIRE_FALSE(latin.hasGlyph(U'あ'));
	REQUIRE(jp.hasGlyph(U'あ'));

	constexpr size_t n = 4096;
	const String available(n, U'A');
	const String dense(n, U'あ');
	String sparse = available;
	for (size_t i = 0; i < n; i += 64)
	{
		sparse[i] = U'あ';
	}
	const auto resolve = [&](const char* label, const String& text)
	{
		const auto glyphs = primary.getResolvedGlyphs(text);
		REQUIRE(glyphs.size() == n);
		std::cout << fmt::format("fallback {} count={} missing={} capacity={}\n", label,
			static_cast<size_t>(std::count_if(glyphs.begin(), glyphs.end(), [](const auto& g) { return (g.fontIndex != 0); })),
			static_cast<size_t>(std::count_if(glyphs.begin(), glyphs.end(), [](const auto& g) { return (g.glyphIndex == 0); })),
			glyphs.capacity());
		Measure(label, n, [&] { return primary.getResolvedGlyphs(text).size(); });
	};
	resolve("primary", available);
	REQUIRE(primary.addFallback(latin));
	resolve("registered", available);
	resolve("miss-all", dense);
	REQUIRE(primary.addFallback(jp));
	resolve("sparse-second", sparse);
	resolve("dense-second", dense);
	String mixed = dense;
	mixed[n / 2] = U'\U0010FFFF';
	resolve("dense-one-missing", mixed);
	Measure("direct-jp", n, [&] { return jp.getResolvedGlyphs(dense).size(); });

	// Use the same lengths as the original baseline, where RTL retries shaped entire suffixes.
	const Font oneFallback{ FontSize, Typeface::ChangaOne_Italic };
	REQUIRE(oneFallback.addFallback(jp));
	for (const size_t length : { 32, 64, 128, 256, 512 })
	{
		const String text(length, U'あ');
		const auto rtl = oneFallback.getResolvedGlyphs(text, { .direction = ReadingDirection::RightToLeft });
		std::cout << fmt::format("rtl n={} glyphs={} result_bytes={}\n", length, rtl.size(), rtl.capacity() * sizeof(ResolvedGlyph));
		Measure("missing-ltr", length, [&] { return oneFallback.getResolvedGlyphs(text).size(); });
		Measure("missing-rtl", length, [&] { return oneFallback.getResolvedGlyphs(text, { .direction = ReadingDirection::RightToLeft }).size(); });
	}
}

TEST_CASE("TextRendering.joining_benchmark", "[.benchmark]")
{
	const Font primary{ FontMethod::Bitmap, FontSize, Test::JoiningPrimary };
	const Font fallback{ FontMethod::Bitmap, FontSize, Test::JoiningFallback };
	REQUIRE(primary.addFallback(fallback));
	const Font latin{ FontMethod::Bitmap, FontSize, Typeface::ChangaOne_Italic };
	const Font alternate{ FontMethod::Bitmap, FontSize, Test::JoiningAlternate };
	REQUIRE(latin.addFallback(fallback));
	REQUIRE(latin.addFallback(alternate));
	constexpr auto rtl = ReadingDirection::RightToLeft;
	for (const size_t n : { 4096, 65536 })
	{
		const String known(n, U'ب');
		const String sparse = Repeat(U"بتب ", n);
		const String joined = Repeat(U"بت", n);
		const String partial = Repeat(U"نتب ", n);
		const String ligature = Repeat(U"نلا ", n);
		const String chain = (U"ن" + Repeat(U"بت", (n - 3)) + U"لا");
		// 1,024 different joining groups. Neither face covers the entire group.
		String varied, variedLigature;
		varied.reserve(n);
		variedLigature.reserve(n);
		for (size_t i = 0; i < (n / 8); ++i)
		{
			varied += U"نت";
			variedLigature.push_back(U'ن');
			for (size_t j = 0; j < 5; ++j)
			{
				const char32 ch = U"بلتن"[(i >> (2 * j)) & 3];
				varied.push_back(ch);
				variedLigature.push_back(ch);
			}
			varied.push_back(U' ');
			variedLigature += U"لا";
		}
		Measure("rtl-covered", n, [&] { return primary(rtl, known).resolvedGlyphs().size(); });
		Measure("rtl-words", n, [&] { return primary(rtl, sparse).resolvedGlyphs().size(); });
		Measure("rtl-connected", n, [&] { return primary(rtl, joined).resolvedGlyphs().size(); });
		Measure("rtl-partial", n, [&] { return primary(rtl, partial).resolvedGlyphs().size(); });
		Measure("rtl-partial-ligature", n, [&] { return primary(rtl, ligature).resolvedGlyphs().size(); });
		Measure("rtl-chain-ligature", n, [&] { return primary(rtl, chain).resolvedGlyphs().size(); });
		Measure("rtl-varied", n, [&] { return primary(rtl, varied).resolvedGlyphs().size(); });
		Measure("rtl-varied-ligature", n, [&] { return primary(rtl, variedLigature).resolvedGlyphs().size(); });
		const String pairs = Repeat(U"ننتلا ", n);
		Measure("rtl-multi-pairs", n, [&] { return latin(rtl, pairs).resolvedGlyphs().size(); });
		Measure("rtl-multi-varied", n, [&] { return latin(rtl, variedLigature).resolvedGlyphs().size(); });
	}
}

TEST_CASE("TextRendering.label_draw_benchmark", "[.benchmark]")
{
	const Font font{ FontMethod::MSDF, 24, Typeface::CJK_Regular_JP };
	const RenderTexture output{ Size{ 480, 160 }, Palette::Black };
	REQUIRE(font);
	REQUIRE(output);
	const Vec2 pos{ 8, 6 };
	const RectF box{ pos, 440, 140 };
	Image pixels;
	const auto measureDraw = [&](const char* name, const size_t n, const auto& draw, const size_t batch)
	{
		// Readback alone does not rewind Metal's per-frame vertex and index buffers.
		REQUIRE(System::Update());
		const ScopedRenderTarget2D target{ output };
		REQUIRE(draw() > 0);
		REQUIRE(output.readAsImage(pixels));
		Measure(name, n, draw, batch);
		REQUIRE(output.readAsImage(pixels));

		// Verify a submission still reaches the target at the end of the batch.
		output.clear(Palette::Black);
		REQUIRE(draw() > 0);
		REQUIRE(output.readAsImage(pixels));
		REQUIRE(std::ranges::any_of(pixels, [](Color pixel) { return (pixel != Palette::Black); }));
	};
	for (const size_t n : { 4, 16, 48, 256, 4096 })
	{
		const auto text = Repeat(Dialogue, n);
		RichText rich;
		rich.append(StringView{ text }.substr(0, 2), { .color = Palette::Orange }).append(StringView{ text }.substr(2));
		const auto label = font(text);
		const auto batch = std::clamp<size_t>(1024 / n, 1, 128);
		const auto measure = [&](const char* name, const auto& draw)
		{
			measureDraw(name, n, draw, batch);
		};
		measure("pos-new", [&] { return font(text).draw(pos).w; });
		measure("pos-held", [&] { return label.draw(pos).w; });
		measure("area-new", [&] { return font(text).draw(box).region.w; });
		measure("area-held", [&] { return label.draw(box).region.w; });
		const auto outline = TextStyle::Outline(3.0, Palette::Black);
		measure("outline-new", [&] { return font(text).draw(outline, box).region.w; });
		measure("outline-held", [&] { return label.draw(outline, box).region.w; });
		auto spaced = outline;
		spaced.characterSpacing = 1.5;
		spaced.lineHeightScale = 1.1;
		const auto tracked = font(text);
		measure("spaced-new", [&] { return font(text).draw(spaced, box).region.w; });
		measure("spaced-held", [&] { return tracked.draw(spaced, box).region.w; });
		const auto styled = font(rich);
		measure("rich-pos-new", [&] { return font(rich).draw(pos).w; });
		measure("rich-pos-held", [&] { return styled.draw(pos).w; });
		measure("rich-area-new", [&] { return font(rich).draw(box).region.w; });
		measure("rich-area-held", [&] { return styled.draw(box).region.w; });
		const TextLayout layout{ font, rich, { .width = box.w, .height = box.h } };
		measure("layout-held", [&] { return static_cast<double>(layout.draw(pos)); });

		// Interleave both requests without submitting any more glyphs.
		Measure("rich-both-measure", n, [&] { return (styled.region().w + styled.fits(box).region.w); }, 128);
		bool narrow = false;
		measure("area-resize", [&]
		{
			narrow = (not narrow);
			return label.draw(RectF{ pos, (narrow ? 360 : box.w), box.h }).region.w;
		});
	}

	REQUIRE(font.preload(U"SCORE 0123456789"));
	int32 score = 10000;
	measureDraw("score-new", 11, [&] { return font(U"SCORE ", ++score).draw(pos).w; }, 128);
}

TEST_CASE("TextRendering.layout_benchmark", "[.benchmark]")
{
	const RenderTexture output{ Size{ 400, 128 }, Palette::Black };
	REQUIRE(output);
	const ScopedRenderTarget2D target{ output };
	const RectF box{ 0, 0, 400, 112 };
	Image pixels;
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		const Font font{ method, FontSize, Typeface::Regular };
		REQUIRE(font);
		const auto input = Repeat(Dialogue, 4096);
		const auto retained = font(input);
		REQUIRE_FALSE(font.getTexture());
		const auto start = Clock::now();
		const auto result = retained.fits(box);
		const auto elapsed = MicrosecondsF{ Clock::now() - start }.count();
		REQUIRE(result.region.w > 0);
		REQUIRE_FALSE(font.getTexture());
		std::cout << fmt::format("first fits method={} us={:.3f} texture={}\n",
			(method == FontMethod::Bitmap ? "Bitmap" : "MSDF"), elapsed, static_cast<int32>(!!font.getTexture()));
		for (const auto n : { 16, 4096, 65536 })
		{
			const auto text = Repeat(Dialogue, n);
			const auto label = font(text);
			Measure("region", n, [&] { return label.region().w; });
			Measure("fits", n, [&] { return label.fits(box).region.w; });
			Measure("draw-held", n, [&] { return label.draw(box).region.w; });
			Measure("fits+draw-held", n, [&] { return label.fits(box).region.w + label.draw(box).region.w; });
			Measure("construct+draw", n, [&] { return font(text).draw(box).region.w; });
			REQUIRE(output.readAsImage(pixels));
			if (n == 65536)
			{
				bool success = true;
				Measure("draw+readback", n, [&]
				{
					label.draw(box);
					success &= output.readAsImage(pixels);
					return pixels.width();
				});
				REQUIRE(success);
			}
		}
	}
}

TEST_CASE("TextRendering.vertical_layout_benchmark", "[.benchmark]")
{
	REQUIRE(BudouX::IsJapaneseModelAvailable());
	constexpr auto vertical = ReadingDirection::TopToBottom;
	const Font font{ FontMethod::MSDF, FontSize, Typeface::Regular };
	REQUIRE(font);
	const RectF area{ 0, 0, 3 * font.height(), 400 };
	const TextDrawOptions drawOptions{ .wrap = TextWrap::Phrase };
	for (const size_t n : { 16, 4096, 65536 })
	{
		const auto text = Repeat(Dialogue, n);
		const TextLayoutOptions options{ .height = area.h, .wrap = TextWrap::Phrase, .direction = vertical };
		Measure("vertical-layout", n, [&] { return TextLayout{ font, text, options }.width(); }, Max<size_t>(1, 1024 / n));
		TextLayout layout{ font, text, options };
		REQUIRE(layout.fits());
		const auto caret = layout.caretRect({ n - 1 });
		REQUIRE(caret);
		const auto point = caret->center();
		const auto hit = layout.hitTest(point);
		REQUIRE(hit);
		REQUIRE(hit->position.index == (n - 1));
		Measure("vertical-hit", n, [&] { return layout.hitTest(point)->position.index; }, 1024);
		auto limits = layout.constraints();
		const auto resize = [&]
		{
			limits.height = ((*limits.height == area.h) ? 640.0 : area.h);
			return (layout.reflow(limits) ? layout.width() : 0.0);
		};
		Measure("vertical-reflow", n, resize, 2);
		limits.width = area.w;
		Measure("vertical-reflow-3", n, resize, 16);
		REQUIRE(layout.width() <= area.w);
		REQUIRE_FALSE(font.getTexture());
	}

	const RenderTexture output{ Size{ 256, 400 }, Palette::Black };
	REQUIRE(output);
	const ScopedRenderTarget2D target{ output };
	const auto label = font(vertical, Repeat(Dialogue, 4096));
	const auto measured = label.fits(area, drawOptions);
	REQUIRE_FALSE(font.getTexture());
	const auto drawn = label.draw(area, drawOptions);
	REQUIRE(drawn.isTruncated());
	REQUIRE(measured.region == drawn.region);
	Measure("vertical-fits", 4096, [&] { return label.fits(area, drawOptions).region.w; }, 256);
	Measure("vertical-fits+draw", 4096, [&]
	{
		return (label.fits(area, drawOptions).region.w + label.draw(area, drawOptions).region.w);
	}, 16);
	Image pixels;
	REQUIRE(output.readAsImage(pixels));
}

TEST_CASE("TextRendering.vertical_benchmark", "[.benchmark]")
{
	const String text = StringView{ U"「縦書き。」\n続きです！\nか\u3099ぁー🌙\n空白　" }.repeat(200);
	for (const auto method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		for (const auto face : { Typeface::Regular, Typeface::CJK_Regular_JP })
		{
			const Font font{ method, FontSize, face };
			REQUIRE(font.addFallback(Font{ 32, Typeface::ColorEmoji }));
			const auto label = font(ReadingDirection::TopToBottom, text);
			const auto start = Clock::now();
			const auto result = label.region();
			const double elapsed = MicrosecondsF{ Clock::now() - start }.count();
			REQUIRE(result.h > 0);
			REQUIRE_FALSE(font.getTexture());
			std::cout << fmt::format("vertical method={} face={} first_us={:.3f}\n", (method == FontMethod::Bitmap ? "Bitmap" : "MSDF"),
				(face == Typeface::Regular ? "M+" : "Noto"), elapsed);
			Measure("vertical-region", text.size(), [&] { return label.region().h; }, 32);
			Measure("vertical-resolve", text.size(), [&]
			{
				return font.getResolvedGlyphs(text, { .direction = ReadingDirection::TopToBottom }).size();
			});
			Measure("vertical-construct", text.size(), [&] { return font(ReadingDirection::TopToBottom, text).resolvedGlyphs().size(); });
		}
	}

	// A run with no repeated glyphs exposes the overhead when every metrics lookup misses.
	const Font cjk{ FontMethod::Bitmap, FontSize, Typeface::CJK_Regular_JP };
	String distinct;
	for (char32 ch = U'一'; ch < (U'一' + 4096); ++ch)
	{
		distinct.push_back(ch);
	}
	Measure("vertical-distinct", distinct.size(), [&] { return cjk(ReadingDirection::TopToBottom, distinct).resolvedGlyphs().size(); });
}

TEST_CASE("TextRendering.updates_benchmark", "[.benchmark]")
{
	const Font font{ FontSize, Typeface::Regular };
	REQUIRE(font);
	const String text = Repeat(Dialogue, 65536);
	const auto label = font(text);
	const RectF box{ 0, 0, 400, 112 };
	REQUIRE(label.fits(box).region.w > 0);

	// Same total input. Only one 256-character paragraph is visible or edited at a time.
	const auto paragraph = [&](size_t i) { return StringView{ text }.substr(i * 256, 256); };
	Measure("256-paragraphs", text.size(), [&]
	{
		size_t glyphs = 0;
		for (size_t i = 0; i < 256; ++i)
		{
			glyphs += font.getResolvedGlyphs(paragraph(i)).size();
		}
		return glyphs;
	});

	RectF resized = box;
	size_t index = 0;
	Measure("width-change", text.size(), [&]
	{
		resized.w = (resized.w == 400) ? 320 : 400;
		return label.fits(resized).region.w;
	});
	Measure("scroll-one-paragraph", 256, [&]
	{
		return font(String{ paragraph((index++) % 256) }).fits(box).region.w;
	});

	String edit = text;
	Measure("edit-whole", text.size(), [&]
	{
		edit[32768] = (edit[32768] == U'山') ? U'川' : U'山';
		return font.getResolvedGlyphs(edit).size();
	});
	Measure("edit-one-paragraph", 256, [&]
	{
		edit[32768] = (edit[32768] == U'山') ? U'川' : U'山';
		return font.getResolvedGlyphs(StringView{ edit }.substr(32768, 256)).size();
	});

	// Re-shape every growing prefix vs. resolving once before a typewriter effect.
	const auto prefix = StringView{ text }.substr(0, 1024);
	Measure("reveal-all-prefixes", prefix.size(), [&]
	{
		size_t count = 0;
		for (size_t i = 1; i <= prefix.size(); ++i)
		{
			count += font.getResolvedGlyphs(prefix.substr(0, i)).size();
		}
		return count;
	});
	Measure("reveal-once", prefix.size(), [&] { return font.getResolvedGlyphs(prefix).size(); });

	const RenderTexture output{ Size{ 800, 600 }, Palette::Black };
	REQUIRE(output);
	const ScopedRenderTarget2D target{ output };
	Measure("change-color", text.size(), [&]
	{
		return label.draw(box, ColorF{ 1.0, ((index++ % 2) ? 0.5 : 1.0) }).region.w;
	});
	CPrint log;
	log.init();
	const auto line = Repeat(Dialogue, 24);
	for (size_t i = 0; i < 8; ++i)
	{
		log.writeln(line);
	}
	Measure("print-8-lines", line.size() * 8, [&] { log.draw(); return 1; });
	Graphics2D::Flush();
}

TEST_CASE("TextRendering.print_benchmark", "[.benchmark]")
{
	const auto config = Scene::GetConfig();
	const ScopeExit restore{ [&] { Scene::Configure(config); } };
	Scene::Configure(SceneConfig::Fixed({ 800, 600 }));
	const RenderTexture output{ Scene::Size(), Palette::Black };
	REQUIRE(output);
	const ScopedRenderTarget2D target{ output };
	CPrint log;
	log.init();

	// Keep formatting outside the timed clear, writes and draw submission.
	const auto measure = [&](const char* name, const String& line, const size_t changed, const size_t count = 8)
	{
		String alternate = line;
		alternate.back() = U'い';
		bool toggle = false;
		Measure(name, line.size() * count, [&]
		{
			toggle = (not toggle);
			log.clear();
			for (size_t i = 0; i < count; ++i)
			{
				log.writeln(((i < changed) && toggle) ? alternate : line);
			}
			log.draw();
			return count;
		});
		Graphics2D::Flush();
	};
	const String shortLine = Repeat(Dialogue, 24);
	measure("print-clear-same", shortLine, 0);
	Measure("print-redraw", shortLine.size() * 8, [&] { log.draw(); return 1; });
	measure("print-clear-one", shortLine, 1);
	measure("print-clear-all", shortLine, 8);
	measure("print-clear-wrapped", String(60, U'あ'), 8);
	measure("print-burst", U"received a message", 0, 10000);

	// Restore the same long, open message before each timed append.
	const String prefix(65536, U'あ');
	Samples samples;
	for (auto& time : samples)
	{
		log.clear();
		log.write(prefix);
		log.draw();
		const auto start = Clock::now();
		log.write(U"い");
		log.draw();
		time = MicrosecondsF{ Clock::now() - start }.count();
	}
	Report("print-append", prefix.size(), samples);

	output.clear(Palette::Black);
	log.draw();
	Image pixels;
	REQUIRE(output.readAsImage(pixels));
	REQUIRE(std::ranges::any_of(pixels, [](Color pixel) { return (pixel != Palette::Black); }));
}

TEST_CASE("TextRendering.font_resources_benchmark", "[.benchmark]")
{
	constexpr char32 home = U'\U000F02DC';
	REQUIRE(Icon::HasGlyph(home));
	Measure("mdi-index", 1, [&] { return Icon::GetGlyphIndex(home); }, 4096);
	Measure("mdi-bitmap", 1, [&] { return Icon::CreateImage(home, 32).pixelCount(); }, 128);
	Measure("mdi-msdf", 1, [&] { return Icon::CreateMSDFImage(home, 32).pixelCount(); }, 8);

	const String text = Repeat(Dialogue, 256);
	const Font regular{ FontMethod::Bitmap, FontSize, Typeface::CJK_Regular_JP };
	const Font bold{ FontMethod::Bitmap, FontSize, Typeface::CJK_Regular_JP, FontOptions{ .bold = true } };
	Measure("regular-line", text.size(), [&] { return TextLine{ regular, text }.width(); }, 8);
	Measure("bold-line", text.size(), [&] { return TextLine{ bold, text }.width(); }, 8);
	const Font emoji{ FontMethod::Bitmap, FontSize, Typeface::ColorEmoji };
	Measure("font-emoji-bitmap", 1, [&] { return emoji.generateBitmapGlyph(U'🍎').image.pixelCount(); }, 8);
}

TEST_CASE("TextRendering.emoji_benchmark", "[.benchmark]")
{
	constexpr StringView apple = U"🍎";
	constexpr StringView astronaut = U"👩🏽‍🚀";
	constexpr size_t ShortCount = 8;
	constexpr StringView icons[]{
		apple, U"😀", astronaut, U"🇯🇵", U"⚽", U"🔥", U"🌴", U"👍🏽",
		U"🐈", U"🌈", U"🐧", U"🍕", U"🚲", U"🌻", U"🎨", U"💡",
		U"💻", U"🦊", U"🍣", U"🎉", U"🧑‍🚒", U"🇺🇦", U"🍉", U"🚀",
		U"☕", U"🐬", U"🎸", U"🍩", U"🎈", U"🗻", U"🥑", U"🚗"
	};
	for (const auto icon : icons)
	{
		REQUIRE(Emoji::HasGlyph(icon));
	}

	size_t i = 0;
	Measure("emoji-index", 1, [&] { return Emoji::GetGlyphIndex(apple); }, 4096);
	Measure("emoji-index-zwj", 1, [&] { return Emoji::GetGlyphIndex(astronaut); }, 4096);
	Measure("emoji-index-mixed", 1, [&] { return Emoji::GetGlyphIndex(icons[i++ % ShortCount]); }, 4096);

	const auto countPixels = [](const Array<Image>& images)
	{
		size_t pixels = 0;
		for (const auto& image : images)
		{
			pixels += image.pixelCount();
		}
		return pixels;
	};

	for (const int32 size : { 32, Emoji::DefaultSize, 512 })
	{
		std::cout << "emoji size=" << size << '\n';
		const size_t batch = ((size <= Emoji::DefaultSize) ? 8 : 1);
		Measure("emoji-color", 1, [&] { return Emoji::CreateImage(apple, size).pixelCount(); }, batch);
		Measure("emoji-silhouette", 1, [&] { return Emoji::CreateSilhouetteImage(apple, size).pixelCount(); }, batch);
		// Keep all outputs alive for both paths. Each pass ends on a different glyph from the next start.
		for (const size_t n : { ShortCount, std::size(icons) })
		{
			if ((size > Emoji::DefaultSize) && (n > ShortCount))
			{
				continue;
			}
			const auto inputs = std::span{ icons }.first(n);
			{
				const auto images = Emoji::CreateImages(inputs, size);
				REQUIRE(images.size() == n);
				for (size_t j = 0; j < n; ++j)
				{
					REQUIRE(images[j].size() == Size{ size, size });
					REQUIRE(images[j] == Emoji::CreateImage(inputs[j], size));
				}
			}
			MeasurePair(n, 1, "emoji-color-mixed", [&]
			{
				Array<Image> images(n);
				for (size_t j = 0; j < n; ++j)
				{
					images[j] = Emoji::CreateImage(inputs[j], size);
				}
				return countPixels(images);
			}, "emoji-color-batch", [&] { return countPixels(Emoji::CreateImages(inputs, size)); });
		}
	}
}

TEST_CASE("TextRendering.glyph_generation_benchmark", "[.benchmark]")
{
	const Font font{ FontMethod::Bitmap, FontSize, Typeface::CJK_Regular_JP };
	const GlyphIndex index = font.getGlyphIndex(U'語');
	REQUIRE(index != 0);
	Measure("index-char", 1, [&] { return font.getGlyphIndex(U'語'); }, 512);
	Measure("index-string", 1, [&] { return font.getGlyphIndex(U"語"); }, 128);
	Measure("bitmap-char", 1, [&] { return font.generateBitmapGlyph(U'語').image.width(); }, 32);
	Measure("bitmap-string", 1, [&] { return font.generateBitmapGlyph(U"語").image.width(); }, 32);
	Measure("bitmap-index", 1, [&] { return font.generateBitmapGlyphByGlyphIndex(index).image.width(); }, 32);
	Measure("outline-index", 1, [&] { return font.generateOutlineGlyphByGlyphIndex(index).rings.size(); }, 32);
	Measure("polygon-index", 1, [&] { return font.generatePolygonGlyphByGlyphIndex(index).polygons.size(); }, 16);
	const Font bold{ FontMethod::Bitmap, FontSize, Typeface::CJK_Regular_JP, FontOptions{ .bold = true } };
	const Font emoji{ FontMethod::Bitmap, FontSize, Typeface::ColorEmoji };
	Measure("bitmap-bold", 1, [&] { return bold.generateBitmapGlyph(U'語').image.width(); }, 16);
	Measure("bitmap-color", 1, [&] { return emoji.generateBitmapGlyph(U'😀').image.width(); }, 8);
	for (const int32 size : { 16, 40, 96, 256 })
	{
		const Font msdf{ FontMethod::MSDF, size, 2, Typeface::CJK_Regular_JP };
		std::cout << "glyph baseSize=" << size << '\n';
		Measure("msdf-simple", 1, [&] { return msdf.generateMSDFGlyph(U'A').image.width(); });
		Measure("msdf-complex", 1, [&] { return msdf.generateMSDFGlyph(U'語').image.width(); });
		msdf.setBufferThickness(8);
		Measure("msdf-padded", 1, [&] { return msdf.generateMSDFGlyph(U'語').image.width(); });
	}
	for (const StringView s : { U"AB8i@oMgjW01田語日本", U"語語語語語語語語語語語語語語語語", U"B8@i田語 B8@i田語 B8" })
	{
		std::cout << "glyph text=" << Unicode::ToUTF8(s) << '\n';
		Measure("outline-batch", s.size(), [&] { return font.generateOutlineGlyphs(s).size(); }, 8);
		Measure("polygon-batch", s.size(), [&] { return font.generatePolygonGlyphs(s).size(); }, 4);
	}
}

TEST_CASE("TextRendering.glyph_cache_benchmark", "[.benchmark]")
{
	constexpr StringView text = U"AB8i@oMgjW01田語日本";
	for (const FontMethod method : { FontMethod::Bitmap, FontMethod::MSDF })
	{
		std::cout << "glyph cache=" << ((method == FontMethod::Bitmap) ? "Bitmap" : "MSDF") << '\n';
		Samples first{}, separate{}, together{}, vertical{};
		double sum = 0;
		for (size_t i = 0; i < first.size(); ++i)
		{
			const Font a{ method, FontSize, Typeface::CJK_Regular_JP };
			const Font b{ method, FontSize, Typeface::CJK_Regular_JP };
			first[i] = MeasureBatch([&] { return a.getGlyph(U'A').width; }, 1, sum);
			separate[i] = MeasureBatch([&]
			{
				double width = 0;
				for (const auto ch : text.substr(1))
				{
					width += a.getGlyph(ch).width;
				}
				return width;
			}, 1, sum);
			together[i] = MeasureBatch([&] { return b.getGlyphs(text).size(); }, 1, sum);
			const auto glyphs = b.getGlyphs(text);
			vertical[i] = MeasureBatch([&]
			{
				double height = 0;
				for (const auto& glyph : glyphs)
				{
					height += b.getGlyphByGlyphIndex(glyph.glyphIndex, ReadingDirection::TopToBottom).height;
				}
				return height;
			}, 1, sum);
		}
		REQUIRE(sum > 0);
		Report("cache-first", 1, first);
		Report("cache-incremental", (text.size() - 1), separate);
		Report("cache-batch", text.size(), together);
		Report("cache-to-vertical", text.size(), vertical);

		const Font font{ method, FontSize, Typeface::CJK_Regular_JP };
		const auto index = font.getGlyphIndex(U'語');
		Measure("cache-hit-index", 1, [&] { return font.getGlyphByGlyphIndex(index).width; }, 512);
		Measure("cache-hit-batch", text.size(), [&] { return font.getGlyphs(text).size(); }, 64);
	}
}

TEST_CASE("TextRendering.glyph_mesh_benchmark", "[.benchmark]")
{
	const Font font{ FontMethod::Bitmap, FontSize, Typeface::CJK_Regular_JP };
	const auto index = font.getGlyphIndex(U'語');
	const auto source = font.generatePolygonGlyphByGlyphIndex(index);
	const auto mesh = source.toMeshGlyph(8);
	REQUIRE_FALSE(mesh.mesh.isEmpty());
	std::cout << "glyph mesh vertices=" << mesh.mesh.vertices.size() << " triangles=" << mesh.mesh.indices.size() << '\n';
	Measure("mesh-index", 1, [&] { return font.generateMeshGlyphByGlyphIndex(index, 8).mesh.vertices.size(); }, 16);
	Measure("mesh-from-polygon", 1, [&] { return source.toMeshGlyph(8).mesh.vertices.size(); }, 16);
	for (const StringView s : { U"AB8i@oMgjW01田語日本", U"語語語語語語語語語語語語語語語語", U"B8@i田語 B8@i田語 B8" })
	{
		std::cout << "glyph text=" << Unicode::ToUTF8(s) << '\n';
		Measure("mesh-batch", s.size(), [&] { return font.generateMeshGlyphs(s, 8).size(); }, 4);
	}
}
