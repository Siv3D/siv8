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
# include "Types.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	BC7Preset
	//
	////////////////////////////////////////////////////////////////

	/// @brief BC7 圧縮のプリセット
	/// @remark 同じ画像サイズとミップマップ数では、どちらのプリセットでも出力サイズは同じです。
	enum class BC7Preset : uint8
	{
		/// @brief エンコード速度を優先します。
		PreferSpeed,

		/// @brief 画質を優先し、特に輝度の差を小さくするように圧縮します。
		PreferQuality,
	};
}
