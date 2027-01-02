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
# include "Common.hpp"
# include "FunctionRef.hpp"
# include "LineStyle.hpp"
# include "PointsAndVectors.hpp"
# include "Stroke.hpp"

namespace s3d
{
	/// @brief 三次ベジェ曲線
	/// 4 点（開始点 p0、制御点 p1, p2、終了点 p3）で定義される三次ベジェ曲線です。
	/// パラメータ t（0.0～1.0）に対して曲線上の座標・導関数（接線 / 法線 / 曲率）・長さ・分割などを提供します。
	/// @pre 適応分割や描画に使う制御点、`targetError`、線幅や矢じりの寸法には有限の値を使い、計算途中の値も double の範囲に収めてください。
	/// draw 系の関数では変換も有限で、描画座標と線幅が float の範囲に収まる必要があります。
	struct Bezier3
	{
		/// @brief 座標型
		using position_type = Vec2;

		/// @brief 要素型
		using value_type = position_type::value_type;

		/// @brief 開始点
		position_type p0;

		/// @brief 制御点 1
		position_type p1;

		/// @brief 制御点 2
		position_type p2;

		/// @brief 終了点
		position_type p3;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Bezier3() = default;

		/// @brief 4 点から三次ベジェ曲線を作成します。
		/// @param _p0 開始点
		/// @param _p1 制御点 1
		/// @param _p2 制御点 2
		/// @param _p3 終了点
		[[nodiscard]]
		constexpr Bezier3(const position_type& _p0, const position_type& _p1, const position_type& _p2, const position_type& _p3) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withP0
		//
		////////////////////////////////////////////////////////////////

		/// @brief 開始点 p0 を変更した新しい曲線を返します。
		/// @param _x 開始点の X 座標
		/// @param _y 開始点の Y 座標
		/// @return p0 を変更した新しい三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withP0(value_type _x, value_type _y) const noexcept;

		/// @brief 開始点 p0 を変更した新しい曲線を返します。
		/// @param _p0 開始点
		/// @return p0 を変更した新しい三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withP0(position_type _p0) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withP1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 制御点 p1 を変更した新しい曲線を返します。
		/// @param _x 制御点の X 座標
		/// @param _y 制御点の Y 座標
		/// @return p1 を変更した新しい三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withP1(value_type _x, value_type _y) const noexcept;

		/// @brief 制御点 p1 を変更した新しい曲線を返します。
		/// @param _p1 制御点
		/// @return p1 を変更した新しい三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withP1(position_type _p1) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withP2
		//
		////////////////////////////////////////////////////////////////

		/// @brief 制御点 p2 を変更した新しい曲線を返します。
		/// @param _x 制御点の X 座標
		/// @param _y 制御点の Y 座標
		/// @return p2 を変更した新しい三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withP2(value_type _x, value_type _y) const noexcept;

		/// @brief 制御点 p2 を変更した新しい曲線を返します。
		/// @param _p2 制御点
		/// @return p2 を変更した新しい三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withP2(position_type _p2) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withP3
		//
		////////////////////////////////////////////////////////////////

		/// @brief 終了点 p3 を変更した新しい曲線を返します。
		/// @param _x 終了点の X 座標
		/// @param _y 終了点の Y 座標
		/// @return p3 を変更した新しい三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withP3(value_type _x, value_type _y) const noexcept;

		/// @brief 終了点 p3 を変更した新しい曲線を返します。
		/// @param _p3 終了点
		/// @return p3 を変更した新しい三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withP3(position_type _p3) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 3 点すべてにオフセットを加えた新しい曲線を返します。
		/// @param x X 方向のオフセット
		/// @param y Y 方向のオフセット
		/// @return オフセット後の三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withOffset(value_type x, value_type y) const noexcept;

		/// @brief 3 点すべてにオフセットを加えた新しい曲線を返します。
		/// @param v オフセット
		/// @return オフセット後の三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withOffset(position_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY
		//
		////////////////////////////////////////////////////////////////

