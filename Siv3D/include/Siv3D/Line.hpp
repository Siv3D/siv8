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
# include "PointsAndVectors.hpp"
# include "Colors.hpp"
# include "CurveQuality.hpp"
# include "Array.hpp"
# include "Optional.hpp"
# include "PredefinedNamedParameter.hpp"
# include "PredefinedYesNo.hpp"
# include "JoinStyle.hpp"
# include "SpringStyle.hpp"

namespace s3d
{
	enum class LineCap : uint8;
	struct LineStyle;

	////////////////////////////////////////////////////////////////
	//
	//	Line
	//
	////////////////////////////////////////////////////////////////

	/// @brief 線分
	struct Line
	{
		/// @brief 線分の座標を表現する型
		using position_type	= Vec2;

		/// @brief 始点から終点までの移動量を表現する型
		using vector_type	= position_type;

		/// @brief 線分の座標の成分の型
		using value_type	= position_type::value_type;

		/// @brief 線分の開始位置
		position_type start;

		/// @brief 線分の終点位置
		position_type end;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Line() = default;

		/// @brief 線分を作成します。
		/// @param startX 始点の X 座標
		/// @param startY 始点の Y 座標
		/// @param endX 終点の X 座標
		/// @param endY 終点の Y 座標
		[[nodiscard]]
		constexpr Line(value_type startX, value_type startY, value_type endX, value_type endY) noexcept;

		/// @brief 線分を作成します。
		/// @param startX 始点の X 座標
		/// @param startY 始点の Y 座標
		/// @param endX 終点の X 座標
		/// @param endY 終点の Y 座標
		[[nodiscard]]
		constexpr Line(Concept::Arithmetic auto startX, Concept::Arithmetic auto startY, Concept::Arithmetic auto endX, Concept::Arithmetic auto endY) noexcept;

		/// @brief 線分を作成します。
		/// @param _start 始点の座標
		/// @param endX 終点の X 座標
		/// @param endY 終点の Y 座標
		[[nodiscard]]
		constexpr Line(position_type _start, value_type endX, value_type endY) noexcept;

		/// @brief 線分を作成します。
		/// @param _start 始点の座標
		/// @param endX 終点の X 座標
		/// @param endY 終点の Y 座標
		[[nodiscard]]
		constexpr Line(position_type _start, Concept::Arithmetic auto endX, Concept::Arithmetic auto endY) noexcept;

		/// @brief 線分を作成します。
		/// @param startX 始点の X 座標
		/// @param startY 始点の Y 座標
		/// @param _end 終点の座標
		[[nodiscard]]
		constexpr Line(value_type startX, value_type startY, position_type _end) noexcept;

		/// @brief 線分を作成します。
		/// @param startX 始点の X 座標
		/// @param startY 始点の Y 座標
		/// @param _end 終点の座標
		[[nodiscard]]
		constexpr Line(Concept::Arithmetic auto startX, Concept::Arithmetic auto startY, position_type _end) noexcept;

		/// @brief 線分を作成します。
		/// @param _start 始点の座標
		/// @param _end 終点の座標
		[[nodiscard]]
		constexpr Line(position_type _start, position_type _end) noexcept;

		/// @brief 線分を作成します。
		/// @param originX 始点の X 座標
		/// @param originY 始点の Y 座標
		/// @param offset 始点から終点までの移動量
		[[nodiscard]]
		constexpr Line(value_type originX, value_type originY, Arg::offset_<vector_type> offset) noexcept;

		/// @brief 線分を作成します。
		/// @param originX 始点の X 座標
		/// @param originY 始点の Y 座標
		/// @param offset 始点から終点までの移動量
		[[nodiscard]]
		constexpr Line(Concept::Arithmetic auto originX, Concept::Arithmetic auto originY, Arg::offset_<vector_type> offset) noexcept;

		/// @brief 線分を作成します。
		/// @param origin 始点の座標
		/// @param offset 始点から終点までの移動量
		[[nodiscard]]
		constexpr Line(position_type origin, Arg::offset_<vector_type> offset) noexcept;

		/// @brief 線分を作成します。
		/// @param originX 始点の X 座標
		/// @param originY 始点の Y 座標
		/// @param angle 始点から見た終点の方向（ラジアン）
		/// @param length 線分の長さ
		[[nodiscard]]
		Line(value_type originX, value_type originY, Arg::angle_<value_type> angle, value_type length) noexcept;

		/// @brief 線分を作成します。
		/// @param originX 始点の X 座標
		/// @param originY 始点の Y 座標
		/// @param angle 始点から見た終点の方向（ラジアン）
		/// @param length 線分の長さ
		[[nodiscard]]
		Line(value_type originX, value_type originY, Arg::angle_<value_type> angle, Concept::Arithmetic auto length) noexcept;

