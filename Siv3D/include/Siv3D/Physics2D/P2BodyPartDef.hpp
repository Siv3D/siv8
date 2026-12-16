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
	/// @brief 物体の一括生成時に指定する部品 1 個分の形状と設定
	/// @remark 多角形には P2PreparedShape を使用します。重なった部品の質量はそれぞれ加算されます。
	/// @remark 例えば本体と足元のセンサーをまとめて作ると、`player.shape(1)` でセンサーを参照できます。
	/// @code
	/// P2World world;
	/// auto player = world.createBody({ .type = P2Dynamic, .pos = { 400, 100 }, .lockRotation = true },
	/// {
	///     { RectF{ -16, -24, 32, 48 } },
	///     { RectF{ -12, 22, 24, 6 }, { .isSensor = true } },
	/// });
	/// P2SensorTracker feet{ player.shape(1) };
	/// @endcode
	/// @see P2World::createBody(), P2BodyRef::isGrounded()
	struct P2BodyPartDef
	{
		/// @brief 物体の原点を基準にした局所座標の形状（cm）
		std::variant<Circle, RectF, RoundRect, P2Capsule, Line, Triangle, Quad, P2PreparedShape, P2Chain> geometry;

		/// @brief 密度、材質、センサー、通知などの設定
		P2ShapeDef shape{};
	};
}