		/// @brief 3 点すべてに X 方向のオフセットを加えた新しい曲線を返します。
		/// @param x X 方向のオフセット
		/// @return オフセット後の三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withOffsetX(value_type x) const noexcept;

		/// @brief 3 点すべてに Y 方向のオフセットを加えた新しい曲線を返します。
		/// @param y Y 方向のオフセット
		/// @return オフセット後の三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 withOffsetY(value_type y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 平行移動した新しい曲線を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 移動後の三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 movedBy(value_type x, value_type y) const noexcept;

		/// @brief 平行移動した新しい曲線を返します。
		/// @param v 移動量
		/// @return 移動後の三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 movedBy(position_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線を平行移動します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return *this
		constexpr Bezier3& moveBy(value_type x, value_type y) noexcept;

		/// @brief 曲線を平行移動します。
		/// @param v 移動量
		/// @return *this
		constexpr Bezier3& moveBy(position_type v) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	controlPoints
		//
		////////////////////////////////////////////////////////////////

		/// @brief 4 点の制御点を配列で返します。
		/// @return 制御点の配列
		[[nodiscard]]
		constexpr std::array<position_type, 4> controlPoints() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	controlPointAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief インデックスで制御点を取得します。
		/// @param index 0: p0, 1: p1, 2: p2, 3: p3
		/// @return 指定した点への参照
		/// @throw std::out_of_range index が 0～3 の範囲外の場合
		[[nodiscard]]
		position_type& controlPointAtIndex(size_t index);

		/// @brief インデックスで制御点を取得します。
		/// @param index 0: p0, 1: p1, 2: p2, 3: p3
		/// @return 指定した点への参照
		/// @throw std::out_of_range index が 0～3 の範囲外の場合
		[[nodiscard]]
		const position_type& controlPointAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	pointAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief パラメータ t に対応する曲線上の座標を返します。
		/// @param t パラメータ（0.0～1.0）
		/// @return 曲線上の座標
		[[nodiscard]]
		constexpr position_type pointAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	derivativeAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief パラメータ t における 1 階導関数（速度ベクトル）を返します。
		/// @param t パラメータ（0.0～1.0）
		/// @return 1 階導関数ベクトル
		[[nodiscard]]
		constexpr Vec2 derivativeAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	secondDerivativeAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief パラメータ t における 2 階導関数（加速度ベクトル）を返します。
		/// @param t パラメータ（0.0～1.0）
		/// @return 2 階導関数ベクトル
		[[nodiscard]]
		constexpr Vec2 secondDerivativeAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	thirdDerivative
		//
		////////////////////////////////////////////////////////////////