		/// @brief 線分を作成します。
		/// @param origin 始点の座標
		/// @param angle 始点から見た終点の方向（ラジアン）
		/// @param length 線分の長さ
		[[nodiscard]]
		Line(position_type origin, Arg::angle_<value_type> angle, value_type length) noexcept;

		/// @brief 線分を作成します。
		/// @param origin 始点の座標
		/// @param angle 始点から見た終点の方向（ラジアン）
		/// @param length 線分の長さ
		[[nodiscard]]
		Line(position_type origin, Arg::angle_<value_type> angle, Concept::Arithmetic auto length) noexcept;

		/// @brief 線分を作成します。
		/// @param center 線分の中心座標
		/// @param vector 始点から終点までの移動量
		[[nodiscard]]
		constexpr Line(Arg::center_<position_type> center, vector_type vector) noexcept;

		/// @brief 線分を作成します。
		/// @param center 線分の中心座標
		/// @param angle 始点から見た終点の方向（ラジアン）
		/// @param length 線分の長さ
		[[nodiscard]]
		Line(Arg::center_<position_type> center, Arg::angle_<value_type> angle, value_type length) noexcept;

		/// @brief 線分を作成します。
		/// @param center 線分の中心座標
		/// @param angle 始点から見た終点の方向（ラジアン）
		/// @param length 線分の長さ
		[[nodiscard]]
		Line(Arg::center_<position_type> center, Arg::angle_<value_type> angle, Concept::Arithmetic auto length) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの Line が等しいかを返します。
		/// @param lhs 一方の Line
		/// @param rhs もう一方の Line
		/// @return 2 つの Line が等しい場合 true, それ以外の場合は false
		[[nodiscard]]
		friend constexpr bool operator ==(const Line lhs, const Line rhs) noexcept
		{
			return ((lhs.start == rhs.start)
				 && (lhs.end == rhs.end));
		}

		////////////////////////////////////////////////////////////////
		//
		//	withStart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点を変更した新しい線分を返します。
		/// @param startX 新しい始点の X 座標
		/// @param startY 新しい始点の Y 座標
		/// @return 始点を変更した新しい線分
		[[nodiscard]]
		constexpr Line withStart(value_type startX, value_type startY) const noexcept;

		/// @brief 始点を変更した新しい線分を返します。
		/// @param _start 新しい始点の座標
		/// @return 始点を変更した新しい線分
		[[nodiscard]]
		constexpr Line withStart(position_type _start) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withEnd
		//
		////////////////////////////////////////////////////////////////

		/// @brief 終点を変更した新しい線分を返します。
		/// @param endX 新しい終点の X 座標
		/// @param endY 新しい終点の Y 座標
		/// @return 終点を変更した新しい線分
		[[nodiscard]]
		constexpr Line withEnd(value_type endX, value_type endY) const noexcept;

		/// @brief 終点を変更した新しい線分を返します。
		/// @param _end 新しい終点の座標
		/// @return 終点を変更した新しい線分
		[[nodiscard]]
		constexpr Line withEnd(position_type _end) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を変更した新しい線分を返します。
		/// @param x 新しい中心座標の X 座標
		/// @param y 新しい中心座標の Y 座標
		/// @return 中心座標を変更した新しい線分
		[[nodiscard]]
		constexpr Line withCenter(value_type x, value_type y) const noexcept;

		/// @brief 中心座標を変更した新しい線分を返します。
		/// @param _center 新しい中心座標
		/// @return 中心座標を変更した新しい線分
		[[nodiscard]]
		constexpr Line withCenter(position_type _center) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setStart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点を変更します。
		/// @param startX 新しい始点の X 座標
		/// @param startY 新しい始点の Y 座標
		/// @return *this
		constexpr Line& setStart(value_type startX, value_type startY) noexcept;

		/// @brief 始点を変更します。
		/// @param _start 新しい始点の座標
		/// @return *this
		constexpr Line& setStart(position_type _start) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setEnd
		//
		////////////////////////////////////////////////////////////////

		/// @brief 終点を変更します。
		/// @param endX 新しい終点の X 座標
		/// @param endY 新しい終点の Y 座標
		/// @return *this
		constexpr Line& setEnd(value_type endX, value_type endY) noexcept;

		/// @brief 終点を変更します。
		/// @param _end 新しい終点の座標
		/// @return *this
		constexpr Line& setEnd(position_type _end) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を変更します。
		/// @param x 新しい中心座標の X 座標
		/// @param y 新しい中心座標の Y 座標
		/// @return *this
		constexpr Line& setCenter(value_type x, value_type y) noexcept;

