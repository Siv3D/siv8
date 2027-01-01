//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/Print/IPrint.hpp"
# include <iostream>
# include <sstream>

namespace
{
	struct CaptureFormattedText
	{
		String& text;

		friend void Formatter(FormatData& data, const CaptureFormattedText& capture)
		{
			capture.text = data.string;
		}
	};

	Image RenderPrint()
	{
		const RenderTexture canvas{ Size{ 160, 96 }, Palette::Black };
		const ScopedRenderTarget2D target{ canvas };
		SIV3D_ENGINE(Print)->draw();
		Image image;
		REQUIRE(canvas.readAsImage(image));
		return image;
	}

	std::string CaptureMovedOutput(std::ostream& stream, const auto& output)
	{
		std::ostringstream capture;
		auto* previous = stream.rdbuf(capture.rdbuf());
		const ScopeExit restore{ [&] { stream.rdbuf(previous); } };
		{
			auto source = (output << 42);
			auto owner = std::move(source);
			owner << U" + " << 1;
		}
		{
			auto source = (output << U"");
			auto owner = std::move(source);
		}
		return capture.str();
	}
}

TEST_CASE("PrintBuffer.move_and_chain")
{
	ClearPrint();
	const ScopeExit clear{ [] { ClearPrint(); } };
	Print.writeln(U"42 + 1");
	const Image expected = RenderPrint();
	REQUIRE(std::ranges::any_of(expected, [](Color c) { return (c != Palette::Black); }));

	ClearPrint();
	{
		auto source = (Print << 42);
		auto owner = std::move(source);
		owner << U" + " << 1;
	}
	CHECK(RenderPrint() == expected);
}

TEST_CASE("PrintBuffer.empty_string")
{
	ClearPrint();
	const ScopeExit clear{ [] { ClearPrint(); } };
	Print.writeln(U"AB");
	const Image expected = RenderPrint();

	ClearPrint();
	Print.write(U"A");
	{
		auto source = (Print << U"");
		auto owner = std::move(source);
	}
	Print << String{ U"B" };
	CHECK(RenderPrint() == expected);
}

TEST_CASE("ConsoleBuffer.move_and_chain")
{
	Console.open();
	CHECK(CaptureMovedOutput(std::cout, Console) == "42 + 1\n\n");
}

TEST_CASE("LoggerBuffer.move_and_chain")
{
	// Windows sends logs directly to the debugger, so inspect the text before output.
	String text;
	auto source = (Logger << 42);
	auto owner = std::move(source);
	owner << U" + " << 1 << CaptureFormattedText{ text };
	CHECK(text == U"42 + 1");
}

# if SIV3D_PLATFORM(MACOS) || SIV3D_PLATFORM(LINUX)
TEST_CASE("LoggerBuffer.output")
{
	const auto level = Logger.getOutputLevel();
	const ScopeExit restore{ [level] { Logger.setOutputLevel(level); } };
	Logger.setOutputLevel(LogLevel::App);
	const auto output = CaptureMovedOutput(std::clog, Logger);
	CHECK(std::ranges::count(output, '\n') == 2);
	CHECK(output.contains("[log] 42 + 1\n"));
	CHECK(output.ends_with("[log] \n"));
}
# endif
