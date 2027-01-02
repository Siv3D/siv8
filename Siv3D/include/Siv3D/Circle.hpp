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
# include "Geometry2D/Geometry2DConcepts.hpp"
# include "Anchor.hpp"
# include "PointsAndVectors.hpp"
# include "Colors.hpp"
# include "Brush2D.hpp"
# include "PointsPerCircle.hpp"
# include "CurveQuality.hpp"
# include "CircularDashStyle.hpp"
# include "PredefinedNamedParameter.hpp"

namespace s3d
{
	struct LineStyle;

	enum class LineCap : uint8;
	struct TexturedCircle;

	////////////////////////////////////////////////////////////////
	//
	//	Circle
	//
	////////////////////////////////////////////////////////////////

	/// @brief 円
	/// @pre 描画時は座標・半径・角度・線幅・dotOffset などに有限の値を使い、計算結果が double の範囲に収まること。
	/// draw 系の関数では変換も有限で、描画座標と線幅が float の範囲に収まること。
	struct Circle
	{
		/// @brief 円の中心座標を表現する型
		using position_type	= Vec2;

		/// @brief 円の半径を表現する型
		using size_type		= position_type::value_type;

		/// @brief 円の座標や半径の値の成分の型
		using value_type	= position_type::value_type;

	SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4201)

		union
		{
			/// @brief 円の中心座標
			position_type center;

			struct
			{
				/// @brief 円の中心の X 座標
				value_type x;

				/// @brief 円の中心の Y 座標
				value_type y;
			};
		};

		/// @brief 円の半径
		/// @remark この値が負の時の挙動は未規定です。
		size_type r;

	SIV3D_DISABLE_MSVC_WARNINGS_POP()
	
		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Circle() = default;

		/// @brief 中心が (0, 0) の円を作成します。
		/// @param _r 半径
		[[nodiscard]]
		explicit constexpr Circle(size_type _r) noexcept;

		/// @brief 中心が (0, 0) の円を作成します。
		/// @param _r 半径
		[[nodiscard]]
		explicit constexpr Circle(Concept::Arithmetic auto _r) noexcept;

		/// @brief 円を作成します。
		/// @param _x 中心の X 座標
		/// @param _y 中心の Y 座標
		/// @param _r 半径
		[[nodiscard]]
		constexpr Circle(value_type _x, value_type _y, size_type _r) noexcept;

		/// @brief 円を作成します。
		/// @param _x 中心の X 座標
		/// @param _y 中心の Y 座標
		/// @param _r 半径
		[[nodiscard]]
		constexpr Circle(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y, Concept::Arithmetic auto _r) noexcept;

		/// @brief 円を作成します。
		/// @param _center 中心座標
		/// @param _r 半径
		[[nodiscard]]
		constexpr Circle(position_type _center, size_type _r) noexcept;

		/// @brief 円を作成します。
		/// @param _center 中心座標
		/// @param _r 半径
		[[nodiscard]]
		constexpr Circle(position_type _center, Concept::Arithmetic auto _r) noexcept;

		/// @brief 指定したアンカーを基準に円を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _r 半径
		[[nodiscard]]
		constexpr Circle(Anchor anchor, value_type _x, value_type _y, size_type _r) noexcept;

		/// @brief 指定したアンカーを基準に円を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _r 半径
		[[nodiscard]]
		constexpr Circle(Anchor anchor, value_type _x, value_type _y, Concept::Arithmetic auto _r) noexcept;

		/// @brief 指定したアンカーを基準に円を作成します。
		/// @param anchor アンカーの種類
		/// @param _pos アンカーの座標
		/// @param _r 半径
		[[nodiscard]]
		constexpr Circle(Anchor anchor, position_type _pos, size_type _r) noexcept;

		/// @brief 指定したアンカーを基準に円を作成します。
		/// @param anchor アンカーの種類
		/// @param _pos アンカーの座標
		/// @param _r 半径
		[[nodiscard]]
		constexpr Circle(Anchor anchor, position_type _pos, Concept::Arithmetic auto _r) noexcept;

		/// @brief 指定した 2 点を通る円を作成します。
		/// @param p0 点
		/// @param p1 点
		[[nodiscard]]
		Circle(position_type p0, position_type p1) noexcept;

		/// @brief 指定した 3 点を通る円を作成します。
		/// @param p0 点
		/// @param p1 点
		/// @param p2 点
		[[nodiscard]]
		Circle(const position_type& p0, const position_type& p1, const position_type& p2) noexcept;

		/// @brief 指定した直径を持つ円を作成します。
		/// @param diameter 直径
		[[nodiscard]]
		explicit Circle(const Line& diameter) noexcept;
	
		/// @brief 中心と、円周上の点を指定して円を作成します。
		/// @param _center 中心座標
		/// @param p 円周上の点
		[[nodiscard]]
		Circle(Arg::center_<position_type> _center, const position_type& p) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの Circle が等しいかを返します。
		/// @param lhs 一方の Circle
		/// @param rhs もう一方の Circle
		/// @return 2 つの Circle が等しい場合 true, それ以外の場合は false
		[[nodiscard]]
		friend constexpr bool operator ==(const Circle& lhs, const Circle& rhs) noexcept
		{
			return ((lhs.center == rhs.center)
				 && (lhs.r == rhs.r));
		}