		/// @brief 中心座標を変更します。
		/// @param _center 新しい中心座標
		/// @return *this
		constexpr Line& setCenter(position_type _center) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分を変更します。
		/// @param startX 新しい始点の X 座標
		/// @param startY 新しい始点の Y 座標
		/// @param endX 新しい終点の X 座標
		/// @param endY 新しい終点の Y 座標
		/// @return *this
		constexpr Line& set(value_type startX, value_type startY, value_type endX, value_type endY) noexcept;

		/// @brief 線分を変更します。
		/// @param _start 新しい始点の座標
		/// @param endX 新しい終点の X 座標
		/// @param endY 新しい終点の Y 座標
		/// @return *this
		constexpr Line& set(position_type _start, value_type endX, value_type endY) noexcept;

		/// @brief 線分を変更します。
		/// @param startX 新しい始点の X 座標
		/// @param startY 新しい始点の Y 座標
		/// @param _end 新しい終点の座標
		/// @return *this
		constexpr Line& set(value_type startX, value_type startY, position_type _end) noexcept;

		/// @brief 線分を変更します。
		/// @param _start 新しい始点の座標
		/// @param _end 新しい終点の座標
		/// @return *this
		constexpr Line& set(position_type _start, position_type _end) noexcept;

		/// @brief 線分を変更します。
		/// @param line 新しい線分
		/// @return *this
		constexpr Line& set(const Line& line) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 座標を移動した新しい線分を返します。
		/// @param x X 軸方向の移動量
		/// @param y Y 軸方向の移動量
		/// @return 座標を移動した新しい線分
		[[nodiscard]]
		constexpr Line movedBy(value_type x, value_type y) const noexcept;

