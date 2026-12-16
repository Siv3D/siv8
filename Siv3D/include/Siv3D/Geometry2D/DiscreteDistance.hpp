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
# include "../LineString.hpp"

namespace s3d
{
	namespace Geometry2D
	{
		//////////////////////////////////////////////////
		//
		//	DiscreteFrechetDistance
		//
		//////////////////////////////////////////////////

		/// @brief 2 つの折れ線間の離散 Fréchet 距離を計算します。
		/// @param a 折れ線
		/// @param b もう一方の折れ線
		/// @return `a` と `b` の離散 Fréchet 距離。どちらか一方が空の場合は正の無限大
		/// @remark 各折れ線の頂点を順番どおりに対応付けたときの距離です。線分内部の点は評価対象に含まれません。
		/// @remark 折れ線の進行方向および頂点の順序が結果に影響します。
		[[nodiscard]]
		double DiscreteFrechetDistance(const LineString& a, const LineString& b);

		//////////////////////////////////////////////////
		//
		//	DiscreteHausdorffDistance
		//
		//////////////////////////////////////////////////

		/// @brief 折れ線 `a` から折れ線 `b` への片方向の離散 Hausdorff 距離を計算します。
		/// @param a 比較元の折れ線
		/// @param b 比較先の折れ線
		/// @return `a` の各頂点から `b` の最も近い頂点までの距離の最大値。どちらか一方が空の場合は正の無限大
		/// @remark 引数を入れ替えると結果が変わる場合があります。線分内部の点と頂点の通過順序は評価対象に含まれません。
		[[nodiscard]]
		double DiscreteHausdorffDistance(const LineString& a, const LineString& b);
	}
}
