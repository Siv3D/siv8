//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# pragma once
# include "Siv3DTest.hpp"

# if SIV3D_PLATFORM(WINDOWS)
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer/D3D11/CRenderer_D3D11.hpp>

namespace s3d::Test
{
	// Mixed tests keep checking public behavior on every renderer.
	[[nodiscard]]
	inline CRenderer_D3D11* GetD3D11Renderer() noexcept
	{
		return dynamic_cast<CRenderer_D3D11*>(SIV3D_ENGINE(Renderer));
	}

	// Only for cases that require the running renderer's native resources.
	[[nodiscard]]
	inline CRenderer_D3D11* RequireD3D11Renderer()
	{
		auto* renderer = GetD3D11Renderer();
		if (not renderer)
		{
			SKIP("Requires an active D3D11 renderer");
		}
		return renderer;
	}
}
# endif