		/// @brief 座標を移動した新しい線分を返します。
		/// @param v 移動量
		/// @return 座標を移動した新しい線分
		[[nodiscard]]
		constexpr Line movedBy(vector_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分を移動させます。
		/// @param x X 軸方向の移動量
		/// @param y Y 軸方向の移動量
		/// @return *this
		constexpr Line& moveBy(value_type x, value_type y) noexcept;

		/// @brief 線分を移動させます。
		/// @param v 移動量
		/// @return *this
		constexpr Line& moveBy(vector_type v) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 座標をオフセットした新しい線分を返します。
		/// @param x X 軸方向のオフセット量
		/// @param y Y 軸方向のオフセット量
		/// @return 新しい線分
		[[nodiscard]]
		constexpr Line withOffset(value_type x, value_type y) const noexcept;

		/// @brief 座標をオフセットした新しい線分を返します。
		/// @param v オフセット量
		///	@return 新しい線分
		[[nodiscard]]
		constexpr Line withOffset(vector_type v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸方向にオフセットした新しい線分を返します。
		/// @param x オフセット量
		/// @return 新しい線分
		[[nodiscard]]
		constexpr Line withOffsetX(value_type x) const noexcept;

		/// @brief Y 軸方向にオフセットした新しい線分を返します。
		/// @param y オフセット量
		/// @return 新しい線分
		[[nodiscard]]
		constexpr Line withOffsetY(value_type y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	stretched
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分を伸縮した新しい線分を返します。
		/// @param extensionBothSides 両側に伸縮する量（合わせて、この 2 倍の長さが追加されます）
		/// @return 線分を伸縮した新しい線分
		[[nodiscard]]
		Line stretched(value_type extensionBothSides) const noexcept;

		/// @brief 線分を伸縮した新しい線分を返します。
		/// @param extensionStart 始点側に伸縮する量
		/// @param extensionEnd 終点側に伸縮する量
		/// @return 線分を伸縮した新しい線分
		[[nodiscard]]
		Line stretched(value_type extensionStart, value_type extensionEnd) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFromStart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点を固定して線分を拡大縮小した新しい線分を返します。
		/// @param scale 拡大倍率
		/// @return 始点を固定して線分を拡大縮小した新しい線分
		[[nodiscard]]
		Line scaledFromStart(value_type scale) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFromEnd
		//
		////////////////////////////////////////////////////////////////

		/// @brief 終点を固定して線分を拡大縮小した新しい線分を返します。
		/// @param scale 拡大倍率
		/// @return 終点を固定して線分を拡大縮小した新しい線分
		[[nodiscard]]
		Line scaledFromEnd(value_type scale) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFromCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心を固定して線分を拡大縮小した新しい線分を返します。
		/// @param scale 拡大倍率
		/// @return 中心を固定して線分を拡大縮小した新しい線分
		[[nodiscard]]
		Line scaledFromCenter(value_type scale) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAtStart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点を固定して時計回りに回転させた新しい線分を返します。
		/// @param angle 回転角度（ラジアン）
		/// @return 始点を固定して回転させた新しい線分
		[[nodiscard]]
		Line rotatedAtStart(double angle) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotateAtStart
		//
		////////////////////////////////////////////////////////////////
		
		/// @brief 始点を固定して時計回りに回転させます。
		/// @param angle 回転角度（ラジアン）
		/// @return *this
		Line& rotateAtStart(double angle) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAtEnd
		//
		////////////////////////////////////////////////////////////////

		/// @brief 終点を固定して時計回りに回転させた新しい線分を返します。
		/// @param angle 回転角度（ラジアン）
		/// @return 終点を固定して回転させた新しい線分
		[[nodiscard]]
		Line rotatedAtEnd(double angle) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotateAtEnd
		//
		////////////////////////////////////////////////////////////////

		/// @brief 終点を固定して時計回りに回転させます。
		/// @param angle 回転角度（ラジアン）
		/// @return *this
		Line& rotateAtEnd(double angle) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAtCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心を固定して時計回りに回転させた新しい線分を返します。
		/// @param angle 回転角度（ラジアン）
		/// @return 中心を固定して回転させた新しい線分
		[[nodiscard]]
		Line rotatedAtCenter(double angle) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotateAtCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心を固定して時計回りに回転させます。
		/// @param angle 回転角度（ラジアン）
		/// @return *this
		Line& rotateAtCenter(double angle) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vector
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点から終点までの移動量を返します。
		/// @return 始点から終点までの移動量
		[[nodiscard]]
		constexpr vector_type vector() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	normalizedVector
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分の方向（始点から終点へのベクトル）を正規化したベクトルを返します。
		/// @return 線分の方向を表す単位ベクトル。線分の長さが 0 の場合はゼロベクトル
		[[nodiscard]]
		vector_type normalizedVector() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	perpendicularUnitVector
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分の方向（始点から終点へのベクトル）に直交する単位ベクトルを返します。
		/// @return 線分の方向に直交する単位ベクトル。線分の長さが 0 の場合はゼロベクトル
		[[nodiscard]]
		vector_type perpendicularUnitVector() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reversed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点と終点を入れ替えた新しい線分を返します。
		/// @return 始点と終点を入れ替えた新しい線分
		[[nodiscard]]
		constexpr Line reversed() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reverse
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点と終点を入れ替えます。
		/// @return *this
		constexpr Line& reverse() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分が 0 より大きい長さを持つかを返します。
		/// @return 線分が 0 より大きい長さを持つ場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool hasLength() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	length
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分の長さを返します。
		/// @return 線分の長さ
		[[nodiscard]]
		value_type length() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	lengthSq
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分の長さの二乗を返します。
		/// @return 線分の長さの二乗
		[[nodiscard]]
		constexpr value_type lengthSq() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vertices
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分の始点と終点の座標を配列にして返します。
		/// @return 線分の始点と終点の座標を格納した配列
		[[nodiscard]]
		constexpr std::array<position_type, 2> vertices() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vertexAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの頂点座標の参照を返します
		/// @param index インデックス（0: 始点, 1: 終点）
		/// @return 指定したインデックスの頂点座標の参照
		/// @throw std::out_of_range index が 0 または 1 でない場合
		[[nodiscard]]
		position_type& vertexAtIndex(size_t index);

		/// @brief 指定したインデックスの頂点座標の参照を返します
		/// @param index インデックス（0: 始点, 1: 終点）
		/// @return 指定したインデックスの頂点座標の参照
		[[nodiscard]]
		const position_type& vertexAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	pointAtLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分（またはその延長線）上で始点から指定した長さの距離にある座標を返します。
		/// @param length 始点からの距離
		/// @return 線分（またはその延長線）上で始点から指定した長さの距離にある座標
		/// @remark 線分の長さが 0 の場合は始点の座標を返します。
		[[nodiscard]]
		position_type pointAtLength(double length) const;

		////////////////////////////////////////////////////////////////
		//
		//	interpolatedPointAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分の長さを 1 として、線分（またはその延長線）上で指定した位置に対応する座標を返します。
		/// @param t 位置（始点から、線分の長さを 1 とした場合の位置）
		/// @return 線分（またはその延長線）上で指定した位置に対応する座標
		[[nodiscard]]
		constexpr position_type interpolatedPointAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	center
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分の中心座標を返します。
		/// @return 線分の中心座標
		[[nodiscard]]
		constexpr position_type center() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	closestPointTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標に最も近い線分上の座標を返します。
		/// @param pos 座標
		/// @return 指定した座標に最も近い線分上の座標
		[[nodiscard]]
		position_type closestPointTo(position_type pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	projectPoint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標を、線分を通る直線に射影した座標を返します。
		/// @param pos 座標
		/// @return 指定した座標を、線分を通る直線に射影した座標
		/// @remark `.closestPointTo(pos)` と異なり、線分の範囲外の座標を返すことがあります。
		[[nodiscard]]
		position_type projectPoint(position_type pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	distanceFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標からの距離を返します。
		/// @param pos 座標
		/// @return 指定した座標からの距離
		/// @remark `.distanceTo(pos)` と同じです。
		[[nodiscard]]
		double distanceFrom(position_type pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	distanceFromSq
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標からの距離の二乗を返します。
		/// @param pos 座標
		/// @return 指定した座標からの距離の二乗
		/// @remark `.distanceToSq(pos)` と同じです。
		[[nodiscard]]
		double distanceFromSq(position_type pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	distanceTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標への距離を返します。
		/// @param pos 座標
		/// @return 指定した座標への距離
		/// @remark `.distanceFrom(pos)` と同じです。
		[[nodiscard]]
		double distanceTo(position_type pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	distanceToSq
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標への距離の二乗を返します。
		/// @param pos 座標
		/// @return 指定した座標への距離の二乗
		/// @remark `.distanceFromSq(pos)` と同じです。
		[[nodiscard]]
		double distanceToSq(position_type pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	boundingRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分を囲む最小の長方形を返します。
		/// @return 線分を囲む最小の長方形
		[[nodiscard]]
		constexpr RectF boundingRect() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withThickness
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分に太さを与えて作成した、新しい四角形を返します。
		/// @param thickness 太さ
		/// @return 新しい四角形
		[[nodiscard]]
		Quad withThickness(double thickness) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeMiterBufferPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分を太らせて作成した、新しい Polygon を返します。
		/// @param distance 太らせる距離
		/// @return 線分に垂直な端をもつ長方形。distance が 0 以下、または線分の長さが 0 の場合は空の Polygon
		[[nodiscard]]
		Polygon computeMiterBufferPolygon(double distance) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeRoundBufferPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分の両端を半円で丸く太らせた、カプセル形状の Polygon を返します。
		/// @param distance 太らせる距離
		/// @param curveQuality 半円の分割品質。同じ半径の Circle::asPolygon() と同じ品質指定です。
		/// @return カプセル形状の Polygon。distance が 0 以下の場合は空の Polygon
		/// @remark 線分の長さが 0 の場合は、始点を中心、distance を半径とする Circle::asPolygon(curveQuality) と同じ多角形を返します。
		[[nodiscard]]
		Polygon computeRoundBufferPolygon(double distance, const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の線分との線形補間を返します。
		/// @param other 別の線分
		/// @param f 補間係数
		/// @return 線形補間された線分
		[[nodiscard]]
		constexpr Line lerp(const Line& other, double f) const noexcept;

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

		/// @brief 線分を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 線分の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& paint(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param lineCap 線端の形状
		/// @param thickness 線分の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& paint(ImagePaintTarget dst, LineCap lineCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点の線端の形状
		/// @param endCap 終点の線端の形状
		/// @param thickness 線分の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @see ImageDraw::Line()
		/// @return *this
		const Line& paint(ImagePaintTarget dst, LineCap startCap, LineCap endCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 線分の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& overwrite(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param lineCap 線端の形状
		/// @param thickness 線分の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& overwrite(MutableImageView dst, LineCap lineCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点の線端の形状
		/// @param endCap 終点の線端の形状
		/// @param thickness 線分の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @see ImageDraw::Line()
		/// @return *this
		const Line& overwrite(MutableImageView dst, LineCap startCap, LineCap endCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分をもとに矢印を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param width 矢印の線の幅
		/// @param headSize 先端で線幅に加える幅と先端の長さ（同じ値）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 始点の線端は Flat です。
		/// @see ImageDraw::Arrow()
		/// @return *this
		const Line& paintArrow(ImagePaintTarget dst, double width, double headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分をもとに矢印を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param width 矢印の線の幅
		/// @param headSize 先端で線幅に加える幅と先端の長さ（幅, 長さ）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 始点の線端は Flat です。
		/// @see ImageDraw::Arrow()
		/// @return *this
		const Line& paintArrow(ImagePaintTarget dst, double width, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分をもとに矢印を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点（尾側）の線端の形状
		/// @param width 矢印の線の幅
		/// @param headSize 先端で線幅に加える幅と先端の長さ（同じ値）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @see ImageDraw::Arrow()
		/// @return *this
		const Line& paintArrow(ImagePaintTarget dst, LineCap startCap, double width, double headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分をもとに矢印を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点（尾側）の線端の形状
		/// @param width 矢印の線の幅
		/// @param headSize 先端で線幅に加える幅と先端の長さ（幅, 長さ）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @see ImageDraw::Arrow()
		/// @return *this
		const Line& paintArrow(ImagePaintTarget dst, LineCap startCap, double width, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分をもとに矢印を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param width 矢印の線の幅
		/// @param headSize 先端で線幅に加える幅と先端の長さ（同じ値）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 始点の線端は Flat です。
		/// @see ImageDraw::Arrow()
		/// @return *this
		const Line& overwriteArrow(MutableImageView dst, double width, double headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分をもとに矢印を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param width 矢印の線の幅
		/// @param headSize 先端で線幅に加える幅と先端の長さ（幅, 長さ）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @remark 始点の線端は Flat です。
		/// @see ImageDraw::Arrow()
		/// @return *this
		const Line& overwriteArrow(MutableImageView dst, double width, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分をもとに矢印を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点（尾側）の線端の形状
		/// @param width 矢印の線の幅
		/// @param headSize 先端で線幅に加える幅と先端の長さ（同じ値）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @see ImageDraw::Arrow()
		/// @return *this
		const Line& overwriteArrow(MutableImageView dst, LineCap startCap, double width, double headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分をもとに矢印を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点（尾側）の線端の形状
		/// @param width 矢印の線の幅
		/// @param headSize 先端で線幅に加える幅と先端の長さ（幅, 長さ）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @see ImageDraw::Arrow()
		/// @return *this
		const Line& overwriteArrow(MutableImageView dst, LineCap startCap, double width, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分をもとに両方向矢印を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param width 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& paintDoubleHeadedArrow(ImagePaintTarget dst, double width, double headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分をもとに両方向矢印を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param width 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& paintDoubleHeadedArrow(ImagePaintTarget dst, double width, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分をもとに両方向矢印を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param width 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& overwriteDoubleHeadedArrow(MutableImageView dst, double width, double headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 線分をもとに両方向矢印を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param width 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Line& overwriteDoubleHeadedArrow(MutableImageView dst, double width, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分を描きます。
		/// @param color 色
		/// @return *this
		const Line& draw(const ColorF& color = Palette::White) const;

		/// @brief 線分を描きます。
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& draw(const ColorF& colorStart, const ColorF& colorEnd) const;

		/// @brief 線分を描きます。
		/// @param thickness 線分の太さ
		/// @param color 色
		/// @return *this
		const Line& draw(double thickness, const ColorF& color = Palette::White) const;

		/// @brief 線分を描きます。
		/// @param thickness 線分の太さ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& draw(double thickness, const ColorF& colorStart, const ColorF& colorEnd) const;

		/// @brief 線分を描きます。
		/// @param startCap 始点側の形状
		/// @param endCap 終点側の形状
		/// @param thickness 線分の太さ
		/// @param color 色
		/// @return *this
		const Line& draw(LineCap startCap, LineCap endCap, double thickness, const ColorF& color = Palette::White) const;

		/// @brief 線分を描きます。
		/// @param startCap 始点側の形状
		/// @param endCap 終点側の形状
		/// @param thickness 線分の太さ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& draw(LineCap startCap, LineCap endCap, double thickness, const ColorF& colorStart, const ColorF& colorEnd) const;

		/// @brief 線分を描きます。
		/// @param style 線のスタイル
		/// @param thickness 線分の太さ
		/// @param color 色
		/// @return *this
		const Line& draw(const LineStyle& style, double thickness, const ColorF& color = Palette::White) const;

		/// @brief 線分を描きます。
		/// @param style 線のスタイル
		/// @param thickness 線分の太さ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& draw(const LineStyle& style, double thickness, const ColorF& colorStart, const ColorF& colorEnd) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawUncapped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点や終点をキャップせずに線分を描きます。
		/// @param color 色
		/// @return *this
		const Line& drawUncapped(const ColorF& color = Palette::White) const;

		/// @brief 始点や終点をキャップせずに線分を描きます。
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& drawUncapped(const ColorF& colorStart, const ColorF& colorEnd) const;

		/// @brief 始点や終点をキャップせずに線分を描きます。
		/// @param thickness 線分の太さ
		/// @param color 色
		/// @return *this
		const Line& drawUncapped(double thickness, const ColorF& color = Palette::White) const;

		/// @brief 始点や終点をキャップせずに線分を描きます。
		/// @param thickness 線分の太さ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& drawUncapped(double thickness, const ColorF& colorStart, const ColorF& colorEnd) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawRounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点と終点が丸い線分を描きます。
		/// @param color 色
		/// @return *this
		const Line& drawRounded(const ColorF& color = Palette::White) const;

		/// @brief 始点と終点が丸い線分を描きます。
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& drawRounded(const ColorF& colorStart, const ColorF& colorEnd) const;

		/// @brief 始点と終点が丸い線分を描きます。
		/// @param thickness 線分の太さ
		/// @param color 色
		/// @return *this
		const Line& drawRounded(double thickness, const ColorF& color = Palette::White) const;

		/// @brief 始点と終点が丸い線分を描きます。
		/// @param thickness 線分の太さ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& drawRounded(double thickness, const ColorF& colorStart, const ColorF& colorEnd) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawShadow
		//
		////////////////////////////////////////////////////////////////

		/// @brief `draw(thickness)` と同じ両端が四角い実線の影だけを描きます。
		/// @param thickness 線の太さ（ピクセル）。0 以下なら描きません。
		/// @param offset 本体から影をずらす量（ピクセル）
		/// @param blur 輪郭の内外を合わせたぼかしの幅（ピクセル）。0 以下ならぼかしません。
		/// @param spread 輪郭を外側に広げる量（ピクセル）。負の値で縮めます。
		/// @param color 影の色
		/// @param fill 影の中央部を塗りつぶすか
		/// @return `*this`
		/// @see @ref line_shadow_caps
		const Line& drawShadow(double thickness, const Vec2& offset, double blur, double spread = 0.0, const ColorF& color = ColorF{ 0.0, 0.5 }, bool fill = true) const;

		/// @anchor line_shadow_caps
		/// @brief 両端の形状を指定して実線の影だけを描きます。
		/// @param cap 両端の形状。省略時は LineCap::Square
		/// @param thickness 線の太さ（ピクセル）。0 以下なら描きません。
		/// @param offset 本体から影をずらす量（ピクセル）。線の向きによらず描画座標で指定します。
		/// @param blur 輪郭の内外を合わせたぼかしの幅（ピクセル）。0 以下ならぼかしません。
		/// @param spread 輪郭を外側に広げる量（ピクセル）。負の値で縮めます。
		/// @param color 影の色
		/// @param fill 影の中央部を塗りつぶすか
		/// @return `*this`
		/// @remark 長さ 0 では Square は軸に平行な正方形、Round は円です。Flat は `spread > 0` のときだけ長方形になります。
		/// @remark 多数の線をすべての影より手前に描ける場合、影をまとめて描いてから本体をまとめて描くと描画回数を減らせます。
		/// 交差部分の影を重ねず一つにまとめる場合は ShadowLayer2D を使います。
		/// @code
		/// const Line line{ 40, 80, 160, 40 };
		/// line.drawShadow(LineCap::Round, 12, { 0, 4 }, 16).drawRounded(12, Palette::Orange);
		/// @endcode
		/// @see @ref shadow_skip_fill "RectF::drawShadow() の共通仕様と使用例"
		const Line& drawShadow(LineCap cap, double thickness, const Vec2& offset, double blur, double spread = 0.0, const ColorF& color = ColorF{ 0.0, 0.5 }, bool fill = true) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawGlow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両端が四角い実線の光彩だけを加算描画します。
		/// @param thickness 線の太さ（ピクセル）。0 以下なら描きません。
		/// @param blur 輪郭の内外を合わせたぼかしの幅（ピクセル）。0 以下ならぼかしません。
		/// @param color 光の色
		/// @param intensity 光の強度。0 以下なら描きません。
		/// @param spread 輪郭を外側に広げる量（ピクセル）。負の値で縮めます。
		/// @return `*this`
		/// @see @ref shape_glow "RectF::drawGlow() の共通仕様と使用例"
		const Line& drawGlow(double thickness, double blur, const ColorF& color, double intensity = 1.0, double spread = 0.0) const;

		/// @brief 両端の形状を指定して実線の光彩だけを加算描画します。
		/// @param cap 両端の形状。省略時は LineCap::Square
		/// @param thickness 線の太さ（ピクセル）。0 以下なら描きません。
		/// @param blur 輪郭の内外を合わせたぼかしの幅（ピクセル）。0 以下ならぼかしません。
		/// @param color 光の色
		/// @param intensity 光の強度。0 以下なら描きません。
		/// @param spread 輪郭を外側に広げる量（ピクセル）。負の値で縮めます。
		/// @return `*this`
		/// @remark 長さ 0 のときの形状は @ref line_shadow_caps "Line::drawShadow()" と同じです。
		/// @code
		/// const Line beam{ 40, 80, 160, 40 };
		/// beam.drawGlow(LineCap::Round, 4, 32, Palette::Cyan, 1.8).drawRounded(4, Palette::White);
		/// @endcode
		/// @see @ref shape_glow "RectF::drawGlow() の共通仕様と使用例"
		const Line& drawGlow(LineCap cap, double thickness, double blur, const ColorF& color, double intensity = 1.0, double spread = 0.0) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawSpring
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点と終点を結ぶばねを描きます。
		/// @param thickness 線の太さ。0 以下では描きません。
		/// @param color 線の色
		/// @param joinStyle 折れ目の結合方法。JoinStyle::Round で角を丸めます。
		/// @return `*this`
		/// @see @ref line_draw_spring
		const Line& drawSpring(double thickness = 1.0, const ColorF& color = Palette::White, JoinStyle joinStyle = JoinStyle::Bevel) const;

		/// @anchor line_draw_spring
		/// @brief 巻き数や幅を指定して、始点と終点を結ぶばねを描きます。
		/// @param style ばねの形状。例えば `{ .turns = 8, .width = 24 }`
		/// @param thickness 線の太さ。0 以下では描きません。
		/// @param color 線の色
		/// @param joinStyle 折れ目の結合方法。JoinStyle::Miter では鋭角の先端が大きく突出します。
		/// @remark 1 巻きの間隔が線幅の 3 倍未満になると振幅を徐々に小さくし、2 倍以下では直線を描きます。両端は平らです。始点と終点が同じ場合は描きません。
		/// @return `*this`
		const Line& drawSpring(const SpringStyle& style, double thickness = 1.0, const ColorF& color = Palette::White, JoinStyle joinStyle = JoinStyle::Bevel) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分をもとに矢印を描きます。
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color 色
		/// @return *this
		const Line& drawArrow(double thickness = 1.0, double headSize = 5.0, const ColorF& color = Palette::White) const;

		/// @brief 線分をもとに矢印を描きます。
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& drawArrow(double thickness, double headSize, const ColorF& colorStart, const ColorF& colorEnd) const;

		/// @brief 矢印を描きます。
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color 色
		/// @return *this
		const Line& drawArrow(double thickness, const SizeF& headSize, const ColorF& color = Palette::White) const;

		/// @brief 線分をもとに矢印を描きます。
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& drawArrow(double thickness, const SizeF& headSize, const ColorF& colorStart, const ColorF& colorEnd) const;

		/// @brief 線分をもとに矢印を描きます。
		/// @param startCap 始点側の形状
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color 色
		/// @return *this
		const Line& drawArrow(LineCap startCap, double thickness = 1.0, double headSize = 5.0, const ColorF& color = Palette::White) const;

		/// @brief 線分をもとに矢印を描きます。
		/// @param startCap 始点側の形状
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& drawArrow(LineCap startCap, double thickness, double headSize, const ColorF& colorStart, const ColorF& colorEnd) const;

		/// @brief 矢印を描きます。
		/// @param startCap 始点側の形状
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color 色
		/// @return *this
		const Line& drawArrow(LineCap startCap, double thickness, const SizeF& headSize, const ColorF& color = Palette::White) const;

		/// @brief 線分をもとに矢印を描きます。
		/// @param startCap 始点側の形状
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param colorStart 始点側の色
		/// @param colorEnd 終点側の色
		/// @return *this
		const Line& drawArrow(LineCap startCap, double thickness, const SizeF& headSize, const ColorF& colorStart, const ColorF& colorEnd) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線分をもとに両方向矢印を描きます。
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color 色
		/// @return *this
		const Line& drawDoubleHeadedArrow(double thickness = 1.0, double headSize = 5.0, const ColorF& color = Palette::White) const;

		/// @brief 線分をもとに両方向矢印を描きます。
		/// @param thickness 矢印の線の幅
		/// @param headSize 矢印の三角形のサイズ
		/// @param color 色
		/// @return *this
		const Line& drawDoubleHeadedArrow(double thickness, const SizeF& headSize, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 出力ストリームに Line の内容を出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value Line
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Line& value)
		{
			return output << CharType('(')
				<< value.start << CharType(',') << CharType(' ')
				<< value.end << CharType(')');
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力ストリームから Line の内容を読み込みます。
		/// @tparam CharType 入力ストリームの文字型
		/// @param input 入力ストリーム
		/// @param value Line の格納先
		/// @return 入力ストリーム
		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, Line& value)
		{
			CharType unused;
			return input >> unused
				>> value.start >> unused
				>> value.end >> unused;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief Line を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value Rect
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const Line& value);

	private:

		[[noreturn]]
		static void ThrowVertexAtIndexOutOfRange();
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::Line>
{
	std::string tag;

	constexpr auto parse(format_parse_context& ctx)
	{
		return s3d::FmtHelper::GetFormatTag(tag, ctx);
	}

	format_context::iterator format(const s3d::Line& value, format_context& ctx) const;
};

template <>
struct fmt::formatter<s3d::Line, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::Line& value, s3d::BufferContext& ctx) const;
};

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::Line>
{
	[[nodiscard]]
	size_t operator ()(const s3d::Line& value) const noexcept
	{
		return value.hash();
	}
};
