//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Print/CPrint.hpp>
# include <latch>
# include <thread>

namespace
{
	struct RestoreScene
	{
		const SceneConfig config = Scene::GetConfig();

		~RestoreScene()
		{
			Scene::Configure(config);
		}
	};

	Image Render(ISiv3DPrint& log)
	{
		const RenderTexture canvas{ Scene::Size(), Palette::Black };
		const ScopedRenderTarget2D target{ canvas };
		log.draw();
		Image pixels;
		REQUIRE(canvas.readAsImage(pixels));
		return pixels;
	}
}

TEST_CASE("Print.retained_lines_and_reflow")
{
	const RestoreScene restore;
	constexpr Size narrow{ 69, 240 }, wide{ 114, 240 };
	Scene::Configure(SceneConfig::Fixed(narrow));
	CPrint log;
	log.write(U"あ");
	log.draw(); // Pending text survives until the font is initialized.
	log.init();
	const Image initial = Render(log);
	REQUIRE(std::ranges::any_of(initial, [](const Color c) { return (c != Palette::Black); }));
	log.write(U"い、う\r");
	CHECK(Render(log) != initial); // The CR and LF arrive in different frames.
	log.write(U"\n\n");
	log.writeln(U"終");
	const Image wrapped = Render(log);
	CHECK(wrapped != initial);
	CHECK(Render(log) == wrapped);

	Scene::Configure(SceneConfig::Fixed(wide));
	const Image unwrapped = Render(log);
	Scene::Configure(SceneConfig::Fixed(narrow));
	CHECK(Render(log) == wrapped);

	// At 45 px the comma must stay with the preceding character.
	log.clear();
	log.writeln(U"あ\nい、\nう\n\n終");
	CHECK(Render(log) == wrapped);
	Scene::Configure(SceneConfig::Fixed(wide));
	// Start the first message as a single line, then narrow the scene.
	log.clear();
	log.writeln(U"あい、う\r\n\r\n終");
	CHECK(Render(log) == unwrapped);
	Scene::Configure(SceneConfig::Fixed(narrow));
	CHECK(Render(log) == wrapped);
	log.clear();
	CHECK(std::ranges::all_of(Render(log), [](const Color c) { return (c == Palette::Black); }));
}

TEST_CASE("Print.replace_frame")
{
	const RestoreScene restore;
	Scene::Configure(SceneConfig::Fixed({ 180, 160 }));
	CPrint log;
	log.init();
	const auto frame = [&](const StringView text)
	{
		log.clear();
		log.writeln(text);
		return Render(log);
	};

	const Image shortFrame = frame(U"Status\n42");
	const Image original = frame(U"Status\n42\nReady");
	REQUIRE(original != shortFrame);
	CHECK(frame(U"Status\n42\nReady") == original);
	CHECK(frame(U"Status\n43\nReady") != original);

	log.clear();
	log.write(U"Sta");
	log.writeln(U"");
	log.writeln(U"tus");
	log.writeln(U"42");
	log.write(U"Ready");
	CHECK(Render(log) == original);

	log.write(U"pending");
	log.clear();
	log.writeln(U"discard");
	log.clear();
	log.writeln(U"Status");
	log.write(U"42");
	CHECK(Render(log) == shortFrame);

	// An implicit newline must not consume a CR at the end of the preceding text.
	log.clear();
	log.writeln(U"A\r");
	log.writeln(U"B");
	const Image separate = Render(log);
	CHECK(frame(U"A\n\nB") == separate);
	CHECK(frame(U"A\r\nB") != separate);
}