		/// @brief 3 階導関数（ジャークベクトル）を返します。
		/// @return 3 階導関数ベクトル
		[[nodiscard]]
		constexpr Vec2 thirdDerivative() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	tangentAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正規化された接線ベクトルを返します。
		/// @param t パラメータ（0.0 ～ 1.0）
		/// @return 接線ベクトル
		[[nodiscard]]
		Vec2 tangentAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	normalAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief パラメータ t における進行方向左手の正規化法線ベクトルを返します。
		/// @param t パラメータ（0.0 ～ 1.0）
		/// @return 法線ベクトル
		[[nodiscard]]
		Vec2 normalAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	headingAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 接線方向の角度（ラジアン）を返します。
		/// @param t パラメータ（0.0 ～ 1.0）
		/// @return 角度（-π～π）
		[[nodiscard]]
		double headingAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	curvatureAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲率 κ(t) を返します（符号付き）。
		/// @param t パラメータ（0.0 ～ 1.0）
		/// @return 曲率
		[[nodiscard]]
		double curvatureAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	radiusOfCurvatureAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲率半径 ρ(t) = 1/|κ(t)| を返します。
		/// @param t パラメータ（0.0 ～ 1.0）
		/// @return 曲率半径（直線に近い場合は Inf を返すことがあります）
		[[nodiscard]]
		double radiusOfCurvatureAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	computeLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線の弧長を数値積分により計算します。
		/// @return 曲線の弧長の近似値
		[[nodiscard]]
		double computeLength() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	computeTAtDistance
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した長さになる位置のパラメータ t を計算します。
		/// @param distanceFromStart 始点から曲線に沿って測った距離（有限値）
		/// @return パラメータ t の近似値（0.0 ～ 1.0）。負の距離は 0、全長以上は 1。長さ 0 の曲線では 0。
		[[nodiscard]]
		double computeTAtDistance(double distanceFromStart) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	computePointAtDistance
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点から指定した距離にある曲線上の座標を計算します。
		/// @param distanceFromStart 始点から曲線に沿って測った距離（有限値）
		/// @return 座標の近似値。負の距離は始点、全長以上は終点。長さ 0 の曲線では始点。
		[[nodiscard]]
		position_type computePointAtDistance(double distanceFromStart) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//  computeClosestT
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した点に最も近い曲線上の位置のパラメータ t を返します。
		/// @param targetPoint 対象の点
		/// @return パラメータ t（0.0～1.0）
		[[nodiscard]]
		double computeClosestT(const position_type& targetPoint) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//  computeClosestPoint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した点に最も近い曲線上の点を返します。
		/// @param targetPoint 対象の点
		/// @return 曲線上の最近傍点
		[[nodiscard]]
		position_type computeClosestPoint(const position_type& targetPoint) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toLineString
		//
		////////////////////////////////////////////////////////////////

		/// @brief パラメータ t を等分して曲線を LineString で近似します。
		/// @param segments 分割数（最低 1）
		/// @return LineString
		[[nodiscard]]
		LineString toLineString(int32 segments = 24) const;

