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
# include "PointsAndVectors.hpp"
# include "LineCap.hpp"
# include "Colors.hpp"
# include "Brush2D.hpp"
# include "PredefinedNamedParameter.hpp"

namespace s3d
{
	struct LineStyle;

	/// @brief 楕円
	struct Ellipse
	{
		/// @brief 楕円の座標を表現する型
		using position_type	= Vec2;

		/// @brief 楕円の半径を表現する型
		using size_type		= SizeF;

		/// @brief 楕円の座標や半径の要素の型
		using value_type	= position_type::value_type;

	SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4201)

		union
		{
			/// @brief 楕円の中心座標
			position_type center;

			struct
			{
				/// @brief 楕円の中心の X 座標
				value_type x;

				/// @brief 楕円の中心の Y 座標
				value_type y;
			};
		};

		union
		{
			/// @brief 楕円の X 軸 Y 軸に沿った半径
			size_type axes;

			struct
			{
				/// @brief 楕円の X 軸上の半径
				value_type a;

				/// @brief 楕円の Y 軸上の半径
				value_type b;
			};
		};

	SIV3D_DISABLE_MSVC_WARNINGS_POP()

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Ellipse() = default;

		/// @brief 中心が (0, 0) の楕円（円）を作成します。
		/// @param r 楕円の半径
		[[nodiscard]]
		explicit constexpr Ellipse(value_type r) noexcept;

		/// @brief 中心が (0, 0) の楕円（円）を作成します。
		/// @param r 楕円の半径
		[[nodiscard]]
		explicit constexpr Ellipse(Concept::Arithmetic auto r) noexcept;

		/// @brief 中心が (0, 0) の楕円を作成します。
		/// @param _a X 軸上の半径
		/// @param _b Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(value_type _a, value_type _b) noexcept;

		/// @brief 中心が (0, 0) の楕円を作成します。
		/// @param _a X 軸上の半径
		/// @param _b Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(Concept::Arithmetic auto _a, Concept::Arithmetic auto _b) noexcept;

		/// @brief 楕円（円）を作成します。
		/// @param _x 中心の X 座標
		/// @param _y 中心の Y 座標
		/// @param r 楕円の半径
		[[nodiscard]]
		constexpr Ellipse(value_type _x, value_type _y, value_type r) noexcept;

		/// @brief 楕円（円）を作成します。
		/// @param _x 中心の X 座標
		/// @param _y 中心の Y 座標
		/// @param r 楕円の半径
		[[nodiscard]]
		constexpr Ellipse(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y, Concept::Arithmetic auto r) noexcept;

		/// @brief 楕円を作成します。
		/// @param _x 中心の X 座標
		/// @param _y 中心の Y 座標
		/// @param _a X 軸上の半径
		/// @param _b Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(value_type _x, value_type _y, value_type _a, value_type _b) noexcept;

		/// @brief 楕円を作成します。
		/// @param _x 中心の X 座標
		/// @param _y 中心の Y 座標
		/// @param _a X 軸上の半径
		/// @param _b Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y, Concept::Arithmetic auto _a, Concept::Arithmetic auto _b) noexcept;

		/// @brief 楕円（円）を作成します。
		/// @param _center 中心座標
		/// @param r 楕円の半径
		[[nodiscard]]
		constexpr Ellipse(const position_type& _center, value_type r) noexcept;

		/// @brief 楕円（円）を作成します。
		/// @param _center 中心座標
		/// @param r 楕円の半径
		[[nodiscard]]
		constexpr Ellipse(const position_type& _center, Concept::Arithmetic auto r) noexcept;

		/// @brief 楕円を作成します。
		/// @param _center 中心座標
		/// @param _a X 軸上の半径
		/// @param _b Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(const position_type& _center, value_type _a, value_type _b) noexcept;

		/// @brief 楕円を作成します。
		/// @param _center 中心座標
		/// @param _a X 軸上の半径
		/// @param _b Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(const position_type& _center, Concept::Arithmetic auto _a, Concept::Arithmetic auto _b) noexcept;

		/// @brief 楕円を作成します。
		/// @param _x 中心の X 座標
		/// @param _y 中心の Y 座標
		/// @param _axes X 軸上の半径と Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(value_type _x, value_type _y, const size_type& _axes) noexcept;

		/// @brief 楕円を作成します。
		/// @param _x 中心の X 座標
		/// @param _y 中心の Y 座標
		/// @param _axes X 軸上の半径と Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y, const size_type& _axes) noexcept;

		/// @brief 楕円を作成します。
		/// @param _center 中心座標
		/// @param _axes X 軸上の半径と Y 軸上の半径
		[[nodiscard]]
		constexpr Ellipse(const position_type& _center, const size_type& _axes) noexcept;

