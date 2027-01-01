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

namespace s3d
{
	inline constexpr GlowQuality GlowQuality::Fast{ 0.5, MSAASampleCount::NoMSAA, false };
	inline constexpr GlowQuality GlowQuality::Balanced{};
	inline constexpr GlowQuality GlowQuality::High{ 1.0, MSAASampleCount::X4MSAA, false };
}
