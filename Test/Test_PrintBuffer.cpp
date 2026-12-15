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

namespace
{
	Image RenderPrint()
	{
		const RenderTexture canvas{ Size{ 160, 96 }, Palette::Black };
		const ScopedRenderTarget2D target{ canvas };
		SIV3D_ENGINE(Print)->draw();
		Image image;
		REQUIRE(canvas.readAsImage(image));
		return image;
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
	const ScopeExit clear{ [] { ClearPrint(); } };
	auto source = (Print << U"");
	auto owner = std::move(source);
	CHECK_FALSE(source.formatData);
	REQUIRE(owner.formatData);
	CHECK(owner.formatData->string.isEmpty());
}