		////////////////////////////////////////////////////////////////
		//
		//	toLineStringAdaptive
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線を適応分割した折れ線に変換します。
		/// @param targetError 中心線と折れ線のずれの目標値。座標と同じ単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @return 始点と終点を含む折れ線。連続する同一点はまとめます。
		/// @remark 描画時の拡大・縮小は分割に反映しません。targetError は目安で、分割数の上限に達すると目標より粗くなります。
		[[nodiscard]]
		LineString toLineStringAdaptive(double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を適応分割し、既存の折れ線へ書き込みます。
		/// @param destination 結果で置き換える折れ線。確保済みの領域を再利用します。
		/// @param targetError 中心線と折れ線のずれの目標値。座標と同じ単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 品質、入力条件、端点と重複点の扱いは、値を返す overload と共通です。
		void toLineStringAdaptive(LineString& destination, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	split
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した t で曲線を 2 つに分割します（De Casteljau 法）。
		/// @param t 分割位置（0.0～1.0）
		/// @return 分割された 2 つの三次ベジェ曲線（first: [0,t], second: [t,1]）
		[[nodiscard]]
		constexpr std::pair<Bezier3, Bezier3> split(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	subcurve
		//
		////////////////////////////////////////////////////////////////

		/// @brief 区間 [t0, t1] に対応する部分曲線を返します。
		/// @param t0 開始パラメータ
		/// @param t1 終了パラメータ
		/// @return 部分曲線（t1 < t0 の場合は反転して返されます）
		[[nodiscard]]
		Bezier3 subcurve(double t0, double t1) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reverse, reversed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線の向きを反転します（p0 と p3 を入れ替え、制御点順も反転します）。
		/// @return *this
		constexpr Bezier3& reverse() noexcept;

		/// @brief 反転した新しい曲線を返します。
		/// @return 反転後の三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 reversed() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	controlPointsBoundingRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 制御点を包含する軸平行矩形（AABB）を返します。
		/// @return バウンディングボックス
		[[nodiscard]]
		constexpr RectF controlPointsBoundingRect() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	computeBoundingRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線を包含する軸平行矩形（AABB）を返します。
		/// @return バウンディングボックス
		[[nodiscard]]
		RectF computeBoundingRect() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	p0p1, p1p2, p2p3, p0p3
		//
		////////////////////////////////////////////////////////////////

		/// @brief p0 から p1 への線分を返します。
		/// @return Line{ p0, p1 }
		[[nodiscard]]
		constexpr Line p0p1() const noexcept;

		/// @brief p1 から p2 への線分を返します。
		/// @return Line{ p1, p2 }
		[[nodiscard]]
		constexpr Line p1p2() const noexcept;

		/// @brief p2 から p3 への線分を返します。
		/// @return Line{ p2, p3 }
		[[nodiscard]]
		constexpr Line p2p3() const noexcept;

		/// @brief p0 から p3 への線分を返します。
		/// @return Line{ p0, p3 }
		[[nodiscard]]
		constexpr Line p0p3() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	p1p0, p2p1, p3p2, p3p0
		//
		////////////////////////////////////////////////////////////////

		/// @brief p1 から p0 への線分を返します。
		/// @return Line{ p1, p0 }
		[[nodiscard]]
		constexpr Line p1p0() const noexcept;

		/// @brief p2 から p1 への線分を返します。
		/// @return Line{ p2, p1 }
		[[nodiscard]]
		constexpr Line p2p1() const noexcept;

		/// @brief p3 から p2 への線分を返します。
		/// @return Line{ p3, p2 }
		[[nodiscard]]
		constexpr Line p3p2() const noexcept;

		/// @brief p3 から p0 への線分を返します。
		/// @return Line{ p3, p0 }
		[[nodiscard]]
		constexpr Line p3p0() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	computeInflectionTs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 反曲点（inflection）候補の t を返します。
		/// @remark 0～1 の範囲にある解のみ返します。存在しない場合は空配列。
		/// @return 反曲点候補の t の配列
		[[nodiscard]]
		Array<double> computeInflectionTs() const;

		////////////////////////////////////////////////////////////////
		//
		//	lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の三次ベジェ曲線との線形補間を計算します。
		/// @param other 別の三次ベジェ曲線
		/// @param f 補間係数
		/// @return 線形補間された三次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier3 lerp(const Bezier3& other, double f) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	approximatedBezier2
		//
		////////////////////////////////////////////////////////////////

		/// @brief この三次ベジェ曲線を近似する二次ベジェ曲線を返します。
		/// @return 近似された二次ベジェ曲線
		[[nodiscard]]
		constexpr Bezier2 approximatedBezier2() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hash
		//
		////////////////////////////////////////////////////////////////

		/// @brief ハッシュ値を返します。
		/// @return ハッシュ値
		[[nodiscard]]
		uint64 hash() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	intersects
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形と交差しているかを返します。
		/// @tparam Shape2DType 別の図形の型
		/// @param other 別の図形
		/// @return 別の図形と交差している場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
		[[nodiscard]]
		constexpr bool intersects(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	intersectsAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形との孤立した交点を返します。
		/// @tparam Shape2DType 別の図形の型
		/// @param other 別の図形
		/// @return 交点の配列、または none。空配列を含む返り値の意味は @ref geometry2d_intersection_points を参照。
		template <class Shape2DType>
		[[nodiscard]]
		Optional<Array<Vec2>> intersectsAt(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @return *this
		const Bezier3& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を指定した太さで Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @return *this
		const Bezier3& paint(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を指定した線端と太さで Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param lineCap 線端の種類
		/// @param thickness 太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @return *this
		const Bezier3& paint(ImagePaintTarget dst, LineCap lineCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を指定した線端と太さで Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点の線端の形状
		/// @param endCap 終点の線端の形状
		/// @param thickness 太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @remark 制御点がすべて同じ位置の場合は何も描きません。
		/// @see ImageDraw::LineString()
		/// @return *this
		const Bezier3& paint(ImagePaintTarget dst, LineCap startCap, LineCap endCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @return *this
		const Bezier3& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を指定した太さで Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @return *this
		const Bezier3& overwrite(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を指定した線端と太さで Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param lineCap 線端の種類
		/// @param thickness 太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @return *this
		const Bezier3& overwrite(MutableImageView dst, LineCap lineCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を指定した線端と太さで Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点の線端の形状
		/// @param endCap 終点の線端の形状
		/// @param thickness 太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @remark 制御点がすべて同じ位置の場合は何も描きません。
		/// @see ImageDraw::LineString()
		/// @return *this
		const Bezier3& overwrite(MutableImageView dst, LineCap startCap, LineCap endCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 分割数の上限（1～4096）
		/// @return *this
		/// @remark 始端は LineCap::Flat です。
		const Bezier3& paintArrow(ImagePaintTarget dst, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点の線端
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 分割数の上限（1～4096）
		/// @return *this
		/// @remark 矢じりの配置・縮小・省略は drawArrow() と共通です。結合は丸く、軸と矢じりはまとめて一度だけ合成します。
		const Bezier3& paintArrow(ImagePaintTarget dst, LineCap startCap, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 分割数の上限（1～4096）
		/// @return *this
		/// @see paintArrow()
		const Bezier3& overwriteArrow(MutableImageView dst, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点の線端
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 分割数の上限（1～4096）
		/// @return *this
		/// @see paintArrow()
		const Bezier3& overwriteArrow(MutableImageView dst, LineCap startCap, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両端矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 分割数の上限（1～4096）
		/// @return *this
		/// @remark 矢じりの配置・縮小・省略は drawDoubleHeadedArrow() と共通です。結合は丸く、軸と矢じりはまとめて一度だけ合成します。
		const Bezier3& paintDoubleHeadedArrow(ImagePaintTarget dst, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両端矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 分割数の上限（1～4096）
		/// @return *this
		/// @see paintDoubleHeadedArrow()
		const Bezier3& overwriteDoubleHeadedArrow(MutableImageView dst, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線を適応分割で描画します。
		/// @param color 色
		/// @param targetError 中心線と折れ線のずれの目標値。描画先のピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @see @ref bezier3_draw "適応分割の品質と入力条件"
		/// @see @ref reuse_curve_polyline "同じ曲線を重ね描きする場合"
		/// @return *this
		const Bezier3& draw(const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を適応分割で描画します。
		/// @param thickness 太さ
		/// @param color 色
		/// @param targetError 中心線と折れ線のずれの目標値。描画先のピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @see @ref bezier3_draw "適応分割の品質と入力条件"
		/// @return *this
		const Bezier3& draw(double thickness, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 曲線を適応分割で描画します。
		/// @param lineCap 線端の種類
		/// @param thickness 太さ
		/// @param color 色
		/// @param targetError 中心線と折れ線のずれの目標値。描画先のピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @see @ref bezier3_draw "適応分割の品質と入力条件"
		/// @return *this
		const Bezier3& draw(LineCap lineCap, double thickness, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @anchor bezier3_draw
		/// @brief 曲線を指定した両端の線端と太さで適応分割して描画します。
		/// @param startCap 始点側の線端の種類
		/// @param endCap 終点側の線端の種類
		/// @param thickness 太さ
		/// @param color 色
		/// @param targetError 中心線と折れ線のずれの目標値。描画先のピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 品質評価には Local、Camera とシーンの解像度倍率を反映します。QuadWarp とカスタム頂点シェーダは含みません。
		/// @remark targetError は厳密な誤差上限ではありません。分割上限に達すると目標より粗くなります。線幅と線端形状の誤差は対象外です。
		/// @remark 太さには絶対値を使用します。すべての制御点が同じ場合は、その点に線端を描画します。
		/// @return *this
		const Bezier3& draw(LineCap startCap, LineCap endCap, double thickness, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @anchor bezier3_draw_gradient
		/// @brief 始点から終点へのグラデーションで曲線を適応分割して描きます。
		/// @param startColor 始点側の色
		/// @param endColor 終点側の色
		/// @param targetError 描画先のピクセル単位の目標誤差
		/// @param maxSegments 分割数の上限（1～4096）
		/// @see @ref bezier3_draw "適応分割の品質と入力条件"
		/// @remark 色は線端を含む折れ線の長さに沿って補間します。
		/// @return *this
		const Bezier3& draw(Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 始点から終点へのグラデーションで曲線を適応分割して描きます。
		/// @param thickness 太さ
		/// @param startColor 始点側の色
		/// @param endColor 終点側の色
		/// @param targetError 描画先のピクセル単位の目標誤差
		/// @param maxSegments 分割数の上限（1～4096）
		/// @see @ref bezier3_draw_gradient
		/// @return *this
		const Bezier3& draw(double thickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 始点から終点へのグラデーションで曲線を適応分割して描きます。
		/// @param lineCap 線端の種類
		/// @param thickness 太さ
		/// @param startColor 始点側の色
		/// @param endColor 終点側の色
		/// @param targetError 描画先のピクセル単位の目標誤差
		/// @param maxSegments 分割数の上限（1～4096）
		/// @see @ref bezier3_draw_gradient
		/// @return *this
		const Bezier3& draw(LineCap lineCap, double thickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @brief 始点から終点へのグラデーションで曲線を適応分割して描きます。
		/// @param startCap 始点側の線端の種類
		/// @param endCap 終点側の線端の種類
		/// @param thickness 太さ
		/// @param startColor 始点側の色
		/// @param endColor 終点側の色
		/// @param targetError 描画先のピクセル単位の目標誤差
		/// @param maxSegments 分割数の上限（1～4096）
		/// @see @ref bezier3_draw_gradient
		/// @return *this
		const Bezier3& draw(LineCap startCap, LineCap endCap, double thickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	FromLine
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分を等速でたどる三次ベジェ曲線を作成します。
		/// @param p0 始点
		/// @param p3 終点
		/// @return `pointAt(t)` が `p0.lerp(p3, t)` に対応する曲線。両端が同じならその点に留まります。
		[[nodiscard]]
		static constexpr Bezier3 FromLine(const position_type& p0, const position_type& p3) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	FromHermite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点・終点の位置と速度（接線）から曲線を作成します（Hermite → Bezier）。
		/// @param p0 開始点
		/// @param v0 開始点の速度ベクトル
		/// @param p3 終了点
		/// @param v3 終了点の速度ベクトル
		/// @return 作成した三次ベジェ曲線
		[[nodiscard]]
		static constexpr Bezier3 FromHermite(const position_type& p0, const Vec2& v0, const position_type& p3, const Vec2& v3) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	FromCatmullRom
		//
		////////////////////////////////////////////////////////////////

		/// @brief Catmull-Rom スプラインの 1 区間を計算し、ベジェ曲線に変換します。
		/// @param pPrev 前の制御点（カーブの進入角度に影響します）
		/// @param p0 セグメント開始点（実際の描画開始位置）
		/// @param p3 セグメント終了点（実際の描画終了位置）
		/// @param pNext 次の制御点（カーブの脱出角度に影響します）
		/// @param tension テンション（0.0: 標準。1.0 に近づくほど直線的になり、負の値だと緩く膨らみます）
		/// @return 作成した三次ベジェ曲線
		[[nodiscard]]
		static constexpr Bezier3 FromCatmullRom(const position_type& pPrev, const position_type& p0, const position_type& p3, const position_type& pNext, double tension = 0.0) noexcept;

		/// @brief 指定した線のスタイルで曲線を描画します。
		/// @param style 線のスタイル。パターンと位相の単位は Line と共通です。
		/// @param thickness 太さ。絶対値を使用します。
		/// @param color 色
		/// @param targetError 中心線と折れ線のずれの目標値。描画先のピクセル単位の正の値
		/// @param maxSegments 分割数の上限。1～4096
		/// @remark 破線は適応分割した折れ線の距離で配置します。変換や分割設定により配置が変わることがあります。
		/// @see draw(), @ref styled_path_drawing "破線描画の入力条件と制約"
		/// @return *this
		const Bezier3& draw(const LineStyle& style, double thickness, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawStroke
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線の媒介変数 t に応じて全幅と左右の色を変えながら描きます。
		/// @param segments t の区間 [0, 1] の分割数。1～4096
		/// @param sample 各分割点の t を受け取り、StrokeSample を返す関数
		/// @param options 線端の設定
		/// @see StrokeOptions, @ref bezier_stroke_sampling "関数の評価順序と描画条件"
		/// @return *this
		const Bezier3& drawStroke(int32 segments, FunctionRef<StrokeSample(double)> sample, const StrokeOptions& options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線の終点を先端とする矢印を描きます。始端は LineCap::Flat です。
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と、矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @param targetError 描画先のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 軸の分割数の上限（1～4096）
		/// @see @ref bezier3_draw_arrow
		/// @return *this
		const Bezier3& drawArrow(double thickness, const SizeF& headSize, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegments = 256) const;

		/// @anchor bezier3_draw_arrow
		/// @brief 曲線上の根元から終点へ向けた矢印を描きます。
		/// @param startCap 始端の線端形状
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と、矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @param targetError 描画先のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 軸の分割数の上限（1～4096）
		/// @see @ref bezier2_draw_arrow "矢じりの配置・縮小・省略と半透明描画"
		/// @remark 全制御点が同じ場合は描画しません。
		/// @return *this
		const Bezier3& drawArrow(LineCap startCap, double thickness, const SizeF& headSize, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線の両端を先端とする矢印を描きます。
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 両端に共通の、軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @param targetError 描画先のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegments 軸の分割数の上限（1～4096）
		/// @see @ref curve_draw_double_headed_arrow "両端矢印の配置・縮小・省略"
		/// @return *this
		const Bezier3& drawDoubleHeadedArrow(double thickness, const SizeF& headSize, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegments = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 出力ストリームに Bezier3 の内容を出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value Bezier3
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Bezier3& value)
		{
			return output << CharType('(')
				<< value.p0 << CharType(',') << CharType(' ')
				<< value.p1 << CharType(',') << CharType(' ')
				<< value.p2 << CharType(',') << CharType(' ')
				<< value.p3 << CharType(')');
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////
		
		/// @brief 入力ストリームから Bezier3 の内容を読み込みます。
		/// @tparam CharType 入力ストリームの文字型
		/// @param input 入力ストリーム
		/// @param value Bezier3 の格納先
		/// @return 入力ストリーム
		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, Bezier3& value)
		{
			CharType unused;
			return input >> unused
				>> value.p0 >> unused
				>> value.p1 >> unused
				>> value.p2 >> unused
				>> value.p3 >> unused;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief Bezier3 を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value Bezier3
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const Bezier3& value);

	private:

		/// @brief controlPointAtIndex() の範囲外アクセス時に例外を送出します。
		[[noreturn]]
		static void ThrowControlPointAtIndexOutOfRange();
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::Bezier3>
{
	std::string tag;

	constexpr auto parse(format_parse_context& ctx)
	{
		return s3d::FmtHelper::GetFormatTag(tag, ctx);
	}

	format_context::iterator format(const s3d::Bezier3& value, format_context& ctx) const;
};

template <>
struct fmt::formatter<s3d::Bezier3, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::Bezier3& value, s3d::BufferContext& ctx) const;
};

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::Bezier3>
{
	[[nodiscard]]
	size_t operator ()(const s3d::Bezier3& value) const noexcept
	{
		return value.hash();
	}
};
