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
# include <Siv3D/Types.hpp>

namespace s3d::detail
{
	enum class AudioReadStatus : uint8
	{
		Data,
		End,
		Error,
	};

	// End でも出力先の先頭 frames 個は有効。Error では今回の出力全体を破棄し、再オープンが必要。
	struct AudioReadResult
	{
		size_t frames;
		AudioReadStatus status;
	};
}
