# include <Siv3D.hpp>
# include "Bakery.hpp"
# include "Cafe.hpp"
# include "Chalkboard.hpp"
# include "Combat.hpp"
# include "Departures.hpp"
# include "Messages.hpp"
# include "Whale.hpp"

namespace
{
	constexpr int32 Width = 1440;
	constexpr int32 RowHeight = 288;
	constexpr auto Vertical = ReadingDirection::TopToBottom;
	constexpr StringView Dialogue = U"「ねぇ、もうちょっと……。コーヒー、冷めちゃうよ」";
	constexpr StringView Mixed = U"第12話Ａ棟の鍵";
	constexpr StringView Inventory = U"装備を変更　鍵 ×12　HP 85/120　+5%";
	constexpr StringView Probe = U"霙霆鬪髙﨑𠮷＋";

	struct Face
	{
		String name;
		Font font;
	};

	using Sheet = Array<Face>;

	// Count code points without rendering thousands of unused kanji into the atlas.
	int32 CountKanji(const Font& font, const StringView chars)
	{
		int32 count = 0;
		for (const char32 ch : chars)
		{
			count += font.hasGlyph(ch);
		}
		return count;
	}

	JSON Measure(const Face& face, const StringView level1, const StringView level2)
	{
		const auto& font = face.font;
		if (not font) { throw Error{ U"Could not load " + face.name }; }
		JSON row = JSON::EmptyObject();
		row[U"name"] = face.name;
		row[U"face"] = font.properties().postscriptName;
		row[U"first"] = CountKanji(font, level1);
		row[U"second"] = CountKanji(font, level2);
		row[U"vertical"] = font.properties().hasVertical;

		// Check substitutions separately from vertical advances and actual placement.
		String unchanged;
		for (const char32 ch : StringView{ U"「」、。ー…ぇょっ" })
		{
			const auto index = font.getGlyphIndex(ch, Vertical);
			if (not index) { throw Error{ U"Missing vertical glyph in " + face.name }; }
			if (index == font.getGlyphIndex(ch)) { unchanged << ch; }
		}
		row[U"unchanged"] = unchanged;

		// A vertical substitution can still put the three dots side by side.
		const auto dots = font.generateOutlineGlyph(U'…', CloseRing::No, Vertical);
		if (dots.rings.empty() || (dots.width == dots.height))
		{
			throw Error{ U"Check the vertical ellipsis in " + face.name };
		}
		row[U"verticalDots"] = (dots.height > dots.width);

		String missing;
		for (const char32 ch : Probe)
		{
			if (not font.hasGlyph(ch)) { missing << ch; }
		}
		row[U"missing"] = missing;
		for (const auto& sample : { Dialogue, Mixed, Inventory })
		{
			for (const auto direction : { ReadingDirection::LeftToRight, Vertical })
			{
				const auto glyphs = font.getResolvedGlyphs(sample, { .direction = direction }, EnableFontFallback::No);
				if (glyphs.empty() || glyphs.any([](const ResolvedGlyph& g) { return (g.glyphIndex == GlyphIndexNotdef); }))
				{
					throw Error{ U"Check sample coverage in " + face.name + U": " + sample };
				}
			}
		}
		return row;
	}

