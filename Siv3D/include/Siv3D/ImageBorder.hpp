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
	/// @brief 画像またはビューの外側の画素の扱い
	enum class ImageBorder : uint8
	{
		/// @brief 透明な黒
		Transparent,

		/// @brief 端の画素を延長
		Clamp,

		/// @brief 画像を繰り返す
		Repeat,

		/// @brief 端の画素も重ねて反転を繰り返す（ABC → ABCCBA…）
		Mirror,
	};
}
