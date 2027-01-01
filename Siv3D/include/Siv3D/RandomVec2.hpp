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

/// @file RandomVec2.hpp
/// @brief ランダムな向きの 2 次元ベクトルや、図形内の位置を生成します。
/// @details
/// 乱数エンジンを省略すると、現在のスレッドの既定の乱数エンジンを使います。
/// 指定した乱数エンジンはコピーせずに使います。
///
/// 図形の内部から位置を選ぶときは、同じ面積の領域を同じ確率で選びます。
/// 座標、長さ、半径には有限値を指定し、座標差や図形の各端の座標が `double` の有限値に収まるようにしてください。
/// 四角形では面積の計算も `double` の有限範囲に収めてください。
/// 丸め誤差により、ベクトルの長さや図形の境界上の位置にわずかなずれが生じることがあります。

# pragma once
# include <utility>
# include "Common.hpp"
# include "PointsAndVectors.hpp"
# include "Random.hpp"
# include "2DShapes.hpp"
# include "DiscreteDistribution.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	RandomUnitVec2
	//
	////////////////////////////////////////////////////////////////

	/// @brief ランダムな向きの単位ベクトルを返します。
	/// @return 全方向に均等に分布する、長さ 1 のベクトル
	/// @remark `RandomVec2(1.0)` と同じです。
	[[nodiscard]]
	Vec2 RandomUnitVec2();

	/// @brief ランダムな向きの単位ベクトルを返します。
	/// @param urbg 使用する乱数エンジン
	/// @return 全方向に均等に分布する、長さ 1 のベクトル
	/// @remark `RandomVec2(1.0, urbg)` と同じです。
	[[nodiscard]]
	Vec2 RandomUnitVec2(Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomVec2
	//
	////////////////////////////////////////////////////////////////

	/// @brief 長さを指定して、ランダムな向きのベクトルを返します。
	/// @param length ベクトルの長さ（0 以上）
	/// @return 全方向に均等に分布する、指定した長さのベクトル。length が 0 の場合はゼロベクトル
	[[nodiscard]]
	Vec2 RandomVec2(double length);

	/// @brief 長さを指定して、ランダムな向きのベクトルを返します。
	/// @param length ベクトルの長さ（0 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return 全方向に均等に分布する、指定した長さのベクトル。length が 0 の場合はゼロベクトル
	[[nodiscard]]
	Vec2 RandomVec2(double length, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 各成分の範囲を指定して、ランダムなベクトルを返します。
	/// @param xMinMax X 成分の { 最小値, 上限値 }
	/// @param yMinMax Y 成分の { 最小値, 上限値 }
	/// @pre 各範囲の幅（上限値 − 最小値）は 0 以上とし、`double` の有限値に収めてください。
	/// @return 各成分をそれぞれの範囲から独立に、一様に選んだベクトル。
	/// 最小値を含み、上限値は含みません。両者が等しい成分は、その値に固定されます。
	[[nodiscard]]
	Vec2 RandomVec2(const std::pair<double, double>& xMinMax, const std::pair<double, double>& yMinMax);

	/// @brief 各成分の範囲を指定して、ランダムなベクトルを返します。
	/// @param xMinMax X 成分の { 最小値, 上限値 }
	/// @param yMinMax Y 成分の { 最小値, 上限値 }
	/// @param urbg 使用する乱数エンジン
	/// @pre 各範囲の幅（上限値 − 最小値）は 0 以上とし、`double` の有限値に収めてください。
	/// @return 各成分をそれぞれの範囲から独立に、一様に選んだベクトル。
	/// 最小値を含み、上限値は含みません。両者が等しい成分は、その値に固定されます。
	[[nodiscard]]
	Vec2 RandomVec2(const std::pair<double, double>& xMinMax, const std::pair<double, double>& yMinMax, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 各成分の上限を指定して、ランダムなベクトルを返します。
	/// @param xMax X 成分の上限値（0 以上の有限値）
	/// @param yMax Y 成分の上限値（0 以上の有限値）
	/// @return 各成分を 0 以上、指定した上限未満から独立に、一様に選んだベクトル。上限が 0 の成分は 0
	[[nodiscard]]
	Vec2 RandomVec2(double xMax, double yMax);

	/// @brief 各成分の上限を指定して、ランダムなベクトルを返します。
	/// @param xMax X 成分の上限値（0 以上の有限値）
	/// @param yMax Y 成分の上限値（0 以上の有限値）
	/// @param urbg 使用する乱数エンジン
	/// @return 各成分を 0 以上、指定した上限未満から独立に、一様に選んだベクトル。上限が 0 の成分は 0
	[[nodiscard]]
	Vec2 RandomVec2(double xMax, double yMax, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 線分上の位置を一様に選びます。
	/// @param line 対象の線分
	/// @return 両端を含む線分上の位置。長さが 0 の場合は始点
	[[nodiscard]]
	Vec2 RandomVec2(const Line& line);

	/// @brief 線分上の位置を一様に選びます。
	/// @param line 対象の線分
	/// @param urbg 使用する乱数エンジン
	/// @return 両端を含む線分上の位置。長さが 0 の場合は始点
	[[nodiscard]]
	Vec2 RandomVec2(const Line& line, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 円の内部からランダムな位置を返します。
	/// @param circle 対象の円（半径は 0 以上）
	/// @return 円の内部に均等に分布する位置。半径が 0 の場合は中心
	/// @par 使用例
	/// 円周上の位置を選ぶには、半径と同じ長さのベクトルを中心に加えます。
	/// @code
	/// const Circle circle{ 400, 300, 100 };
	/// const Vec2 inside = RandomVec2(circle);
	/// const Vec2 onEdge = circle.center + RandomVec2(circle.r);
	/// @endcode
	[[nodiscard]]
	Vec2 RandomVec2(const Circle& circle);

	/// @brief 円の内部からランダムな位置を返します。
	/// @param circle 対象の円（半径は 0 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return 円の内部に均等に分布する位置。半径が 0 の場合は中心
	[[nodiscard]]
	Vec2 RandomVec2(const Circle& circle, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 長方形の内部からランダムな位置を返します。
	/// @param rect 対象の長方形（幅と高さは 0 以上）
	/// @return 左端と上端を含み、右端と下端を含まない長方形に均等に分布する位置。
	/// 幅が 0 の場合は X 座標が `rect.x`、高さが 0 の場合は Y 座標が `rect.y` に固定されます。
	[[nodiscard]]
	Vec2 RandomVec2(const RectF& rect);

	/// @brief 長方形の内部からランダムな位置を返します。
	/// @param rect 対象の長方形（幅と高さは 0 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return 左端と上端を含み、右端と下端を含まない長方形に均等に分布する位置。
	/// 幅が 0 の場合は X 座標が `rect.x`、高さが 0 の場合は Y 座標が `rect.y` に固定されます。
	[[nodiscard]]
	Vec2 RandomVec2(const RectF& rect, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 三角形の内部からランダムな位置を返します。
	/// @param triangle 対象の三角形
	/// @return 三角形の内部に均等に分布する位置。面積が 0 の場合は線分上の一様分布を保証しません。
	[[nodiscard]]
	Vec2 RandomVec2(const Triangle& triangle);

	/// @brief 三角形の内部からランダムな位置を返します。
	/// @param triangle 対象の三角形
	/// @param urbg 使用する乱数エンジン
	/// @return 三角形の内部に均等に分布する位置。面積が 0 の場合は線分上の一様分布を保証しません。
	[[nodiscard]]
	Vec2 RandomVec2(const Triangle& triangle, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 凸四角形の内部からランダムな位置を返します。
	/// @param quad 境界に沿って頂点を並べた凸四角形
	/// @return 四角形の内部に均等に分布する位置。面積が 0 の場合は `quad.p0`
	[[nodiscard]]
	Vec2 RandomVec2(const Quad& quad);

	/// @brief 凸四角形の内部からランダムな位置を返します。
	/// @param quad 境界に沿って頂点を並べた凸四角形
	/// @param urbg 使用する乱数エンジン
	/// @return 四角形の内部に均等に分布する位置。面積が 0 の場合は `quad.p0`
	[[nodiscard]]
	Vec2 RandomVec2(const Quad& quad, Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomVec2InsideUnitCircle
	//
	////////////////////////////////////////////////////////////////

	/// @brief 原点を中心とする半径 1 の円の内部からランダムな位置を返します。
	/// @return 単位円の内部に均等に分布する位置
	/// @remark `RandomVec2(Circle{ 1.0 })` と同じです。
	[[nodiscard]]
	Vec2 RandomVec2InsideUnitCircle();

	/// @brief 原点を中心とする半径 1 の円の内部からランダムな位置を返します。
	/// @param urbg 使用する乱数エンジン
	/// @return 単位円の内部に均等に分布する位置
	/// @remark `RandomVec2(Circle{ 1.0 }, urbg)` と同じです。
	[[nodiscard]]
	Vec2 RandomVec2InsideUnitCircle(Concept::UniformRandomBitGenerator auto&& urbg);
	
	////////////////////////////////////////////////////////////////
	//
	//	RandomVec2InsideAnnulus
	//
	////////////////////////////////////////////////////////////////

	/// @brief 原点を中心とする 2 つの円の間（環状領域）からランダムな位置を返します。
	/// @param innerRadius 内側の円の半径（0 以上）
	/// @param outerRadius 外側の円の半径（innerRadius 以上）
	/// @pre 各半径の 2 乗が `double` の有限値に収まること。
	/// @return 環状領域の内部に均等に分布する位置。
	/// 両半径が等しい場合はその円周上に均等に分布する位置、両方 0 の場合は原点を返します。
	[[nodiscard]]
	Vec2 RandomVec2InsideAnnulus(double innerRadius, double outerRadius);

	/// @brief 原点を中心とする 2 つの円の間（環状領域）からランダムな位置を返します。
	/// @param innerRadius 内側の円の半径（0 以上）
	/// @param outerRadius 外側の円の半径（innerRadius 以上）
	/// @param urbg 使用する乱数エンジン
	/// @pre 各半径の 2 乗が `double` の有限値に収まること。
	/// @return 環状領域の内部に均等に分布する位置。
	/// 両半径が等しい場合はその円周上に均等に分布する位置、両方 0 の場合は原点を返します。
	[[nodiscard]]
	Vec2 RandomVec2InsideAnnulus(double innerRadius, double outerRadius, Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/RandomVec2.ipp"
