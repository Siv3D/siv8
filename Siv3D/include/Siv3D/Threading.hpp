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
	namespace Threading
	{
		////////////////////////////////////////////////////////////////
		//
		//	GetConcurrency
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同時に実行できるスレッド数の目安を返します。
		/// @return ハードウェアがサポートする並列スレッド数。取得できない場合は 1
		[[nodiscard]]
		size_t GetConcurrency() noexcept;
	}
}