		/// @brief 指定した円を楕円に変換します。
		/// @param circle 円
		[[nodiscard]]
		explicit constexpr Ellipse(const Circle& circle) noexcept;

		/// @brief 指定した長方形に内接する楕円を作成します。
		/// @param rect 長方形
		[[nodiscard]]
		explicit constexpr Ellipse(const RectF& rect) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの Ellipse が等しいかを返します。
		/// @param lhs 一方の Ellipse
		/// @param rhs もう一方の Ellipse
		/// @return 2 つの Ellipse が等しい場合 true, それ以外の場合は false
		[[nodiscard]]
		friend constexpr bool operator ==(const Ellipse& lhs, const Ellipse& rhs) noexcept
		{
			return ((lhs.center == rhs.center)
				&& (lhs.axes == rhs.axes));
		}

		////////////////////////////////////////////////////////////////
		//
		//	withX
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心の X 座標を変更した新しい楕円を返します。
		/// @param _x 新しい X 座標
		/// @return 中心の X 座標を変更した新しい楕円
		[[nodiscard]]
		constexpr Ellipse withX(value_type _x) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withY
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心の Y 座標を変更した新しい楕円を返します。
		/// @param _y 新しい Y 座標
		/// @return 中心の Y 座標を変更した新しい楕円
		[[nodiscard]]
		constexpr Ellipse withY(value_type _y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を変更した新しい楕円を返します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @return 中心座標を変更した新しい楕円
		[[nodiscard]]
		constexpr Ellipse withCenter(value_type _x, value_type _y) const noexcept;

		/// @brief 中心座標を変更した新しい楕円を返します。
		/// @param _center 新しい中心座標
		/// @return 中心座標を変更した新しい楕円
		[[nodiscard]]
		constexpr Ellipse withCenter(position_type _center) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withA
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸上の半径を変更した新しい楕円を返します。
		/// @param _a 新しい X 軸上の半径
		/// @return X 軸上の半径を変更した新しい楕円
		[[nodiscard]]
		constexpr Ellipse withA(value_type _a) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withB
		//
		////////////////////////////////////////////////////////////////

		/// @brief Y 軸上の半径を変更した新しい楕円を返します。
		/// @param _b 新しい Y 軸上の半径
		/// @return Y 軸上の半径を変更した新しい楕円
		[[nodiscard]]
		constexpr Ellipse withB(value_type _b) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withAxes
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸上の半径と Y 軸上の半径を変更した新しい楕円を返します。
		/// @param _a 新しい X 軸上の半径
		/// @param _b 新しい Y 軸上の半径
		/// @return X 軸上の半径と Y 軸上の半径を変更した新しい楕円
		[[nodiscard]]
		constexpr Ellipse withAxes(value_type _a, value_type _b) const noexcept;

		/// @brief X 軸上の半径と Y 軸上の半径を変更した新しい楕円を返します。
		/// @param _axes 新しい X 軸上の半径と Y 軸上の半径
		/// @return X 軸上の半径と Y 軸上の半径を変更した新しい楕円
		[[nodiscard]]
		constexpr Ellipse withAxes(size_type _axes) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の中心座標を変更します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @return *this
		/// @remark `.setCenter(_x, _y)` と同じです。
		constexpr Ellipse& setPos(value_type _x, value_type _y) noexcept;

		/// @brief 楕円の中心座標を変更します。
		/// @param _center 新しい中心座標
		/// @return *this
		/// @remark `.setCenter(_center)` と同じです。
		constexpr Ellipse& setPos(position_type _center) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の中心座標を変更します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @return *this
		/// @remark `.setPos(_x, _y)` と同じです。
		constexpr Ellipse& setCenter(value_type _x, value_type _y) noexcept;

		/// @brief 楕円の中心座標を変更します。
		/// @param _center 新しい中心座標
		/// @return *this
		/// @remark `.setPos(_center)` と同じです。
		constexpr Ellipse& setCenter(position_type _center) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setA
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸上の半径を変更します。
		/// @param _a 新しい X 軸上の半径
		/// @return *this
		constexpr Ellipse& setA(value_type _a) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setB
		//
		////////////////////////////////////////////////////////////////

		/// @brief Y 軸上の半径を変更します。
		/// @param _b 新しい Y 軸上の半径
		/// @return *this
		constexpr Ellipse& setB(value_type _b) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setAxes
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸上の半径と Y 軸上の半径を変更します。
		/// @param _a 新しい X 軸上の半径
		/// @param _b 新しい Y 軸上の半径
		/// @return *this
		constexpr Ellipse& setAxes(value_type _a, value_type _b) noexcept;

		/// @brief X 軸上の半径と Y 軸上の半径を変更します。
		/// @param _axes 新しい X 軸上の半径と Y 軸上の半径
		/// @return *this
		constexpr Ellipse& setAxes(size_type _axes) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の中心座標と半径を変更します。
		/// @param _x 新しい中心の X 座標
		/// @param _y 新しい中心の Y 座標
		/// @param _r 新しい半径
		/// @return *this
		constexpr Ellipse& set(value_type _x, value_type _y, value_type _r) noexcept;

		/// @brief 楕円の中心座標と半径を変更します。
		/// @param _center 新しい中心座標
		/// @param _r 新しい半径
		/// @return *this
		constexpr Ellipse& set(const position_type& _center, value_type _r) noexcept;

		/// @brief 楕円の中心座標と半径を変更します。
		/// @param _x 新しい中心の X 座標
		/// @param _y 新しい中心の Y 座標
		/// @param _a 新しい X 軸上の半径
		/// @param _b 新しい Y 軸上の半径
		/// @return *this
		constexpr Ellipse& set(value_type _x, value_type _y, value_type _a, value_type _b) noexcept;

		/// @brief 楕円の中心座標と半径を変更します。
		/// @param _center 新しい中心座標
		/// @param _a 新しい X 軸上の半径
		/// @param _b 新しい Y 軸上の半径
		/// @return *this
		constexpr Ellipse& set(const position_type& _center, value_type _a, value_type _b) noexcept;

		/// @brief 楕円の中心座標と半径を変更します。
		/// @param _x 新しい中心の X 座標
		/// @param _y 新しい中心の Y 座標
		/// @param _axes 新しい X 軸上の半径と Y 軸上の半径
		/// @return *this
		constexpr Ellipse& set(value_type _x, value_type _y, const size_type& _axes) noexcept;

		/// @brief 楕円の中心座標と半径を変更します。
		/// @param _center 新しい中心座標
		/// @param _axes 新しい X 軸上の半径と Y 軸上の半径
		/// @return *this
		constexpr Ellipse& set(const position_type& _center, const size_type& _axes) noexcept;

		/// @brief 楕円の中心座標と半径を変更します。
		/// @param circle 新しい楕円
		/// @return *this
		constexpr Ellipse& set(const Circle& circle) noexcept;

		/// @brief 楕円の中心座標と半径を変更します。
		/// @param ellipse 新しい楕円
		/// @return *this
		constexpr Ellipse& set(const Ellipse& ellipse) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を移動した新しい楕円を返します。
		/// @param _x X 軸方向の移動量
		/// @param _y Y 軸方向の移動量
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse movedBy(value_type _x, value_type _y) const noexcept;

		/// @brief 中心座標を移動した新しい楕円を返します。
		/// @param v 移動量
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse movedBy(position_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を移動させます。
		/// @param _x X 軸方向の移動量
		/// @param _y Y 軸方向の移動量
		/// @return *this
		constexpr Ellipse& moveBy(value_type _x, value_type _y) noexcept;

		/// @brief 中心座標を移動させます。
		/// @param v 移動量
		/// @return *this
		constexpr Ellipse& moveBy(position_type v) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標をオフセットした新しい楕円を返します。
		/// @param _x X 軸方向のオフセット量
		///	@param _y Y 軸方向のオフセット量
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse withOffset(value_type _x, value_type _y) const noexcept;

		/// @brief 中心座標をオフセットした新しい楕円を返します。
		/// @param v オフセット量
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse withOffset(position_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸方向にオフセットした新しい楕円を返します。
		/// @param _x オフセット量
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse withOffsetX(value_type _x) const noexcept;

		/// @brief Y 軸方向にオフセットした新しい楕円を返します。
		/// @param _y オフセット量
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse withOffsetY(value_type _y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	stretched
		//
		////////////////////////////////////////////////////////////////

		/// @brief 半径を拡大縮小した新しい楕円を返します。
		/// @param size X 軸、Y 軸 4 方向それぞれの拡大縮小量
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse stretched(value_type size) const noexcept;

		/// @brief 半径を拡大縮小した新しい楕円を返します。
		/// @param _x X 軸の 2 方向にそれぞれの拡大縮小量
		/// @param _y Y 軸の 2 方向にそれぞれの拡大縮小量
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse stretched(double _x, double _y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaled
		//
		////////////////////////////////////////////////////////////////

		/// @brief 半径を拡大縮小した新しい楕円を返します。
		/// @param s 拡大倍率
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse scaled(double s) const noexcept;

		/// @brief 半径を拡大縮小した新しい楕円を返します。
		/// @param sx X 軸方向の拡大倍率
		/// @param sy Y 軸方向の拡大倍率
		/// @return 新しい楕円
		[[nodiscard]]
		constexpr Ellipse scaled(double sx, double sy) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	top, right, bottom, left
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の周上で最も上にある点の座標を返します。
		/// @return 最も上にある点の座標
		[[nodiscard]]
		constexpr position_type top() const noexcept;

		/// @brief 楕円の周上で最も右にある点の座標を返します。
		/// @return 最も右にある点の座標
		[[nodiscard]]
		constexpr position_type right() const noexcept;

		/// @brief 楕円の周上で最も下にある点の座標を返します。
		/// @return 最も下にある点の座標
		[[nodiscard]]
		constexpr position_type bottom() const noexcept;

		/// @brief 楕円の周上で最も左にある点の座標を返します。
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
		/// @remark `Line{ left(), right() }` と同じです。
		[[nodiscard]]
		constexpr Line horizontalDiameter() const noexcept;

		/// @brief Y 軸に平行な直径（線分）を返します。
		/// @return Y 軸に平行な直径（線分）
		/// @remark `Line{ top(), bottom() }` と同じです。
		[[nodiscard]]
		constexpr Line verticalDiameter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	area
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の面積を返します。
		/// @return 楕円の面積
		[[nodiscard]]
		constexpr value_type area() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	perimeter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の周の長さの近似値を返します。
		/// @return 楕円の周の長さの近似値
		/// @remark ラマヌジャンの近似式を使用します。
		[[nodiscard]]
		value_type perimeter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	boundingCircle
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円に外接する円を返します。
		/// @return 楕円に外接する円
		[[nodiscard]]
		constexpr Circle boundingCircle() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	boundingRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円に外接する長方形を返します。
		/// @return 楕円に外接する長方形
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
		//	outer
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の外周を表現する頂点配列を返します。
		/// @param pointsPerCircle 円周の分割数
		/// @return 楕円の外周を表現する頂点配列
		[[nodiscard]]
		Array<Vec2> outer(const PointsPerCircle& pointsPerCircle) const;

		/// @brief 楕円の外周を表現する頂点配列を返します。分割数は半径と curveQuality に応じて自動的に決定されます。
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 楕円の外周を表現する頂点配列
		[[nodiscard]]
		Array<Vec2> outer(const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	asPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円から Polygon を作成します。
		/// @param pointsPerCircle 頂点数
		/// @return Polygon。@ref points_per_circle_polygon_limit "頂点数の上限" を超える場合は空の Polygon
		[[nodiscard]]
		Polygon asPolygon(const PointsPerCircle& pointsPerCircle) const;

		/// @brief 楕円から Polygon を作成します。分割数は半径に応じて自動的に決定されます。
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return Polygon
		[[nodiscard]]
		Polygon asPolygon(const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の楕円との線形補間を返します。
		/// @param other 別の楕円
		/// @param f 補間係数
		/// @return 線形補間された楕円
		[[nodiscard]]
		constexpr Ellipse lerp(const Ellipse& other, double f) const noexcept;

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
			requires detail::SupportsOverlaps<Ellipse, Shape2DType>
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
			requires detail::SupportsContains<Ellipse, Shape2DType>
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

		/// @brief 楕円が現在のフレームで左クリックされ始めたかを返します。
		/// @return 楕円が現在のフレームで左クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftClicked() const noexcept;

		/// @brief 楕円が左クリックされているかを返します。
		/// @return 楕円が左クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftPressed() const noexcept;

		/// @brief 現在のフレームで楕円への左クリックが離されたかを返します。
		/// @return 現在のフレームで楕円への左クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rightClicked, rightPressed, rightReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円が現在のフレームで右クリックされ始めたかを返します。
		/// @return 楕円が現在のフレームで右クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightClicked() const noexcept;

		/// @brief 楕円が右クリックされているかを返します。
		/// @return 楕円が右クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightPressed() const noexcept;

		/// @brief 現在のフレームで楕円への右クリックが離されたかを返します。
		/// @return 現在のフレームで楕円への右クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	mouseOver
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円上にマウスカーソルがあるかを返します。
		/// @return 楕円上にマウスカーソルがある場合 true, それ以外の場合は false
		[[nodiscard]]
		bool mouseOver() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Ellipse& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Ellipse& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Ellipse& paintFrame(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 楕円の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Ellipse& paintFrame(ImagePaintTarget dst, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Ellipse& overwriteFrame(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 楕円の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Ellipse& overwriteFrame(MutableImageView dst, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintPie
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の扇形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startAngle 中心から見た開始方向（ラジアン、12 時方向を 0 として時計回り）
		/// @param angle 扇形の角度（ラジアン、正は時計回り、負は反時計回り）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see @ref image_draw_ellipse_pie "楕円の扇形の描画"
		const Ellipse& paintPie(ImagePaintTarget dst, double startAngle, double angle, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwritePie
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の扇形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startAngle 中心から見た開始方向（ラジアン、12 時方向を 0 として時計回り）
		/// @param angle 扇形の角度（ラジアン、正は時計回り、負は反時計回り）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see @ref image_draw_ellipse_pie "楕円の扇形の描画"
		const Ellipse& overwritePie(MutableImageView dst, double startAngle, double angle, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintRotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 回転した楕円を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param rotation 回転角度（時計回りのラジアン）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @remark 楕円の中心を基準に回転します。半軸が 0 以下の場合は何も描きません。
		const Ellipse& paintRotated(ImagePaintTarget dst, double rotation, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteRotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 回転した楕円を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param rotation 回転角度（時計回りのラジアン）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintRotated()
		const Ellipse& overwriteRotated(MutableImageView dst, double rotation, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintFrameRotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 回転した楕円の枠を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param rotation 回転角度（時計回りのラジアン）
		/// @param thickness 中央配置の枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @remark 半軸が 0 以下の場合は何も描きません。枠の太さは元の楕円の法線方向に測ります。
		const Ellipse& paintFrameRotated(ImagePaintTarget dst, double rotation, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 回転した楕円の枠を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param rotation 回転角度（時計回りのラジアン）
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @remark 半軸が 0 以下の場合は何も描きません。枠の太さは元の楕円の法線方向に測ります。
		const Ellipse& paintFrameRotated(ImagePaintTarget dst, double rotation, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteFrameRotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 回転した楕円の枠を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param rotation 回転角度（時計回りのラジアン）
		/// @param thickness 中央配置の枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintFrameRotated()
		const Ellipse& overwriteFrameRotated(MutableImageView dst, double rotation, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 回転した楕円の枠を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param rotation 回転角度（時計回りのラジアン）
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintFrameRotated()
		const Ellipse& overwriteFrameRotated(MutableImageView dst, double rotation, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintArc
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円弧を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 角度の大きさ（ラジアン、負は反時計回り）
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintArc(ImagePaintTarget, LineCap, LineCap, double, double, double, double, const Color&, EnableAntialiasing) const
		const Ellipse& paintArc(ImagePaintTarget dst, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 楕円弧を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param lineCap 両端の線端
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 角度の大きさ（ラジアン、負は反時計回り）
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintArc(ImagePaintTarget, LineCap, LineCap, double, double, double, double, const Color&, EnableAntialiasing) const
		const Ellipse& paintArc(ImagePaintTarget dst, LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 楕円弧を画像に描き込みます。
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
		/// @pre 座標・角度・太さと計算途中の値が有限であること。
		/// @remark 半軸が 0 以下、太さが負、または太さの合計が 0 の場合は描きません。全周以上では線端を付けず paintFrame() と一致し、内側は中軸までに制限します。
		const Ellipse& paintArc(ImagePaintTarget dst, LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteArc
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円弧を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 角度の大きさ（ラジアン、負は反時計回り）
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintArc()
		const Ellipse& overwriteArc(MutableImageView dst, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 楕円弧を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param lineCap 両端の線端
		/// @param startAngle 開始角度（12 時方向を 0 とする時計回りのラジアン）
		/// @param angle 角度の大きさ（ラジアン、負は反時計回り）
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see paintArc()
		const Ellipse& overwriteArc(MutableImageView dst, LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 楕円弧を画像に上書きします。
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
		const Ellipse& overwriteArc(MutableImageView dst, LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円を描きます。
		/// @param color 楕円の色
		/// @return *this
		const Ellipse& draw(const ColorF& color = Palette::White) const;

		/// @brief 楕円を描きます。
		/// @param innerColor 楕円の内側の色
		/// @param outerColor 楕円の外側の色
		/// @return *this
		const Ellipse& draw(const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 楕円を描きます。
		/// @param topColor 楕円の上側の色
		/// @param bottomColor 楕円の下側の色
		/// @return *this
		const Ellipse& draw(Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 楕円を描きます。
		/// @param leftColor 楕円の左側の色
		/// @param rightColor 楕円の右側の色
		/// @return *this
		const Ellipse& draw(Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 楕円を描きます。
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Ellipse& draw(const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の枠を描きます
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 枠の色
		/// @return *this
		const Ellipse& drawFrame(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 楕円の枠を描きます
		/// @param thickness 枠の太さ（ピクセル）
		/// @param innerColor 内側部分の枠の色
		/// @param outerColor 外側部分の枠の色
		/// @return *this
		const Ellipse& drawFrame(double thickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 楕円の枠を描きます。
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ（ピクセル）
		/// @param color 枠の色
		/// @return *this
		const Ellipse& drawFrame(double innerThickness, double outerThickness, const ColorF& color = Palette::White) const;

		/// @brief 楕円の枠を描きます。
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ（ピクセル）
		/// @param innerColor 内側部分の枠の色
		/// @param outerColor 外側部分の枠の色
		/// @return *this
		const Ellipse& drawFrame(double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 楕円の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Ellipse& drawFrame(double thickness, const Brush2D& brush) const;

		/// @brief 楕円の枠を描きます。
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Ellipse& drawFrame(double innerThickness, double outerThickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawRotated
		//
		////////////////////////////////////////////////////////////////

		/// @anchor ellipse_draw_rotated
		/// @brief 回転した楕円を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param color 楕円の色
		/// @remark 各軸の長さには絶対値を使用します。いずれかの軸が 0 なら描画しません。
		/// @return *this
		const Ellipse& drawRotated(double rotation, const ColorF& color = Palette::White) const;

		/// @brief 回転した楕円を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param innerColor 楕円の内側の色
		/// @param outerColor 楕円の外側の色
		/// @see @ref ellipse_draw_rotated
		/// @return *this
		const Ellipse& drawRotated(double rotation, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 回転した楕円を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param topColor 楕円の上側の色
		/// @param bottomColor 楕円の下側の色
		/// @remark グラデーションは楕円とともに回転します。
		/// @see @ref ellipse_draw_rotated
		/// @return *this
		const Ellipse& drawRotated(double rotation, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 回転した楕円を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param leftColor 楕円の左側の色
		/// @param rightColor 楕円の右側の色
		/// @remark グラデーションは楕円とともに回転します。
		/// @see @ref ellipse_draw_rotated
		/// @return *this
		const Ellipse& drawRotated(double rotation, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 回転した楕円を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param brush 模様またはグラデーション
		/// @see @ref ellipse_draw_rotated
		/// @remark rotation はブラシの座標には適用しません。
		/// @return *this
		const Ellipse& drawRotated(double rotation, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawFrameRotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 回転した楕円の枠を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 枠の色
		/// @see @ref ellipse_draw_frame_rotated
		/// @return *this
		const Ellipse& drawFrameRotated(double rotation, double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 回転した楕円の枠を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param thickness 枠の太さ（ピクセル）
		/// @param innerColor 内側部分の枠の色
		/// @param outerColor 外側部分の枠の色
		/// @see @ref ellipse_draw_frame_rotated
		/// @return *this
		const Ellipse& drawFrameRotated(double rotation, double thickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @anchor ellipse_draw_frame_rotated
		/// @brief 回転した楕円の枠を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ（ピクセル）
		/// @param color 枠の色
		/// @remark 各軸の長さには絶対値を使用します。いずれかの軸が 0、または太さの合計が 0 以下なら描画しません。
		/// @remark 内側への太さが曲率半径を超える部分では、枠が折り返して重なることがあります。
		/// @return *this
		const Ellipse& drawFrameRotated(double rotation, double innerThickness, double outerThickness, const ColorF& color = Palette::White) const;

		/// @brief 回転した楕円の枠を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ（ピクセル）
		/// @param innerColor 内側部分の枠の色
		/// @param outerColor 外側部分の枠の色
		/// @see @ref ellipse_draw_frame_rotated
		/// @return *this
		const Ellipse& drawFrameRotated(double rotation, double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 回転した楕円の枠を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @see @ref ellipse_draw_frame_rotated
		/// @remark rotation はブラシの座標には適用しません。
		/// @return *this
		const Ellipse& drawFrameRotated(double rotation, double thickness, const Brush2D& brush) const;

		/// @brief 回転した楕円の枠を描きます。
		/// @param rotation 中心を基準とする時計回りの回転角（ラジアン）
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @see @ref ellipse_draw_frame_rotated
		/// @remark rotation はブラシの座標には適用しません。
		/// @return *this
		const Ellipse& drawFrameRotated(double rotation, double innerThickness, double outerThickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawDashedFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の破線を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param color 色
		/// @return *this
		const Ellipse& drawDashedFrame(double thickness, const RectangularDashStyle& style = {}, const ColorF& color = Palette::White) const;

		/// @brief 楕円の破線を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param innerColor 内側部分の色
		/// @param outerColor 外側部分の色
		/// @return *this
		const Ellipse& drawDashedFrame(double thickness, const RectangularDashStyle& style, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 楕円の破線を描きます。
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param color 色
		/// @return *this
		const Ellipse& drawDashedFrame(double innerThickness, double outerThickness, const RectangularDashStyle& style = {}, const ColorF& color = Palette::White) const;

		/// @brief 楕円の破線を描きます。
		/// @param innerThickness 基準の楕円から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の楕円から外側方向への枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param innerColor 内側部分の色
		/// @param outerColor 外側部分の色
		/// @return *this
		const Ellipse& drawDashedFrame(double innerThickness, double outerThickness, const RectangularDashStyle& style, const ColorF& innerColor, const ColorF& outerColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawArc
		//
		////////////////////////////////////////////////////////////////

		/// @anchor ellipse_draw_arc
		/// @brief 平らな線端（Flat）で、楕円の法線方向に幅を持つ弧を描きます。
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param color 弧の色
		/// @remark 各軸の長さには絶対値を使用します。いずれかの軸が 0、または太さの合計が 0 以下なら描画しません。
		/// @remark 角度の絶対値が全周以上なら一周を描き、線端を省きます。角度 0 では Round / Square の線端だけを描きます。
		/// @remark 内側への太さが曲率半径を超える部分では、枠が折り返して重なることがあります。
		/// @return *this
		const Ellipse& drawArc(double startAngle, double angle, double innerThickness = 1.0, double outerThickness = 0.0, const ColorF& color = Palette::White) const;

		/// @brief 平らな線端（Flat）で、楕円の法線方向に幅を持つ弧を描きます。
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param innerColor 内側の色
		/// @param outerColor 外側の色
		/// @see @ref ellipse_draw_arc
		/// @return *this
		const Ellipse& drawArc(double startAngle, double angle, double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @anchor ellipse_draw_arc_gradient
		/// @brief 平らな線端（Flat）で、楕円の法線方向に幅を持つ弧を描きます。
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param startColor 始点側の色
		/// @param endColor 終点側の色
		/// @see @ref ellipse_draw_arc
		/// @remark 色は線端の延長を含む長さに沿って補間します。
		/// @return *this
		const Ellipse& drawArc(double startAngle, double angle, double innerThickness, double outerThickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor) const;

		/// @brief 平らな線端（Flat）で、楕円の法線方向に幅を持つ弧を描きます。
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param brush 模様またはグラデーション
		/// @see @ref ellipse_draw_arc
		/// @return *this
		const Ellipse& drawArc(double startAngle, double angle, double innerThickness, double outerThickness, const Brush2D& brush) const;

		/// @brief 楕円の法線方向に幅を持つ弧を描きます。
		/// @param lineCap 線端のスタイル
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param color 弧の色
		/// @see @ref ellipse_draw_arc
		/// @return *this
		const Ellipse& drawArc(LineCap lineCap, double startAngle, double angle, double innerThickness = 1.0, double outerThickness = 0.0, const ColorF& color = Palette::White) const;

		/// @brief 楕円の法線方向に幅を持つ弧を描きます。
		/// @param lineCap 線端のスタイル
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param innerColor 内側の色
		/// @param outerColor 外側の色
		/// @see @ref ellipse_draw_arc
		/// @return *this
		const Ellipse& drawArc(LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 楕円の法線方向に幅を持つ弧を描きます。
		/// @param lineCap 線端のスタイル
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param startColor 始点側の色
		/// @param endColor 終点側の色
		/// @see @ref ellipse_draw_arc_gradient
		/// @return *this
		const Ellipse& drawArc(LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor) const;

		/// @brief 楕円の法線方向に幅を持つ弧を描きます。
		/// @param lineCap 線端のスタイル
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param brush 模様またはグラデーション
		/// @see @ref ellipse_draw_arc
		/// @return *this
		const Ellipse& drawArc(LineCap lineCap, double startAngle, double angle, double innerThickness, double outerThickness, const Brush2D& brush) const;

		/// @brief 楕円の法線方向に幅を持つ弧を描きます。
		/// @param startCap 開始角側の線端
		/// @param endCap 終了角側の線端
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param color 弧の色
		/// @see @ref ellipse_draw_arc
		/// @return *this
		const Ellipse& drawArc(LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness = 1.0, double outerThickness = 0.0, const ColorF& color = Palette::White) const;

		/// @brief 楕円の法線方向に幅を持つ弧を描きます。
		/// @param startCap 開始角側の線端
		/// @param endCap 終了角側の線端
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param innerColor 内側の色
		/// @param outerColor 外側の色
		/// @see @ref ellipse_draw_arc
		/// @return *this
		const Ellipse& drawArc(LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 楕円の法線方向に幅を持つ弧を描きます。
		/// @param startCap 開始角側の線端
		/// @param endCap 終了角側の線端
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param startColor 始点側の色
		/// @param endColor 終点側の色
		/// @see @ref ellipse_draw_arc_gradient
		/// @return *this
		const Ellipse& drawArc(LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, Arg::start_<ColorF> startColor, Arg::end_<ColorF> endColor) const;

		/// @brief 楕円の法線方向に幅を持つ弧を描きます。
		/// @param startCap 開始角側の線端
		/// @param endCap 終了角側の線端
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 楕円から内側への太さ
		/// @param outerThickness 楕円から外側への太さ
		/// @param brush 模様またはグラデーション
		/// @see @ref ellipse_draw_arc
		/// @return *this
		const Ellipse& drawArc(LineCap startCap, LineCap endCap, double startAngle, double angle, double innerThickness, double outerThickness, const Brush2D& brush) const;

		/// @brief 指定した線のスタイルで弧を描きます。
		/// @param style 線のスタイル
		/// @param startAngle 中心から見た開始方向（ラジアン、上方向から時計回り）
		/// @param angle 弧の角度（ラジアン、負は反時計回り）
		/// @param innerThickness 基準の図形から内側への太さ
		/// @param outerThickness 基準の図形から外側への太さ
		/// @param color 色
		/// @see @ref styled_arc_drawing
		/// @see @ref ellipse_draw_arc
		/// @remark 破線の配置は、内外の輪郭の中央を通る線の近似弧長に基づきます。
		/// @return *this
		const Ellipse& drawArc(const LineStyle& style, double startAngle, double angle, double innerThickness = 1.0, double outerThickness = 0.0, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawPie
		//
		////////////////////////////////////////////////////////////////

		/// @brief 楕円の扇形を描きます。
		/// @param startAngle 扇形の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 扇形の角度（ラジアン、正は時計回り、負は反時計回り。絶対値が 2π 以上なら楕円全体）
		/// @param color 扇形の色
		/// @return *this
		const Ellipse& drawPie(double startAngle, double angle, const ColorF& color = Palette::White) const;

		/// @brief 楕円の扇形を描きます。
		/// @param startAngle 扇形の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 扇形の角度（ラジアン、正は時計回り、負は反時計回り。絶対値が 2π 以上なら楕円全体）
		/// @param innerColor 扇の中心部分の色
		/// @param outerColor 扇の外側部分の色
		/// @return *this
		const Ellipse& drawPie(double startAngle, double angle, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 楕円の扇形を描きます。
		/// @param startAngle 扇形の開始角度（ラジアン, 0 時の方向から時計回り）
		/// @param angle 扇形の角度（ラジアン、正は時計回り、負は反時計回り。絶対値が 2π 以上なら楕円全体）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Ellipse& drawPie(double startAngle, double angle, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 出力ストリームに Ellipse の内容を出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value Ellipse
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Ellipse& value)
		{
			return output << CharType('(')
				<< value.x << CharType(',') << CharType(' ')
				<< value.y << CharType(',') << CharType(' ')
				<< value.a << CharType(',') << CharType(' ')
				<< value.b << CharType(')');
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力ストリームから Ellipse の内容を読み込みます。
		/// @tparam CharType 入力ストリームの文字型
		/// @param input 入力ストリーム
		/// @param value Ellipse の格納先
		/// @return 入力ストリーム
		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, Ellipse& value)
		{
			CharType unused;
			return input >> unused
				>> value.x >> unused
				>> value.y >> unused
				>> value.a >> unused
				>> value.b >> unused;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief Ellipse を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value Ellipse
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const Ellipse& value);
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::Ellipse>
{
	std::string tag;

	constexpr auto parse(format_parse_context& ctx)
	{
		return s3d::FmtHelper::GetFormatTag(tag, ctx);
	}

	format_context::iterator format(const s3d::Ellipse& value, format_context& ctx) const;
};

template <>
struct fmt::formatter<s3d::Ellipse, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::Ellipse& value, s3d::BufferContext& ctx) const;
};

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::Ellipse>
{
	[[nodiscard]]
	size_t operator ()(const s3d::Ellipse& value) const noexcept
	{
		return value.hash();
	}
};
