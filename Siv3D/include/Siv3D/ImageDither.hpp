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
	//	ImageDither
	//
	////////////////////////////////////////////////////////////////

	/// @brief 画像の減色時に使うディザリング方式
	enum class ImageDither : uint8
	{
		/// @brief 最も近い色に置き換えます。均一な塗りを保ちたい場合に適しています。
		None_,

		/// @brief 処理範囲の左上を基準に、規則的なパターンで色を混ぜます。
		Ordered,

		/// @brief 周囲の画素に誤差を分配します。写真やグラデーションに適しています。
		FloydSteinberg,
	};
}
