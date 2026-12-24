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
# include "../IAnimatedImageDecoder.hpp"
# include <Siv3D/ImageInfo.hpp>
# include <Siv3D/Optional.hpp>

namespace s3d::detail
{
	[[nodiscard]]
	std::unique_ptr<IAnimatedImageDecoder> MakeAnimatedWebPDecoder(std::unique_ptr<IReader> reader,
		const uint8 (&header)[12], const AnimatedImageDecodeOptions& options, AnimationDecodeMode mode);

	[[nodiscard]]
	Optional<ImageInfo> GetAnimatedWebPImageInfo(const IReader& reader);
}
