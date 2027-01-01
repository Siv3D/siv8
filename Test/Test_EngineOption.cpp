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
# include <Siv3D/EngineOption/EngineOptions.hpp>

TEST_CASE("EngineOption.defaults")
{
	const EngineOptions options;
	CHECK(options.d3d11Driver == EngineOption::D3D11Driver::Hardware);
	CHECK(options.framePacing == EngineOption::FramePacing::Smooth);
}

TEST_CASE("EngineOption.each_setting_is_independent")
{
	const EngineOptions previous = Internal::GetEngineOptions();
	const ScopeExit restore{ [previous]
	{
		Internal::SetEngineOption(previous.d3d11Driver);
		Internal::SetEngineOption(previous.framePacing);
	} };

	Internal::SetEngineOption(EngineOption::D3D11Driver::Hardware);
	Internal::SetEngineOption(EngineOption::FramePacing::LowLatency);
	const auto lowLatency = Internal::GetEngineOptions();
	CHECK(lowLatency.framePacing == EngineOption::FramePacing::LowLatency);
	CHECK(lowLatency.d3d11Driver == EngineOption::D3D11Driver::Hardware);

	Internal::SetEngineOption(EngineOption::D3D11Driver::WARP);
	const auto warp = Internal::GetEngineOptions();
	CHECK(warp.framePacing == EngineOption::FramePacing::LowLatency);
	CHECK(warp.d3d11Driver == EngineOption::D3D11Driver::WARP);

	Internal::SetEngineOption(EngineOption::FramePacing::Smooth);
	const auto smooth = Internal::GetEngineOptions();
	CHECK(smooth.framePacing == EngineOption::FramePacing::Smooth);
	CHECK(smooth.d3d11Driver == EngineOption::D3D11Driver::WARP);
}
