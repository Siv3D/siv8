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
	//	WindowStyle
	//
	////////////////////////////////////////////////////////////////

	/// @brief ウィンドウスタイル
	enum class WindowStyle : uint8
	{
		/// @brief サイズ変更できない枠付きのウィンドウ
		Fixed,

		/// @brief サイズ変更できる枠付きのウィンドウ
		Sizable,

		/// @brief 枠の無いウィンドウ
		Frameless,
	};
}