	void DrawRow(const Face& face, const Font& label)
	{
		const ColorF paper{ U"#FBF5E7" }, ink{ U"#142838" }, accent{ U"#994433" };
		Rect{ 0, 0, 574, RowHeight }.draw(paper);
		Rect{ 574, 0, 506, RowHeight }.draw(ink);
		Rect{ 1080, 0, 360, RowHeight }.draw(ColorF{ U"#DEEDE9" });
		Rect{ 0, 0, Width, 1 }.draw(ColorF{ U"#889695" });
		Rect{ 32, 20, 4, 19 }.draw(accent);
		label(face.name).draw(23, Anchor::MiddleLeft, 48, 29, accent);

		const auto& font = face.font;
		font(U"月夜の喫茶店").draw(64, Anchor::MiddleLeft, 28, 99, ink);
		font(U"「ねぇ、もうちょっと……。").draw(26, Anchor::MiddleLeft, 22, 165, ink);
		font(U"コーヒー、冷めちゃうよ」").draw(26, Anchor::MiddleLeft, 48, 203, ink);
		font(Inventory).draw(16, Anchor::MiddleLeft, 32, 253, ink);

		auto style = TextStyle::RoundOutlineShadow(0, 5, ColorF{ U"#8B3121" }, { 0, 7 }, ColorF{ U"#8B3121" });
		style.characterSpacing = 4;
		font(U"逆転勝利！").drawAt(style, 68, 827, 70, ColorF{ U"#FFDF85" });
		font(U"まだまだっ！").drawAt(44, 827, 151, paper);
		font(Inventory).draw(20, Anchor::MiddleLeft, 606, 213, ColorF{ U"#90E4D6" });
		font(Inventory).draw(16, Anchor::MiddleLeft, 606, 253, paper);

		font(Vertical, U"月夜の喫茶店").drawAt(36, 1386, 144, ink);
		const auto result = font(Vertical, Dialogue).draw(RectF{ 1148, 16, 192, 256 },
			{ .size = 26, .wrap = TextWrap::JapaneseStrict, .lineGap = 3 }, ink);
		const auto mixed = font(Vertical, Mixed).drawAt(24, 1118, 144, accent);
		if ((not result.fits()) || (mixed.h > RowHeight))
		{
			throw Error{ U"Vertical text does not fit: " + face.name };
		}
	}

	void DrawStory(const Face& face, const Font& label)
	{
		DrawCafe();
		const auto& font = face.font;
		const ColorF cream{ U"#FFEDD0" }, ink{ U"#091422" }, gold{ U"#EFC585" };
		font(Vertical, U"雨の喫茶店").drawAt(38, 64, 130, cream);
		const auto name = label(face.name);
		name.region(17, Anchor::MiddleRight, 690, 31).stretched(12, 5).rounded(4).draw(ink.withAlpha(0.85));
		name.draw(17, Anchor::MiddleRight, 690, 31, gold);

		RoundRect{ 18, 263, 684, 123, 8 }.draw(ink.withAlpha(0.93)).drawFrame(1, gold.withAlpha(0.65));
		font(U"雨がやむまで、ここにいて。").drawAt(32, 360, 300, cream);
		RoundRect{ 127, 333, 221, 38, 4 }.draw(gold);
		label(U"もう少し待つ").drawAt(18, 238, 352, ink);
		RoundRect{ 372, 333, 221, 38, 4 }.drawFrame(1, gold);
		label(U"傘を貸す").drawAt(18, 482, 352, cream);
	}

	void DrawFallback(const Font& base, const Font& alternate, const Font& label)
	{
		const Font mixed{ FontMethod::MSDF, 64, 12, Typeface::Black };
		if (not mixed.addFallback(alternate)) { throw Error{ U"Cannot add fallback" }; }
		const String text = U"霙の降る夜";
		const auto primary = mixed.getResolvedGlyphs(text, {}, EnableFontFallback::No);
		const auto resolved = mixed.getResolvedGlyphs(text);
		if ((primary.size() != text.size()) || (resolved.size() != text.size()))
		{
			throw Error{ U"Recheck the bundled fonts for 霙" };
		}
		for (size_t i = 0; i < text.size(); ++i)
		{
			if (((primary[i].glyphIndex == GlyphIndexNotdef) != (i == 0))
				|| (resolved[i].glyphIndex == GlyphIndexNotdef) || (resolved[i].fontIndex != (i == 0 ? 1u : 0u)))
			{
				throw Error{ U"Expected only 霙 to use the fallback" };
			}
		}

		const auto panel = [&](int32 x, const Font& face, StringView title)
		{
			Rect{ x, 0, 480, 172 }.draw(ColorF{ U"#142838" });
			RectF{ x + 48, 60, face(U"霙").region(76).w, 88 }.draw(ColorF{ U"#84402F" });
			label(title).draw(18, Anchor::MiddleLeft, x + 48, 30, ColorF{ U"#FFDF85" });
			face(text).draw(76, Anchor::MiddleLeft, x + 48, 104);
		};
		panel(0, base, U"M+ 1p Black のみ");
		panel(480, mixed, U"先頭だけ Noto で補う");
		panel(960, alternate, U"すべて Noto で組む");
	}

