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

/// @file RandomPoint.hpp
/// @brief X 座標と Y 座標を独立に一様に選び、整数座標の点を返します。
/// @details 乱数エンジンを省略すると、現在のスレッドの既定の乱数エンジンを使います。

# pragma once
# include "Common.hpp"
# include "PointsAndVectors.hpp"
# include "2DShapes.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	RandomPoint
	//
	////////////////////////////////////////////////////////////////

	/// @brief X 座標と Y 座標の範囲を指定して、ランダムな点を返します。
	/// @param xMinMax X 座標の { 最小値, 最大値 }
	/// @param yMinMax Y 座標の { 最小値, 最大値 }
	/// @pre 各範囲で最小値 ≤ 最大値としてください。
	/// @return 各範囲の両端を含めて選んだ点。最小値と最大値が等しい座標はその値に固定されます。
	[[nodiscard]]
	Point RandomPoint(const std::pair<int32, int32> xMinMax, const std::pair<int32, int32> yMinMax);

	/// @brief X 座標と Y 座標の範囲を指定して、ランダムな点を返します。
	/// @param xMinMax X 座標の { 最小値, 最大値 }
	/// @param yMinMax Y 座標の { 最小値, 最大値 }
	/// @param urbg 使用する乱数エンジン
	/// @pre 各範囲で最小値 ≤ 最大値としてください。
	/// @return 各範囲の両端を含めて選んだ点。最小値と最大値が等しい座標はその値に固定されます。
	[[nodiscard]]
	Point RandomPoint(const std::pair<int32, int32> xMinMax, const std::pair<int32, int32> yMinMax, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 長方形内の整数座標から 1 点を一様に選びます。
	/// @param rect 幅と高さがともに正の長方形
	/// @pre `rect.x + rect.w` と `rect.y + rect.h` が `int32` で表せること。
	/// @return X 座標が `[rect.x, rect.x + rect.w)`、Y 座標が `[rect.y, rect.y + rect.h)` の点
	/// @par 使用例
	/// 長方形の幅と高さを渡す場合と、各座標の最大値を渡す場合で、選ばれる点の範囲が異なります。
	/// @code
	/// const Point pixel = RandomPoint(Rect{ 0, 0, 800, 600 }); // X は 0 ～ 799、Y は 0 ～ 599
	/// const Point grid = RandomPoint(800, 600);               // X は 0 ～ 800、Y は 0 ～ 600
	/// @endcode
	[[nodiscard]]
	Point RandomPoint(const Rect& rect);

	/// @brief 長方形内の整数座標から 1 点を一様に選びます。
	/// @param rect 幅と高さがともに正の長方形
	/// @param urbg 使用する乱数エンジン
	/// @pre `rect.x + rect.w` と `rect.y + rect.h` が `int32` で表せること。
	/// @return X 座標が `[rect.x, rect.x + rect.w)`、Y 座標が `[rect.y, rect.y + rect.h)` の点
	[[nodiscard]]
	Point RandomPoint(const Rect& rect, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 各座標の最大値を指定して、ランダムな点を返します。
	/// @param xMax X 座標の最大値（0 以上）
	/// @param yMax Y 座標の最大値（0 以上）
	/// @return X 座標が `[0, xMax]`、Y 座標が `[0, yMax]` の点
	[[nodiscard]]
	Point RandomPoint(int32 xMax, int32 yMax);

	/// @brief 各座標の最大値を指定して、ランダムな点を返します。
	/// @param xMax X 座標の最大値（0 以上）
	/// @param yMax Y 座標の最大値（0 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return X 座標が `[0, xMax]`、Y 座標が `[0, yMax]` の点
	[[nodiscard]]
	Point RandomPoint(int32 xMax, int32 yMax, Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/RandomPoint.ipp"
