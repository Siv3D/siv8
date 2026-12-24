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
# include "../../Siv3D/ImageFormat/IAnimatedImageDecoder.hpp"
# include <span>

namespace s3d::detail
{
	[[nodiscard]]
	std::unique_ptr<IAnimatedImageDecoder> MakeWuffsAnimatedDecoder(std::unique_ptr<IReader> reader,
		std::span<const uint8> header, const AnimatedImageDecodeOptions& options, AnimationDecodeMode mode);

	[[nodiscard]]
	Image DecodeFirstGIFFrame(
		std::unique_ptr<IReader> reader,
		PremultiplyAlpha premultiplyAlpha);
}