TEST_CASE("Print.append_after_overflow")
{
	const RestoreScene restore;
	const Font font{ FontMethod::MSDF, 18, Typeface::CJK_Regular_JP };
	REQUIRE(font);
	const int32 width = static_cast<int32>(TextLine{ font, U"ああああ" }.width());
	const int32 height = static_cast<int32>(2 * font.height());
	Scene::Configure(SceneConfig::Fixed({ width + 2 * CPrint::TextPadding, height + 2 * CPrint::TextPadding }));

	CPrint log;
	log.init();
	log.writeln(U"古い行");
	const String longText(1024, U'あ');
	log.write(longText);
	const Image before = Render(log);
	log.write(U"いいいい");
	const Image after = Render(log);
	REQUIRE(before != after);
	log.write(U"う");
	CHECK(Render(log) != after);
	log.writeln(U"えおか");
	const Image continued = Render(log);
	log.clear();
	log.writeln(U"いいいい\nうえおか");
	CHECK(Render(log) == continued);

	log.clear();
	for (size_t i = 0; i < 4096; ++i)
	{
		log.writeln(U"old");
	}
	log.writeln(U"ああああ");
	log.writeln(U"いいいい");
	CHECK(Render(log) == after);
	log.write(U"old\nolder\nいいいい\nうえおか");
	CHECK(Render(log) == continued);
}

TEST_CASE("Print.concurrent_writers")
{
	const RestoreScene restore;
	Scene::Configure(SceneConfig::Fixed({ 160, 180 }));
	const ScopeExit clear{ [] { ClearPrint(); } };
	auto& log = *SIV3D_ENGINE(Print);
	ClearPrint();
	Print.writeln(U"first\nA1\nsecond\nB2");
	const Image ab = Render(log);
	ClearPrint();
	Print.writeln(U"second\nB2\nfirst\nA1");
	const Image ba = Render(log);
	REQUIRE(ab != ba);

	// Either order is valid, but a single output must stay together across the draw.
	ClearPrint();
	std::latch start{ 3 };
	std::jthread first{ [&] { start.arrive_and_wait(); Print << U"first\nA" << 1; } };
	std::jthread second{ [&] { start.arrive_and_wait(); Print(U"second\nB", 2); } };
	start.arrive_and_wait();
	const Image during = Render(log);
	first.join();
	second.join();
	const Image output = Render(log);
	REQUIRE(((output == ab) || (output == ba)));
	if ((during != output) && std::ranges::any_of(during, [](const Color c) { return (c != Palette::Black); }))
	{
		ClearPrint();
		Print.writeln((output == ab) ? U"first\nA1" : U"second\nB2");
		CHECK(during == Render(log));
	}

	Print.write(U"pending");
	std::jthread worker{ [] { ClearPrint(); Print.write(U"first\nA1\n"); } };
	worker.join();
	Print.writeln(U"second\nB2");
	CHECK(Render(log) == ab);
}

TEST_CASE("Print.color_emoji")
{
	if (not Font::IsAvailable(Typeface::ColorEmoji))
	{
		return;
	}
	const RestoreScene restore;
	Scene::Configure(SceneConfig::Fixed({ 128, 96 }));
	CPrint log;
	log.init();
	log.writeln(U"A\U0001F600B");
	const Image pixels = Render(log);
	CHECK(std::ranges::any_of(pixels, [](const Color c) { return (c.r > 180) && (c.g > 100) && (c.b < 100); }));
}

TEST_CASE("Print.skip_hidden_glyphs")
{
	const Font latin{ FontMethod::MSDF, 18, Typeface::ChangaOne_Italic };
	const Font japanese{ FontMethod::MSDF, 18, Typeface::CJK_Regular_JP };
	REQUIRE(latin.addFallback(japanese));
	const TextLayout layout{ latin, U"あ\nA" };
	REQUIRE(layout.lines().size() == 2);
	REQUIRE(layout.runs().size() == 2);
	REQUIRE(layout.runs().front().font == japanese);

	// Print passes only the visible lines, with run and glyph indices still relative to the full layout.
	const auto visible = std::span{ layout.lines() }.subspan(1);
	const Vec2 pos{ 0, (visible.front().ascender - visible.front().baseline.y) };
	const RenderTexture canvas{ Size{ 64, 64 }, Palette::Black };
	const ScopedRenderTarget2D target{ canvas };
	REQUIRE(SIV3D_ENGINE(Font)->drawTextLines(layout.runs(), layout.glyphs(), visible, pos, Palette::White));
	CHECK(latin.getTexture());
	CHECK_FALSE(japanese.getTexture());
}
