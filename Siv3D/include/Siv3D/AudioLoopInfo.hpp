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
# include "Common.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	AudioLoopInfo
	//
	////////////////////////////////////////////////////////////////

	/// @brief 音声に記録されたループ区間 [begin, end)。単位は再生速度や出力レートに依存しない原音のフレームです。
	struct AudioLoopInfo
	{
		/// @brief ループの先頭フレーム
		uint64 begin = 0;

		/// @brief ループに含めない終端フレーム
		uint64 end = 0;

		friend constexpr bool operator ==(const AudioLoopInfo&, const AudioLoopInfo&) = default;
	};
}
