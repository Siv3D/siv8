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

# pragma once
# include <Siv3D/EngineOption.hpp>

namespace s3d
{
	struct EngineOptions
	{
		EngineOption::D3D11Driver d3d11Driver	= EngineOption::D3D11Driver::Hardware;

		EngineOption::FramePacing framePacing	= EngineOption::FramePacing::Smooth;
	};

	namespace Internal
	{
		[[nodiscard]]
		EngineOptions GetEngineOptions() noexcept;
	}
}
