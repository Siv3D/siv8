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
# include "../2DShapes.hpp"
# include <variant>

namespace s3d
{
	/// @brief 線分を中心線とするカプセル
	/// @remark 両端の半円の中心を線分の端点に置きます。中心線は長さ 0 なら円になり、それ以外では 0.5 cm を超える長さが必要です。
	struct P2Capsule
	{
		/// @brief 中心線（cm）
		Line line{ 0, 0, 0, 0 };

		/// @brief 半径（cm）。正の値を指定します。
		double r = 50.0;
	};

	/// @brief 重なり検索および形状キャストに使える単一の凸形状
	/// @remark 四角形は凸である必要があります。線分に厚さはありません。
	using P2QueryShape = std::variant<Circle, RectF, RoundRect, P2Capsule, Line, Triangle, Quad>;
}
