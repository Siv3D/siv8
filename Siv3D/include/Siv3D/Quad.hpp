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
# include "Colors.hpp"
# include "Brush2D.hpp"
# include "JoinStyle.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Quad
	//
	////////////////////////////////////////////////////////////////

	/// @brief 凸四角形
	/// @remark 幾何判定では、凸な境界に沿って頂点を並べます。時計回り・反時計回りの両方を扱い、面積を保つ隣接頂点の共線も許容します。凹形状・自己交差・境界順でない入力の結果は保証しません。
	/// @remark 縮退は、`{ A, B, C, C }`, `{ A, B, B, C }`, `{ A, A, B, C }`, `{ A, B, C, A }` を三角形 ABC、`{ A, B, B, A }`, `{ A, A, B, B }` を線分 AB、`{ A, A, A, A }` を点 A として扱います。その他の縮退の結果は保証しません。
	struct Quad
	{
		/// @brief 四角形の座標を表現する型
		using position_type	= Vec2;

		/// @brief 四角形の座標の成分の型
		using value_type	= position_type::value_type;

		/// @brief 四角形の点 0 の座標
		position_type p0;

		/// @brief 四角形の点 1 の座標
		position_type p1;

		/// @brief 四角形の点 2 の座標
		position_type p2;

		/// @brief 四角形の点 3 の座標
		position_type p3;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Quad() = default;

		/// @brief 四角形を作成します。
		/// @param x0 点 0 の X 座標
		/// @param y0 点 0 の Y 座標
		/// @param x1 点 1 の X 座標
		/// @param y1 点 1 の Y 座標
		/// @param x2 点 2 の X 座標
		/// @param y2 点 2 の Y 座標
		/// @param x3 点 3 の X 座標
		/// @param y3 点 3 の Y 座標
		[[nodiscard]]
		constexpr Quad(value_type x0, value_type y0, value_type x1, value_type y1, value_type x2, value_type y2, value_type x3, value_type y3) noexcept;

		/// @brief 四角形を作成します。
		/// @param x0 点 0 の X 座標
		/// @param y0 点 0 の Y 座標
		/// @param x1 点 1 の X 座標
		/// @param y1 点 1 の Y 座標
		/// @param x2 点 2 の X 座標
		/// @param y2 点 2 の Y 座標
		/// @param x3 点 3 の X 座標
		/// @param y3 点 3 の Y 座標
		[[nodiscard]]
		constexpr Quad(Concept::Arithmetic auto x0, Concept::Arithmetic auto y0, Concept::Arithmetic auto x1, Concept::Arithmetic auto y1, Concept::Arithmetic auto x2, Concept::Arithmetic auto y2, Concept::Arithmetic auto x3, Concept::Arithmetic auto y3) noexcept;

		/// @brief 四角形を作成します。
		/// @param _p0 点 0 の座標
		/// @param _p1 点 1 の座標
		/// @param _p2 点 2 の座標
		/// @param _p3 点 3 の座標
		[[nodiscard]]
		constexpr Quad(const position_type& _p0, const position_type& _p1, const position_type& _p2, const position_type& _p3) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの Quad が等しいかを返します。
		/// @param lhs 一方の Quad
		/// @param rhs もう一方の Quad
		/// @return 2 つの Quad が等しい場合 true, それ以外の場合は false
		[[nodiscard]]
		friend constexpr bool operator ==(const Quad& lhs, const Quad& rhs) noexcept
		{
			return ((lhs.p0 == rhs.p0)
				&& (lhs.p1 == rhs.p1)
				&& (lhs.p2 == rhs.p2)
				&& (lhs.p3 == rhs.p3));
		}

		////////////////////////////////////////////////////////////////
		//
		//	withP0
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の点 0 の座標を変更した新しい四角形を返します。
		/// @param _x 新しい点 0 の X 座標
		/// @param _y 新しい点 0 の Y 座標
		/// @return 新しい点 0 の座標を持つ新しい四角形
		[[nodiscard]]
		constexpr Quad withP0(value_type _x, value_type _y) const noexcept;

		/// @brief 四角形の点 0 の座標を変更した新しい四角形を返します。
		/// @param _p0 新しい点 0 の座標
		/// @return 新しい点 0 の座標を持つ新しい四角形
		[[nodiscard]]
		constexpr Quad withP0(position_type _p0) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withP1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の点 1 の座標を変更した新しい四角形を返します。
		/// @param _x 新しい点 1 の X 座標
		/// @param _y 新しい点 1 の Y 座標
		/// @return 新しい点 1 の座標を持つ新しい四角形
		[[nodiscard]]
		constexpr Quad withP1(value_type _x, value_type _y) const noexcept;

		/// @brief 四角形の点 1 の座標を変更した新しい四角形を返します。
		/// @param _p1 新しい点 1 の座標
		/// @return 新しい点 1 の座標を持つ新しい四角形
		[[nodiscard]]
		constexpr Quad withP1(position_type _p1) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withP2
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の点 2 の座標を変更した新しい四角形を返します。
		/// @param _x 新しい点 2 の X 座標
		/// @param _y 新しい点 2 の Y 座標
		/// @return 新しい点 2 の座標を持つ新しい四角形
		[[nodiscard]]
		constexpr Quad withP2(value_type _x, value_type _y) const noexcept;

		/// @brief 四角形の点 2 の座標を変更した新しい四角形を返します。
		/// @param _p2 新しい点 2 の座標
		/// @return 新しい点 2 の座標を持つ新しい四角形
		[[nodiscard]]
		constexpr Quad withP2(position_type _p2) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withP3
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の点 3 の座標を変更した新しい四角形を返します。
		/// @param _x 新しい点 3 の X 座標
		/// @param _y 新しい点 3 の Y 座標
		/// @return 新しい点 3 の座標を持つ新しい四角形
		[[nodiscard]]
		constexpr Quad withP3(value_type _x, value_type _y) const noexcept;

		/// @brief 四角形の点 3 の座標を変更した新しい四角形を返します。
		/// @param _p3 新しい点 3 の座標
		/// @return 新しい点 3 の座標を持つ新しい四角形
		[[nodiscard]]
		constexpr Quad withP3(position_type _p3) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の各頂点の座標を変更します。
		/// @param x0 点 0 の X 座標
		/// @param y0 点 0 の Y 座標
		/// @param x1 点 1 の X 座標
		/// @param y1 点 1 の Y 座標
		/// @param x2 点 2 の X 座標
		/// @param y2 点 2 の Y 座標
		/// @param x3 点 3 の X 座標
		/// @param y3 点 3 の Y 座標
		/// @return *this
		constexpr Quad& set(value_type x0, value_type y0, value_type x1, value_type y1, value_type x2, value_type y2, value_type x3, value_type y3) noexcept;

		/// @brief 四角形の各頂点の座標を変更します。
		/// @param _p0 点 0 の座標
		/// @param _p1 点 1 の座標
		/// @param _p2 点 2 の座標
		/// @param _p3 点 3 の座標
		/// @return *this
		constexpr Quad& set(const position_type& _p0, const position_type& _p1, const position_type& _p2, const position_type& _p3) noexcept;

		/// @brief 四角形を変更します。
		/// @param triangle 新しい四角形
		/// @return *this
		constexpr Quad& set(const Quad& triangle) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を平行移動した新しい四角形を返します。
		/// @param x X 方向の移動距離
		/// @param y Y 方向の移動距離
		/// @return 平行移動した新しい四角形
		[[nodiscard]]
		constexpr Quad movedBy(value_type x, value_type y) const noexcept;

		/// @brief 四角形を平行移動した新しい四角形を返します。
		/// @param v 移動距離
		/// @return 平行移動した新しい四角形
		[[nodiscard]]
		constexpr Quad movedBy(position_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を平行移動します。
		/// @param x X 方向の移動距離
		/// @param y Y 方向の移動距離
		/// @return *this
		constexpr Quad& moveBy(value_type x, value_type y) noexcept;

		/// @brief 四角形を平行移動します。
		/// @param v 移動距離
		/// @return *this
		constexpr Quad& moveBy(position_type v) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 座標をオフセットした新しい四角形を返します。
		/// @param x X 軸方向のオフセット量
		/// @param y Y 軸方向のオフセット量
		/// @return オフセットした新しい四角形
		[[nodiscard]]
		constexpr Quad withOffset(value_type x, value_type y) const noexcept;

		/// @brief 座標をオフセットした新しい四角形を返します。
		/// @param v オフセット量
		/// @return オフセットした新しい四角形
		[[nodiscard]]
		constexpr Quad withOffset(position_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸方向にオフセットした新しい四角形を返します。
		/// @param x X 軸方向のオフセット量
		/// @return オフセットした新しい四角形
		[[nodiscard]]
		constexpr Quad withOffsetX(value_type x) const noexcept;

		/// @brief Y 軸方向にオフセットした新しい四角形を返します。
		/// @param y Y 軸方向のオフセット量
		/// @return オフセットした新しい四角形
		[[nodiscard]]
		constexpr Quad withOffsetY(value_type y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	stretched
		//
		////////////////////////////////////////////////////////////////

		/// @brief 辺を外側に拡大または内側に縮小した新しい四角形を返します。
		/// @param size 拡大縮小の量（正の値で外側に拡大、負の値で内側に縮小）
		/// @return 拡大縮小した新しい四角形
		[[nodiscard]]
		Quad stretched(value_type size) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標を中心に回転させた新しい四角形を返します。
		/// @param x 回転の中心の X 座標
		/// @param y 回転の中心の Y 座標
		/// @param angle 回転角度（ラジアン）
		/// @return 回転させた新しい四角形
		[[nodiscard]]
		Quad rotatedAt(value_type x, value_type y, value_type angle) const noexcept;

		/// @brief 指定した座標を中心に回転させた新しい四角形を返します。
		/// @param pos 回転の中心の座標
		/// @param angle 回転角度（ラジアン）
		/// @return 回転させた新しい四角形
		[[nodiscard]]
		Quad rotatedAt(position_type pos, value_type angle) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFromOrigin
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点を基準に拡大縮小した新しい四角形を返します。
		/// @param s 拡大倍率
		/// @return 拡大縮小した新しい四角形
		[[nodiscard]]
		constexpr Quad scaledFromOrigin(value_type s) const noexcept;

		/// @brief 原点を基準に拡大縮小した新しい四角形を返します。
		/// @param sx X 方向の拡大倍率
		/// @param sy Y 方向の拡大倍率
		/// @return 拡大縮小した新しい四角形
		[[nodiscard]]
		constexpr Quad scaledFromOrigin(value_type sx, value_type sy) const noexcept;

		/// @brief 原点を基準に拡大縮小した新しい四角形を返します。
		/// @param s X 方向および Y 方向の拡大倍率
		/// @return 拡大縮小した新しい四角形
		[[nodiscard]]
		constexpr Quad scaledFromOrigin(Vec2 s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaleFromOrigin
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点を基準に拡大縮小します。
		/// @param s 拡大倍率
		/// @return *this
		constexpr Quad& scaleFromOrigin(value_type s) noexcept;

		/// @brief 原点を基準に拡大縮小します。
		/// @param sx X 方向の拡大倍率
		/// @param sy Y 方向の拡大倍率
		/// @return *this
		constexpr Quad& scaleFromOrigin(value_type sx, value_type sy) noexcept;

		/// @brief 原点を基準に拡大縮小します。
		/// @param s X 方向および Y 方向の拡大倍率
		/// @return *this
		constexpr Quad& scaleFromOrigin(Vec2 s) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を基準に拡大縮小した新しい四角形を返します。
		/// @param pos 基準位置
		/// @param s 拡大倍率
		/// @return 拡大縮小した新しい四角形
		[[nodiscard]]
		constexpr Quad scaledFrom(position_type pos, value_type s) const noexcept;

		/// @brief 指定した位置を基準に拡大縮小した新しい四角形を返します。
		/// @param pos 基準位置
		/// @param sx X 方向の拡大倍率
		/// @param sy Y 方向の拡大倍率
		/// @return 拡大縮小した新しい四角形
		[[nodiscard]]
		constexpr Quad scaledFrom(position_type pos, value_type sx, value_type sy) const noexcept;

		/// @brief 指定した位置を基準に拡大縮小した新しい四角形を返します。
		/// @param pos 基準位置
		/// @param s X 方向および Y 方向の拡大倍率
		/// @return 拡大縮小した新しい四角形
		[[nodiscard]]
		constexpr Quad scaledFrom(position_type pos, Vec2 s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaleFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を基準に拡大縮小します。
		/// @param pos 基準位置
		/// @param s 拡大倍率
		/// @return *this
		constexpr Quad& scaleFrom(position_type pos, value_type s) noexcept;

		/// @brief 指定した位置を基準に拡大縮小します。
		/// @param pos 基準位置
		/// @param sx X 方向の拡大倍率
		/// @param sy Y 方向の拡大倍率
		/// @return *this
		constexpr Quad& scaleFrom(position_type pos, value_type sx, value_type sy) noexcept;

		/// @brief 指定した位置を基準に拡大縮小します。
		/// @param pos 基準位置
		/// @param s X 方向および Y 方向の拡大倍率
		/// @return *this
		constexpr Quad& scaleFrom(position_type pos, Vec2 s) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isClockwise
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の頂点が時計回りであるかを返します。
		/// @return 頂点が時計回りである場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isClockwise() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isConvex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形が凸四角形であるかを返します。
		/// @return 四角形が凸四角形である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isConvex() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasArea
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形が面積を持つかを返します。
		/// @return 四角形が面積を持つ場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool hasArea() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	centroidX, centroidY
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の重心の X 座標を返します。
		/// @return 四角形の重心の X 座標
		[[nodiscard]]
		constexpr value_type centroidX() const noexcept;

		/// @brief 四角形の重心の Y 座標を返します。
		/// @return 四角形の重心の Y 座標
		[[nodiscard]]
		constexpr value_type centroidY() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	centroid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の重心を返します。
		/// @return 四角形の重心
		[[nodiscard]]
		constexpr position_type centroid() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vertices
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の頂点の座標を配列として返します。
		/// @return 四角形の頂点の座標を格納した配列
		[[nodiscard]]
		constexpr std::array<position_type, 4> vertices() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	sides
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の辺を配列として返します。
		/// @return 四角形の辺を格納した配列
		[[nodiscard]]
		constexpr std::array<Line, 4> sides() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vertexAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの頂点への参照を返します。
		/// @param index 頂点のインデックス（0 が p0, 1 が p1, 2 が p2, 3 が p3）
		/// @return 指定したインデックスの頂点への参照
		/// @throw std::out_of_range index が範囲外の場合
		[[nodiscard]]
		position_type& vertexAtIndex(size_t index);

		/// @brief 指定したインデックスの頂点への参照を返します。
		/// @param index 頂点のインデックス（0 が p0, 1 が p1, 2 が p2, 3 が p3）
		/// @return 指定したインデックスの頂点への参照
		/// @throw std::out_of_range index が範囲外の場合
		[[nodiscard]]
		const position_type& vertexAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	pointAtLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の周上の指定した距離に対応する座標を返します。
		/// @param length 距離（p0-p1-p2-p3 の順）
		/// @return 四角形の周上の指定した距離に対応する座標
		[[nodiscard]]
		Vec2 pointAtLength(double length) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	p0p1, p1p2, p2p3, p3p0
		//
		////////////////////////////////////////////////////////////////

		/// @brief p0 から p1 への線分を返します。
		/// @return p0 から p1 への線分
		[[nodiscard]]
		constexpr Line p0p1() const noexcept;

		/// @brief p1 から p2 への線分を返します。
		/// @return p1 から p2 への線分
		[[nodiscard]]
		constexpr Line p1p2() const noexcept;

		/// @brief p2 から p3 への線分を返します。
		/// @return p2 から p3 への線分
		[[nodiscard]]
		constexpr Line p2p3() const noexcept;

		/// @brief p3 から p0 への線分を返します。
		/// @return p3 から p0 への線分
		[[nodiscard]]
		constexpr Line p3p0() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	p1p0, p2p1, p3p2, p0p3
		//
		////////////////////////////////////////////////////////////////

		/// @brief p1 から p0 への線分を返します。
		/// @return p1 から p0 への線分
		[[nodiscard]]
		constexpr Line p1p0() const noexcept;

		/// @brief p2 から p1 への線分を返します。
		/// @return p2 から p1 への線分
		[[nodiscard]]
		constexpr Line p2p1() const noexcept;

		/// @brief p3 から p2 への線分を返します。
		/// @return p3 から p2 への線分
		[[nodiscard]]
		constexpr Line p3p2() const noexcept;

		/// @brief p0 から p3 への線分を返します。
		/// @return p0 から p3 への線分
		[[nodiscard]]
		constexpr Line p0p3() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	interpolatedPointAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の周の長さを 1 として、周上の指定した位置に対応する座標を返します。
		/// @param t 位置（p0-p1-p2-p3 の順、周の長さを 1 とした場合の位置）
		/// @return 四角形の周上の指定した位置に対応する座標
		[[nodiscard]]
		Vec2 interpolatedPointAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	sideAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの辺を Line として返します。
		/// @param index インデックス（0 が p0-p1, 1 が p1-p2, 2 が p2-p3, 3 が p3-p0）
		/// @return 指定したインデックスの辺
		/// @throw std::out_of_range index が範囲外の場合
		[[nodiscard]]
		constexpr Line sideAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	sideIndexAtLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の周上の指定した距離に対応する辺のインデックスを返します。
		/// @param length 距離（p0-p1-p2-p3 の順）
		/// @return 四角形の周上の指定した距離に対応する辺のインデックス（0 が p0-p1, 1 が p1-p2, 2 が p2-p3, 3 が p3-p0）
		[[nodiscard]]
		size_t sideIndexAtLength(double length) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	triangleAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を構成する 2 つの三角形のうち、指定したインデックスの三角形を返します。
		/// @param index 三角形のインデックス（0 または 1）
		/// @return 指定したインデックスの三角形
		[[nodiscard]]
		constexpr Triangle triangleAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	area
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の面積を返します。
		/// @return 四角形の面積
		[[nodiscard]]
		constexpr value_type area() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	perimeter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の周の長さを返します。
		/// @return 四角形の周の長さ
		[[nodiscard]]
		value_type perimeter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	boundingRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を囲む最小の長方形を返します。
		/// @return 四角形を囲む最小の長方形
		[[nodiscard]]
		RectF boundingRect() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	boundingCircle
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を囲む最小の円を返します。
		/// @return 四角形を囲む最小の円
		[[nodiscard]]
		Circle boundingCircle() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	outline
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の輪郭を LineString として返します。
		/// @param closeRing 頂点配列の終点を始点と重ねるか
		/// @return 四角形の輪郭の LineString
		[[nodiscard]]
		LineString outline(CloseRing closeRing = CloseRing::No) const;

		/// @brief 四角形の輪郭の一部を LineString として返します。
		/// @param distanceFromOrigin 開始地点の距離（四角形の頂点から時計回りでの距離）
		/// @param length 長さ
		/// @return 四角形の輪郭の一部の LineString
		[[nodiscard]]
		LineString outline(double distanceFromOrigin, double length) const;

		////////////////////////////////////////////////////////////////
		//
		//	outer
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の頂点の配列 { p0, p1, p2, p3 } を返します。
		/// @return 四角形の頂点の配列 { p0, p1, p2, p3 }
		[[nodiscard]]
		Array<Vec2> outer() const;

		////////////////////////////////////////////////////////////////
		//
		//	ring
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の頂点の配列 { p0, p1, p2, p3, p0 } を返します。
		/// @return 四角形の頂点の配列 { p0, p1, p2, p3, p0 }
		[[nodiscard]]
		Array<Vec2> ring() const;

		////////////////////////////////////////////////////////////////
		//
		//	asPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を Polygon として返します。
		/// @return 四角形の Polygon
		[[nodiscard]]
		Polygon asPolygon() const;

		////////////////////////////////////////////////////////////////
		//
		//	rounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 角を丸めて作成した、新しい多角形を返します。分割数は半径に応じて自動的に決定されます。
		/// @param round 角の半径
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 新しい多角形
		[[nodiscard]]
		Polygon rounded(double round, const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeMiterBufferPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 辺を外側に拡大または内側に縮小した新しい多角形を返します。
		/// @param distance 拡大縮小の量（正の値で外側に拡大、負の値で内側に縮小）
		/// @return 拡大縮小した新しい多角形
		/// @remark 縮小時に三角形になる場合にも正しく処理されます。
		[[nodiscard]]
		Polygon computeMiterBufferPolygon(double distance) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeRoundBufferPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を丸く太らせて作成した、新しい多角形を返します。分割数は半径に応じて自動的に決定されます。
		/// @param distance 太らせる距離
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 新しい多角形。distance が 0 以下の場合は空の多角形
		[[nodiscard]]
		Polygon computeRoundBufferPolygon(double distance, const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の四角形との線形補間を計算します。
		/// @param other 別の四角形
		/// @param f 補間係数
		/// @return 線形補間された四角形
		[[nodiscard]]
		constexpr Quad lerp(const Quad& other, double f) const noexcept;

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
			requires detail::SupportsOverlaps<Quad, Shape2DType>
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
			requires detail::SupportsContains<Quad, Shape2DType>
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

		/// @brief 四角形が現在のフレームで左クリックされ始めたかを返します。
		/// @return 四角形が現在のフレームで左クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftClicked() const noexcept;

		/// @brief 四角形が左クリックされているかを返します。
		/// @return 四角形が左クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftPressed() const noexcept;

		/// @brief 現在のフレームで四角形への左クリックが離されたかを返します。
		/// @return 現在のフレームで四角形への左クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rightClicked, rightPressed, rightReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形が現在のフレームで右クリックされ始めたかを返します。
		/// @return 四角形が現在のフレームで右クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightClicked() const noexcept;

		/// @brief 四角形が右クリックされているかを返します。
		/// @return 四角形が右クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightPressed() const noexcept;

		/// @brief 現在のフレームで四角形への右クリックが離されたかを返します。
		/// @return 現在のフレームで四角形への右クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	mouseOver
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形上にマウスカーソルがあるかを返します。
		/// @return 四角形上にマウスカーソルがある場合 true, それ以外の場合は false
		[[nodiscard]]
		bool mouseOver() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Quad& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Quad& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の枠を Bevel 結合で Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 枠の太さ。0 以下の場合は何もしません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see paintFrame(ImagePaintTarget, JoinStyle, double, const Color&, EnableAntialiasing) const
		const Quad& paintFrame(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 角の結合方法を指定して、四角形の中央配置の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param joinStyle 角の結合方法
		/// @param thickness 枠の太さ。0 以下の場合は何もしません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 凹形状や自己交差でも、辺と角の領域を合わせて一度だけ合成します。
		/// @remark 隣り合う重複点を除いて 3 点未満になる場合は何もしません。
		/// @remark Bevel と Miter は、直線上の折り返しに角を追加しません。
		/// @return *this
		const Quad& paintFrame(ImagePaintTarget dst, JoinStyle joinStyle, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 四角形の内側と外側の太さを指定して、枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param innerThickness 輪郭から内側への太さ
		/// @param outerThickness 輪郭から外側への太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 頂点の回り順にかかわらず、偶奇規則による塗りつぶし領域を内側とします。角は Bevel 結合になります。
		/// @remark 太さが負、両方の太さが 0、または塗りつぶし領域を持たない場合は何もしません。
		/// @return *this
		const Quad& paintFrame(ImagePaintTarget dst, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 四角形の内側と外側の太さを指定して、枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param joinStyle 角の結合方法
		/// @param innerThickness 輪郭から内側への太さ
		/// @param outerThickness 輪郭から外側への太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 頂点の回り順にかかわらず、偶奇規則による塗りつぶし領域を内側とします。
		/// @remark 太さが負、両方の太さが 0、または塗りつぶし領域を持たない場合は何もしません。
		/// @return *this
		const Quad& paintFrame(ImagePaintTarget dst, JoinStyle joinStyle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の枠を Bevel 結合で Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 枠の太さ。0 以下の場合は何もしません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		/// @see overwriteFrame(MutableImageView, JoinStyle, double, const Color&, EnableAntialiasing) const
		const Quad& overwriteFrame(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 角の結合方法を指定して、四角形の中央配置の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param joinStyle 角の結合方法
		/// @param thickness 枠の太さ。0 以下の場合は何もしません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 凹形状や自己交差でも、辺と角の領域を合わせて一度だけ合成します。
		/// @remark 隣り合う重複点を除いて 3 点未満になる場合は何もしません。
		/// @remark Bevel と Miter は、直線上の折り返しに角を追加しません。
		/// @return *this
		const Quad& overwriteFrame(MutableImageView dst, JoinStyle joinStyle, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 四角形の内側と外側の太さを指定して、枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param innerThickness 輪郭から内側への太さ
		/// @param outerThickness 輪郭から外側への太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 頂点の回り順にかかわらず、偶奇規則による塗りつぶし領域を内側とします。角は Bevel 結合になります。
		/// @remark 太さが負、両方の太さが 0、または塗りつぶし領域を持たない場合は何もしません。
		/// @return *this
		const Quad& overwriteFrame(MutableImageView dst, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 四角形の内側と外側の太さを指定して、枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param joinStyle 角の結合方法
		/// @param innerThickness 輪郭から内側への太さ
		/// @param outerThickness 輪郭から外側への太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 頂点の回り順にかかわらず、偶奇規則による塗りつぶし領域を内側とします。
		/// @remark 太さが負、両方の太さが 0、または塗りつぶし領域を持たない場合は何もしません。
		/// @return *this
		const Quad& overwriteFrame(MutableImageView dst, JoinStyle joinStyle, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形を描きます。
		/// @param color 四角形の色
		/// @return *this
		const Quad& draw(const ColorF& color = Palette::White) const;

		/// @brief 四角形を描きます。
		/// @param color0 頂点 0 の色
		/// @param color1 頂点 1 の色
		/// @param color2 頂点 2 の色
		/// @param color3 頂点 3 の色
		/// @return *this
		const Quad& draw(const ColorF& color0, const ColorF& color1, const ColorF& color2, const ColorF& color3) const;

		/// @brief 四角形を描きます。
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Quad& draw(const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四角形の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 枠の色
		/// @param joinStyle 線分の結合スタイル
		/// @return *this
		const Quad& drawFrame(double thickness = 1.0, const ColorF& color = Palette::White, JoinStyle joinStyle = JoinStyle::Bevel) const;

		/// @brief 四角形の枠を描きます。
		/// @param innerThickness 基準の四角形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の四角形から外側方向への枠の太さ（ピクセル）
		/// @param color 枠の色
		/// @param joinStyle 角の結合方法
		/// @remark 頂点の回り順にかかわらず、偶奇規則による塗りつぶし領域を内側とします。
		/// @remark 太さが負、両方の太さが 0、または塗りつぶし領域を持たない場合は何もしません。
		/// @return *this
		const Quad& drawFrame(double innerThickness, double outerThickness, const ColorF& color = Palette::White, JoinStyle joinStyle = JoinStyle::Bevel) const;

		/// @brief 四角形の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @param joinStyle 線分の結合スタイル
		/// @return *this
		const Quad& drawFrame(double thickness, const Brush2D& brush, JoinStyle joinStyle = JoinStyle::Bevel) const;

		/// @brief 四角形の枠を描きます。
		/// @param innerThickness 基準の四角形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の四角形から外側方向への枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @param joinStyle 角の結合方法
		/// @remark 頂点の回り順にかかわらず、偶奇規則による塗りつぶし領域を内側とします。
		/// @remark 太さが負、両方の太さが 0、または塗りつぶし領域を持たない場合は何もしません。
		/// @return *this
		const Quad& drawFrame(double innerThickness, double outerThickness, const Brush2D& brush, JoinStyle joinStyle = JoinStyle::Bevel) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャを四角形に貼り付けた TexturedQuad を返します。
		/// @param texture テクスチャ
		/// @return TexturedQuad
		[[nodiscard]]
		TexturedQuad operator ()(const Texture& texture) const;

		/// @brief テクスチャ領域を四角形に貼り付けた TexturedQuad を返します。
		/// @param textureRegion テクスチャ領域
		/// @return TexturedQuad
		[[nodiscard]]
		TexturedQuad operator ()(const TextureRegion& textureRegion) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 出力ストリームに Quad の内容を出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value Quad
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Quad& value)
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

		/// @brief 入力ストリームから Quad の内容を読み込みます。
		/// @tparam CharType 入力ストリームの文字型
		/// @param input 入力ストリーム
		/// @param value Quad の格納先
		/// @return 入力ストリーム
		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, Quad& value)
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

		/// @brief Quad を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value Quad
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const Quad& value);

	private:

		[[noreturn]]
		static void ThrowVertexAtIndexOutOfRange();

		[[noreturn]]
		static void ThrowSideAtIndexOutOfRange();

		[[noreturn]]
		static void ThrowTriangleAtIndexOutOfRange();
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::Quad>
{
	std::string tag;

	constexpr auto parse(format_parse_context& ctx)
	{
		return s3d::FmtHelper::GetFormatTag(tag, ctx);
	}

	format_context::iterator format(const s3d::Quad& value, format_context& ctx) const;
};

template <>
struct fmt::formatter<s3d::Quad, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::Quad& value, s3d::BufferContext& ctx) const;
};

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::Quad>
{
	[[nodiscard]]
	size_t operator ()(const s3d::Quad& value) const noexcept
	{
		return value.hash();
	}
};
