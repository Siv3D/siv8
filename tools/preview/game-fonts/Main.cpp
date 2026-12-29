# include <Siv3D.hpp>
# include "Dive.hpp"
# include "Rally.hpp"
# include "Rhythm.hpp"
# include "Storybook.hpp"

namespace
{
	constexpr int32 Width = 1440;
	constexpr int32 RowHeight = 154;

	struct Specimen
	{
		String name;
		Font font;
	};

	using Sheet = Array<Specimen>;

	Array<Sheet> LoadSheets(const JSON& pages)
	{
		Array<Sheet> sheets;
		sheets.push_back(Sheet{
			{ U"Changa One Italic", Font{ FontMethod::MSDF, 64, 12, Typeface::ChangaOne_Italic } },
			{ U"Oxanium ExtraBold", Font{ FontMethod::MSDF, 64, 12, Typeface::Oxanium_ExtraBold } },
			{ U"M+ 1p Black", Font{ FontMethod::MSDF, 64, 12, Typeface::Black } },
		});

		for (const auto& page : pages.arrayView())
		{
			Sheet sheet;
			for (const auto& row : page.arrayView())
			{
				const String name = row[U"name"].getString();
				const String style = row[U"style"].getString();
				const Font font{ FontMethod::MSDF, 64, 12, row[U"path"].getString(), FontOptions{ .styleName = style } };
				if ((not font) || ((not style.empty()) && (font.styleName() != style)))
				{
					throw Error{ U"Could not load the requested font style: " + name };
				}
				sheet.push_back({ name, font });
			}
			sheets.push_back(std::move(sheet));
		}
		return sheets;
	}

	void DrawExample(const String& name, const HashTable<String, Font>& fonts)
	{
		if (name == U"rhythm")
		{
			DrawRhythm(fonts.at(U"Changa One Italic"), fonts.at(U"Oxanium ExtraBold"));
		}
		else if (name == U"rally")
		{
			DrawRally(fonts.at(U"Racing Sans One"), fonts.at(U"Chivo Black Italic"));
		}
		else if (name == U"dive")
		{
			DrawDive(fonts.at(U"Jersey 10"));
		}
		else if (name == U"storybook")
		{
			const Font menu{ FontMethod::MSDF, 64, 12, Typeface::Bold };
			DrawStorybook(fonts.at(U"Ruslan Display"), menu);
		}
		else { throw Error{ U"Unknown scene: " + name }; }
	}

	void DrawRow(const Font& label, const Specimen& specimen)
	{
		const ColorF mint{ U"#6BF4CF" }, ink{ U"#201132" };
		Rect{ 0, 0, Width, RowHeight }.draw(ColorF{ U"#121C2D" });
		Rect{ 900, 0, 540, RowHeight }.draw(ColorF{ U"#543359" });
		Rect{ 0, 0, Width, 1 }.draw(ColorF{ U"#344358" });
		label(specimen.name).drawBase(26, 36, mint);

		const Font& font = specimen.font;
		font(U"PERFECT!").drawBase(46, 24, 92);
		font(U"Stage 03").drawBase(23, 26, 130, ColorF{ U"#C6D3EF" });
		font(U"0123456789").drawBase(44, 425, 65);
		font(U"01:23.45").drawBase(29, 425, 116, mint);
		font(U"89.5%").drawBase(24, 699, 116, ColorF{ U"#FFC54A" });

		const auto style = TextStyle::RoundOutlineShadow(0, 6.5, ink, { 0, 8.5 }, ink);
		for (const bool heal : { false, true })
		{
			const Transformer2D pose{ Mat3x2::Rotate(heal ? 0 : -9_deg).translated(heal ? 1294 : 1030, 74) };
			const TextEffect::VerticalGradient fill{ Palette::White, heal ? ColorF{ U"#31F9A7" } : ColorF{ U"#FFBF24" }, 0.45, 0.67 };
			font(heal ? U"+394" : U"476").drawAt(style, (heal ? 68.0 : 78.0), Vec2{ 0, 0 }, fill);
		}
	}
}

void Main()
{
	const auto& args = System::GetCommandLineArgs();
	if (args.size() != 2)
	{
		throw Error{ U"Run generate.py to prepare the font list." };
	}

	Window::Resize(936, 880);
	const Font label{ 21, Typeface::Bold };
	if (not label) { throw Error{ U"Missing label font: M+ 1p Bold" }; }
	const JSON input = JSON::Load(args[1], AllowExceptions::Yes);
	const auto sheets = LoadSheets(input[U"pages"]);
	const JSON scenes = input[U"scenes"];
	HashTable<String, Font> fonts;
	for (const auto& sheet : sheets)
	{
		for (const auto& specimen : sheet)
		{
			if (not specimen.font) { throw Error{ U"Missing font: " + specimen.name }; }
			if (not fonts.emplace(specimen.name, specimen.font).second)
			{
				throw Error{ U"Duplicate face: " + specimen.name };
			}
		}
	}
	size_t page = 0;
	while (System::Update())
	{
		if (page >= sheets.size())
		{
			if ((page - sheets.size()) >= scenes.size()) { break; }
			const auto scene = scenes[page++ - sheets.size()];
			Scene::Configure(SceneConfig::Fixed({ Width, scene[U"height"].get<int32>() }));
			DrawExample(scene[U"name"].getString(), fonts);
			continue;
		}
		const auto& sheet = sheets[page++];
		Scene::Configure(SceneConfig::Fixed({ Width, RowHeight * static_cast<int32>(sheet.size()) }));

		int32 y = 0;
		for (const auto& specimen : sheet)
		{
			const ScopedViewport2D viewport{ 0, y, Width, RowHeight };
			DrawRow(label, specimen);
			y += RowHeight;
		}
	}
}
