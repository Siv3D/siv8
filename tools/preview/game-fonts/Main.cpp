# include <Siv3D.hpp>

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

	Array<Sheet> LoadSheets(FilePathView path)
	{
		Array<Sheet> sheets;
		sheets.push_back(Sheet{
			{ U"Changa One Italic", Font{ FontMethod::MSDF, 64, 12, Typeface::ChangaOne_Italic } },
			{ U"Oxanium ExtraBold", Font{ FontMethod::MSDF, 64, 12, Typeface::Oxanium_ExtraBold } },
			{ U"M+ 1p Black", Font{ FontMethod::MSDF, 64, 12, Typeface::Black } },
		});

		const JSON pages = JSON::Load(path, AllowExceptions::Yes);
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
	const auto sheets = LoadSheets(args[1]);
	size_t page = 0;
	while (System::Update())
	{
		if (page == sheets.size()) { break; }
		const auto& sheet = sheets[page++];
		Scene::Configure(SceneConfig::Fixed({ Width, RowHeight * static_cast<int32>(sheet.size()) }));

		int32 y = 0;
		for (const auto& specimen : sheet)
		{
			if (not specimen.font) { throw Error{ U"Missing font: " + specimen.name }; }
			const ScopedViewport2D viewport{ 0, y, Width, RowHeight };
			DrawRow(label, specimen);
			y += RowHeight;
		}
	}
}
