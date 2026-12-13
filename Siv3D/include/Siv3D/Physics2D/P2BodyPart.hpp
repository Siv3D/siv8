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
# include "P2ShapeDef.hpp"
# include "P2Geometry.hpp"
# include "P2PreparedShape.hpp"
# include "P2Chain.hpp"

namespace s3d
{
	/// @brief 一括生成する物体の 1 つの部品
	/// @remark 多角形には P2PreparedShape を使用します。重なった部品の質量はそれぞれ加算されます。
	struct P2BodyPart
	{
		/// @brief 物体の原点を基準にした局所座標の形状（cm）
		std::variant<Circle, RectF, RoundRect, P2Capsule, Line, Triangle, Quad, P2PreparedShape, P2Chain> geometry;

		/// @brief 密度、材質、センサー、通知などの設定
		P2ShapeDef shape{};
	};
}
