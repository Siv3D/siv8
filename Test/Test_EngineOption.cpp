//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("EngineOption.defaults")
{
	const EngineOptions options;
	CHECK(options.d3d11Driver == EngineOption::D3D11Driver::Hardware);
	CHECK(options.framePacing == EngineOption::FramePacing::LowLatency);
}

TEST_CASE("EngineOption.each_setting_is_independent")
{
	const EngineOptions previous = g_engineOptions;
	const ScopeExit restore{ [&] { g_engineOptions = previous; } };

	g_engineOptions = {};
	Internal::SetEngineOption(EngineOption::FramePacing::Smooth);
	CHECK(g_engineOptions.framePacing == EngineOption::FramePacing::Smooth);
	CHECK(g_engineOptions.d3d11Driver == EngineOption::D3D11Driver::Hardware);

	Internal::SetEngineOption(EngineOption::D3D11Driver::WARP);
	CHECK(g_engineOptions.framePacing == EngineOption::FramePacing::Smooth);
	CHECK(g_engineOptions.d3d11Driver == EngineOption::D3D11Driver::WARP);

	Internal::SetEngineOption(EngineOption::FramePacing::LowLatency);
	CHECK(g_engineOptions.framePacing == EngineOption::FramePacing::LowLatency);
	CHECK(g_engineOptions.d3d11Driver == EngineOption::D3D11Driver::WARP);
}
