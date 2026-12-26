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

# include "EngineOptions.hpp"

namespace s3d
{
	namespace
	{
		// 他の翻訳単位で SIV3D_SET() が実行される前に既定値を確定する。
		constinit EngineOptions g_engineOptions;
	}

	namespace Internal
	{
		EngineOptions GetEngineOptions() noexcept
		{
			return g_engineOptions;
		}

		int32 SetEngineOption(const EngineOption::D3D11Driver value) noexcept
		{
			g_engineOptions.d3d11Driver = value;
			return 0;
		}

		int32 SetEngineOption(const EngineOption::FramePacing value) noexcept
		{
			g_engineOptions.framePacing = value;
			return 0;
		}
	}
}
