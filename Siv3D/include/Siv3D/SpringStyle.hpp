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
	/// @brief 線分や距離ジョイントに描くばねの形状
	/// @remark 巻き数を保ったまま接続点間の距離に合わせて巻きの間隔を変えます。
	/// @see Line::drawSpring(), P2DistanceJoint::drawSpring()
	struct SpringStyle
	{
		/// @brief 巻き数。1 巻きは山と谷の 1 組です。上限は 64 で、0 以下では直線になります。
		int32 turns = 6;

		/// @brief 山と谷の中心線どうしの幅。0 以下では直線になります。
		double width = 16.0;

		/// @brief 両端にそれぞれ設ける直線部分の長さ。線分では 0 以下で省略できます。ピンがある場合は中心からの長さです。
		/// @remark 直線部分を描くときは、ピンを除いて線幅の半分以上を確保します。
		double leadLength = 8.0;
	};
}
