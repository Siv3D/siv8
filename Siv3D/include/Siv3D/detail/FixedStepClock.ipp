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

# include "../Step.hpp"

namespace s3d
{
	constexpr auto FixedStepFrame::begin() const noexcept
	{
		return step(count).begin();
	}

	constexpr auto FixedStepFrame::end() const noexcept
	{
		return step(count).end();
	}
}