		////////////////////////////////////////////////////////////////
		//
		//	withX
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心の X 座標を変更した新しい円を返します。
		/// @param _x 新しい X 座標
		/// @return 中心の X 座標を変更した新しい円
		[[nodiscard]]
		constexpr Circle withX(value_type _x) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withY
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心の Y 座標を変更した新しい円を返します。
		/// @param _y 新しい Y 座標
		/// @return 中心の Y 座標を変更した新しい円
		[[nodiscard]]
		constexpr Circle withY(value_type _y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を変更した新しい円を返します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @return 中心座標を変更した新しい円
		[[nodiscard]]
		constexpr Circle withCenter(value_type _x, value_type _y) const noexcept;

		/// @brief 中心座標を変更した新しい円を返します。
		/// @param _center 新しい中心座標
		/// @return 中心座標を変更した新しい円
		[[nodiscard]]
		constexpr Circle withCenter(position_type _center) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withR
		//
		////////////////////////////////////////////////////////////////

		/// @brief 半径を変更した新しい円を返します。
		/// @param _r 新しい半径
		/// @return 半径を変更した新しい円
		[[nodiscard]]
		constexpr Circle withR(value_type _r) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の中心座標を変更します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @return *this
		/// @remark `.setCenter(_x, _y)` と同じです。
		constexpr Circle& setPos(value_type _x, value_type _y) noexcept;

		/// @brief 円の中心座標を変更します。
		/// @param _center 新しい中心座標
		/// @return *this
		/// @remark `.setCenter(_center)` と同じです。
		constexpr Circle& setPos(position_type _center) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の中心座標を変更します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @return *this
		/// @remark `.setPos(_x, _y)` と同じです。
		constexpr Circle& setCenter(value_type _x, value_type _y) noexcept;

		/// @brief 円の中心座標を変更します。
		/// @param _center 新しい中心座標
		/// @return *this
		/// @remark `.setPos(_center)` と同じです。
		constexpr Circle& setCenter(position_type _center) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setR
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の半径を変更します。
		/// @param _r 新しい半径
		/// @return *this
		constexpr Circle& setR(value_type _r) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の中心座標と半径を変更します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @param _r 新しい半径
		/// @return *this
		constexpr Circle& set(value_type _x, value_type _y, size_type _r) noexcept;

		/// @brief 円の中心座標と半径を変更します。
		/// @param _center 新しい中心座標
		/// @param _r 新しい半径
		/// @return *this
		constexpr Circle& set(position_type _center, size_type _r) noexcept;

		/// @brief 指定したアンカーを基準に円を変更します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _r 新しい半径
		/// @return *this
		constexpr Circle& set(Anchor anchor, value_type _x, value_type _y, size_type _r) noexcept;

		/// @brief 指定したアンカーを基準に円を変更します。
		/// @param anchor アンカーの種類
		/// @param _pos アンカーの座標
		/// @param _r 新しい半径
		/// @return *this
		constexpr Circle& set(Anchor anchor, position_type _pos, size_type _r) noexcept;

		/// @brief 円を変更します。
		/// @param circle 新しい円
		/// @return *this
		constexpr Circle& set(const Circle& circle) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を移動した新しい円を返します。
		/// @param _x X 軸方向の移動量
		/// @param _y Y 軸方向の移動量
		/// @return 新しい円
		[[nodiscard]]
		constexpr Circle movedBy(value_type _x, value_type _y) const noexcept;

		/// @brief 中心座標を移動した新しい円を返します。
		/// @param v 移動量
		/// @return 新しい円
		[[nodiscard]]
		constexpr Circle movedBy(position_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を移動させます。
		/// @param _x X 軸方向の移動量
		/// @param _y Y 軸方向の移動量
		/// @return *this
		constexpr Circle& moveBy(value_type _x, value_type _y) noexcept;

		/// @brief 中心座標を移動させます。
		/// @param v 移動量
		/// @return *this
		constexpr Circle& moveBy(position_type v) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標をオフセットした新しい円を返します。
		/// @param _x X 軸方向のオフセット量
		///	@param _y Y 軸方向のオフセット量
		/// @return 新しい円
		[[nodiscard]]
		constexpr Circle withOffset(value_type _x, value_type _y) const noexcept;

		/// @brief 中心座標をオフセットした新しい円を返します。
		/// @param v オフセット量
		/// @return 新しい円
		[[nodiscard]]
		constexpr Circle withOffset(position_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸方向にオフセットした新しい円を返します。
		/// @param _x オフセット量
		/// @return 新しい円
		[[nodiscard]]
		constexpr Circle withOffsetX(value_type _x) const noexcept;

		/// @brief Y 軸方向にオフセットした新しい円を返します。
		/// @param _y オフセット量
		/// @return 新しい円
		[[nodiscard]]
		constexpr Circle withOffsetY(value_type _y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	stretched
		//
		////////////////////////////////////////////////////////////////

		/// @brief 半径を変化させた新しい円を返します。
		/// @param size 半径の変化量
		/// @return 新しい円
		[[nodiscard]]
		constexpr Circle stretched(value_type size) const noexcept;

		/// @brief X 軸、Y 軸上で径を変化させて楕円を作成します。
		/// @param _x X 軸上の径の変化量
		/// @param _y Y 軸上の径の変化量
		/// @return 楕円
		[[nodiscard]]
		constexpr Ellipse stretched(double _x, double _y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaled
		//
		////////////////////////////////////////////////////////////////

		/// @brief 半径を拡大した新しい円を返します。
		/// @param s 拡大倍率
		/// @return 新しい円
		[[nodiscard]]
		constexpr Circle scaled(double s) const noexcept;

		/// @brief X 軸、Y 軸上に拡大して楕円を作成します。
		/// @param sx X 軸方向の拡大倍率
		/// @param sy Y 軸方向の拡大倍率
		/// @return 楕円
		[[nodiscard]]
		constexpr Ellipse scaled(double sx, double sy) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円が空であるかを返します。
		/// @return 空の円である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasArea
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円が面積を持っているかを返します。
		/// @return 円が面積を持っている場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool hasArea() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	top, right, bottom, left
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円周上で最も上にある点の座標を返します。
		/// @return 最も上にある点の座標
		[[nodiscard]]
		constexpr position_type top() const noexcept;

		/// @brief 円周上で最も右にある点の座標を返します。
		/// @return 最も右にある点の座標
		[[nodiscard]]
		constexpr position_type right() const noexcept;

		/// @brief 円周上で最も下にある点の座標を返します。
		/// @return 最も下にある点の座標
		[[nodiscard]]
		constexpr position_type bottom() const noexcept;

		/// @brief 円周上で最も左にある点の座標を返します。
		/// @return 最も左にある点の座標
		[[nodiscard]]
		constexpr position_type left() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	horizontalDiameter, verticalDiameter
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸に平行な直径（線分）を返します。
		/// @return X 軸に平行な直径（線分）
		[[nodiscard]]
		constexpr Line horizontalDiameter() const noexcept;

		/// @brief Y 軸に平行な直径（線分）を返します。
		/// @return Y 軸に平行な直径（線分）
		[[nodiscard]]
		constexpr Line verticalDiameter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	area
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の面積を返します。
		/// @return 円の面積
		[[nodiscard]]
		constexpr value_type area() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	perimeter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の周の長さを返します。
		/// @return 円の周の長さ
		[[nodiscard]]
		constexpr value_type perimeter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	boundingRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円に外接する正方形を返します。
		/// @return 円に外接する正方形
		[[nodiscard]]
		constexpr RectF boundingRect() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getPointByAngle
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円周上の点をラジアン (12 時方向が 0, 3 時方向が π/2, 6 時方向が π) で取得します。
		/// @param angle 方向（ラジアン）
		/// @return 円周上の点
		[[nodiscard]]
		position_type getPointByAngle(double angle) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	pointAtLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円周上の指定した距離に対応する座標を返します。
		/// @param length 距離（最も上の点から時計回り）
		/// @return 円周上の指定した距離に対応する座標
		[[nodiscard]]
		position_type pointAtLength(double length) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	interpolatedPointAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円周の長さを 1 として、周上の指定した位置に対応する座標を返します。
		/// @param t 位置（最も上の点から時計回り、周の長さを 1 とした場合の位置）
		/// @return 円周上の指定した位置に対応する座標
		[[nodiscard]]
		position_type interpolatedPointAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	signedDistanceTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標から円周までの符号付き距離を返します。
		/// @param _x 座標の X 成分
		/// @param _y 座標の Y 成分
		/// @return 円周までの符号付き距離。円の外側では正、内側では負
		[[nodiscard]]
		double signedDistanceTo(double _x, double _y) const noexcept;

		/// @brief 指定した座標から円周までの符号付き距離を返します。
		/// @param point 座標
		/// @return 円周までの符号付き距離。円の外側では正、内側では負
		[[nodiscard]]
		double signedDistanceTo(position_type point) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	closestPointOnCircumference
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標に最も近い円周上の座標を返します。
		/// @param point 座標
		/// @return 指定した座標に最も近い円周上の座標。指定した座標が円の中心の場合は円の上端
		[[nodiscard]]
		position_type closestPointOnCircumference(position_type point) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	outer
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の外周を表現する頂点配列を返します。
		/// @param pointsPerCircle 円周の分割数
		/// @return 円の外周を表現する頂点配列
		[[nodiscard]]
		Array<Vec2> outer(const PointsPerCircle& pointsPerCircle) const;

		/// @brief 円の外周を表現する頂点配列を返します。分割数は半径と curveQuality に応じて自動的に決定されます。
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 円の外周を表現する頂点配列
		[[nodiscard]]
		Array<Vec2> outer(const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	asPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円から Polygon を作成します。
		/// @param pointsPerCircle 頂点数
		/// @return Polygon。@ref points_per_circle_polygon_limit "頂点数の上限" を超える場合は空の Polygon
		[[nodiscard]]
		Polygon asPolygon(const PointsPerCircle& pointsPerCircle) const;

		/// @brief 円から Polygon を作成します。分割数は半径に応じて自動的に決定されます。
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return Polygon
		[[nodiscard]]
		Polygon asPolygon(const CurveQuality& curveQuality = CurveQuality{}) const;

		////////////////////////////////////////////////////////////////
		//
		//	pieAsPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 扇形の Polygon を作成します。
		/// @remark 開始角度 0 は円の上端で、正角は画面上の時計回りです。負の angle は逆方向の領域を指定しますが、戻り値の外周は時計回りです。
		/// @param startAngle 開始角度（ラジアン）
		/// @param angle 角度（ラジアン）
		/// @param pointsPerCircle 完全な円の分割数。指定した円弧そのものの分割数ではありません。
		/// @return Polygon。@ref points_per_circle_polygon_limit "頂点数の上限" を超える場合は空の Polygon
		[[nodiscard]]
		Polygon pieAsPolygon(double startAngle, double angle, const PointsPerCircle& pointsPerCircle) const;

		/// @brief 扇形の Polygon を作成します。分割数は半径に応じて自動的に決定されます。
		/// @remark 開始角度 0 は円の上端で、正角は画面上の時計回りです。負の angle は逆方向の領域を指定しますが、戻り値の外周は時計回りです。
		/// @param startAngle 開始角度（ラジアン）
		/// @param angle 角度（ラジアン）
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return Polygon
		[[nodiscard]]
		Polygon pieAsPolygon(double startAngle, double angle, const CurveQuality& curveQuality = CurveQuality{}) const;

		////////////////////////////////////////////////////////////////
		//
		//	arcAsPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円弧の Polygon を作成します。
		/// @remark 開始角度 0 は円の上端で、正角は画面上の時計回りです。負の angle は逆方向の領域を指定しますが、戻り値の外周は時計回りです。
		/// @param startAngle 開始角度（ラジアン）
		/// @param angle 角度（ラジアン）
		/// @param innerThickness 内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 外側方向への枠の太さ（ピクセル）
		/// @param pointsPerCircle 完全な円の分割数。指定した円弧そのものの分割数ではありません。
		/// @return Polygon。@ref points_per_circle_polygon_limit "頂点数の上限" を超える場合は空の Polygon
		[[nodiscard]]
		Polygon arcAsPolygon(double startAngle, double angle, double innerThickness, double outerThickness, const PointsPerCircle& pointsPerCircle) const;

		/// @brief 円弧の Polygon を作成します。分割数は半径に応じて自動的に決定されます。
		/// @remark 開始角度 0 は円の上端で、正角は画面上の時計回りです。負の angle は逆方向の領域を指定しますが、戻り値の外周は時計回りです。
		/// @param startAngle 開始角度（ラジアン）
		/// @param angle 角度（ラジアン）
		/// @param innerThickness 内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 外側方向への枠の太さ（ピクセル）
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return Polygon
		[[nodiscard]]
		Polygon arcAsPolygon(double startAngle, double angle, double innerThickness, double outerThickness, const CurveQuality& curveQuality = CurveQuality{}) const;

		////////////////////////////////////////////////////////////////
		//
		//	lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の円との線形補間を返します。
		/// @param other 別の円
		/// @param f 補間係数
		/// @return 線形補間された円
		[[nodiscard]]
		constexpr Circle lerp(const Circle& other, double f) const noexcept;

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
		//	overlaps
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形と交差する領域が面積を持つかを返します。
		/// @tparam Shape2DType `Geometry2D::Overlaps(*this, other)` が呼び出せる型
		/// @param other 別の図形
		/// @return 別の図形と交差する領域が面積を持つ場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
			requires detail::SupportsOverlaps<Circle, Shape2DType>
		[[nodiscard]]
		constexpr bool overlaps(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	contains
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形を完全に含んでいるかを返します。
		/// @tparam Shape2DType `Geometry2D::Contains(*this, other)` が呼び出せる型
		/// @param other 別の図形
		/// @return 別の図形を完全に含んでいる場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
			requires detail::SupportsContains<Circle, Shape2DType>
		[[nodiscard]]
		constexpr bool contains(const Shape2DType& other) const;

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
		//	leftClicked, leftPressed, leftReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円が現在のフレームで左クリックされ始めたかを返します。
		/// @return 円が現在のフレームで左クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftClicked() const noexcept;

		/// @brief 円が左クリックされているかを返します。
		/// @return 円が左クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftPressed() const noexcept;

		/// @brief 現在のフレームで円への左クリックが離されたかを返します。
		/// @return 現在のフレームで円への左クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rightClicked, rightPressed, rightReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円が現在のフレームで右クリックされ始めたかを返します。
		/// @return 円が現在のフレームで右クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightClicked() const noexcept;

		/// @brief 円が右クリックされているかを返します。
		/// @return 円が右クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightPressed() const noexcept;

		/// @brief 現在のフレームで円への右クリックが離されたかを返します。
		/// @return 現在のフレームで円への右クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	mouseOver
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円上にマウスカーソルがあるかを返します。
		/// @return 円上にマウスカーソルがある場合 true, それ以外の場合は false
		[[nodiscard]]
		bool mouseOver() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @remark アンチエイリアスを無効にすると、中心座標と半径を整数に丸めて描画します。
		const Circle& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @remark アンチエイリアスを無効にすると、中心座標と半径を整数に丸めて描画します。
		const Circle& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Circle& paintFrame(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 円の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param innerThickness 基準の円から内側方向への枠の太さ
		/// @param outerThickness 基準の円から外側方向への枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Circle& paintFrame(ImagePaintTarget dst, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Circle& overwriteFrame(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 円の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param innerThickness 基準の円から内側方向への枠の太さ
		/// @param outerThickness 基準の円から外側方向への枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Circle& overwriteFrame(MutableImageView dst, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintPie
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の扇形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startAngle 開始角度（ラジアン）
		/// @param angle 角度の大きさ（ラジアン）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Circle& paintPie(ImagePaintTarget dst, double startAngle, double angle, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwritePie
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の扇形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startAngle 開始角度（ラジアン）
		/// @param angle 角度の大きさ（ラジアン）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Circle& overwritePie(MutableImageView dst, double startAngle, double angle, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintArc
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円弧を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startAngle 開始角度（ラジアン）
		/// @param angle 角度の大きさ（ラジアン）
		/// @param innerThickness 基準の円周から内側方向への太さ
		/// @param outerThickness 基準の円周から外側方向への太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @remark 線端は LineCap::Flat です。
		/// @see @ref image_draw_circle_arc
		const Circle& paintArc(ImagePaintTarget dst, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線端を指定して円弧を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param lineCap 線端の形状
		/// @param startAngle 開始角度（ラジアン、12 時方向を 0 として時計回り）
		/// @param angle 円弧の角度（ラジアン、正は時計回り、負は反時計回り）
		/// @param innerThickness 基準の円周から内側方向への太さ
		/// @param outerThickness 基準の円周から外側方向への太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see @ref image_draw_circle_arc
		const Circle& paintArc(ImagePaintTarget dst, LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 両端の線端を指定した円弧を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点の線端
		/// @param endCap 終点の線端
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 角度の大きさ（ラジアン、負は反時計回り）
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see @ref image_draw_circle_arc
		const Circle& paintArc(ImagePaintTarget dst, LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteArc
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円弧を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startAngle 開始角度（ラジアン）
		/// @param angle 角度の大きさ（ラジアン）
		/// @param innerThickness 基準の円周から内側方向への太さ
		/// @param outerThickness 基準の円周から外側方向への太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @remark 線端は LineCap::Flat です。
		/// @see @ref image_draw_circle_arc
		const Circle& overwriteArc(MutableImageView dst, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線端を指定して円弧を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param lineCap 線端の形状
		/// @param startAngle 開始角度（ラジアン、12 時方向を 0 として時計回り）
		/// @param angle 円弧の角度（ラジアン、正は時計回り、負は反時計回り）
		/// @param innerThickness 基準の円周から内側方向への太さ
		/// @param outerThickness 基準の円周から外側方向への太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see @ref image_draw_circle_arc
		const Circle& overwriteArc(MutableImageView dst, LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 両端の線端を指定した円弧を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点の線端
		/// @param endCap 終点の線端
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 角度の大きさ（ラジアン、負は反時計回り）
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintArc()
		const Circle& overwriteArc(MutableImageView dst, LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintTrimmedArc
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両側辺を内側へ平行移動して切り詰めた円弧を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startAngle 切り詰める前の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 切り詰める前の弧の角度（ラジアン）。負なら反時計回りです。
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param trim 各側辺を垂直方向へ移す距離。0 以下なら切り詰めません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 形状の扱いは drawTrimmedArc() と共通です。
		/// @return *this
		/// @see ImagePixel::ApplyWithCoverage()
		const Circle& paintTrimmedArc(ImagePaintTarget dst, double startAngle, double angle, double innerThickness, double outerThickness, double trim, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteTrimmedArc
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両側辺を内側へ平行移動して切り詰めた円弧を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startAngle 切り詰める前の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 切り詰める前の弧の角度（ラジアン）。負なら反時計回りです。
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param trim 各側辺を垂直方向へ移す距離。0 以下なら切り詰めません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see paintTrimmedArc()
		/// @see ImagePixel::OverwriteWithCoverage()
		const Circle& overwriteTrimmedArc(MutableImageView dst, double startAngle, double angle, double innerThickness, double outerThickness, double trim, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintSegment
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の弓形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param arcMidpointAngle 弧の中央の方向（ラジアン、12 時方向を 0 として時計回り）
		/// @param height 弦から弧の中央までの高さ（ピクセル）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see @ref image_draw_circle_segment
		const Circle& paintSegment(ImagePaintTarget dst, double arcMidpointAngle, double height, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteSegment
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の弓形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param arcMidpointAngle 弧の中央の方向（ラジアン、12 時方向を 0 として時計回り）
		/// @param height 弦から弧の中央までの高さ（ピクセル）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see @ref image_draw_circle_segment
		const Circle& overwriteSegment(MutableImageView dst, double arcMidpointAngle, double height, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintSegmentFromAngles
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の弓形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startAngle 弧の開始角度（ラジアン、12 時方向を 0 として時計回り）
		/// @param angle 弧の角度（ラジアン、正は時計回り、負は反時計回り）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see @ref image_draw_circle_segment_angles
		const Circle& paintSegmentFromAngles(ImagePaintTarget dst, double startAngle, double angle, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteSegmentFromAngles
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の弓形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startAngle 弧の開始角度（ラジアン、12 時方向を 0 として時計回り）
		/// @param angle 弧の角度（ラジアン、正は時計回り、負は反時計回り）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see @ref image_draw_circle_segment_angles
		const Circle& overwriteSegmentFromAngles(MutableImageView dst, double startAngle, double angle, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintCrescent
		//
		////////////////////////////////////////////////////////////////

		/// @brief 三日月を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param openingAngle 開口方向（12 時方向を 0 とする時計回りのラジアン）
		/// @param width 三日月の最大幅
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @remark 形状の調整・省略条件は drawCrescent() と共通です。
		const Circle& paintCrescent(ImagePaintTarget dst, double openingAngle, double width, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteCrescent
		//
		////////////////////////////////////////////////////////////////

		/// @brief 三日月を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param openingAngle 開口方向（12 時方向を 0 とする時計回りのラジアン）
		/// @param width 三日月の最大幅
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintCrescent()
		const Circle& overwriteCrescent(MutableImageView dst, double openingAngle, double width, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintTeardrop
		//
		////////////////////////////////////////////////////////////////

		/// @brief しずく形を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param tip 先端の座標
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @remark 形状の調整・省略条件は drawTeardrop() と共通です。
		const Circle& paintTeardrop(ImagePaintTarget dst, const Vec2& tip, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteTeardrop
		//
		////////////////////////////////////////////////////////////////

		/// @brief しずく形を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param tip 先端の座標
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintTeardrop()
		const Circle& overwriteTeardrop(MutableImageView dst, const Vec2& tip, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintArcArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 円弧の角度（ラジアン、負は反時計回り）
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @remark 始端は LineCap::Flat です。
		const Circle& paintArcArrow(ImagePaintTarget dst, double startAngle, double angle, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点の線端
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 円弧の角度（ラジアン、負は反時計回り）
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @remark 矢じりの配置・縮小・省略は drawArcArrow() と共通です。結合は丸く、軸と矢じりはまとめて一度だけ合成します。
		const Circle& paintArcArrow(ImagePaintTarget dst, LineCap startCap, double startAngle, double angle, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteArcArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 円弧の角度（ラジアン、負は反時計回り）
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintArcArrow()
		const Circle& overwriteArcArrow(MutableImageView dst, double startAngle, double angle, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点の線端
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 円弧の角度（ラジアン、負は反時計回り）
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintArcArrow()
		const Circle& overwriteArcArrow(MutableImageView dst, LineCap startCap, double startAngle, double angle, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintArcDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両端矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 円弧の角度（ラジアン、負は反時計回り）
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @remark 矢じりの配置・縮小・省略は drawArcDoubleHeadedArrow() と共通です。結合は丸く、軸と矢じりはまとめて一度だけ合成します。
		const Circle& paintArcDoubleHeadedArrow(ImagePaintTarget dst, double startAngle, double angle, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteArcDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両端矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 円弧の角度（ラジアン、負は反時計回り）
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintArcDoubleHeadedArrow()
		const Circle& overwriteArcDoubleHeadedArrow(MutableImageView dst, double startAngle, double angle, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円を描きます。
		/// @param color 円の色
		/// @return *this
		const Circle& draw(const ColorF& color = Palette::White) const;

		/// @brief 円を描きます。
		/// @param innerColor 円の内側の色
		/// @param outerColor 円の外側の色
		/// @return *this
		/// @remark 中心から縁に向かって薄れる光は、外側の色を透明にすると、半径の異なる円を何枚も重ねずに描けます。
		const Circle& draw(const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 円を描きます。
		/// @param topColor 円の上側の色
		/// @param bottomColor 円の下側の色
		/// @return *this
		const Circle& draw(Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 円を描きます。
		/// @param leftColor 円の左側の色
		/// @param rightColor 円の右側の色
		/// @return *this
		const Circle& draw(Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;
		
		/// @brief 円を描きます。
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Circle& draw(const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の枠を描きます
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 枠の色
		/// @return *this
		const Circle& drawFrame(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 円の枠を描きます
		/// @param thickness 枠の太さ（ピクセル）
		/// @param innerColor 内側部分の枠の色
		/// @param outerColor 外側部分の枠の色
		/// @return *this
		const Circle& drawFrame(double thickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 円の枠を描きます。
		/// @param innerThickness 基準の円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の円から外側方向への枠の太さ（ピクセル）
		/// @param color 枠の色
		/// @return *this
		const Circle& drawFrame(double innerThickness, double outerThickness, const ColorF& color = Palette::White) const;

		/// @brief 円の枠を描きます。
		/// @param innerThickness 基準の円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の円から外側方向への枠の太さ（ピクセル）
		/// @param innerColor 内側部分の枠の色
		/// @param outerColor 外側部分の枠の色
		/// @return *this
		const Circle& drawFrame(double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 円の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Circle& drawFrame(double thickness, const Brush2D& brush) const;

		/// @brief 円の枠を描きます。
		/// @param innerThickness 基準の円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の円から外側方向への枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Circle& drawFrame(double innerThickness, double outerThickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawDashedFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円形の破線を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param color 色
		/// @return *this
		const Circle& drawDashedFrame(double thickness, const CircularDashStyle& style = {}, const ColorF& color = Palette::White) const;

		/// @brief 円形の破線を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param innerColor 内側部分の色
		/// @param outerColor 外側部分の色
		/// @return *this
		const Circle& drawDashedFrame(double thickness, const CircularDashStyle& style, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 円形の破線を描きます。
		/// @param innerThickness 基準の円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の円から外側方向への枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param color 色
		/// @return *this
		const Circle& drawDashedFrame(double innerThickness, double outerThickness, const CircularDashStyle& style = {}, const ColorF& color = Palette::White) const;

		/// @brief 円形の破線を描きます。
		/// @param innerThickness 基準の円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の円から外側方向への枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param innerColor 内側部分の色
		/// @param outerColor 外側部分の色
		/// @return *this
		const Circle& drawDashedFrame(double innerThickness, double outerThickness, const CircularDashStyle& style, const ColorF& innerColor, const ColorF& outerColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawPie
		//
		////////////////////////////////////////////////////////////////

		/// @brief 扇形を描きます。
		/// @param startAngle 扇形の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 扇形の角度（ラジアン）
		/// @param color 扇形の色
		/// @return *this
		const Circle& drawPie(double startAngle, double angle, const ColorF& color = Palette::White) const;

		/// @brief 扇形を描きます。
		/// @param startAngle 扇形の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 扇形の角度（ラジアン）
		/// @param innerColor 扇の中心部分の色
		/// @param outerColor 扇の外側部分の色
		/// @return *this
		const Circle& drawPie(double startAngle, double angle, const ColorF& innerColor, const ColorF& outerColor) const;
		
		/// @brief 扇形を描きます。
		/// @param startAngle 扇形の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 扇形の角度（ラジアン）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Circle& drawPie(double startAngle, double angle, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawArcArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円弧の終点を先端とする矢印を描きます。始端は LineCap::Flat です。
		/// @param startAngle 開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）。-2π～2π に制限します。
		/// @param thickness 円周を中心線とする軸の全幅。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と、矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @see @ref circle_draw_arc_arrow
		/// @return *this
		const Circle& drawArcArrow(double startAngle, double angle, double thickness, const SizeF& headSize, const ColorF& color = Palette::White) const;

		/// @anchor circle_draw_arc_arrow
		/// @brief 円弧上の根元から終点へ向けた矢印を描きます。
		/// @param startCap 始端の線端形状
		/// @param startAngle 開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）。-2π～2π に制限します。負なら反時計回りです。
		/// @param thickness 円周を中心線とする軸の全幅。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と、矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @see @ref bezier2_draw_arrow "矢じりの配置・縮小・省略と半透明描画"
		/// @remark 半径は絶対値を使います。半径または角度が 0 なら描画しません。
		/// @remark 一周では先端と始点が一致し、Flat 始端の切り口中央に先端が重なります。
		/// @return *this
		const Circle& drawArcArrow(LineCap startCap, double startAngle, double angle, double thickness, const SizeF& headSize, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawArcDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円弧の両端を先端とする矢印を描きます。
		/// @param startAngle 開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）。-2π～2π に制限します。
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 両端に共通の、軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @see @ref curve_draw_double_headed_arrow "両端矢印の配置・縮小・省略"
		/// @remark 半径は絶対値を使い、半径または角度が 0 なら描画しません。一周では両先端が一致します。
		/// @return *this
		const Circle& drawArcDoubleHeadedArrow(double startAngle, double angle, double thickness, const SizeF& headSize, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawArc
		//
		////////////////////////////////////////////////////////////////

		/// @brief 平らな線端（Flat）で円の弧を描きます。
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param color 弧の色
		/// @return *this
		/// @see @ref circle_draw_arc_caps "線幅と全周の扱い"
		const Circle& drawArc(double startAngle, double angle, double innerThickness = 1.0, double outerThickness = 0.0, const ColorF& color = Palette::White) const;

		/// @brief 平らな線端（Flat）で円の弧を描きます。
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param innerColor 内側部分の弧の色
		/// @param outerColor 外側部分の弧の色
		/// @return *this
		/// @see @ref circle_draw_arc_caps "線幅と全周の扱い"
		const Circle& drawArc(double startAngle, double angle, double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 平らな線端（Flat）で円の弧を描きます。
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param startColor 弧の開始部分の色
		/// @param endColor 弧の終了部分の色
		/// @return *this
		/// @see @ref circle_draw_arc_caps "線幅と全周のグラデーション"
		const Circle& drawArc(double startAngle, double angle, double innerThickness, double outerThickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor) const;

		/// @anchor circle_draw_arc_caps
		/// @brief 円の弧を描きます。
		/// @param lineCap 線端のスタイル
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param color 弧の色
		/// @return *this
		/// @remark 内側と外側の太さの合計が 0 なら描画しません。角度だけが 0 の場合は線端だけを描きます。
		/// @remark Square は両端を接線方向へ線幅の半分だけ延長します。角度 0 では線幅を一辺とする正方形になります。
		/// @remark 角度の絶対値が 2π 以上の場合は線端を付けず、指定した方向に 1 周だけ描きます。
		/// 始終色を指定した場合は 1 周で始点色から終点色へ変化し、両色が異なると開始角で色が切り替わります。
		const Circle& drawArc(LineCap lineCap, double startAngle, double angle, double innerThickness = 1.0, double outerThickness = 0.0, const ColorF& color = Palette::White) const;

		/// @brief 円の弧を描きます。
		/// @param lineCap 線端のスタイル
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param innerColor 内側部分の弧の色
		/// @param outerColor 外側部分の弧の色
		/// @return *this
		/// @see @ref circle_draw_arc_caps
		const Circle& drawArc(LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 円の弧を描きます。
		/// @param lineCap 線端のスタイル
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param startColor 弧の開始部分の色
		/// @param endColor 弧の終了部分の色
		/// @return *this
		/// @see @ref circle_draw_arc_caps
		const Circle& drawArc(LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor) const;

		/// @brief 平らな線端（Flat）で円の弧を描きます。
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param brush 模様またはグラデーション
		/// @return *this
		/// @see @ref circle_draw_arc_caps "線幅と全周の扱い"
		const Circle& drawArc(double startAngle, double angle, double innerThickness, double outerThickness, const Brush2D& brush) const;

		/// @brief 円の弧を描きます。
		/// @param lineCap 線端のスタイル
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param brush 模様またはグラデーション
		/// @return *this
		/// @see @ref circle_draw_arc_caps
		const Circle& drawArc(LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, const Brush2D& brush) const;

		/// @anchor circle_draw_arc_independent_caps
		/// @brief 円の弧を描きます。
		/// @param startCap 開始角側の線端のスタイル
		/// @param endCap 終了角側の線端のスタイル
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param color 弧の色
		/// @remark 角度 0 では指定した線端だけを描きます。全周では両方の線端を省きます。
		/// @see @ref circle_draw_arc_caps
		/// @return *this
		const Circle& drawArc(LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness = 1.0, double outerThickness = 0.0, const ColorF& color = Palette::White) const;

		/// @brief 円の弧を描きます。
		/// @param startCap 開始角側の線端のスタイル
		/// @param endCap 終了角側の線端のスタイル
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param innerColor 内側部分の弧の色
		/// @param outerColor 外側部分の弧の色
		/// @return *this
		/// @see @ref circle_draw_arc_independent_caps
		const Circle& drawArc(LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 円の弧を描きます。
		/// @param startCap 開始角側の線端のスタイル
		/// @param endCap 終了角側の線端のスタイル
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param startColor 弧の開始部分の色
		/// @param endColor 弧の終了部分の色
		/// @return *this
		/// @see @ref circle_draw_arc_independent_caps
		const Circle& drawArc(LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor) const;

		/// @brief 円の弧を描きます。
		/// @param startCap 開始角側の線端のスタイル
		/// @param endCap 終了角側の線端のスタイル
		/// @param startAngle 弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弧の角度（ラジアン）
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param brush 模様またはグラデーション
		/// @return *this
		/// @see @ref circle_draw_arc_independent_caps
		const Circle& drawArc(LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, const Brush2D& brush) const;

		/// @brief 指定した線のスタイルで弧を描きます。
		/// @param style 線のスタイル
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 基準の図形から内側への太さ
		/// @param outerThickness 基準の図形から外側への太さ
		/// @param color 色
		/// @anchor styled_arc_drawing
		/// @remark Solid は通常の drawArc() と同じ線端です。非実線は内外の輪郭の中央に配置し、全ての角度で全周長に整数個の周期が収まるよう調整します。位相は調整後の単位で、開始方向が原点です。丸点の直径は太さの合計を保ちます。
		/// @remark 非実線の Flat は端で切り、他の線端は太さの半分だけ延長します。未描画の長さが太さ未満なら、その半分まで延長を縮めます。角度の絶対値が全周以上なら一周を描きます。太い線や近接する丸点は重なる場合があります。
		/// @remark 長さまたは太さの合計が 0 以下、または描画するパターン片が 4,096 個を超える場合は描画しません。継ぎ目で分割される同じ丸点は 1 個と数えます。
		/// @return *this
		const Circle& drawArc(const LineStyle& style, double startAngle, double angle, double innerThickness = 1.0, double outerThickness = 0.0, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawTrimmedArc
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両側辺を内側へ平行移動して切り詰めた円弧を描きます。
		/// @param startAngle 切り詰める前の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 切り詰める前の弧の角度（ラジアン）。負なら反時計回りです。
		/// @param innerThickness 基準の円から内側方向への弧の太さ
		/// @param outerThickness 基準の円から外側方向への弧の太さ
		/// @param trim 各側辺を垂直方向へ移す距離。0 以下なら切り詰めません。
		/// @param color 弧の色
		/// @remark 半径は絶対値を使い、内半径は 0 以上に制限します。元の内外の円で囲まれた範囲から切り詰めます。
		/// @remark 同じ trim で隣接する区画を描くと、側辺間の隙間は 2 * trim になります。
		/// @remark 内周に届かない側辺どうしは、180° 以下の区画では交点、180° を超える区画では半径 trim の円弧でつなぎます。
		/// @remark 角度が 0、太さの合計が 0 以下、または切り詰め後に面積が残らない場合は描画しません。全周以上の角度では切り詰めずに一周を描きます。
		/// @return *this
		const Circle& drawTrimmedArc(double startAngle, double angle, double innerThickness, double outerThickness, double trim, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawCrescent
		//
		////////////////////////////////////////////////////////////////

		/// @anchor circle_crescent
		/// @brief 同じ半径の円をずらして差し引いた三日月を塗りつぶします。
		/// @param openingAngle 開く方向（ラジアン）。12 時方向が 0、時計回りが正です。
		/// @param width 円中心を通る開口方向の線で測った厚み。0 以下なら描画せず、直径以上なら円を描きます。
		/// @param color 色
		/// @remark 半径は絶対値を使い、0 なら描画しません。差し引く円の中心を openingAngle 方向へ width だけ移動します。
		/// @return *this
		const Circle& drawCrescent(double openingAngle, double width, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawTeardrop
		//
		////////////////////////////////////////////////////////////////

		/// @anchor circle_teardrop
		/// @brief 円と先端の凸包である、しずくの外形を塗りつぶします。
		/// @param tip 先端の座標。円の内部・境界なら円を描きます。
		/// @param color 色
		/// @remark 半径は絶対値を使い、0 なら描画しません。円の外部の先端とは二本の接線で接続します。
		/// @return *this
		const Circle& drawTeardrop(const Vec2& tip, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawSegment
		//
		////////////////////////////////////////////////////////////////

		/// @brief 弓形を描きます。
		/// @param arcMidpointAngle 弓形の弧の中心を円の中心から見た角度（ラジアン, 0 時の方向から時計回り）
		/// @param height 弓形の高さ
		/// @param color 色
		/// @return *this
		const Circle& drawSegment(double arcMidpointAngle, double height, const ColorF& color = Palette::White) const;

		/// @brief 弓形を描きます。
		/// @param arcMidpointAngle 弓形の弧の中心を円の中心から見た角度（ラジアン, 0 時の方向から時計回り）
		/// @param height 弓形の高さ
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Circle& drawSegment(double arcMidpointAngle, double height, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawSegmentFromAngles
		//
		////////////////////////////////////////////////////////////////

		/// @brief 弓形を描きます。
		/// @param startAngle 弓形の弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弓形の弧の角度（ラジアン）
		/// @param color 色
		/// @return *this
		const Circle& drawSegmentFromAngles(double startAngle, double angle, const ColorF& color = Palette::White) const;

		/// @brief 弓形を描きます。
		/// @param startAngle 弓形の弧の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 弓形の弧の角度（ラジアン）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Circle& drawSegmentFromAngles(double startAngle, double angle, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawShadow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の影だけを描きます。
		/// @param offset 本体から影をずらす量（ピクセル）
		/// @param blur 輪郭の内外を合わせたぼかしの幅（ピクセル）。0 以下ならぼかしません。
		/// @param spread 半径の絶対値に加える量（ピクセル）。加算後の半径が 0 以下なら描きません。
		/// @param color 影の色
		/// @param fill 影の中央部を塗りつぶすか
		/// @return *this
		/// @see @ref shadow_skip_fill "RectF::drawShadow() の共通仕様と使用例"
		const Circle& drawShadow(const Vec2& offset, double blur, double spread = 0.0, const ColorF& color = ColorF{ 0.0, 0.5 }, bool fill = true) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawGlow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円の光彩だけを加算描画します。
		/// @param blur 輪郭の内外を合わせたぼかしの幅（ピクセル）。0 以下ならぼかしません。
		/// @param color 光の色
		/// @param intensity 光の強度。0 以下なら描きません。
		/// @param spread 半径の絶対値に加える量（ピクセル）。加算後の半径が 0 以下なら描きません。
		/// @return `*this`
		/// @see @ref shape_glow "RectF::drawGlow() の共通仕様と使用例"
		const Circle& drawGlow(double blur, const ColorF& color, double intensity = 1.0, double spread = 0.0) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャを円に貼り付けた TexturedCircle を返します。
		/// @param texture テクスチャ
		/// @return TexturedCircle
		[[nodiscard]]
		TexturedCircle operator ()(const Texture& texture) const;

		/// @brief テクスチャ領域を円に貼り付けた TexturedCircle を返します。
		/// @param textureRegion テクスチャ領域
		/// @return TexturedCircle
		[[nodiscard]]
		TexturedCircle operator ()(const TextureRegion& textureRegion) const;

		////////////////////////////////////////////////////////////////
		//
		//	FromPoints
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した 3 点を通る円を作成します。
		/// @param p0 点
		/// @param p1 点
		/// @param p2 点
		/// @return 作成した円
		[[nodiscard]]
		static Circle FromPoints(const position_type& p0, const position_type& p1, const position_type& p2) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 出力ストリームに Circle の内容を出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value Circle
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Circle& value)
		{
			return output << CharType('(')
				<< value.x << CharType(',') << CharType(' ')
				<< value.y << CharType(',') << CharType(' ')
				<< value.r << CharType(')');
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力ストリームから Circle の内容を読み込みます。
		/// @tparam CharType 入力ストリームの文字型
		/// @param input 入力ストリーム
		/// @param value Circle の格納先
		/// @return 入力ストリーム
		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, Circle& value)
		{
			CharType unused;
			return input >> unused
				>> value.x >> unused
				>> value.y >> unused
				>> value.r >> unused;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief Circle を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value Circle
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const Circle& value);
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::Circle>
{
	std::string tag;

	constexpr auto parse(format_parse_context& ctx)
	{
		return s3d::FmtHelper::GetFormatTag(tag, ctx);
	}

	format_context::iterator format(const s3d::Circle& value, format_context& ctx) const;
};

template <>
struct fmt::formatter<s3d::Circle, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::Circle& value, s3d::BufferContext& ctx) const;
};

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::Circle>
{
	[[nodiscard]]
	size_t operator ()(const s3d::Circle& value) const noexcept
	{
		return value.hash();
	}
};