	void DrawExample(const String& name, const HashTable<String, Face>& cast, const Sheet& bundled, const Font& label)
	{
		if (name == U"cafe")
		{
			int32 i = 0;
			for (const auto face : { U"Shippori Mincho SemiBold", U"Klee One SemiBold", U"Zen Maru Gothic Bold", U"DotGothic16" })
			{
				const ScopedViewport2D viewport{ (i % 2) * 720, (i / 2) * 400, 720, 400 };
				DrawStory(cast.at(face), label);
				++i;
			}
		}
		else if (name == U"combat")
		{
			DrawCombat(cast.at(U"Yuji Syuku").font, cast.at(U"Dela Gothic One").font, cast.at(U"Reggae One").font);
		}
		else if (name == U"fallback") { DrawFallback(bundled[2].font, bundled[3].font, label); }
		else if (name == U"departures") { DrawDepartures(cast.at(U"WDXL Lubrifont JP N").font, label); }
		else if (name == U"whale") { DrawWhale(cast.at(U"Zen Old Mincho Medium").font); }
		else if (name == U"chalkboard") { DrawChalkboard(cast.at(U"Yusei Magic").font); }
		else if (name == U"bakery")
		{
			DrawBakery(cast.at(U"M PLUS Rounded 1c Medium").font, cast.at(U"M PLUS Rounded 1c Bold").font,
				cast.at(U"M PLUS Rounded 1c ExtraBold").font);
		}
		else if (name == U"messages")
		{
			DrawMessages(cast.at(U"LINE Seed JP Regular").font, cast.at(U"LINE Seed JP Bold").font);
		}
		else { throw Error{ U"Unknown scene: " + name }; }
	}
}

void Main()
{
	const auto& args = System::GetCommandLineArgs();
	if (args.size() != 2) { throw Error{ U"Run generate.py --japanese" }; }
	const JSON input = JSON::Load(args[1], AllowExceptions::Yes);
	const String first = input[U"first"].getString(), second = input[U"second"].getString();
	const Font label{ FontMethod::MSDF, 32, Typeface::Medium };
	Array<Sheet> sheets;
	sheets.push_back(Sheet{
		{ U"M+ 1p Regular", Font{ FontMethod::MSDF, 64, 12, Typeface::Regular } },
		{ U"M+ 1p Bold", Font{ FontMethod::MSDF, 64, 12, Typeface::Bold } },
		{ U"M+ 1p Black", Font{ FontMethod::MSDF, 64, 12, Typeface::Black } },
		{ U"Noto Sans CJK JP Medium", Font{ FontMethod::MSDF, 64, 12, Typeface::CJK_Regular_JP } },
	});
	HashTable<String, Face> cast;
	for (const auto& page : input[U"pages"].arrayView())
	{
		Sheet sheet;
		for (const auto& src : page.arrayView())
		{
			const Font font{ FontMethod::MSDF, 64, 12, src[U"path"].getString() };
			sheet.push_back({ src[U"name"].getString(), font });
			// The scene may use several weights from one family.
			if (not cast.emplace(sheet.back().name, sheet.back()).second)
			{
				throw Error{ U"Duplicate face: " + sheet.back().name };
			}
		}
		sheets.push_back(std::move(sheet));
	}

	JSON report = JSON::EmptyArray();
	for (const auto& sheet : sheets)
	{
		for (const auto& face : sheet)
		{
			report.push_back(Measure(face, first, second));
		}
	}
	if (not report.save(U"coverage.json")) { throw Error{ U"Cannot save measurements" }; }

	Window::Resize(960, 768);
	const JSON scenes = input[U"scenes"];
	size_t page = 0;
	while (System::Update())
	{
		if (page < sheets.size())
		{
			const auto& sheet = sheets[page];
			Scene::Configure(SceneConfig::Fixed({ Width, RowHeight * static_cast<int32>(sheet.size()) }));
			int32 y = 0;
			for (const auto& face : sheet)
			{
				const ScopedViewport2D viewport{ 0, y, Width, RowHeight };
				DrawRow(face, label);
				y += RowHeight;
			}
		}
		else if (page < (sheets.size() + scenes.size()))
		{
			const auto scene = scenes[page - sheets.size()];
			Scene::Configure(SceneConfig::Fixed({ Width, scene[U"height"].get<int32>() }));
			DrawExample(scene[U"name"].getString(), cast, sheets[0], label);
		}
		else { break; }
		++page;
	}
}
