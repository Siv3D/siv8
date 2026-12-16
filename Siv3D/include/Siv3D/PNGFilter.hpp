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
# include <ThirdParty/EnumBitmask/EnumBitmask.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	PNGFilter
	//
	////////////////////////////////////////////////////////////////

	/// @brief PNG で圧縮前に使う可逆フィルタの候補
	/// @remark 複数の候補を `|` で組み合わせると、行ごとにフィルタを選びます。
	enum class PNGFilter : int32
	{
		/// @brief 差分を取らずに圧縮します。
		None_	= 0x08,

		/// @brief 左の画素との差分を使います。
		Sub		= 0x10,

		/// @brief 上の画素との差分を使います。
		Up		= 0x20,

		/// @brief 左と上の画素の平均値との差分を使います。
		Avg		= 0x40,

		/// @brief 左、上、左上の画素から選んだ予測値との差分を使います。
		Paeth	= 0x80,

		/// @brief 計算量の少ない 3 種類を候補にします。
		Fast	= (None_ | Sub | Up),

		/// @brief 全 5 種類を候補にします。
		All		= (Fast | Avg | Paeth),

		/// @brief Image の PNG 保存で既定の候補を使います。
		Default	= Fast,
	};
	DEFINE_BITMASK_OPERATORS(PNGFilter);
}
