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
# include <span>
# include <Siv3D/PointsAndVectors.hpp>

namespace s3d
{
	namespace Geometry2D
	{
		////////////////////////////////////////////////////////////////
		//
		//	PoleOfInaccessibility
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の内部で境界から最も遠い点（到達不能極）を近似します。
		/// @param points 自己交差のない多角形の外周。末尾で先頭の頂点を繰り返してもかまいません。
		/// @param precision 境界までの距離の許容誤差。座標と同じ単位で、0 以下の場合は 0.1 を使います。
		/// @return 到達不能極の候補の 1 つ。空の場合は (0, 0)、幅または高さが 0 の場合は外接矩形の左上、その他の面積が 0 の場合は先頭の頂点
		/// @remark 精度は点の座標に対する保証ではありません。細い領域では許容誤差によって境界上の点を返すことがあります。
		[[nodiscard]]
		Vec2 PoleOfInaccessibility(std::span<const Vec2> points, double precision = 0.1);
	}
}
